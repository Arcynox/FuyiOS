// Proceso separado de la interfaz. El modo automático solo admite el plan detectado para este equipo.
#include "hardware.hpp"
#include <algorithm>
#include <cstdint>
#include <fcntl.h>
#include <glib.h>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <sys/file.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <unistd.h>
#include <vector>
using namespace std;
using Args = vector<string>;
static string capture(Args cmd) {
    vector<char *> argv;
    for (auto &s : cmd)
        argv.push_back(s.data());
    argv.push_back(nullptr);
    char *data = nullptr;
    int status;
    if (!g_spawn_sync(nullptr, argv.data(), nullptr, G_SPAWN_DEFAULT, nullptr, nullptr, &data, nullptr,
                      &status, nullptr) ||
        status) {
        g_free(data);
        throw 68;
    }
    string out(data);
    g_free(data);
    return out;
}
static string execute(Args args, bool metadata = false, bool drivers = false) {
    Args cmd = {metadata ? "/usr/bin/apt-cache" : "/usr/bin/apt-get",
                "-o",
                "Acquire::Retries=1",
                "-o",
                "Acquire::https::Timeout=15",
                "-o",
                "Acquire::Languages=none",
                "-o",
                "APT::Get::List-Cleanup=0",
                "-o",
                drivers ? "Dir::Etc::sourcelist=/usr/local/share/fuyi/drivers.list" :
                          "Dir::Etc::sourcelist=/usr/local/share/fuyi/debian.list",
                "-o",
                "Dir::Etc::sourceparts=-",
                "-o",
                "APT::Update::Error-Mode=any",
                "-o",
                "Dpkg::Options::=--force-confold"};
    if (!metadata)
        cmd.push_back("--no-remove");
    cmd.insert(cmd.end(), args.begin(), args.end());
    return capture(cmd);
}
struct Plan {
    string token, rows;
    Args names;
};
static Plan plan(string output, bool drivers = false, bool installed = false) {
    istringstream in(output);
    string s;
    Args rows;
    Plan p;
    const regex update(R"(^Inst ([a-z0-9][a-z0-9+.:_-]*) (?:\[([^\] \t]+)\] )?\(([^ \t)]+).*$)");
    while (getline(in, s)) {
        if (s.rfind("Remv ", 0) == 0 || s.rfind("Purg ", 0) == 0)
            throw 68;
        if (s.rfind("Inst ", 0) != 0)
            continue;
        smatch m;
        if (!regex_match(s, m, update) || (!drivers && !installed && !m[2].matched) ||
            (drivers && m[1].str().rfind("linux-image-", 0) == 0))
            throw 68;
        rows.push_back(m[1].str() + "\t" + (m[2].matched ? m[2].str() : "-") + "\t" + m[3].str() + "\n");
        p.names.push_back(m[1].str() + "=" + m[3].str());
    }
    sort(rows.begin(), rows.end());
    for (auto &r : rows)
        p.rows += r;
    char *hash = g_compute_checksum_for_string(G_CHECKSUM_SHA256, p.rows.c_str(), p.rows.size());
    p.token = hash;
    g_free(hash);
    return p;
}
// APT también puede proponer como candidata una versión que solo existe en
// /var/lib/dpkg/status. Para decir “al día” exigimos repositorio y estado de dpkg.
using Versions = set<string>;
static Versions published(const string &madison) {
    Versions available;
    istringstream in(madison);
    for (string line; getline(in, line);) {
        istringstream fields(line);
        string name, version, left, right, source;
        if (fields >> name >> left >> version >> right >> source && left == "|" && right == "|" &&
            source.rfind("https://deb.debian.org/", 0) == 0)
            available.insert(name.substr(0, name.find(':')) + "=" + version);
    }
    return available;
}
static Versions configured(const string &status) {
    Versions installed;
    istringstream in(status);
    for (string line; getline(in, line);) {
        istringstream fields(line);
        string name, arch, want, error, state, version;
        if (fields >> name >> arch >> want >> error >> state >> version &&
            error == "ok" && state == "installed") {
            installed.insert(name + ":" + arch + "=" + version);
            if (arch == "amd64" || arch == "all")
                installed.insert(name + "=" + version);
        }
    }
    return installed;
}
static Versions installedVersions() {
    return configured(capture({"/usr/bin/dpkg-query", "-W",
                               "-f=${Package} ${Architecture} ${Status} ${Version}\\n"}));
}
static bool complete(const Args &expected, const Versions &actual) {
    return all_of(expected.begin(), expected.end(), [&](const string &pkg) { return actual.count(pkg); });
}
struct Selection {
    Args changes, missing, current;
    string kernel;
};
static Selection selectDrivers(const set<string> &targets, const string &policy,
                               const Versions &available, const Versions &configured,
                               const string &running) {
    istringstream in(policy);
    string name, line, installed;
    Selection result;
    auto unknown = targets;
    while (getline(in, line)) {
        if (!line.empty() && line.front() != ' ' && line.back() == ':') {
            name = line.substr(0, line.find(':'));
            installed.clear();
        } else if (line.rfind("  Installed: ", 0) == 0) {
            installed = line.substr(13);
        } else if (line.rfind("  Candidate: ", 0) == 0 && unknown.count(name)) {
            auto version = line.substr(13);
            if (installed.empty() || !available.count(name + "=" + version))
                continue;
            if (name == "linux-image-amd64") {
                // El kernel activo de una sesión Live se reemplaza al iniciar otra ISO.
                if (configured.count("linux-image-" + running + "=" + version))
                    result.current.push_back(name + "\t" + version);
                else
                    result.kernel = running + "\t" + version;
            } else if (version == installed && !configured.count(name + "=" + version))
                continue;
            else if (version != installed)
                result.changes.push_back(name + "=" + version);
            else
                result.current.push_back(name + "\t" + installed);
            unknown.erase(name);
        }
    }
    result.missing.assign(unknown.begin(), unknown.end());
    return result;
}
static uint64_t needed(string meta, size_t count) {
    istringstream in(meta);
    string line;
    size_t sizes = 0, archives = 0;
    uint64_t total = 256ULL << 20;
    while (getline(in, line)) {
        bool kb = line.rfind("Installed-Size: ", 0) == 0;
        if (!kb && line.rfind("Size: ", 0) != 0)
            continue;
        uint64_t size = stoull(line.substr(kb ? 16 : 6)), factor = kb ? 1024 : 1;
        if (size > (UINT64_MAX - total) / factor)
            throw 65;
        total += size * factor;
        if (kb)
            sizes++;
        else
            archives++;
    }
    if (min(sizes, archives) < count)
        throw 65;
    return total;
}
#ifndef TEST_PLAN
int main(int argc, char **argv) try {
    bool installed = g_file_test("/etc/fuyios/instalado",G_FILE_TEST_IS_REGULAR);
    if (argc != 2 || geteuid() || (!installed && !g_file_test("/run/live/medium", G_FILE_TEST_IS_DIR)) ||
        !regex_match(argv[1], regex("buscar|drivers|drivers-auto|(?:drivers-)?[a-f0-9]{64}")))
        return 64;
    clearenv();
    setenv("PATH", "/usr/sbin:/usr/bin:/sbin:/bin", 1);
    setenv("LC_ALL", "C", 1);
    setenv("DEBIAN_FRONTEND", "noninteractive", 1);
    int fd = open("/run/fuyi-apt.lock", O_CREAT | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0)
        return 68;
    if (flock(fd, LOCK_EX | LOCK_NB))
        return 67;
    string action = argv[1];
    bool drivers = action.rfind("drivers", 0) == 0;
    bool automatic = action == "drivers-auto";
    bool query = action == "buscar" || action == "drivers";
    Args operation = {"-s", "upgrade"};
    if (installed && !drivers) operation.insert(operation.begin()+1,"--with-new-pkgs");
    Selection selection;
    set<string> targetsAtScan;
    if (drivers) {
        if (!g_file_test("/usr/local/share/fuyi/firmware.tsv", G_FILE_TEST_IS_REGULAR))
            return 70;
        auto targets = hardware::targets(hardware::scan("/sys/bus", false));
        targets.insert("linux-image-amd64");
        if (automatic) targetsAtScan = targets;
        if (query || automatic)
            execute({"update"}, false, true);
        Args policy = {"policy"};
        policy.insert(policy.end(), targets.begin(), targets.end());
        auto candidates = execute(policy, true, true);
        policy.front() = "madison";
        utsname system{};
        if (uname(&system))
            return 70;
        selection = selectDrivers(targets, candidates, published(execute(policy, true, true)),
                                  installedVersions(), system.release);
        operation = {"-s", "--no-install-recommends", "install"};
        operation.insert(operation.end(), selection.changes.begin(), selection.changes.end());
    } else if (query)
        execute({"update"});
    auto p = plan(drivers && selection.changes.empty() ? "" : execute(operation, false, drivers), drivers, installed);
    if (drivers) {
        if (!complete(selection.changes, Versions(p.names.begin(), p.names.end())))
            return 70;
        p.token = "drivers-" + p.token;
    }
    auto report = [&] {
        cout << p.token << '\n' << p.rows;
        for (auto &name : selection.missing)
            cout << "?\t" << name << '\n';
        for (auto &item : selection.current)
            cout << "=\t" << item << '\n';
        if (!selection.kernel.empty())
            cout << "~\t" << selection.kernel << '\n';
    };
    if (query || (automatic && p.names.empty())) {
        report();
        return 0;
    }
    if (p.names.empty() || (!automatic && p.token != argv[1]))
        return 65;
    auto count = p.names.size();
    Args metadata = {"show"};
    metadata.insert(metadata.end(), p.names.begin(), p.names.end());
    auto bytes = needed(execute(metadata, true, drivers), count);
    struct statvfs st {};
    if (statvfs("/", &st) || st.f_bavail * st.f_frsize < bytes)
        return 66;
    if (automatic) {
        auto fresh = hardware::targets(hardware::scan("/sys/bus",false));
        fresh.insert("linux-image-amd64");
        if (fresh != targetsAtScan) return 65;
        // Repetir la simulación antes de aplicar el plan, bajo el mismo bloqueo.
        if (plan(execute(operation,false,true),true,installed).rows != p.rows) return 65;
    }
    operation.front() = "-y";
    execute(operation, false, drivers);
    if (drivers) {
        if (!complete(p.names, installedVersions()))
            return 70;
        report();
    }
    return 0;
} catch (int code) {
    return code;
} catch (...) {
    return 68;
}
#endif
