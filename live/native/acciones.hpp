#pragma once
#include "archivos.hpp"
#include "ui.hpp"

namespace acciones {
inline void message(const string &s) {
    text(status, s);
    gtk_widget_set_visible(status, !s.empty());
}

inline void submit(Job job) {
    busy = true;
    gtk_widget_set_sensitive(body, false);
    message("Guardando la copia…");
    auto task = g_task_new(nullptr, nullptr, [](GObject *, GAsyncResult *res, gpointer) {
        busy = false;
        GError *err = nullptr;
        if (g_task_propagate_boolean(G_TASK(res), &err)) {
            auto &job = *static_cast<Job *>(g_task_get_task_data(G_TASK(res)));
            if (job.reduce) {
                std::error_code ec;
                fs::path input(job.files.front());
                auto output = input.parent_path() / (job.name + "." + job.format);
                auto before = fs::file_size(input,ec);
                auto after = fs::file_size(output,ec);
                if (!ec)
                    confirm("Copia guardada · " + output.filename().string() + "\n" +
                        take(g_format_size(before)) + " → " + take(g_format_size(after)), "Listo");
            }
            gtk_widget_destroy(win);
        }
        else {
            gtk_widget_set_sensitive(body, true);
            if (g_error_matches(err,G_IO_ERROR,G_IO_ERROR_EXISTS)) {
                auto job=*static_cast<Job *>(g_task_get_task_data(G_TASK(res)));
                job.name=err->message;
                g_error_free(err);
                message("");
                if (confirm("Ese nombre ya existe. ¿Querés conservar ambos y guardar la copia como «"+
                            job.name+"."+job.format+"»?", "Guardar copia"))
                    submit(std::move(job));
                return;
            }
            message(err->message);
            g_error_free(err);
        }
    }, nullptr);
    g_task_set_task_data(task, new Job(std::move(job)), [](gpointer p) { delete static_cast<Job *>(p); });
    g_task_run_in_thread(task, [](GTask *task, gpointer, gpointer data, GCancellable *) {
        auto job=static_cast<Job *>(data);
        auto candidate=job->suggestedName();
        if (!candidate.empty() && candidate!=job->name) {
            g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_EXISTS,"%s",candidate.c_str());
            return;
        }
        auto err=job->run();
        if (err.empty())
            g_task_return_boolean(task, true);
        else
            g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "%s", err.c_str());
    });
    g_object_unref(task);
}

inline void show(bool image, const Strings &files, bool reduce = false) {
    const fs::path src(files.front());
    string title = reduce ? "Reducir peso" : image ? "Convertir imagen" : "Comprimir";
    window(title, 490, 320, true);
    gtk_container_set_border_width(GTK_CONTAINER(body), 24);
    gtk_box_set_spacing(GTK_BOX(body), 14);
    gtk_widget_set_no_show_all(status, true);
    gtk_widget_set_margin_start(status, 24);
    gtk_widget_set_margin_end(status, 24);
    gtk_widget_set_margin_bottom(status, 14);
    gtk_label_set_max_width_chars(GTK_LABEL(status), 46);
    auto heading = add(body, label(title, true));
    style(heading, "section");
    reserve_controls(heading);
    auto source = add(body, box(false, 12));
    add(source, gtk_image_new_from_icon_name(image ? "image-x-generic" : "package-x-generic", GTK_ICON_SIZE_DND));
    auto info = add(source, box(true, 2), true);
    auto desc = add(info, label(files.size() == 1 ? take(g_filename_display_basename(src.c_str()))
                                                  : to_string(files.size()) + " elementos seleccionados"));
    gtk_label_set_ellipsize(GTK_LABEL(desc), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_single_line_mode(GTK_LABEL(desc), true);
    style(add(info, label("Se crea una copia en la misma carpeta.")), "dim-label");

    Strings formats = reduce ? Strings{"WebP", "JPEG"} : image ? Strings{"PNG", "JPEG", "WebP", "TIFF", "BMP"} : Strings{"ZIP", "7z", "TAR.GZ"};
    std::error_code ec;
    if (!image && files.size() == 1 && fs::is_regular_file(src, ec))
        formats.push_back("GZ");
    if (!image)
        formats.push_back("RAR");
    auto fields = add(body, box(false, 12));
    auto left = add(fields, box(true, 5), true);
    add(left, label("Nombre"));
    auto name = add(left, entry("Nombre de la copia"));
    string original = files.size() > 1 ? "Archivo" : take(g_filename_display_basename(src.c_str()));
    string initial = image ? fs::path(original).stem().string() : original;
    gtk_entry_set_text(GTK_ENTRY(name), (initial + (reduce ? " reducida" : "")).c_str());
    auto right = add(fields, box(true, 5));
    add(right, label("Formato"));
    auto format = add(right, combo(formats, image && !reduce && norm(src.extension()) == ".png" ? 1 : 0));
    auto extension = [format] {
        auto ext = norm(selected(format));
        return ext == "jpeg" ? string("jpg") : ext;
    };
    auto hint = add(body, label(""));
    gtk_label_set_max_width_chars(GTK_LABEL(hint), 46);
    style(hint, "dim-label");
    auto protect = add(body, check("Proteger con contraseña"));
    auto passwords = add(body, box(true, 8));
    auto pass = add(passwords, entry("Contraseña"));
    auto repeat = add(passwords, entry("Repetí la contraseña"));
    for (auto w : {pass, repeat}) {
        gtk_entry_set_visibility(GTK_ENTRY(w), false);
        gtk_entry_set_max_length(GTK_ENTRY(w), 128);
        gtk_entry_set_input_purpose(GTK_ENTRY(w), GTK_INPUT_PURPOSE_PASSWORD);
    }
    auto reveal = add(passwords, check("Mostrar contraseña"));
    on(reveal, "toggled", [=] {
        for (auto w : {pass, repeat})
            gtk_entry_set_visibility(GTK_ENTRY(w), active(reveal));
    });
    W limit = nullptr;
    if (image) {
        auto row = add(body,box(false,10));
        add(row,label("Lado mayor"),true);
        limit = add(row,combo({"Original","2560 px","1920 px","1280 px","800 px"},0));
    }
    auto options = add(body, box(false, 10));
    add(options, label("Calidad"));
    auto quality = add(options, gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 10, 100, 1), true);
    gtk_scale_set_value_pos(GTK_SCALE(quality), GTK_POS_RIGHT);
    gtk_range_set_value(GTK_RANGE(quality), reduce ? 80 : 90);
    gtk_widget_show_all(passwords);
    gtk_widget_show_all(options);
    for (W w : {options, passwords, protect})
        gtk_widget_set_no_show_all(w, true);
    auto refresh = [=] {
        auto ext = extension();
        bool encrypt = ext == "zip" || ext == "7z" || ext == "rar";
        gtk_widget_set_visible(protect, encrypt);
        gtk_widget_set_visible(passwords, encrypt && active(protect));
        gtk_widget_set_visible(options, ext == "jpg" || ext == "webp");
        if (image)
            text(hint, ext == "jpg" || ext == "bmp" ? "Las zonas transparentes se verán blancas."
                                                    : "Se conserva la transparencia de la imagen.");
        else if (ext == "rar" && !g_file_test("/usr/bin/rar", G_FILE_TEST_IS_EXECUTABLE))
            text(hint, "RAR requiere una descarga. Podés probarlo gratis durante 40 días.");
        else if (encrypt)
            text(hint, ext == "zip" ? "ZIP con contraseña usa AES y deja los nombres visibles."
                                    : "La contraseña también protege los nombres de los archivos.");
        else
            text(hint, "Este formato se guarda sin contraseña. Para protegerlo, elegí ZIP o 7z.");
        message("");
        if (gtk_widget_get_realized(win) && !gtk_window_is_maximized(GTK_WINDOW(win))) {
            // El ancho asignado al widget incluye las sombras de la decoración GTK.
            int width;
            gtk_window_get_size(GTK_WINDOW(win), &width, nullptr);
            gtk_window_resize(GTK_WINDOW(win), width, 1);
        }
    };
    on(format, "changed", refresh);
    on(protect, "toggled", refresh);
    refresh();
    auto footer = add(body, box(false, 10), true);
    gtk_widget_set_halign(footer, GTK_ALIGN_END);
    gtk_widget_set_valign(footer, GTK_ALIGN_END);
    add(footer, button("Cancelar", [] { gtk_window_close(GTK_WINDOW(win)); }));
    auto save = add(footer, button(reduce ? "Guardar copia" : image ? "Convertir" : "Comprimir", [=] {
        if (busy)
            return;
        auto ext = extension();
        bool encrypted = active(protect) && gtk_widget_get_visible(protect);
        if (encrypted && (value(pass).empty() || value(pass) != value(repeat))) {
            message("Ingresá la misma contraseña en los dos campos.");
            return;
        }
        auto baseName = trim(value(name));
        string suffix = "." + ext;
        if (baseName.size() > suffix.size() && baseName.compare(baseName.size()-suffix.size(), suffix.size(), suffix) == 0)
            baseName.resize(baseName.size()-suffix.size());
        Job job{files, baseName, ext, encrypted ? value(pass) : "",
                int(gtk_range_get_value(GTK_RANGE(quality)))};
        if (limit) job.maxSide = atoi(selected(limit).c_str());
        job.reduce = reduce;
        auto error = job.validate();
        if (!error.empty()) {
            message(error);
            return;
        }
        if (ext != "rar" || g_file_test("/usr/bin/rar", G_FILE_TEST_IS_EXECUTABLE)) {
            submit(std::move(job));
            return;
        }
        if (!g_file_test("/run/live/medium", G_FILE_TEST_IS_DIR) || smoke || getenv("FUYI_DEMO")) {
            message("La descarga de RAR está disponible en la sesión Live de FuyiOS.");
            return;
        }
        if (!confirm("¿Descargar RAR del repositorio APT (non-free) y comprimir? Es software propietario. "
                     "Después de 40 días de prueba necesitás una licencia. La instalación se pierde "
                     "al apagar la sesión Live.", "Instalar y comprimir"))
            return;
        busy = true;
        gtk_widget_set_sensitive(body, false);
        message("Instalando RAR…");
        run({"pkexec", "/usr/local/libexec/fuyi-instalar", "rar"}, [job](int code, string) {
            if (code == 0)
                submit(job);
            else {
                busy = false;
                gtk_widget_set_sensitive(body, true);
                message(code == 126 ? "Instalación cancelada." :
                        "No se pudo instalar RAR. Revisá la conexión o elegí 7z.");
            }
        });
    }));
    style(save, "suggested-action");
    gtk_widget_set_can_default(save, true);
    gtk_widget_grab_default(save);
    for (auto w : {name, repeat})
        gtk_entry_set_activates_default(GTK_ENTRY(w), true);
    on(pass, "activate", [=] { gtk_widget_grab_focus(repeat); });
    gtk_widget_grab_focus(name);
    g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W w, GdkEventKey *e, gpointer) -> gboolean {
        if (e->keyval != GDK_KEY_Escape)
            return FALSE;
        gtk_window_close(GTK_WINDOW(w));
        return TRUE;
    }), nullptr);
}
} // namespace acciones
