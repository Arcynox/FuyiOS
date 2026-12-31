#define TEST_PLAN
#include "../live/native/upgrade.cpp"
#include <cassert>
int main(int argc, char **argv) {
    string a="Inst alpha [1.0] (1.1 Debian:13/stable [amd64])\n";
    string b="Inst beta:amd64 [1:2.0] (1:2.1 Debian:13/stable [amd64])\n";
    assert(plan(a).rows=="alpha\t1.0\t1.1\n");
    assert(plan("").names.empty());
    assert(plan("Inst linux-image-test (6.12 Debian)",false,true).names==Args{"linux-image-test=6.12"});
    try {plan("Remv alpha [1.0]",false,true); assert(false);} catch(int code){assert(code==68);}
    assert(plan(a+b).token==plan(b+a).token);
    assert(plan(a+b).token!=plan(b).token);
    for (string bad: {"Remv alpha [1.0]", "Inst alpha (1.0 Debian)", "Purg alpha"}) {
        try {plan(bad);assert(false);} catch(int code){assert(code==68);}
    }
    assert(needed("Installed-Size: 42\nSize: 500\n",1)==(256ULL<<20)+42*1024+500);
    try {needed("Size: 500\n",1);assert(false);} catch(int code){assert(code==65);}
    auto fresh = plan("Inst firmware-realtek (1:2.1 Debian:13/stable [amd64])", true);
    assert(fresh.rows == "firmware-realtek\t-\t1:2.1\n");
    assert(fresh.names == Args{"firmware-realtek=1:2.1"});
    try {plan("Remv driver [1.0]", true);assert(false);} catch(int code){assert(code==68);}
    auto selection = selectDrivers({"wifi","graphics","audio","unknown","unavailable"},
        "wifi:\n  Installed: (none)\n  Candidate: 1.0\n"
        "graphics:amd64:\n  Installed: 1:2.1\n  Candidate: 1:2.2\n"
        "audio:\n  Installed: 3\n  Candidate: 3\n"
        "unavailable:\n  Installed: (none)\n  Candidate: (none)\n"
        "unrelated:\n  Installed: (none)\n  Candidate: 3\n",
        {"wifi=1.0","graphics=1:2.2","audio=3"}, {"audio=3"}, "6.12");
    assert(selection.changes == Args({"wifi=1.0", "graphics=1:2.2"}));
    assert(selection.missing == Args({"unavailable", "unknown"}));
    assert(selection.current == Args{"audio\t3"});
    auto available = published(
        " test | 3 | https://deb.debian.org/debian trixie/main amd64 Packages\n"
        " other | 2 | /var/lib/dpkg/status\n");
    assert(available == Versions{"test=3"});
    auto actual = configured("test amd64 install ok installed 3\n"
                             "bad all install ok unpacked 1\n"
                             "foreign i386 install ok installed 3\n"
                             "broken amd64 install reinstreq installed 2\n");
    assert(complete({"test=3", "test:amd64=3", "foreign:i386=3"}, actual));
    for (string bad : {"test=4", "bad=1", "broken=2", "foreign=3", "missing=3"})
        assert(!complete({"test=3",bad}, actual));
    for (auto repo : {Versions{}, Versions{"test=3"}}) {
        auto unchecked = selectDrivers({"test"}, "test:\n  Installed: 3\n  Candidate: 3\n",
                                       repo, repo.empty() ? actual : Versions{}, "6.12");
        assert(unchecked.current.empty() && unchecked.missing == Args{"test"});
    }
    auto kernel = [](string running) {
        return selectDrivers({"linux-image-amd64"},
            "linux-image-amd64:\n  Installed: 2\n  Candidate: 3\n",
            {"linux-image-amd64=3"}, {"linux-image-6.12-amd64=3"}, running);
    };
    assert(kernel("6.12-amd64").current.size() == 1);
    auto older = kernel("6.11-amd64");
    assert(!older.kernel.empty() && older.changes.empty() && older.current.empty());
    try {plan("Inst linux-image-amd64 (3 Debian)", true);assert(false);} catch(int code){assert(code==68);}
    using namespace hardware;
    assert(packages("Red","8086","e1000").empty());
    assert(packages("Wi-Fi","8086","iwlwifi").count("firmware-iwlwifi"));
    assert(packages("Red","10ec","8139cp").empty());
    assert(packages("Red","10ec","r8169").count("firmware-realtek"));
    assert(packages("Gráficos","8086","i915").count("firmware-intel-graphics"));
    assert(packages("Gráficos","10de","nouveau").count("firmware-nvidia-graphics"));
    assert(!packages("Gráficos","10de","nvidia").count("firmware-nvidia-graphics"));
    assert(packages("Gráficos","1002","amdgpu").count("firmware-amd-graphics"));
    assert(!packages("Audio","1002","snd_hda_intel").count("firmware-amd-graphics"));
    assert(packages("Audio","8086","sof-audio-pci-intel-tgl").count("firmware-sof-signed"));
    assert(packages("Red","0000","--option").empty());
    assert(argc == 2);
    fs::path bus = fs::path(argv[1]) / "bus";
    auto pci = bus / "pci/devices/0000:00:01.0", usb = bus / "usb/devices/2-1";
    assert(scan(bus).empty());
    fs::create_directories(pci);
    ofstream(pci/"class") << "0x028000";
    ofstream(pci/"vendor") << "0x8086";
    ofstream(pci/"device") << "0x1234";
    fs::create_symlink("../../../drivers/iwlwifi", pci/"driver");
    fs::create_directories(usb);
    ofstream(usb/"idVendor") << "0bda";
    ofstream(usb/"idProduct") << "1234";
    ofstream(usb/"product") << "Bluetooth USB";
    for (string suffix : {":1.0", ":1.1"}) {
        fs::path iface = usb.string() + suffix;
        fs::create_directories(iface);
        ofstream(iface/"bInterfaceClass") << "e0";
        ofstream(iface/"bInterfaceSubClass") << "01";
        ofstream(iface/"bInterfaceProtocol") << "01";
        fs::create_symlink("../../drivers/btusb", iface/"driver");
    }
    auto devices = scan(bus);
    assert(devices.size() == 2 && devices[0].name == "Bluetooth USB" && devices[1].driver == "iwlwifi");
    assert(targets(devices) == set<string>({"firmware-iwlwifi","firmware-realtek"}));
    assert(targets(devices) == targets(scan(bus, false)));
    auto catalog = bus / "firmware.tsv";
    ofstream(catalog) << "rtw88_8822bu Wi-Fi firmware-realtek usb:v0BDApB812d*icFFiscFFipFFin*\n"
                      << "brcmfmac Wi-Fi firmware-brcm80211 sdio:c*v02D0d4355*\n"
                      << "mt7921e Wi-Fi firmware-mediatek pci:v000014C3d00007961*\n"
                      << "untrusted Wi-Fi --option usb:vBAD*\n";
    auto sdio = bus / "sdio/devices/mmc1:0001:1";
    fs::create_directories(sdio);
    ofstream(sdio/"modalias") << "sdio:c00v02D0d4355";
    auto adapter = bus / "usb/devices/2-2";
    fs::create_directories(adapter);
    ofstream(adapter/"idVendor") << "0bda";
    ofstream(adapter/"idProduct") << "b812";
    fs::path iface = adapter.string() + ":1.0";
    fs::create_directories(iface);
    ofstream(iface/"bInterfaceClass") << "ff";
    ofstream(iface/"modalias") << "usb:v0BDApB812d0210dc00dsc00dp00icFFiscFFipFFin00";
    auto wifi = scan(bus, false, catalog);
    assert(wifi.size() == 4 && targets(wifi).count("firmware-brcm80211"));
    assert(any_of(wifi.begin(), wifi.end(), [](const Device &d) {
        return d.id == "0bda:b812" && d.driver.empty() && d.packages.count("firmware-realtek");
    }));
    for (string driver : {"ipheth", "rndis_host", "qmi_wwan", "cdc_mbim", "xpad"}) {
        auto port = bus / "usb/devices" / ("3-" + driver + ":1.0");
        fs::create_directories(port);
        fs::create_symlink("../../drivers/" + driver, port/"driver");
    }
    auto extra = scan(bus, false, catalog);
    assert(extra.size() == wifi.size() + 5 && targets(extra) == targets(wifi));
    assert(count_if(extra.begin(), extra.end(), [](const Device &d) {
        return d.kind == "Control de juegos" && d.driver == "xpad";
    }) == 1);
    assert(packages("Wi-Fi","17cb","ath12k_pci").count("firmware-atheros"));
    Index index(catalog);
    assert(index.resolve("", "usb:vBAD").name.empty());
    assert(index.resolve("", "pci:v000014C3d00007961sv1234").firmware == "firmware-mediatek");
    assert(index.resolve("another", "sdio:c00v02D0d4355").name.empty());
    cout << "Dispositivos PCI, USB y SDIO, versiones de Debian y estado de dpkg OK\n";
}
