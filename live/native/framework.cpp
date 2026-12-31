// Fuyi Application Framework v1. Protocolo local JSON, sin dependencia de GTK.
#include <glib.h>
#include <json-c/json.h>
#include <sys/file.h>
extern "C" {
#include <sys/pidfd.h>
}
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <memory>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;
using namespace std;
using J = json_object *;
using Json = unique_ptr<json_object, decltype(&json_object_put)>;
using Args = vector<string>;

Json own(J j) { return Json(j, json_object_put); }
J get(J j, const char *key) { return json_object_object_get(j, key); }
void put(J j, const char *key, const string &s) {
    json_object_object_add(j, key, json_object_new_string(s.c_str()));
}
string field(J j, const char *key) {
    J v = get(j, key);
    return json_object_is_type(v, json_type_string) ? json_object_get_string(v) : "";
}
void require(bool ok, const string &message) {
    if (!ok)
        throw runtime_error(message);
}
bool matches(const string &s, const char *pattern) {
    return g_regex_match_simple(pattern, s.c_str(), G_REGEX_DEFAULT, G_REGEX_MATCH_DEFAULT);
}
bool validId(const string &id) {
    return id.size() <= 180 && matches(id, R"(\A[a-z][a-z0-9]*(\.[a-z][a-z0-9-]*){2,}\z)");
}
bool validText(J v) {
    if (!json_object_is_type(v, json_type_string))
        return false;
    string s = json_object_get_string(v);
    return s.size() == size_t(json_object_get_string_len(v)) &&
           s.find_first_not_of(" \t\r\n") != string::npos;
}
Args values(J j, const char *key) {
    J a = get(j, key);
    require(json_object_is_type(a, json_type_array), string("Falta la lista ") + key);
    Args v;
    for (size_t i = 0; i < json_object_array_length(a); ++i) {
        J item = json_object_array_get_idx(a, i);
        require(validText(item), string("Valor inválido en ") + key);
        v.emplace_back(json_object_get_string(item));
    }
    return v;
}
Json readManifest(const fs::path &file, bool system) {
    require(fs::is_regular_file(file) && fs::file_size(file) <= 65536, "Archivo inválido o mayor a 64 KiB");
    ifstream f(file);
    string s(istreambuf_iterator<char>(f), {});
    auto parser = json_tokener_new();
    json_tokener_set_flags(parser, JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
    auto doc = own(json_tokener_parse_ex(parser, s.data(), s.size()));
    bool complete = json_tokener_get_parse_end(parser) == s.size();
    json_tokener_free(parser);
    J j = doc.get();
    require(complete && json_object_is_type(j, json_type_object), "JSON inválido");
    require(json_object_is_type(get(j,"schema"), json_type_int) &&
            json_object_get_int64(get(j,"schema")) == 1, "Esquema no admitido");
    string id = field(j,"id");
    for (auto key : {"origin", "state", "available", "pids", "canStop", "startedPid"})
        require(!get(j,key), string("Campo reservado: ") + key);
    require(validText(get(j,"id")) && validId(id), "Identificador inválido");
    require(system || (id.rfind("org.fuyios.", 0) != 0 && id.rfind("com.arcynox.fuyios.", 0) != 0), "Identificador reservado para FuyiOS");
    for (auto key : {"name", "developer", "lifecycle"})
        require(validText(get(j,key)), string("Falta ") + key);
    if (get(j,"versionPackage"))
        require(system && matches(field(j,"versionPackage"), R"(\A[a-z0-9][a-z0-9+.-]*\z)"),
                "Paquete de versión inválido");
    else
        require(validText(get(j,"version")), "Falta version");
    for (auto key : {"permissions","dependencies","capabilities","protocols",
                     "fileAssociations","backgroundServices"})
        values(j,key);
    auto args = values(j,"command");
    require(!args.empty() && fs::path(args.front()).is_absolute(), "El comando requiere una ruta absoluta");
    string mode = field(j,"lifecycle");
    require(mode == "managed" || mode == "launch" || (system && mode == "session"),
            "Ciclo de vida inválido");
    require(!get(j,"executable") || (system && fs::path(field(j,"executable")).is_absolute()),
            "Ejecutable alternativo inválido");
    return doc;
}

struct Process {
    int pid;
    string exe;
    Args args;
};
Args nulList(const string &name) {
    ifstream f(name);
    Args result;
    for (string s; getline(f, s, '\0');)
        result.push_back(s);
    return result;
}
vector<Process> processes() {
    vector<Process> result;
    for (auto &entry : fs::directory_iterator("/proc")) {
        auto path = entry.path();
        auto name = path.filename().string();
        struct stat st{};
        if (!g_ascii_isdigit(name.front()) || stat(path.c_str(), &st) || st.st_uid != getuid())
            continue;
        error_code ec;
        auto exe = fs::read_symlink(path / "exe", ec);
        if (ec)
            continue;
        auto args = nulList(path / "cmdline");
        if (!args.empty())
            result.push_back({stoi(name), exe.string(), move(args)});
    }
    return result;
}

// El PID evita atribuirle al programa los hijos que heredaron su entorno.
bool managed(int pid, const string &id) {
    auto env = nulList("/proc/" + to_string(pid) + "/environ");
    return find(env.begin(), env.end(), "FUYI_APPLICATION_ID=" + id) != env.end() &&
           find(env.begin(), env.end(), "FUYI_APPLICATION_PID=" + to_string(pid)) != env.end();
}
bool sameProgram(const Process &p, const Args &cmd, const string &exe) {
    if (p.exe != exe)
        return false;
    // Los lanzadores de FuyiOS comparten el binario fuyi y se distinguen por argv[0].
    if (fs::path(exe).filename() == "fuyi") {
        if (fs::path(p.args[0]).filename() != fs::path(cmd[0]).filename())
            return false;
        if (fs::path(cmd[0]).filename() == "fuyi-widgets")
            return (p.args.size() > 1 && p.args[1] == "--editar") == (cmd.size() > 1);
    }
    return p.args.size() >= cmd.size() && equal(cmd.begin()+1, cmd.end(), p.args.begin()+1);
}

void versions(map<string,Json> &apps) {
    Args args = {"/usr/bin/dpkg-query","-W","-f=${Package} ${db:Status-Status} ${Version}\\n"};
    for (auto &[id, doc] : apps)
        if (auto pkg = field(doc.get(),"versionPackage"); !pkg.empty())
            args.push_back(pkg);
    if (args.size() == 3)
        return;
    vector<char *> argv;
    for (auto &a : args)
        argv.push_back(a.data());
    argv.push_back(nullptr);
    char *out = nullptr;
    if (!g_spawn_sync(nullptr, argv.data(), nullptr, G_SPAWN_STDERR_TO_DEV_NULL, nullptr, nullptr,
                      &out, nullptr, nullptr, nullptr))
        return;
    istringstream lines(out);
    g_free(out);
    map<string,string> installed;
    for (string pkg, state, version; lines >> pkg >> state >> version;)
        if (state == "installed")
            installed[pkg] = version;
    for (auto &[id, doc] : apps) {
        auto pkg = field(doc.get(),"versionPackage");
        if (installed.count(pkg))
            put(doc.get(),"version",installed.at(pkg));
    }
}

int launch(const string &id, Args command) {
    vector<char *> argv;
    for (auto &s : command)
        argv.push_back(s.data());
    argv.push_back(nullptr);
    int channel[2];
    require(pipe2(channel, O_CLOEXEC) == 0, "No se pudo crear el canal de inicio");
    pid_t pid = fork();
    require(pid >= 0, "No se pudo iniciar la aplicación");
    if (!pid) {
        close(channel[0]);
        int fd = open("/dev/null", O_RDWR);
        if (fd >= 0 && setsid() >= 0 && dup2(fd, 0) >= 0 && dup2(fd, 1) >= 0 && dup2(fd, 2) >= 0 &&
            !setenv("FUYI_APPLICATION_ID", id.c_str(), 1) &&
            !setenv("FUYI_APPLICATION_PID", to_string(getpid()).c_str(), 1)) {
            close(fd);
            execv(argv[0], argv.data());
        }
        int error = errno;
        auto sent = write(channel[1], &error, sizeof error);
        (void)sent;
        _exit(127);
    }
    close(channel[1]);
    int error = 0;
    ssize_t n;
    do {
        n = read(channel[0], &error, sizeof error);
    } while (n < 0 && errno == EINTR);
    close(channel[0]);
    if (n > 0)
        waitpid(pid, nullptr, 0);
    require(n == 0, string("No se pudo ejecutar la aplicación: ") + g_strerror(error));
    return pid;
}

fs::path runtime(const string &id) {
    fs::path dir = fs::path(g_get_user_runtime_dir()) / "fuyi-app";
    require(g_mkdir_with_parents(dir.c_str(), 0700) == 0, "No se pudo crear la carpeta de sesión");
    return dir / id;
}
void lock(const fs::path &path) {
    // El descriptor se libera al salir del comando y no cruza exec.
    int fd = open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    require(fd >= 0 && flock(fd, LOCK_EX) == 0, "No se pudo bloquear el registro");
}
void output(J j) {
    cout << json_object_to_json_string_ext(j, JSON_C_TO_STRING_PLAIN) << endl;
}

int run(int argc, char **argv) {
    require(argc >= 2 && argc <= 3,
            "Uso: fuyi-app list | info/start/stop/unregister ID | register/validate ARCHIVO | resolve MIME/PROTOCOLO");
    string op = argv[1], arg = argc == 3 ? argv[2] : "";
    require((op == "list" && argc == 2) || (op != "list" && argc == 3), "Cantidad de argumentos inválida");
    fs::path system = fs::canonical("/proc/self/exe").parent_path().parent_path() / "share/fuyi/applications";
    fs::path user = fs::path(g_get_user_data_dir()) / "fuyi/applications";
    if (op == "validate" || op == "register") {
        auto doc = readManifest(arg, false);
        string id = field(doc.get(),"id");
        if (op == "register") {
            lock(runtime("registry.lock"));
            fs::create_directories(user);
            auto file = user / (id + ".json");
            require(!fs::exists(file) && !fs::exists(system / file.filename()), "El identificador ya está registrado");
            require(g_file_set_contents(file.c_str(), json_object_to_json_string(doc.get()), -1, nullptr),
                    "No se pudo guardar la inscripción");
        }
        output(doc.get());
        return 0;
    }
    bool multi = op == "list" || op == "resolve";
    require(multi || op == "info" || op == "start" || op == "stop" || op == "unregister",
            "Operación desconocida");
    require(multi || validId(arg), "Identificador inválido");
    // Mantener los comandos de versiones anteriores sin duplicar manifiestos.
    if (!multi && arg.rfind("org.fuyios.", 0) == 0) {
        auto key = arg.substr(string("org.fuyios.").size());
        arg = "com.arcynox.fuyios." + (key == "appstore" ? "appslib" : key);
    }
    if (op != "info" && !multi)
        lock(runtime("registry.lock"));
    map<string, Json> apps;
    for (auto &dir : {system, user}) {
        if (!fs::exists(dir))
            continue;
        for (auto &file : fs::directory_iterator(dir)) {
            auto path = file.path();
            if (path.extension() != ".json" || (!multi && path.stem() != arg))
                continue;
            try {
                auto doc = readManifest(path, dir == system);
                string id = field(doc.get(),"id");
                require(path.stem() == id && !apps.count(id), "Archivo mal nombrado o duplicado");
                put(doc.get(),"origin", dir == system ? "system" : "user");
                if (op == "resolve") {
                    auto types = values(doc.get(), arg.find('/') == string::npos ? "protocols" : "fileAssociations");
                    if (find(types.begin(), types.end(), arg) == types.end())
                        continue;
                }
                apps.emplace(id, move(doc));
            } catch (const exception &e) {
                if (!multi)
                    throw;
                cerr << path << ": " << e.what() << endl;
            }
        }
    }
    require(multi || apps.count(arg), "Aplicación no registrada");
    versions(apps);
    auto snapshot = processes();
    auto list = own(json_object_new_array());
    for (auto &[id, doc] : apps) {
        auto j = doc.get();
        string mode = field(j,"lifecycle");
        auto cmd = values(j,"command");
        auto binary = field(j,"executable");
        error_code ec;
        auto exe = fs::canonical(binary.empty() ? cmd.front() : binary, ec);
        bool available = !ec && access(cmd.front().c_str(), X_OK) == 0 && fs::is_regular_file(exe, ec);
        json_object_object_add(j, "available", json_object_new_boolean(available));
        auto record = runtime(id + ".pid");
        int pid = 0;
        ifstream(record) >> pid;
        bool owned = false;
        auto pids = json_object_new_array();
        json_object_object_add(j, "pids", pids);
        for (auto &p : snapshot) {
            bool mine = pid == p.pid && managed(p.pid, id);
            if (mine || (field(j,"origin") == "system" && sameProgram(p, cmd, exe))) {
                json_object_array_add(pids, json_object_new_int(p.pid));
                owned |= mine;
            }
        }
        bool running = json_object_array_length(pids) != 0;
        put(j,"state",running ? "running" : "stopped");
        json_object_object_add(j,"canStop",json_object_new_boolean(owned && mode == "managed"));
        if (op == "start") {
            require(mode != "session", "Este componente lo gestiona la sesión");
            require(available, "El ejecutable no está disponible");
            if (!running || mode == "launch") {
                int child = launch(id, cmd);
                require(g_file_set_contents(record.c_str(), to_string(child).c_str(), -1, nullptr),
                        "Se inició la aplicación pero no se pudo guardar el PID");
                put(j,"state","starting");
                json_object_array_add(pids, json_object_new_int(child));
                json_object_object_add(j,"startedPid",json_object_new_int(child));
            }
        } else if (op == "stop") {
            require(owned && mode == "managed", "El framework no controla este proceso");
            int fd = pidfd_open(pid, 0);
            require(fd >= 0 && managed(pid,id) && pidfd_send_signal(fd, SIGTERM, nullptr, 0) == 0,
                    "No se pudo solicitar el cierre");
            close(fd);
            put(j,"state","stopping");
            json_object_object_add(j,"canStop",json_object_new_boolean(false));
        } else if (op == "unregister") {
            require(field(j,"origin") == "user", "No se puede quitar una aplicación del sistema");
            require(!running, "Cerrá la aplicación antes de quitar el registro");
            require(fs::remove(user / (id + ".json")), "No se pudo quitar el registro");
            fs::remove(record, ec);
        }
        if (multi)
            json_object_array_add(list.get(), json_object_get(j));
        else
            output(j);
    }
    if (multi)
        output(list.get());
    return 0;
}
int main(int argc, char **argv) {
    try {
        return run(argc, argv);
    } catch (const exception &e) {
        auto error = own(json_object_new_object());
        put(error.get(),"error",e.what());
        output(error.get());
        return 1;
    }
}
