// Compila e instala recetas declarativas del catálogo y abre la app resultante.
#include <glib.h>
#include <json-c/json.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;
using namespace std;
using J = json_object *;
using Owned = unique_ptr<json_object, decltype(&json_object_put)>;

struct Failure : runtime_error {
    int code;
    Failure(const string &message, int code = 1) : runtime_error(message), code(code) {}
};

static bool printable(const string &value) {
    for (unsigned char c : value)
        if (c < 32 || c == 127)
            return false;
    return true;
}

static bool valid_key(const string &key) {
    return regex_match(key, regex("[a-z0-9][a-z0-9.+-]+"));
}

static bool alnum(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

static bool valid_repo(const string &repo) {
    if (repo.size() > 2048 || repo.rfind("https://", 0) != 0 || !printable(repo))
        return false;
    if (repo.find_first_of("@?#\\{}|^`\"'<> ") != string::npos)
        return false;
    auto rest = repo.substr(8);
    auto slash = rest.find('/');
    if (slash == string::npos || slash == 0 || slash + 1 >= rest.size())
        return false;
    auto host = rest.substr(0, slash);
    if (host.size() > 253 || host.find('.') == string::npos || host.find(':') != string::npos ||
        host.front() == '.' || host.back() == '.' || host.find("..") != string::npos)
        return false;
    size_t start = 0;
    while (start <= host.size()) {
        auto dot = host.find('.', start);
        auto label = host.substr(start, dot == string::npos ? dot : dot - start);
        if (label.empty() || label.size() > 63 || !alnum(label.front()) || !alnum(label.back()))
            return false;
        for (char c : label)
            if (!alnum(c) && c != '-')
                return false;
        if (dot == string::npos)
            break;
        start = dot + 1;
    }
    return true;
}

static bool valid_commit(const string &commit) {
    if (commit.size() != 40)
        return false;
    for (char c : commit)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    return true;
}

static bool valid_arg(const string &value, size_t limit) {
    return !value.empty() && value.size() <= limit && printable(value);
}

static bool valid_step_arg(const string &value) {
    if (!valid_arg(value, 1024))
        return false;
    string rest = value;
    for (const char *token : {"{fuente}", "{compilacion}", "{prefijo}", "{jobs}"}) {
        size_t pos = 0;
        while ((pos = rest.find(token, pos)) != string::npos)
            rest.erase(pos, strlen(token));
    }
    return rest.find_first_of("{}") == string::npos;
}

static bool valid_relative_path(const string &value) {
    if (value.empty() || value[0] == '/' || value[0] == '\\' || value[0] == '~' || value[0] == '-' ||
        value.size() > 256 || value.find('\\') != string::npos || !printable(value))
        return false;
    size_t start = 0;
    while (start <= value.size()) {
        auto slash = value.find('/', start);
        auto part = value.substr(start, slash == string::npos ? slash : slash - start);
        if (part.empty() || part == "." || part == "..")
            return false;
        if (slash == string::npos)
            break;
        start = slash + 1;
    }
    return true;
}

static string string_field(J object, const char *key, const string &error) {
    J value = json_object_object_get(object, key);
    if (!value || !json_object_is_type(value, json_type_string))
        throw Failure(error);
    return json_object_get_string(value);
}

static vector<string> string_array(J object, const char *key, bool required, const string &error) {
    J value = json_object_object_get(object, key);
    vector<string> result;
    if (!value) {
        if (required)
            throw Failure(error);
        return result;
    }
    if (!json_object_is_type(value, json_type_array))
        throw Failure(error);
    for (size_t i = 0; i < json_object_array_length(value); ++i) {
        J item = json_object_array_get_idx(value, i);
        if (!item || !json_object_is_type(item, json_type_string))
            throw Failure(error);
        result.emplace_back(json_object_get_string(item));
    }
    return result;
}

static string ensure_slash(string path) {
    if (path.empty() || path.back() != '/')
        path += '/';
    return path;
}

static string data_base() {
    const char *env = g_getenv("FUYI_DATA");
    return ensure_slash(env && *env ? env : "/usr/local/share/fuyi");
}

static string state_dir(const string &key) {
    return string(g_get_user_data_dir()) + "/fuyi/recetas/" + key;
}

static string desktop_file(const string &key) {
    return string(g_get_user_data_dir()) + "/applications/" + key + ".desktop";
}

static string read_text(const string &path) {
    ifstream stream(path, ios::binary);
    if (!stream)
        return "";
    return string(istreambuf_iterator<char>(stream), istreambuf_iterator<char>());
}

static string trimmed(string value) {
    while (!value.empty() && (value.back() == '\n' || value.back() == '\r' || value.back() == ' ' ||
                              value.back() == '\t'))
        value.pop_back();
    size_t start = 0;
    while (start < value.size() && (value[start] == '\n' || value[start] == '\r' ||
                                    value[start] == ' ' || value[start] == '\t'))
        ++start;
    return value.substr(start);
}

static void write_text(const string &path, const string &content, const string &error) {
    if (!g_file_set_contents(path.c_str(), content.data(), gssize(content.size()), nullptr))
        throw Failure(error);
}

struct Recipe {
    string key, name, description, repo, commit, executable;
    vector<string> packages, arguments;
    vector<vector<string>> steps;
    bool terminal = false;
};

static Recipe load_recipe(const string &base, const string &key) {
    if (!valid_key(key))
        throw Failure("La aplicación no es válida.", 64);
    string path = base + "recetas/" + key + ".json";
    J raw = json_object_from_file(path.c_str());
    Owned holder(raw ? raw : json_object_new_object(), json_object_put);
    if (!raw || !json_object_is_type(raw, json_type_object))
        throw Failure("No se encontró la receta de la aplicación.");
    static const set<string> allowed_fields = {
        "clave", "nombre", "descripcion", "categoria", "repo", "commit", "paquetes",
        "pasos", "ejecutable", "terminal", "argumentos"};
    json_object_object_foreach(raw, field, value) {
        (void)value;
        if (!allowed_fields.count(field))
            throw Failure("La receta no es válida.");
    }
    Recipe recipe;
    recipe.key = string_field(raw, "clave", "La receta no es válida.");
    if (recipe.key != key)
        throw Failure("La receta no coincide con la aplicación.");
    recipe.name = string_field(raw, "nombre", "La receta no tiene nombre.");
    recipe.description = string_field(raw, "descripcion", "La receta no tiene descripción.");
    if (!printable(recipe.name) || recipe.name.empty() || !printable(recipe.description) ||
        recipe.description.empty())
        throw Failure("La receta no es válida.");
    recipe.repo = string_field(raw, "repo", "La receta no tiene repositorio.");
    recipe.commit = string_field(raw, "commit", "La receta no tiene versión fijada.");
    if (!valid_repo(recipe.repo) || !valid_commit(recipe.commit))
        throw Failure("La receta no es válida.");
    recipe.packages = string_array(raw, "paquetes", false, "Las dependencias de la receta no son válidas.");
    static const set<string> build_packages = {
        "cmake", "g++", "gcc", "git", "libc6-dev", "libncurses-dev", "make", "pkg-config"};
    if (recipe.packages.size() > build_packages.size())
        throw Failure("Las dependencias de la receta no son válidas.");
    for (const auto &package : recipe.packages)
        if (!build_packages.count(package))
            throw Failure("Las dependencias de la receta no son válidas.");
    recipe.executable = string_field(raw, "ejecutable", "La receta no indica el ejecutable.");
    if (!valid_relative_path(recipe.executable))
        throw Failure("El ejecutable de la receta no es válido.");
    J terminal = json_object_object_get(raw, "terminal");
    if (terminal) {
        if (!json_object_is_type(terminal, json_type_boolean))
            throw Failure("La receta no es válida.");
        recipe.terminal = json_object_get_boolean(terminal);
    }
    recipe.arguments = string_array(raw, "argumentos", false, "Los argumentos de la receta no son válidos.");
    if (recipe.arguments.size() > 32)
        throw Failure("Los argumentos de la receta no son válidos.");
    for (const auto &arg : recipe.arguments)
        if (!valid_arg(arg, 512))
            throw Failure("Los argumentos de la receta no son válidos.");
    J steps = json_object_object_get(raw, "pasos");
    if (!steps || !json_object_is_type(steps, json_type_array) ||
        json_object_array_length(steps) < 1 || json_object_array_length(steps) > 12)
        throw Failure("Los pasos de la receta no son válidos.");
    for (size_t i = 0; i < json_object_array_length(steps); ++i) {
        J item = json_object_array_get_idx(steps, i);
        if (!item || !json_object_is_type(item, json_type_array) ||
            json_object_array_length(item) < 1 || json_object_array_length(item) > 64)
            throw Failure("Los pasos de la receta no son válidos.");
        vector<string> argv;
        for (size_t n = 0; n < json_object_array_length(item); ++n) {
            J value = json_object_array_get_idx(item, n);
            if (!value || !json_object_is_type(value, json_type_string))
                throw Failure("Los pasos de la receta no son válidos.");
            argv.emplace_back(json_object_get_string(value));
        }
        if (argv[0] != "make" && argv[0] != "cmake")
            throw Failure("La receta usa un programa no permitido.");
        for (size_t n = 1; n < argv.size(); ++n)
            if (!valid_step_arg(argv[n]))
                throw Failure("Los pasos de la receta no son válidos.");
        recipe.steps.push_back(argv);
    }
    return recipe;
}

static string expand(const string &value, const string &source, const string &build,
                     const string &prefix, const string &jobs) {
    string out = value;
    const vector<pair<string, string>> tokens = {
        {"{fuente}", source}, {"{compilacion}", build}, {"{prefijo}", prefix}, {"{jobs}", jobs}};
    for (const auto &[token, replacement] : tokens) {
        size_t pos = 0;
        while ((pos = out.find(token, pos)) != string::npos) {
            out.replace(pos, token.size(), replacement);
            pos += replacement.size();
        }
    }
    return out;
}

static void append_log(int fd, const string &text) {
    if (fd < 0)
        return;
    const char *data = text.data();
    size_t left = text.size();
    while (left) {
        ssize_t n = write(fd, data, left);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return;
        }
        data += n;
        left -= size_t(n);
    }
}

static void log_command(int fd, const vector<string> &argv) {
    string line = "$";
    for (const auto &item : argv)
        line += " " + item;
    append_log(fd, line + "\n");
}

static int run_command(const vector<string> &argv, const string &cwd, int logfd) {
    if (argv.empty())
        return -1;
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (!cwd.empty() && chdir(cwd.c_str()) != 0)
            _exit(127);
        int nullfd = open("/dev/null", O_RDONLY);
        if (nullfd >= 0) {
            dup2(nullfd, STDIN_FILENO);
            if (nullfd > 2)
                close(nullfd);
        }
        if (logfd >= 0) {
            dup2(logfd, STDOUT_FILENO);
            dup2(logfd, STDERR_FILENO);
        }
        setenv("GIT_TERMINAL_PROMPT", "0", 1);
        vector<char *> args;
        args.reserve(argv.size() + 1);
        for (const auto &item : argv)
            args.push_back(const_cast<char *>(item.c_str()));
        args.push_back(nullptr);
        execvp(args[0], args.data());
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int job_count() {
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpus < 1)
        cpus = 1;
    if (cpus > 4)
        cpus = 4;
    return int(cpus);
}

static string desktop_quote(const string &value) {
    bool quote = false;
    for (unsigned char c : value)
        if (c == ' ' || c == '\t' || c == '\n' || c == '"' || c == '\\' || c == '\'' ||
            c == '$' || c == '`' || c == ';' || c == '&' || c == '|' || c == '<' || c == '>' ||
            c == '(' || c == ')' || c == '*' || c == '?' || c == '[' || c == ']' || c == '#' || c == '%')
            quote = true;
    if (!quote)
        return value;
    string out = "\"";
    for (char c : value) {
        if (c == '%') {
            out += "%%";
            continue;
        }
        if (c == '"' || c == '\\' || c == '$' || c == '`')
            out += '\\';
        out += c;
    }
    return out + "\"";
}

static string self_executable() {
    char buffer[4096];
    ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length > 0) {
        buffer[length] = 0;
        return buffer;
    }
    return "/usr/local/bin/fuyi-receta";
}

static string desktop_dir() {
    const char *dir = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
    if (dir && *dir)
        return dir;
    return string(g_get_home_dir()) + "/Desktop";
}

static void write_desktop(const Recipe &recipe, const string &base) {
    string dir = string(g_get_user_data_dir()) + "/applications";
    error_code ec;
    fs::create_directories(dir, ec);
    if (ec)
        throw Failure("No se pudo registrar la aplicación en el escritorio.");
    string content = "[Desktop Entry]\nType=Application\n";
    content += "Name=" + recipe.name + "\n";
    content += "Comment=" + recipe.description + "\n";
    auto logo = base + "tienda/" + recipe.key + ".svg";
    content += "Icon=" + (fs::is_regular_file(logo) ? logo : "utilities-terminal") + "\n";
    content += "Exec=" + desktop_quote(self_executable()) + " abrir " + recipe.key + "\n";
    content += "Terminal=false\nStartupNotify=true\nCategories=Utility;\n";
    content += "X-Fuyi-Receta=" + recipe.key + "\n";
    write_text(desktop_file(recipe.key), content, "No se pudo registrar la aplicación en el escritorio.");
    string desk = desktop_dir();
    std::error_code ec2;
    fs::create_directories(desk, ec2);
    if (!ec2) {
        string link = desk + "/" + recipe.key + ".desktop";
        g_file_set_contents(link.c_str(), content.data(), gssize(content.size()), nullptr);
        chmod(link.c_str(), 0755);
    }
}

static void set_progress(const string &state, const string &message) {
    g_file_set_contents((state + "/progreso").c_str(), message.data(), gssize(message.size()), nullptr);
}

static void clear_progress(const string &state) {
    unlink((state + "/progreso").c_str());
}

static string desktop_link(const string &key) {
    return desktop_dir() + "/" + key + ".desktop";
}

static void clean_build(const string &state) {
    error_code ec;
    fs::remove_all(state + "/fuente", ec);
    fs::remove_all(state + "/compilacion", ec);
    fs::remove_all(state + "/prefijo", ec);
    fs::remove(state + "/estado", ec);
    clear_progress(state);
}

static void install_app(const string &base, const string &key) {
    Recipe recipe = load_recipe(base, key);
    string state = state_dir(key);
    error_code ec;
    fs::create_directories(state, ec);
    if (ec)
        throw Failure("No se pudo preparar la instalación.");
    chmod(state.c_str(), 0700);
    int lock = open((state + "/bloqueo").c_str(), O_CREAT | O_RDWR, 0600);
    if (lock < 0)
        throw Failure("No se pudo preparar la instalación.");
    if (flock(lock, LOCK_EX | LOCK_NB) != 0) {
        close(lock);
        throw Failure("Hay otra instalación de esta aplicación en curso.", 67);
    }
    string source = state + "/fuente";
    string build = state + "/compilacion";
    string prefix = state + "/prefijo";
    fs::path executable = fs::path(prefix) / recipe.executable;
    string marker = state + "/estado";
    if (trimmed(read_text(marker)) == recipe.commit && fs::is_regular_file(executable) &&
        access(executable.c_str(), X_OK) == 0) {
        write_desktop(recipe, base);
        close(lock);
        return;
    }
    clean_build(state);
    fs::remove(desktop_file(key), ec);
    fs::remove(desktop_link(key), ec);
    int logfd = open((state + "/registro.log").c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0600);
    if (logfd < 0) {
        close(lock);
        throw Failure("No se pudo preparar el registro de compilación.");
    }
    try {
        set_progress(state, "Descargando el código fuente…");
        fs::create_directories(source, ec);
        fs::create_directories(build, ec);
        fs::create_directories(prefix, ec);
        if (ec)
            throw Failure("No se pudo preparar la compilación.");
        auto run = [&](const vector<string> &argv, const string &cwd, const string &error) {
            log_command(logfd, argv);
            if (run_command(argv, cwd, logfd) != 0)
                throw Failure(error);
        };
        run({"git", "init", "--quiet", source}, state, "No se pudo preparar el código fuente.");
        run({"git", "-C", source, "fetch", "--quiet", "--depth", "1", "--no-tags",
             recipe.repo, recipe.commit}, state, "No se pudo descargar el código fuente.");
        run({"git", "-C", source, "checkout", "--quiet", "--detach", "FETCH_HEAD"}, state,
            "No se pudo preparar el código fuente.");
        if (trimmed(read_text(source + "/.git/HEAD")) != recipe.commit)
            throw Failure("El código fuente descargado no coincide con la versión esperada.");
        set_progress(state, "Compilando…");
        string jobs = to_string(job_count());
        size_t number = 0;
        for (const auto &step : recipe.steps) {
            ++number;
            vector<string> argv;
            for (const auto &arg : step)
                argv.push_back(expand(arg, source, build, prefix, jobs));
            log_command(logfd, argv);
            if (run_command(argv, source, logfd) != 0)
                throw Failure("No se pudo compilar " + recipe.name + " (paso " + to_string(number) +
                              " de " + to_string(recipe.steps.size()) + ").");
        }
        set_progress(state, "Instalando…");
        if (!fs::is_regular_file(executable) || access(executable.c_str(), X_OK) != 0)
            throw Failure("La compilación no generó el ejecutable esperado.");
        write_desktop(recipe, base);
        write_text(marker, recipe.commit + "\n", "No se pudo guardar el estado de la instalación.");
        clear_progress(state);
        close(logfd);
    } catch (...) {
        clean_build(state);
        error_code cleanup;
        fs::remove(desktop_file(key), cleanup);
        fs::remove(desktop_link(key), cleanup);
        close(logfd);
        close(lock);
        throw;
    }
    close(lock);
}

static void open_app(const string &base, const string &key) {
    Recipe recipe = load_recipe(base, key);
    string state = state_dir(key);
    string marker = trimmed(read_text(state + "/estado"));
    if (marker.empty())
        throw Failure("La aplicación no está instalada.");
    if (marker != recipe.commit)
        throw Failure("La receta cambió. Volvé a instalar la aplicación.");
    fs::path executable = fs::path(state) / "prefijo" / recipe.executable;
    if (!fs::is_regular_file(executable) || access(executable.c_str(), X_OK) != 0)
        throw Failure("No se encontró la aplicación instalada. Volvé a instalar.");
    string target = executable.string();
    string prefix = state + "/prefijo";
    const char *currentPath = g_getenv("PATH");
    string path = prefix + "/bin:/usr/local/bin:" +
                  string(currentPath && *currentPath ? currentPath : "/usr/bin:/bin");
    setenv("PATH", path.c_str(), 1);
    string terminal;
    vector<string> argv;
    if (recipe.terminal) {
        char *found = g_find_program_in_path("xfce4-terminal");
        if (!found)
            throw Failure("No se encontró una terminal para abrir la aplicación.");
        terminal = found;
        g_free(found);
        if (terminal.empty())
            throw Failure("No se encontró una terminal para abrir la aplicación.");
        argv.push_back(terminal);
        argv.push_back("--hold");
        argv.push_back("--execute");
    }
    argv.push_back(target);
    for (const auto &arg : recipe.arguments)
        argv.push_back(arg);
    string dirs = prefix + "/share";
    const char *currentDirs = g_getenv("XDG_DATA_DIRS");
    dirs += ":" + string(currentDirs && *currentDirs ? currentDirs : "/usr/local/share:/usr/share");
    setenv("XDG_DATA_DIRS", dirs.c_str(), 1);
    setenv("FUYI_RECETA_PREFIJO", prefix.c_str(), 1);
    vector<char *> args;
    for (auto &item : argv)
        args.push_back(const_cast<char *>(item.c_str()));
    args.push_back(nullptr);
    execv(argv[0].c_str(), args.data());
    throw Failure("No se pudo abrir la aplicación.");
}

int main(int argc, char **argv) {
    if (argc != 3 || (string(argv[1]) != "instalar" && string(argv[1]) != "abrir")) {
        cout << "Uso: fuyi-receta instalar|abrir <clave>\n";
        return 64;
    }
    try {
        if (string(argv[1]) == "instalar")
            install_app(data_base(), argv[2]);
        else
            open_app(data_base(), argv[2]);
        return 0;
    } catch (const Failure &error) {
        cout << error.what() << "\n";
        return error.code;
    } catch (const exception &) {
        cout << "No se pudo completar la operación.\n";
        return 1;
    }
}
