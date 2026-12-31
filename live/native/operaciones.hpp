#pragma once
#include "reglas.hpp"
#include "archivos.hpp"
#include <atomic>
#include <cairo-pdf.h>
#include <gdk/gdk.h>
#include <gst/gst.h>
#include <set>
#include <sstream>

namespace creator {
namespace fs = std::filesystem;
constexpr size_t textLimit = 16 * 1024 * 1024;

inline string saveText(const fs::path &out, const string &value) {
    if (value.size() > textLimit) return "El resultado supera los 16 MiB de texto.";
    return g_file_set_contents(out.c_str(), value.data(), value.size(), nullptr) ?
        "" : "No se pudo guardar el texto.";
}

inline string readText(const fs::path &in, string &value) {
    g_autofree char *bytes = nullptr;
    gsize size = 0;
    std::error_code ec;
    if (fs::file_size(in, ec) > textLimit || ec ||
        !g_file_get_contents(in.c_str(), &bytes, &size, nullptr) || size > textLimit ||
        !g_utf8_validate(bytes, size, nullptr))
        return "Elegí texto UTF-8 de hasta 16 MiB.";
    value.assign(bytes, size);
    return "";
}

inline string transformText(const Step &s, const fs::path &in, const fs::path &out) {
    string value;
    auto error = readText(in, value);
    if (!error.empty()) return error;
    if (s.kind == "case") {
        g_autofree char *v = s.option == "upper" ? g_utf8_strup(value.c_str(), -1) : g_utf8_strdown(value.c_str(), -1);
        return saveText(out, v);
    }
    if (s.kind == "replace") {
        string result;
        size_t start = 0;
        for (auto i = value.find(s.option); i != string::npos; i = value.find(s.option, start)) {
            result.append(value, start, i - start);
            result += s.extra;
            if (result.size() > textLimit) return "El reemplazo supera los 16 MiB.";
            start = i + s.option.size();
        }
        return saveText(out, result.append(value, start));
    }
    if (s.kind == "count") {
        size_t words = 0, chars = 0;
        bool space = true;
        for (auto p = value.c_str(); *p; p = g_utf8_next_char(p)) {
            bool next = g_unichar_isspace(g_utf8_get_char(p));
            words += space && !next;
            ++chars;
            space = next;
        }
        auto lines = std::count(value.begin(), value.end(), '\n') + (!value.empty() && value.back() != '\n');
        return saveText(out, "Palabras\t" + std::to_string(words) + "\nCaracteres\t" +
            std::to_string(chars) + "\nLíneas\t" + std::to_string(lines) + "\n");
    }
    List lines;
    std::set<string> seen;
    std::istringstream input(value);
    for (string line; std::getline(input, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (s.kind == "clean") {
            g_strstrip(line.data());
            line.resize(strlen(line.c_str()));
            if (line.empty()) continue;
        }
        if (s.kind == "unique" && !seen.insert(line).second) continue;
        if (lines.size() >= 250000) return "El límite es de 250.000 líneas.";
        lines.push_back(std::move(line));
    }
    if (s.kind == "lines") {
        if (s.option != "reverse")
            std::stable_sort(lines.begin(), lines.end(), [](const string &a, const string &b) {
                return g_utf8_collate(a.c_str(), b.c_str()) < 0;
            });
        if (s.option != "az") std::reverse(lines.begin(), lines.end());
    }
    string result;
    for (auto &line : lines) result += line + "\n";
    if (!result.empty() && value.back() != '\n') result.pop_back();
    return saveText(out, result);
}

inline string decorate(const Step &s, const fs::path &in, const fs::path &out) {
    auto pix = acciones::Job{{in}, "", "png", ""}.readImage();
    if (!pix) return "No se pudo leer la imagen.";
    int w = gdk_pixbuf_get_width(pix.get()), h = gdk_pixbuf_get_height(pix.get());
    if (s.kind == "crop") {
        auto split = s.option.find(':');
        int a = atoi(s.option.c_str()), b = atoi(s.option.c_str() + split + 1);
        int width = std::clamp(int(int64_t(h) * a / b), 1, w);
        int height = std::clamp(int(int64_t(w) * b / a), 1, h);
        pix.reset(gdk_pixbuf_new_subpixbuf(pix.get(), (w-width)/2, (h-height)/2, width, height));
    } else if (s.kind == "border") {
        int n = s.number;
        if (int64_t(w+2*n) * (h+2*n) > 80000000) return "El resultado supera los 80 megapíxeles.";
        acciones::Pix frame(gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, w+2*n, h+2*n), g_object_unref);
        if (!frame) return "No hay memoria para el marco.";
        gdk_pixbuf_fill(frame.get(), s.option == "clear" ? 0 : s.option == "white" ? 0xffffffff : 0xff);
        gdk_pixbuf_copy_area(pix.get(), 0, 0, w, h, frame.get(), n, n);
        pix.swap(frame);
    } else if (s.kind == "watermark") {
        auto surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
        auto cr = cairo_create(surface);
        gdk_cairo_set_source_pixbuf(cr, pix.get(), 0, 0);
        cairo_paint(cr);
        cairo_select_font_face(cr, "Inter", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        double size = std::max(1., std::min(w, h) / 18.);
        cairo_set_font_size(cr, size);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, s.option.c_str(), &ext);
        size *= std::min(1., .85*w/std::max(1., ext.x_advance));
        cairo_set_font_size(cr, size);
        cairo_text_extents(cr, s.option.c_str(), &ext);
        cairo_move_to(cr, w - ext.x_advance - size*.6, h - size*.6);
        cairo_text_path(cr, s.option.c_str());
        cairo_set_source_rgba(cr, 0, 0, 0, .5);
        cairo_set_line_width(cr, size*.12);
        cairo_stroke_preserve(cr);
        cairo_set_source_rgba(cr, 1, 1, 1, .88);
        cairo_fill(cr);
        auto ok = cairo_status(cr) == CAIRO_STATUS_SUCCESS &&
                  cairo_surface_write_to_png(surface, out.c_str()) == CAIRO_STATUS_SUCCESS;
        cairo_destroy(cr);
        cairo_surface_destroy(surface);
        return ok ? "" : "No se pudo aplicar la marca.";
    } else {
        int channels = gdk_pixbuf_get_n_channels(pix.get());
        for (int y = 0; y < h; ++y) {
            auto p = gdk_pixbuf_get_pixels(pix.get()) + y*gdk_pixbuf_get_rowstride(pix.get());
            for (int x = 0; x < w; ++x, p += channels) {
                int r = p[0], g = p[1], b = p[2];
                int gray = (299*r + 587*g + 114*b) / 1000;
                if (s.option == "sepia") {
                    p[0] = std::min(255, (393*r+769*g+189*b)/1000);
                    p[1] = std::min(255, (349*r+686*g+168*b)/1000);
                    p[2] = std::min(255, (272*r+534*g+131*b)/1000);
                } else if (s.option == "invert") {
                    for (int c = 0; c < 3; ++c) p[c] = 255 - p[c];
                } else p[0] = p[1] = p[2] = s.option == "gray" ? gray : gray >= 128 ? 255 : 0;
            }
        }
    }
    return pix && gdk_pixbuf_save(pix.get(), out.c_str(), "png", nullptr, nullptr) ?
        "" : "No se pudo guardar el PNG.";
}

inline string picturesPdf(const List &files, const fs::path &out, const std::atomic_bool &stop) {
    auto surface = cairo_pdf_surface_create(out.c_str(), 1, 1);
    auto cr = cairo_create(surface);
    string error;
    for (auto &file : files) {
        if (stop) { error = "Ejecución detenida."; break; }
        auto pix = acciones::Job{{file}, "", "png", ""}.readImage();
        if (!pix) { error = "No se pudo leer una de las imágenes."; break; }
        int w = gdk_pixbuf_get_width(pix.get()), h = gdk_pixbuf_get_height(pix.get());
        cairo_pdf_surface_set_size(surface, .75*w, .75*h);
        cairo_save(cr);
        cairo_scale(cr, .75, .75);
        gdk_cairo_set_source_pixbuf(cr, pix.get(), 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_show_page(cr);
    }
    cairo_surface_finish(surface);
    if (cairo_status(cr) || cairo_surface_status(surface)) error = "No se pudo generar el PDF.";
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return error;
}

inline string convertAudio(const fs::path &in, const fs::path &out, const string &format,
                           const std::atomic_bool &stop) {
    if (!gst_init_check(nullptr, nullptr, nullptr)) return "No se pudo iniciar GStreamer.";
    string encoder = format == "mp3" ? "lamemp3enc target=bitrate bitrate=192 cbr=true" :
                     format == "flac" ? "flacenc" : format == "ogg" ? "vorbisenc ! oggmux" : "wavenc";
    // Las rutas son propiedades de los elementos, nunca parte de la descripción.
    string description = "filesrc name=input ! decodebin ! audioconvert ! audioresample ! " +
                         encoder + " ! filesink name=output";
    g_autoptr(GError) error = nullptr;
    g_autoptr(GstElement) pipeline = gst_parse_launch(description.c_str(), &error);
    if (!pipeline || error) return "Falta el códec de audio. Probá WAV.";
    g_autoptr(GstElement) source = gst_bin_get_by_name(GST_BIN(pipeline), "input");
    g_autoptr(GstElement) sink = gst_bin_get_by_name(GST_BIN(pipeline), "output");
    g_object_set(source, "location", in.c_str(), nullptr);
    g_object_set(sink, "location", out.c_str(), nullptr);
    g_autoptr(GstBus) bus = gst_element_get_bus(pipeline);
    bool ok = false;
    if (gst_element_set_state(pipeline, GST_STATE_PLAYING) != GST_STATE_CHANGE_FAILURE) {
        auto last = g_get_monotonic_time();
        gint64 previous = -1;
        while (!stop && g_get_monotonic_time() - last < 30000000) {
            g_autoptr(GstMessage) msg = gst_bus_timed_pop_filtered(bus, 150 * GST_MSECOND,
                GstMessageType(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
            if (msg) { ok = GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS; break; }
            gint64 current;
            if (gst_element_query_position(pipeline, GST_FORMAT_TIME, &current) && current > previous) {
                last = g_get_monotonic_time();
                previous = current;
            }
        }
    }
    gst_element_set_state(pipeline, GST_STATE_NULL);
    if (stop) return "Ejecución detenida.";
    return ok ? "" : "No se encontró una pista de audio compatible.";
}
} // namespace creator
