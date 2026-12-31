#pragma once
#include <fcntl.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <webp/decode.h>
#include <webp/encode.h>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace acciones {
namespace fs = std::filesystem;
using std::string;
using Paths = std::vector<string>;
using Pix = std::unique_ptr<GdkPixbuf, decltype(&g_object_unref)>;

struct Job {
    Paths files;
    string name, format, password;
    int quality = 90, maxSide = 0;
    bool reduce = false;

    string archive(const fs::path &out) const {
        Paths args;
        if (format == "tar.gz")
            args = {"tar", "-czf", out, "--"};
        else if (format == "rar") {
            args = {"/usr/bin/rar", "a", "-cfg-", "-idq", "-ol"};
            if (!password.empty())
                args.emplace_back("-hp");
            args.insert(args.end(), {"--", out});
        } else {
            args = {"7z", "a", "-spd", "-snl", "-t" + (format == "gz" ? "gzip" : format)};
            if (!password.empty()) {
                args.emplace_back("-p");
                args.emplace_back(format == "7z" ? "-mhe=on" : "-mem=AES256");
            }
            args.insert(args.end(), {"--", out});
        }
        const auto dir = fs::path(files.front()).parent_path();
        for (const auto &f : files) {
            if (fs::path(f).parent_path() != dir)
                return "Seleccioná elementos de la misma carpeta.";
            if (format == "rar" && fs::path(f).filename().string().find_first_of("*?") != string::npos)
                return "RAR interpreta * y ? como patrones. Elegí 7z para incluir esos nombres.";
            args.push_back("./" + fs::path(f).filename().string());
        }
        std::vector<const char *> argv;
        for (auto &s : args)
            argv.push_back(s.c_str());
        argv.push_back(nullptr);
        auto launcher = g_subprocess_launcher_new(GSubprocessFlags(G_SUBPROCESS_FLAGS_STDIN_PIPE |
            G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE));
        g_subprocess_launcher_set_cwd(launcher, dir.c_str());
        auto proc = g_subprocess_launcher_spawnv(launcher, argv.data(), nullptr);
        g_object_unref(launcher);
        if (!proc)
            return "No se encontró el compresor. Elegí otro formato.";
        // El compresor lee la clave por la entrada estándar. Nunca forma parte de los argumentos.
        string input = password.empty() ? "" : password + "\n";
        bool ok = g_subprocess_communicate_utf8(proc, input.c_str(), nullptr, nullptr, nullptr, nullptr)
                  && g_subprocess_get_successful(proc);
        g_object_unref(proc);
        return ok ? "" : "No se pudo comprimir. Revisá los permisos y el espacio disponible.";
    }

    Pix readImage() const {
        auto path = files.front().c_str();
        int w = 0, h = 0;
        if (gdk_pixbuf_get_file_info(path, &w, &h)) {
            if (w <= 0 || h <= 0 || int64_t(w) * h > 80000000)
                return Pix(nullptr, g_object_unref);
            Pix src(gdk_pixbuf_new_from_file(path, nullptr), g_object_unref);
            return Pix(src ? gdk_pixbuf_apply_embedded_orientation(src.get()) : nullptr, g_object_unref);
        }
        // XFCE no siempre incluye el cargador de WebP de GdkPixbuf.
        Pix pix(nullptr, g_object_unref);
        auto map = g_mapped_file_new(path, false, nullptr);
        if (!map)
            return pix;
        auto data = reinterpret_cast<const uint8_t *>(g_mapped_file_get_contents(map));
        auto len = g_mapped_file_get_length(map);
        if (WebPGetInfo(data, len, &w, &h) && int64_t(w) * h <= 80000000) {
            pix.reset(gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, w, h));
            if (pix && !WebPDecodeRGBAInto(data, len, gdk_pixbuf_get_pixels(pix.get()),
                                          gdk_pixbuf_get_byte_length(pix.get()), gdk_pixbuf_get_rowstride(pix.get())))
                pix.reset();
        }
        g_mapped_file_unref(map);
        return pix;
    }

    string convert(const fs::path &out, const string &rotation = {}) const {
        auto pix = readImage();
        if (!pix)
            return "No se pudo leer esta imagen. Usá un formato compatible de hasta 80 megapíxeles.";
        if (!rotation.empty()) {
            if (rotation == "flip") pix.reset(gdk_pixbuf_flip(pix.get(), true));
            else pix.reset(gdk_pixbuf_rotate_simple(pix.get(), rotation == "right" ? GDK_PIXBUF_ROTATE_CLOCKWISE :
                rotation == "left" ? GDK_PIXBUF_ROTATE_COUNTERCLOCKWISE : GDK_PIXBUF_ROTATE_UPSIDEDOWN));
            if (!pix) return "No se pudo girar la imagen.";
        }
        int w = gdk_pixbuf_get_width(pix.get()), h = gdk_pixbuf_get_height(pix.get());
        int longest = std::max(w,h);
        if (maxSide > 0 && maxSide < longest) {
            w = std::max(1,int(int64_t(w)*maxSide/longest));
            h = std::max(1,int(int64_t(h)*maxSide/longest));
            pix.reset(gdk_pixbuf_scale_simple(pix.get(),w,h,GDK_INTERP_BILINEAR));
            if (!pix) return "No se pudo cambiar el tamaño.";
        }
        bool alpha = gdk_pixbuf_get_has_alpha(pix.get());
        if (alpha && (format == "jpg" || format == "bmp")) {
            Pix flat(gdk_pixbuf_new(GDK_COLORSPACE_RGB, false, 8, w, h), g_object_unref);
            if (!flat)
                return "No hay memoria suficiente para convertir la imagen.";
            gdk_pixbuf_fill(flat.get(), 0xffffffff);
            gdk_pixbuf_composite(pix.get(), flat.get(), 0, 0, w, h, 0, 0, 1, 1, GDK_INTERP_NEAREST, 255);
            pix.swap(flat);
        }
        bool ok;
        if (format == "webp") {
            uint8_t *bytes = nullptr;
            auto encode = alpha ? WebPEncodeRGBA : WebPEncodeRGB;
            auto len = encode(gdk_pixbuf_get_pixels(pix.get()), w, h, gdk_pixbuf_get_rowstride(pix.get()),
                              quality, &bytes);
            ok = len && g_file_set_contents(out.c_str(), reinterpret_cast<char *>(bytes), len, nullptr);
            WebPFree(bytes);
        } else if (format == "jpg")
            ok = gdk_pixbuf_save(pix.get(), out.c_str(), "jpeg", nullptr, "quality",
                                 std::to_string(quality).c_str(), nullptr);
        else
            ok = gdk_pixbuf_save(pix.get(), out.c_str(), format.c_str(), nullptr, nullptr);
        return ok ? "" : "No se pudo guardar la copia. Revisá el espacio disponible.";
    }

    string validate() const {
        if (files.empty() || name.empty() || name == "." || name == ".." || name.find('/') != string::npos)
            return "Escribí un nombre sin barras.";
        if (!password.empty() && format != "7z" && format != "zip" && format != "rar")
            return "Elegí ZIP, 7z o RAR para proteger el archivo.";
        if (format == "zip" && (!g_str_is_ascii(password.c_str()) || password.size() > 99))
            return "Para usar tildes, ñ o más de 99 caracteres, elegí 7z.";
        if (password.find_first_of("\r\n") != string::npos)
            return "La contraseña debe ocupar una sola línea.";
        return "";
    }

    // Proponer otro nombre antes de convertir o comprimir. El guardado final
    // sigue siendo exclusivo aunque aparezca otro archivo mientras tanto.
    string suggestedName() const {
        if (!validate().empty()) return {};
        auto dir = fs::path(files.front()).parent_path();
        for (int index=1;index<=1000;++index) {
            string candidate=index==1 ? name : name+" ("+std::to_string(index)+")";
            std::error_code ec;
            auto state=fs::symlink_status(dir/(candidate+"."+format),ec);
            if (state.type()==fs::file_type::not_found) return candidate;
            if (ec) break;
        }
        return {};
    }

    string run() const {
        auto err = validate();
        if (!err.empty())
            return err;
        const auto dir = fs::path(files.front()).parent_path();
        const auto dest = dir / (name + "." + format);
        auto tmp = (dir / ".fuyi-XXXXXX").string();
        if (!g_mkdtemp(tmp.data()))
            return "No se puede escribir en esta carpeta. Revisá los permisos y el espacio disponible.";
        // Crear en privado y publicar de una sola vez sin reemplazar otro archivo, incluso en paralelo.
        auto out = fs::path(tmp) / ("copia." + format);
        if (format == "7z" || format == "zip" || format == "gz" || format == "tar.gz" || format == "rar")
            err = archive(out);
        else
            err = convert(out);
        if (reduce && err.empty()) {
            std::error_code ec;
            auto original = fs::file_size(files.front(),ec);
            if (ec || fs::file_size(out,ec) >= original || ec)
                err = "La copia no pesa menos. Bajá la calidad o elegí un tamaño menor.";
        }
        if (err.empty() && renameat2(AT_FDCWD, out.c_str(), AT_FDCWD, dest.c_str(), RENAME_NOREPLACE) != 0)
            err = errno == EEXIST ? "Ese nombre ya existe. Elegí otro para conservar ambos archivos."
                                  : "No se pudo guardar la copia. Revisá el nombre y los permisos.";
        std::error_code ignored;
        fs::remove_all(tmp, ignored);
        return err;
    }
};
} // namespace acciones
