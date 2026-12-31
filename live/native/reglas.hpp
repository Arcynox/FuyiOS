#pragma once
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <algorithm>
#include <string>
#include <vector>

// El proveedor de Thunar y Creator comparten los tipos de entrada y la validación.
// Los datos nunca se interpretan como órdenes del sistema.
namespace creator {
using std::string;
using List = std::vector<string>;
inline const List images{"webp", "jpg", "png", "tiff", "bmp"};
inline const List archives{"zip", "7z", "tar.gz"};
inline const List scopes{"image", "image/png", "image/jpeg", "image/webp", "application/pdf",
                         "file", "folder", "any", "text", "audio", "video", "media", "desktop"};
inline bool includes(const List &list, const string &s) {
    return std::find(list.begin(), list.end(), s) != list.end();
}
inline bool matches(const string &scope, bool folder, const string &mime) {
    if (scope == "desktop") return false;
    if (scope == "any") return true;
    if (folder || scope == "folder") return folder && scope == "folder";
    if (scope == "media") return mime.rfind("audio/", 0) == 0 || mime.rfind("video/", 0) == 0;
    return scope == "file" || mime == scope || mime.rfind(scope + "/", 0) == 0;
}

inline constexpr size_t maxSteps = 128;
inline const List buttons{"left","right","middle","double","move","up","down","drag"};
inline const List windowActions{"wait","focus","min","max","restore","close","position","size"};
inline bool point(const string &value, int &x, int &y) {
    if (value.size() > 11 || value.find_first_not_of("0123456789,") != string::npos) return false;
    auto p = value.find(',');
    if (p == string::npos || p == 0 || p > 5 || p+1 == value.size() ||
        value.size()-p > 6 || value.find(',',p+1) != string::npos) return false;
    x = atoi(value.c_str()); y = atoi(value.c_str()+p+1);
    return x <= 32767 && y <= 32767;
}
inline bool coordinates(const string &value) {
    int x, y;
    return point(value, x, y);
}
inline bool pointerPath(const string &s) {
    size_t first = 0;
    for (;;) {
        auto p = s.find(';', first);
        if (!coordinates(s.substr(first,p-first))) return false;
        if (p == string::npos) return true;
        first = p + 1;
    }
}

struct Choices { List keys, labels; };
inline Choices choices(const string &kind) {
    if (kind == "convert") return {images, {"WebP", "JPEG", "PNG", "TIFF", "BMP"}};
    if (kind == "rotate") return {{"right","left","half","flip"}, {"90° a la derecha","90° a la izquierda","180°","Reflejar horizontal"}};
    if (kind == "crop") return {{"1:1","4:3","3:4","16:9","9:16"}, {"Cuadrado · 1:1","Horizontal · 4:3","Vertical · 3:4","Pantalla · 16:9","Historia · 9:16"}};
    if (kind == "effect") return {{"gray","sepia","invert","bw"}, {"Escala de grises","Sepia","Negativo","Blanco y negro"}};
    if (kind == "border") return {{"white","black","clear"}, {"Blanco","Negro","Transparente"}};
    if (kind == "archive") return {archives, {"ZIP","7z","TAR.GZ"}};
    if (kind == "audio") return {{"mp3","flac","ogg","wav"}, {"MP3","FLAC","Ogg Vorbis","WAV"}};
    if (kind == "filter" || kind == "contents")
        return {{"image","application/pdf","text","audio","video","media","file"},
                {"Imágenes","PDF","Texto","Audio","Video","Audio y video","Todos los archivos"}};
    if (kind == "sort") return {{"az","za","size","date"}, {"Nombre · A a Z","Nombre · Z a A","Mayor tamaño primero","Más recientes primero"}};
    if (kind == "case") return {{"lower","upper"}, {"minúsculas","MAYÚSCULAS"}};
    if (kind == "lines") return {{"az","za","reverse"}, {"A a Z","Z a A","Invertir orden"}};
    if (kind == "inventory") return {{"names","size"}, {"Solo nombres","Nombres y bytes"}};
    return {};
}

struct Step {
    string kind, option;
    int number = 0;
    string extra = "";
    bool writesData() const { return includes({"write","decode","download"},kind); }
    bool desktop() const {
        return writesData() || includes({"read","binary","ini","env","javascript","waitfile","pointer","key","type","waitkey","pixel","locate","window","wait","notify","url","speak",
            "launch","message","prompt","set","log","clip","paste","sound","open","repeat","condition",
            "command","alarm","bell","halt","lock","mail"}, kind);
    }
    bool interactive() const {
        return includes({"pointer","key","type","waitkey","pixel","locate","window","paste"}, kind);
    }
    bool control() const { return kind == "condition" || kind == "repeat"; }
    bool sensitive() const {
        return interactive() || writesData() || includes({"read","binary","ini","javascript","command","launch","url","sound","open","clip","lock","mail"}, kind);
    }
    bool visual() const {
        return includes({"resize","rotate","convert","crop","effect","border","watermark","images-pdf"}, kind);
    }
    bool textual() const { return includes({"case","lines","clean","unique","replace","join","count"}, kind); }
    bool valid() const {
        if (option.size() > (includes({"write","decode","log","clip"},kind)?65536:4096) || extra.size() > 1024 || !g_utf8_validate(option.c_str(), -1, nullptr) ||
            !g_utf8_validate(extra.c_str(), -1, nullptr)) return false;
        if (desktop()) {
            if (number < 0 || number > 3600000) return false;
            if (writesData()) return !option.empty() && g_path_is_absolute(extra.c_str()) &&
                (kind!="download" || option.rfind("https://",0)==0);
            if (kind=="env") return includes({"HOME","USER","LANG","XDG_CURRENT_DESKTOP","XDG_SESSION_TYPE"},option);
            if (kind=="ini") return !option.empty() && extra.find('/')!=string::npos && extra.front()!='/' && extra.back()!='/';
            if (kind == "pointer") return includes(buttons,option) && (pointerPath(extra) || extra=="{punto}") &&
                (option != "drag" || extra.find(';') != string::npos);
            if (kind == "window") {
                if (!includes(windowActions, option) || extra.empty()) return false;
                if (option == "position" || option == "size") return coordinates(extra);
                return true;
            }
            if (kind == "wait") return number > 0;
            if (kind == "locate") return g_path_is_absolute(option.c_str());
            if (kind == "repeat") return number > 0 && number <= 100;
            if (kind == "condition") return !option.empty();
            if (kind == "pixel") return coordinates(option) && extra.size() == 7 && extra[0] == '#' &&
                extra.find_first_not_of("0123456789abcdefABCDEF",1) == string::npos;
            if (kind == "alarm") return option.size() == 5 && option[2] == ':' &&
                option.find_first_not_of("0123456789",0) == 2 && g_ascii_isdigit(option[3]) &&
                g_ascii_isdigit(option[4]) && atoi(option.c_str()) < 24 && atoi(option.c_str()+3) < 60;
            if (kind == "url") return option.rfind("https://",0) == 0 || option.rfind("http://",0) == 0;
            if (kind == "launch") return option.find('/') == string::npos && g_str_has_suffix(option.c_str(),".desktop");
            if (kind == "set" || kind == "prompt") return !option.empty() && option.size() <= 48 &&
                option.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == string::npos;
            if (includes({"open","bell","halt","lock"},kind)) return true;
            return !option.empty();
        }
        if (kind == "resize") return number > 0 && number <= 16384;
        if (kind == "pdf") return number >= 1 && number <= 9999;
        if (kind == "copy") return g_path_is_absolute(option.c_str());
        if (kind == "suffix" || kind == "prefix" || kind == "rename")
            return !option.empty() && option.size() <= 180 && option.find_first_of("/\r\n") == string::npos;
        if (kind == "replace" || kind == "contains" || kind == "watermark")
            return !option.empty() && option.size() <= 512;
        if (kind == "convert" && (number < 10 || number > 100)) return false;
        if (kind == "border" && (number < 1 || number > 512)) return false;
        if (kind == "limit") return number > 0 && number <= 10000;
        if (includes({"images-pdf","merge-pdf","pdf-text","clean","unique","join","count"}, kind)) return true;
        return includes(choices(kind).keys, option);
    }
};

struct Rule {
    string id, name, scope = "image";
    std::vector<Step> steps;
    bool enabled = true;

    bool desktopOnly() const { return scope == "desktop"; }
    bool usesInput() const { return std::any_of(steps.begin(),steps.end(),[](auto &s){ return s.interactive(); }); }
    bool needsReview() const { return std::any_of(steps.begin(),steps.end(),[](auto &s){ return s.sensitive(); }); }
    bool producesFiles() const { return std::any_of(steps.begin(),steps.end(),[](auto &s){ return !s.desktop(); }); }
    string problem() const {
        if (steps.empty()) return "Agregá una acción de la biblioteca.";
        if (steps.size() > maxSteps) return "El flujo admite hasta 128 pasos.";
        string type = scope;
        for (size_t i = 0; i < steps.size(); ++i) {
            const auto &s = steps[i];
            const auto &k = s.kind;
            string prefix = "Paso " + std::to_string(i + 1) + " · ";
            if (!s.valid()) return prefix + (k == "copy" ? "Elegí una carpeta de destino." :
                includes({"suffix","prefix","rename"}, k) ? "Elegí un nombre corto sin barras." : "Revisá las opciones.");
            if (s.desktop()) {
                if (k == "open" && desktopOnly()) return prefix + "Elegí una entrada de Archivos.";
                if (s.control() && (i+1 == steps.size() || !steps[i+1].desktop() || steps[i+1].control()))
                    return prefix + "Agregá una acción de escritorio después del control.";
                if (k == "halt" && i+1 < steps.size() && (!i || steps[i-1].kind!="condition")) return prefix + "Detener debe ser el último paso.";
                continue;
            }
            if (desktopOnly()) return prefix + "Elegí el tipo de archivo de entrada.";
            if (k == "contents" && type != "folder") return prefix + "Elegí Carpetas como entrada.";
            if (type == "folder" || type == "any") {
                if (k != "contents" && k != "archive" && k != "filter" && k != "inventory")
                    return prefix + "Leé el contenido de las carpetas o comprimí la selección primero.";
            }
            if (s.visual() && type.rfind("image", 0) != 0) return prefix + "Necesita imágenes de entrada.";
            if (s.textual() && type != "text") return prefix + "Necesita archivos de texto.";
            if (includes({"pdf","merge-pdf","pdf-text"}, k) && type != "application/pdf")
                return prefix + "Necesita documentos PDF.";
            if (k == "audio" && !includes({"video","audio","media"}, type))
                return prefix + "Necesita audio o video.";
            if (k == "contents" || k == "filter") type = s.option;
            if (k == "pdf") type = "image";
            if (k == "images-pdf") type = "application/pdf";
            if (k == "inventory" || k == "pdf-text") type = "text";
            if (k == "archive") type = "file";
            if (k == "audio") type = "audio";
            if (k == "copy" && std::any_of(steps.begin()+i+1, steps.end(), [](auto &v){ return !v.desktop(); })) return prefix + "Ubicá la carpeta de destino al final.";
        }
        return "";
    }
    bool valid() const {
        return g_uuid_string_is_valid(id.c_str()) && !name.empty() &&
            g_utf8_validate(name.c_str(), -1, nullptr) && g_utf8_strlen(name.c_str(), -1) <= 60 &&
            name.find_first_of("\r\n\t") == string::npos && includes(scopes, scope) && problem().empty();
    }
    bool matches(bool folder, const string &mime) const { return creator::matches(scope, folder, mime); }
};

struct Library {
    std::vector<Rule> rules;
    string file = string(g_get_user_config_dir()) + "/fuyi/acciones.ini";

    bool load() {
        rules.clear();
        g_autoptr(GKeyFile) ini = g_key_file_new();
        g_autoptr(GError) error = nullptr;
        if (!g_key_file_load_from_file(ini, file.c_str(), G_KEY_FILE_NONE, &error))
            return g_error_matches(error, G_FILE_ERROR, G_FILE_ERROR_NOENT);
        g_auto(GStrv) ids = g_key_file_get_groups(ini, nullptr);
        std::vector<Rule> parsed;
        for (auto p = ids; *p; ++p) {
            auto field = [&](const string &key) -> string {
                g_autofree char *value = g_key_file_get_string(ini, *p, key.c_str(), nullptr);
                return value ? value : "";
            };
            Rule r{*p, field("name"), field("scope"), {}};
            int count = g_key_file_get_integer(ini, *p, "steps", nullptr);
            if (count < 1 || size_t(count) > maxSteps) return false;
            for (int i = 0; i < count; ++i) {
                auto n = std::to_string(i);
                int number = g_key_file_get_integer(ini, *p, ("number" + n).c_str(), &error);
                if (error) return false;
                r.steps.push_back({field("step" + n), field("option" + n), number, field("extra" + n)});
            }
            r.enabled = g_key_file_get_boolean(ini, *p, "enabled", &error);
            if (error || !r.valid()) return false;
            parsed.push_back(std::move(r));
        }
        rules.swap(parsed);
        return true;
    }

    bool save() const {
        g_autoptr(GKeyFile) ini = g_key_file_new();
        for (const auto &r : rules) {
            if (!r.valid()) return false;
            auto id = r.id.c_str();
            g_key_file_set_string(ini, id, "name", r.name.c_str());
            g_key_file_set_string(ini, id, "scope", r.scope.c_str());
            g_key_file_set_boolean(ini, id, "enabled", r.enabled);
            g_key_file_set_integer(ini, id, "steps", r.steps.size());
            for (size_t i = 0; i < r.steps.size(); ++i) {
                auto n = std::to_string(i);
                const auto &s = r.steps[i];
                g_key_file_set_string(ini, id, ("step" + n).c_str(), s.kind.c_str());
                g_key_file_set_string(ini, id, ("option" + n).c_str(), s.option.c_str());
                if (!s.extra.empty()) g_key_file_set_string(ini, id, ("extra" + n).c_str(), s.extra.c_str());
                g_key_file_set_integer(ini, id, ("number" + n).c_str(), s.number);
            }
        }
        return g_key_file_save_to_file(ini, file.c_str(), nullptr);
    }
};
// El intercambio usa una única regla. Nunca se reutilizan el identificador ni el destino.
inline bool portable(Rule rule, const string &path) {
    g_autofree char *uuid = g_uuid_string_random();
    rule.id = uuid;
    rule.enabled = false;
    for (auto &s : rule.steps) if (s.kind == "copy") s.option = "/";
    for (auto &s : rule.steps) if (s.writesData()) s.extra = "/";
    return Library{{rule}, path}.save();
}
inline bool openPortable(const string &path, Rule &rule) {
    GStatBuf info;
    if (g_stat(path.c_str(), &info) || !S_ISREG(info.st_mode) || info.st_size > 2 * 1024 * 1024) return false;
    Library lib{{}, path};
    if (!lib.load() || lib.rules.size() != 1) return false;
    rule = lib.rules.front();
    rule.id.clear();
    rule.enabled = false;
    for (auto &s : rule.steps) if (s.kind == "copy") s.option.clear();
    for (auto &s : rule.steps) if (s.writesData()) s.extra.clear();
    return true;
}
} // namespace creator
