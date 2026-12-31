#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <fnmatch.h>
#include <sstream>
#include <map>
#include <set>
#include <string>
#include <vector>

// El proceso privilegiado vuelve a detectar los dispositivos por su cuenta.
// Ningún nombre o identificador de sysfs se usa como argumento para APT.
namespace hardware {
using namespace std;
namespace fs = std::filesystem;
struct Device {
    string kind, id, name, driver;
    set<string> packages;
};
using Devices = vector<Device>;

// Este índice se genera con los módulos y manifiestos de la ISO. Solo el índice
// del sistema puede aportar nombres de paquetes, nunca el identificador USB.
struct Module {
    string name, kind, firmware;
};
struct Index {
    map<string, Module> modules;
    vector<pair<string, string>> aliases;
    explicit Index(const fs::path &path) {
        ifstream file(path);
        for (string line; getline(file, line);) {
            istringstream fields(line);
            Module m;
            if (!(fields >> m.name >> m.kind >> m.firmware))
                continue;
            if (m.firmware != "-" && (m.firmware.rfind("firmware-", 0) != 0 ||
                m.firmware.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != string::npos))
                continue;
            modules[m.name] = m;
            for (string pattern; fields >> pattern;)
                aliases.emplace_back(pattern, m.name);
        }
    }
    Module resolve(const string &name, const string &alias) const {
        auto it = modules.find(name);
        if (it != modules.end())
            return it->second;
        if (!name.empty() || alias.empty())
            return {};
        Module match;
        for (const auto &[pattern, module] : aliases) {
            if (fnmatch(pattern.c_str(), alias.c_str(), 0))
                continue;
            auto &option = modules.at(module);
            if (!match.name.empty() && (match.kind != option.kind || match.firmware != option.firmware))
                return {};
            match = option;
        }
        return match;
    }
};
inline set<string> packages(const string &kind, const string &vendor, const string &driver,
                            const Module &module = {}) {
    set<string> out;
    auto name = module.name.empty() ? driver : module.name;
    if (kind == "Gráficos") {
        out.insert("libgl1-mesa-dri");
        if (name == "amdgpu" || name == "i915" || name == "xe" || name == "nouveau" || driver == "virtio-pci")
            out.insert("mesa-vulkan-drivers");
        if (name == "amdgpu" || name == "radeon")
            out.insert("firmware-amd-graphics");
        if (name == "i915" || name == "xe")
            out.insert("firmware-intel-graphics");
        if (name == "nouveau")
            out.insert("firmware-nvidia-graphics");
        if (driver == "amdgpu" || driver == "radeon" || driver == "nouveau" || driver == "qxl")
            out.insert("xserver-xorg-video-" + driver);
    }
    if (!module.firmware.empty() && module.firmware != "-")
        out.insert(module.firmware);
    // Los módulos que construyen nombres de archivo en ejecución y btusb
    // necesitan reglas explícitas. Una marca por sí sola no identifica el chip.
    if (name == "ath11k_pci" || name == "ath12k" || name == "ath12k_pci" || name == "ath10k_pci" || name == "ath10k_usb")
        out.insert("firmware-atheros");
    if (name == "iwlwifi" || (kind == "Bluetooth" && vendor == "8087"))
        out.insert("firmware-iwlwifi");
    if (name == "r8169" || name == "r8152" || name == "r8168" || (kind == "Bluetooth" && vendor == "0bda"))
        out.insert("firmware-realtek");
    if (kind == "Bluetooth" && vendor == "0cf3")
        out.insert("firmware-atheros");
    if (kind == "Bluetooth" && vendor == "0e8d")
        out.insert("firmware-mediatek");
    if (name == "brcmfmac" || name == "brcmsmac")
        out.insert("firmware-brcm80211");
    if (kind == "Audio" && vendor == "8086" && driver.find("sof") != string::npos)
        out.insert("firmware-sof-signed");
    return out;
}
inline set<string> targets(const Devices &devices) {
    set<string> names;
    for (const auto &d : devices)
        names.insert(d.packages.begin(), d.packages.end());
    return names;
}
inline string field(const fs::path &path) {
    ifstream in(path);
    string line;
    getline(in, line);
    return line.rfind("0x", 0) == 0 ? line.substr(2) : line;
}
inline string bound(const fs::path &path) {
    error_code ec;
    return fs::read_symlink(path / "driver", ec).filename().string();
}
inline Devices scan(const fs::path &bus = "/sys/bus", bool labels = true,
                    const fs::path &catalog = "/usr/local/share/fuyi/firmware.tsv") {
    Devices found;
    Index index(catalog);
    auto moduleFor = [&](const fs::path &p, const string &driver) {
        error_code error;
        auto name = fs::read_symlink(p / "driver/module", error).filename().string();
        return index.resolve(name.empty() ? driver : name, driver.empty() ? field(p / "modalias") : "");
    };
    error_code ec;
    for (const auto &entry : fs::directory_iterator(bus / "pci/devices", ec)) {
        auto p = entry.path();
        auto code = field(p / "class").substr(0, 4);
        auto group = code.substr(0, 2);
        string kind = group == "03" ? "Gráficos" : group == "04" ? "Audio" :
                      code == "0280" ? "Wi-Fi" : group == "02" ? "Red" :
                      group == "01" ? "Almacenamiento" : code == "0c03" ? "USB" : "";
        if (kind.empty())
            continue;
        auto v = field(p / "vendor"), id = v + ":" + field(p / "device"), driver = bound(p);
        auto module = moduleFor(p, driver);
        if (module.kind == "Wi-Fi")
            kind = module.kind;
        found.push_back({kind, id, id, driver, packages(kind, v, driver, module)});
    }
    if (labels) {
        // Leer la base local una sola vez, sin enviar identificadores a la red.
        ifstream ids("/usr/share/misc/pci.ids");
        map<string, string> models;
        for (auto &d : found)
            models.emplace(d.id, "");
        string line, vendor;
        while (getline(ids, line)) {
            if (line.empty() || line[0] == '#')
                continue;
            if (line[0] != '\t')
                vendor = line.substr(0, 4);
            else if (line.size() > 7 && line[1] != '\t') {
                auto it = models.find(vendor + ":" + line.substr(1, 4));
                if (it != models.end())
                    it->second = line.substr(7);
            }
        }
        for (auto &d : found)
            if (!models[d.id].empty())
                d.name = models[d.id];
    }
    for (const auto &entry : fs::directory_iterator(bus / "sdio/devices", ec)) {
        auto p = entry.path();
        auto driver = bound(p);
        auto module = moduleFor(p, driver);
        if (module.kind != "Wi-Fi")
            continue;
        auto v = field(p / "vendor"), id = v + ":" + field(p / "device");
        found.push_back({"Wi-Fi", id, "SDIO · " + id, driver, packages("Wi-Fi", v, driver, module)});
    }
    // En USB los controladores se vinculan a las interfaces, no al dispositivo padre.
    set<pair<string, string>> seen;
    for (const auto &entry : fs::directory_iterator(bus / "usb/devices", ec)) {
        auto p = entry.path();
        auto port = p.filename().string();
        auto sep = port.find(':');
        if (sep == string::npos)
            continue;
        auto parent = p.parent_path() / port.substr(0, sep);
        auto v = field(parent / "idVendor"), code = field(p / "bInterfaceClass"), driver = bound(p);
        auto module = moduleFor(p, driver);
        string kind;
        if (module.kind == "Wi-Fi" || module.kind == "Red")
            kind = module.kind;
        else if (code == "e0" && field(p / "bInterfaceSubClass") == "01" &&
            field(p / "bInterfaceProtocol") == "01")
            kind = "Bluetooth";
        else if (driver == "xpad" || driver == "xone-dongle") kind = "Control de juegos";
        else if (code == "01") kind = "Audio";
        else if (code == "0e") kind = "Cámara";
        else if (code == "08") kind = "Almacenamiento";
        else if (code == "07") kind = "Impresora";
        else if (code == "03" && field(p / "bInterfaceProtocol") == "01") kind = "Teclado";
        else if (code == "03" && field(p / "bInterfaceProtocol") == "02") kind = "Mouse";
        else if (driver == "r8152" || driver == "asix" || driver == "ax88179_178a" ||
                 driver == "cdc_ether" || driver == "cdc_ncm" || driver == "rndis_host" ||
                 driver == "ipheth" || driver == "cdc_mbim" || driver == "qmi_wwan") kind = "Red";
        else if (driver.rfind("rtl", 0) == 0 || driver.rfind("rtw", 0) == 0 ||
                 driver.rfind("mt76", 0) == 0 || driver == "ath9k_htc" || driver == "brcmfmac")
            kind = "Wi-Fi";
        if (kind.empty() || !seen.emplace(parent.string(), kind).second)
            continue;
        auto id = v + ":" + field(parent / "idProduct");
        auto name = labels ? field(parent / "product") : "";
        found.push_back({kind, id, name.empty() ? id : name, driver, packages(kind, v, driver, module)});
    }
    sort(found.begin(), found.end(), [](const Device &a, const Device &b) {
        return make_tuple(a.packages.empty(), a.kind, a.name) < make_tuple(b.packages.empty(), b.kind, b.name);
    });
    return found;
}
}
