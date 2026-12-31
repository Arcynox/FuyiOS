#pragma once
#include "operaciones.hpp"
#include "escritorio.hpp"

namespace creator {
namespace fs = std::filesystem;
inline string display(const fs::path &path) {
    g_autofree char *s = g_filename_display_name(path.c_str());
    return s;
}

inline fs::path numbered(const fs::path &path, int i) {
    if (!i) return path;
    return path.parent_path() / (path.stem().string() + " (" + std::to_string(i + 1) + ")" + path.extension().string());
}

inline string copyFile(const fs::path &from, const fs::path &to) {
    g_autoptr(GFile) src = g_file_new_for_path(from.c_str());
    g_autoptr(GFile) dst = g_file_new_for_path(to.c_str());
    g_autoptr(GError) error = nullptr;
    if (!g_file_copy(src, dst, G_FILE_COPY_TARGET_DEFAULT_PERMS, nullptr, nullptr, nullptr, &error))
        return error->message;
    return "";
}

// Cada paso consume la salida anterior. Solo el último publica copias completas.
struct Pipeline {
    Rule rule;
    Desktop desktop;
    int repetitions = 1;
    bool skipped = false;
    List files, outputs;
    fs::path temp, destination, previous;
    string date;
    size_t index = 0;
    std::atomic_bool stopped{false};
    std::atomic_size_t progress{0}, total{0};

    Pipeline(Rule r, List inputs) : rule(std::move(r)), files(std::move(inputs)) {}
    ~Pipeline() {
        std::error_code ec;
        if (!temp.empty()) fs::remove_all(temp, ec);
    }

    string prepare() {
        if (!rule.valid() || files.empty() != rule.desktopOnly()) return "Revisá el flujo y la selección.";
        g_autoptr(GDateTime) now = g_date_time_new_now_local();
        g_autofree char *today = g_date_time_format(now, "%Y-%m-%d");
        date = today;
        desktop.vars["fecha"] = date;
        if (rule.desktopOnly()) return "";
        destination = fs::path(files.front()).parent_path();
        for (auto &file : files) {
            fs::path path(file);
            if (!path.is_absolute() || path.filename().empty() || path.filename() == "." ||
                path.filename() == ".." || path.parent_path() != destination)
                return "Elegí elementos de una misma carpeta local.";
            g_autoptr(GFile) src = g_file_new_for_path(file.c_str());
            g_autoptr(GFileInfo) info = g_file_query_info(src, "standard::type,standard::content-type",
                                                          G_FILE_QUERY_INFO_NONE, nullptr, nullptr);
            if (!info) return "No se pudo leer " + display(path.filename()) + ".";
            auto type = g_file_info_get_file_type(info);
            auto mime = g_file_info_get_content_type(info);
            if ((type != G_FILE_TYPE_REGULAR && type != G_FILE_TYPE_DIRECTORY) ||
                !rule.matches(type == G_FILE_TYPE_DIRECTORY, mime ? mime : ""))
                return "La entrada no admite " + display(path.filename()) + ".";
        }
        g_autofree char *dir = g_dir_make_tmp("fuyi-creator-XXXXXX", nullptr);
        if (!dir) return "No hay espacio temporal disponible.";
        temp = dir;
        return "";
    }

    string render(const Step &step, const fs::path &src, const fs::path &out) {
        if (includes({"prefix","suffix","rename"}, step.kind)) return copyFile(src, out);
        if (step.textual()) return transformText(step, src, out);
        if (step.kind == "audio") return convertAudio(src, out, step.option, stopped);
        if (includes({"border","crop","effect","watermark"}, step.kind)) return decorate(step, src, out);
        if (step.kind == "pdf-text") {
            g_autoptr(GSubprocess) proc = g_subprocess_new(G_SUBPROCESS_FLAGS_STDERR_SILENCE, nullptr,
                "/usr/bin/pdftotext", "-nopgbrk", "-enc", "UTF-8", src.c_str(), out.c_str(), nullptr);
            if (!proc || !g_subprocess_wait_check(proc, nullptr, nullptr)) return "No se pudo leer el PDF.";
            std::error_code ec;
            if (!fs::file_size(out, ec) || ec) return "El PDF no tiene texto seleccionable.";
            return "";
        }
        if (step.kind == "pdf") {
            auto page = std::to_string(step.number);
            auto base = out.parent_path() / out.stem();
            g_autoptr(GSubprocess) proc = g_subprocess_new(G_SUBPROCESS_FLAGS_STDERR_SILENCE, nullptr,
                "/usr/bin/pdftoppm", "-png", "-singlefile", "-scale-to", "2500", "-f", page.c_str(),
                "-l", page.c_str(), src.c_str(), base.c_str(), nullptr);
            if (!proc || !g_subprocess_wait_check(proc, nullptr, nullptr) ||
                !g_file_test(out.c_str(), G_FILE_TEST_IS_REGULAR))
                return "No se pudo leer esa página del PDF.";
            return "";
        }
        acciones::Job job{{src}, "", step.kind == "convert" ? step.option : "png", ""};
        if (step.kind == "resize") job.maxSide = step.number;
        if (step.kind == "convert") job.quality = step.number;
        return job.convert(out, step.kind == "rotate" ? step.option : "");
    }

    string select(const Step &s) {
        if (s.kind == "limit") {
            if (files.size() > size_t(s.number)) files.resize(s.number);
            return "";
        }
        if (s.kind == "sort") {
            struct Entry { string file, key; guint64 number; };
            std::vector<Entry> sorted;
            for (auto &file : files) {
                g_autoptr(GFile) f = g_file_new_for_path(file.c_str());
                g_autoptr(GFileInfo) info = g_file_query_info(f, "standard::size,time::modified",
                                                               G_FILE_QUERY_INFO_NONE, nullptr, nullptr);
                if (!info) return "No se pudo ordenar la selección.";
                g_autofree char *key = g_utf8_collate_key_for_filename(display(fs::path(file).filename()).c_str(), -1);
                sorted.push_back({file, key, s.option == "size" ? guint64(g_file_info_get_size(info)) :
                    s.option == "date" ? g_file_info_get_attribute_uint64(info, "time::modified") : 0});
            }
            std::stable_sort(sorted.begin(), sorted.end(), [&](const Entry &a, const Entry &b) {
                if (a.number != b.number) return a.number > b.number;
                return s.option == "za" ? a.key > b.key : a.key < b.key;
            });
            files.clear();
            for (auto &e : sorted) files.push_back(std::move(e.file));
            return "";
        }
        List result;
        g_autofree char *needle = g_utf8_casefold(s.option.c_str(), -1);
        auto consider = [&](const fs::path &file) {
            g_autoptr(GFile) f = g_file_new_for_path(file.c_str());
            g_autoptr(GFileInfo) info = g_file_query_info(f, "standard::type,standard::content-type",
                G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS, nullptr, nullptr);
            if (!info || g_file_info_get_file_type(info) != G_FILE_TYPE_REGULAR) return;
            if (s.kind == "contains") {
                g_autofree char *name = g_utf8_casefold(display(file.filename()).c_str(), -1);
                if (!strstr(name, needle)) return;
            } else {
                auto mime = g_file_info_get_content_type(info);
                if (!matches(s.option, false, mime ? mime : "")) return;
            }
            result.emplace_back(file);
        };
        for (const auto &file : files) {
            if (s.kind != "contents") consider(file);
            else {
                std::error_code ec;
                fs::directory_iterator it(file, ec), end;
                for (; !ec && it != end; it.increment(ec)) {
                    if (stopped) return "Ejecución detenida.";
                    if (it->path().filename().native()[0] != '.') consider(it->path());
                    if (result.size() > 10000) return "Seleccioná hasta 10.000 archivos.";
                }
                if (ec) return "No se pudo leer la carpeta.";
            }
        }
        if (result.empty()) return "Ningún archivo coincide con el filtro.";
        if (s.kind == "contents") std::sort(result.begin(), result.end());
        files.swap(result);
        return "";
    }

    string collect(const Step &s, const fs::path &out) {
        if (s.kind == "images-pdf") return picturesPdf(files, out, stopped);
        if (s.kind == "merge-pdf") {
            std::vector<const char *> argv{"/usr/bin/pdfunite"};
            for (auto &file : files) argv.push_back(file.c_str());
            argv.push_back(out.c_str());
            argv.push_back(nullptr);
            g_autoptr(GSubprocess) proc = g_subprocess_newv(argv.data(), G_SUBPROCESS_FLAGS_STDERR_SILENCE, nullptr);
            if (!proc || !g_subprocess_wait_check(proc, nullptr, nullptr)) return "No se pudieron unir los PDF.";
            return "";
        }
        string result;
        for (auto &file : files) {
            if (stopped) return "Ejecución detenida.";
            if (s.kind == "inventory") {
                result += display(fs::path(file).filename());
                if (s.option == "size") {
                    std::error_code ec;
                    auto n = fs::file_size(file, ec);
                    result += "\t" + (ec ? string("—") : std::to_string(n));
                }
                result += "\n";
            } else {
                string content;
                auto error = readText(file, content);
                if (!error.empty()) return error;
                if (!result.empty()) result += "\n";
                result += content;
            }
            if (result.size() > textLimit) return "El texto combinado supera los 16 MiB.";
        }
        return saveText(out, result);
    }

    string outputName(const Step &s, const fs::path &path, size_t i) const {
        auto stem = path.stem().string();
        auto ext = path.extension().string();
        if (s.kind == "prefix") return s.option + stem + ext;
        if (s.kind == "suffix") return stem + s.option + ext;
        if (s.kind == "rename") {
            g_autofree char *index = g_strdup_printf("%03zu", i + 1);
            string result;
            for (size_t n = 0; n < s.option.size();) {
                if (s.option.compare(n, 8, "{nombre}") == 0) { result += stem; n += 8; }
                else if (s.option.compare(n, 7, "{fecha}") == 0) { result += date; n += 7; }
                else if (s.option.compare(n, 3, "{n}") == 0) { result += index; n += 3; }
                else result += s.option[n++];
            }
            return result + ext;
        }
        if (s.kind == "audio" || s.kind == "convert") return stem + "." + s.option;
        if (s.textual() || s.kind == "pdf-text") return stem + ".txt";
        return stem + ".png";
    }

    string publish() {
        for (const auto &s : files) {
            if (stopped) return "Ejecución detenida.";
            auto pattern = (destination / ".creator-XXXXXX").string();
            if (!g_mkdtemp(pattern.data())) return "No se puede escribir en la carpeta de destino.";
            auto staged = fs::path(pattern) / "copia";
            auto error = copyFile(s, staged);
            if (error.empty()) {
                auto target = destination / fs::path(s).filename();
                for (int n = 0; ; ++n) {
                    auto dest = numbered(target, n);
                    if (renameat2(AT_FDCWD, staged.c_str(), AT_FDCWD, dest.c_str(), RENAME_NOREPLACE) == 0) {
                        outputs.push_back(dest);
                        break;
                    }
                    if (errno != EEXIST || n >= 9999) {
                        error = "No se pudo guardar " + display(dest.filename()) + ".";
                        break;
                    }
                }
            }
            std::error_code ec;
            fs::remove_all(pattern, ec);
            if (!error.empty()) return error;
        }
        return "";
    }

    string next() {
        if (!index) {
            auto error = prepare();
            if (!error.empty()) return error;
        }
        if (index >= rule.steps.size() || stopped) return "Ejecución detenida.";
        const auto &s = rule.steps[index];
        total = files.size();
        progress = 0;
        skipped = false;
        if (s.desktop()) {
            desktop.detail.clear();
            if (s.kind == "repeat") repetitions = s.number;
            else if (s.kind == "condition") {
                desktop.vars["cantidad"] = std::to_string(files.size());
                repetitions = desktop.expand(s.option) == desktop.expand(s.extra) ? 1 : 0;
            } else {
                skipped = repetitions == 0;
                for (int n=0; n<repetitions && !stopped; ++n) {
                    desktop.vars["vuelta"] = std::to_string(n+1);
                    auto error = desktop.run(s,files,stopped);
                    if (!error.empty()) return error;
                }
                repetitions = 1;
            }
            if (stopped) return "Ejecución detenida.";
            if (++index == rule.steps.size() && rule.producesFiles()) return publish();
            return "";
        }
        auto stage = temp / std::to_string(index);
        std::error_code ec;
        if (!fs::create_directory(stage, ec)) return "No se pudo preparar el paso.";
        if (includes({"filter","contents","sort","contains","limit"}, s.kind)) {
            auto error = select(s);
            if (!error.empty()) return error;
        } else if (includes({"inventory","join","images-pdf","merge-pdf"}, s.kind)) {
            auto out = stage / (s.kind == "inventory" ? "Listado.txt" : s.kind == "join" ? "Textos.txt" :
                                s.kind == "images-pdf" ? "Imágenes.pdf" : "Documentos.pdf");
            auto error = collect(s, out);
            if (!error.empty()) return error;
            files = {out};
        } else if (s.kind == "copy") {
            destination = s.option;
        } else if (s.kind == "archive") {
            auto name = files.size() == 1 ? fs::path(files.front()).filename().string() : "Archivo";
            auto out = stage / (name + "." + s.option);
            // Leer carpeta puede reunir nombres iguales de distintas ubicaciones.
            auto parent = fs::path(files.front()).parent_path();
            if (std::any_of(files.begin(), files.end(), [&](auto &p) { return fs::path(p).parent_path() != parent; })) {
                auto inputs = stage / "entradas";
                if (!fs::create_directory(inputs, ec)) return "No se pudo preparar el archivo.";
                for (auto &file : files) {
                    if (stopped) return "Ejecución detenida.";
                    auto target = inputs / fs::path(file).filename();
                    auto copy = target;
                    for (int n = 1; fs::exists(copy, ec); ++n) copy = numbered(target, n);
                    auto err = copyFile(file, copy);
                    if (!err.empty()) return err;
                    file = copy;
                }
            }
            auto error = acciones::Job{files, "", s.option, ""}.archive(out);
            if (!error.empty()) return error;
            files = {out};
        } else {
            List result;
            for (auto &file : files) {
                if (stopped) return "Ejecución detenida.";
                ++progress;
                fs::path path(file);
                auto filename = outputName(s, path, result.size());
                if (filename.empty() || filename == "." || filename == ".." || filename.size() > 255 ||
                    filename.find('/') != string::npos) return "Revisá el nombre de salida.";
                auto target = stage / filename;
                auto out = target;
                for (int n = 1; fs::exists(out, ec); ++n) out = numbered(target, n);
                auto error = render(s, path, out);
                if (!error.empty()) return display(path.filename()) + " · " + error;
                result.push_back(out);
            }
            files.swap(result);
        }
        if (stopped) return "Ejecución detenida.";
        // Una vez consumida, la etapa anterior deja de ocupar espacio en la sesión Live.
        if (!files.empty() && fs::path(files.front()).parent_path() == stage) {
            if (!previous.empty()) fs::remove_all(previous, ec);
            previous = stage;
        }
        if (++index == rule.steps.size()) return publish();
        return "";
    }
};
} // namespace creator
