#pragma once
#include "ajustes.hpp"
#include "flujo.hpp"
#include "ui.hpp"
#include "grabador.hpp"
#include "agenda_ui.hpp"

namespace creator {
struct Action {
    Step step;
    string title, category, icon, help;
};
inline const vector<Action> catalog{
    {{"resize", "", 1280}, "Cambiar tamaño", "Imágenes", "pictures", "Reduce el lado mayor y conserva las proporciones. Devuelve PNG."},
    {{"rotate", "right"}, "Girar o reflejar", "Imágenes", "camera", "Gira la imagen o la refleja en horizontal. Devuelve PNG."},
    {{"convert", "webp", 85}, "Convertir imagen", "Imágenes", "color", "Cambia el formato. JPEG y BMP usan blanco para las zonas transparentes."},
    {{"pdf", "", 1}, "Extraer página", "PDF", "atril", "Convierte una página de cada PDF en PNG de hasta 2500 px."},
    {{"suffix", " - copia"}, "Agregar sufijo", "Archivos", "notes", "Agrega texto al nombre de cada copia, antes de la extensión."},
    {{"archive", "zip"}, "Comprimir", "Archivos", "archive", "Reúne los resultados en un archivo ZIP, 7z o TAR.GZ."},
    {{"copy", ""}, "Copiar a carpeta", "Archivos", "files", "Guarda el resultado en otra carpeta. Usá esta acción al final."},
    {{"crop", "1:1"}, "Recortar al centro", "Imágenes", "camera", "Recorta sin deformar. Elegí la proporción de salida."},
    {{"effect", "gray"}, "Aplicar efecto", "Imágenes", "color", "Permite elegir grises, sepia, negativo o blanco y negro."},
    {{"border", "white", 24}, "Agregar marco", "Imágenes", "pictures", "Agrega un borde blanco, negro o transparente."},
    {{"watermark", "Muestra"}, "Marca de agua", "Imágenes", "notes", "Coloca un texto en la esquina inferior derecha."},
    {{"images-pdf", ""}, "Imágenes a PDF", "PDF", "atril", "Crea un PDF con una página por imagen en el orden del flujo."},
    {{"merge-pdf", ""}, "Unir documentos", "PDF", "documents", "Combina los PDF en un único documento. Podés ordenar antes de unir."},
    {{"pdf-text", ""}, "Extraer texto", "PDF", "notes", "Genera un TXT por PDF con texto seleccionable. No reconoce escaneos."},
    {{"audio", "mp3"}, "Convertir audio", "Multimedia", "musica", "Extrae el audio de un video o convierte una pista a MP3, WAV, FLAC u Ogg."},
    {{"contents", "image"}, "Leer carpeta", "Selección", "files", "Selecciona archivos visibles del primer nivel de las carpetas. Omite enlaces."},
    {{"filter", "image"}, "Filtrar por tipo", "Selección", "buscar", "Conserva solo los archivos del tipo que elijas."},
    {{"contains", "foto"}, "Filtrar por nombre", "Selección", "buscar", "Conserva nombres que contienen el texto, sin distinguir mayúsculas."},
    {{"sort", "az"}, "Ordenar archivos", "Selección", "documents", "Ordena por nombre, tamaño o fecha de modificación."},
    {{"limit", "", 10}, "Limitar cantidad", "Selección", "tasks", "Conserva los primeros elementos de la lista."},
    {{"prefix", "Copia - "}, "Agregar prefijo", "Archivos", "notes", "Agrega texto al principio del nombre de cada copia."},
    {{"rename", "{fecha} - {n}"}, "Renombrar lote", "Archivos", "calendar", "Usá {nombre}, {fecha} y {n} para generar nombres. Conserva la extensión."},
    {{"inventory", "size"}, "Crear listado", "Archivos", "tasks", "Genera un TXT con los nombres y, si querés, el tamaño en bytes."},
    {{"case", "upper"}, "Mayúsculas y minúsculas", "Texto", "notes", "Convierte el texto UTF-8 a mayúsculas o minúsculas."},
    {{"replace", "Buscar"}, "Reemplazar texto", "Texto", "buscar", "Reemplaza todas las coincidencias exactas. Dejá el segundo campo vacío para borrarlas."},
    {{"clean", ""}, "Limpiar líneas", "Texto", "notes", "Quita espacios al inicio y al final de cada línea y descarta las líneas en blanco."},
    {{"unique", ""}, "Quitar duplicados", "Texto", "tasks", "Conserva la primera aparición de cada línea."},
    {{"lines", "az"}, "Ordenar líneas", "Texto", "documents", "Ordena las líneas alfabéticamente o invierte su orden."},
    {{"join", ""}, "Unir textos", "Texto", "portapapeles", "Combina los archivos en un solo TXT con un salto de línea entre ellos."},
    {{"count", ""}, "Contar palabras", "Texto", "tasks", "Genera un informe de palabras, caracteres y líneas por archivo."},
    {{"read","{archivo}"}, "Leer texto", "Datos", "documents", "Lee hasta 64 KiB de texto UTF-8 y deja el contenido en {salida}."},
    {{"binary","{archivo}"}, "Leer datos binarios", "Datos", "archive", "Convierte hasta 48 KiB a Base64 en {salida}."},
    {{"ini","{archivo}",0,"General/Nombre"}, "Leer valor INI", "Datos", "settings", "Ingresá la ruta y la sección/clave. El resultado queda en {salida}."},
    {{"write","{salida}"}, "Guardar texto", "Datos", "notes", "Crea un TXT nuevo en la carpeta elegida. La ruta queda en {ruta}."},
    {{"decode","{salida}"}, "Guardar datos binarios", "Datos", "archive", "Decodifica Base64 en un archivo nuevo. La ruta queda en {ruta}."},
    {{"env","HOME"}, "Leer entorno", "Datos", "settings", "Obtiene un dato de la sesión en {salida}."},
    {{"javascript","datos.nombre.toUpperCase()"}, "Ejecutar JavaScript", "Datos", "xfce4-terminal", "Transformá valores como datos.nombre. La última expresión queda en {salida}. Sin navegador ni Node."},
    {{"download","https://raw.githubusercontent.com/Arcynox/FuyiOS/main/README.md"}, "Descargar archivo", "Internet", "downloads", "Descarga por HTTPS hasta 64 MiB en la carpeta elegida. La ruta queda en {ruta}."},
    {{"waitfile","{archivo}"}, "Esperar archivo", "Control", "files", "Espera hasta 30 segundos a que exista un archivo regular."},
    {{"pointer","left",200,"400,300"}, "Ratón y rueda", "Entrada", "mouse", "Clic simple, doble o derecho, arrastre, movimiento y rueda en coordenadas de pantalla."},
    {{"key","<Control>c",100}, "Pulsar atajo", "Entrada", "teclado", "Elegí una tecla o combinación. F8 detiene la reproducción."},
    {{"type","Hola",200}, "Escribir texto", "Entrada", "teclado", "Escribe en la ventana activa. No incluyas contraseñas ni datos privados."},
    {{"waitkey","Return"}, "Esperar tecla", "Entrada", "teclado", "Espera una tecla hasta 30 segundos."},
    {{"locate",""}, "Buscar en pantalla", "Entrada", "buscar", "Busca un recorte exacto de hasta 512 px por lado durante 30 segundos. Usá {punto} en Ratón y rueda para hacer clic en su centro."},
    {{"pixel","400,300",0,"#ffffff"}, "Esperar color", "Entrada", "color", "Espera hasta 30 segundos a que el píxel indicado tenga ese color."},
    {{"window","wait",0,"Archivos"}, "Controlar ventana", "Ventanas", "ventanas", "Buscá por título o mové y redimensioná la ventana activa."},
    {{"launch","mousepad.desktop"}, "Abrir aplicación", "Sistema", "apps", "Abre una aplicación instalada a partir de su lanzador."},
    {{"open",""}, "Abrir selección", "Sistema", "files", "Abre cada archivo de entrada en su aplicación predeterminada."},
    {{"url","https://github.com/Arcynox/FuyiOS"}, "Abrir enlace", "Internet", "network-wired", "Abre una dirección HTTP o HTTPS con el navegador."},
    {{"mail","",0,""}, "Preparar correo", "Internet", "messages", "Abre un borrador con destinatario y asunto. Vos decidís si lo enviás."},
    {{"command","date"}, "Ejecutar programa", "Sistema", "xfce4-terminal", "Ejecuta un programa local con argumentos. La salida queda en {salida}. Sin intérprete automático."},
    {{"lock",""}, "Bloquear sesión", "Sistema", "settings", "Bloquea la pantalla sin cerrar las aplicaciones."},
    {{"notify","Tarea terminada"}, "Notificación", "Interacción", "preferences-system-notifications", "Publica una notificación en el escritorio."},
    {{"message","¿Continuar?"}, "Mostrar mensaje", "Interacción", "messages", "Permite continuar o cancelar el flujo."},
    {{"prompt","respuesta",0,"Escribí un dato"}, "Pedir un dato", "Interacción", "notes", "Guarda la respuesta en una variable de esta ejecución."},
    {{"speak","Tarea terminada"}, "Leer en voz alta", "Interacción", "accesibilidad", "Lee el texto con el servicio de voz de la sesión."},
    {{"sound",""}, "Reproducir sonido", "Interacción", "audio-volume-high", "Elegí un archivo WAV del equipo."},
    {{"bell",""}, "Aviso sonoro", "Interacción", "audio-volume-high", "Emite el sonido de aviso del escritorio."},
    {{"clip","{fecha}"}, "Copiar texto", "Variables", "portapapeles", "Escribe texto en el portapapeles."},
    {{"paste","texto"}, "Leer portapapeles", "Variables", "portapapeles", "Guarda el texto en una variable de esta ejecución."},
    {{"set","saludo",0,"Hola"}, "Definir variable", "Variables", "notes", "Usá el nombre entre llaves para insertar su valor en otros pasos."},
    {{"log","{fecha}"}, "Escribir en registro", "Variables", "documents", "Muestra texto en el registro de la ventana, sin persistir el contenido."},
    {{"wait","",1000}, "Pausa", "Control", "clock", "Espera la cantidad indicada de milisegundos."},
    {{"alarm","09:00"}, "Esperar hora", "Control", "calendar", "Espera hasta la próxima hora local indicada en formato HH:MM."},
    {{"repeat","",2}, "Repetir acción", "Control", "actualizaciones", "Repite el paso de escritorio siguiente hasta 100 veces. Usá {vuelta}."},
    {{"condition","{cantidad}",0,"1"}, "Si son iguales", "Control", "tasks", "Ejecuta la siguiente acción de escritorio solo si los dos textos coinciden."},
    {{"halt",""}, "Detener flujo", "Control", "energia", "Finaliza sin publicar las copias temporales."}

};
inline const vector<Rule> templates{
    {"", "Preparar para la web", "image", {{"resize", "", 1280}, {"convert", "webp", 85}}},
    {"", "Fotos de perfil", "image", {{"crop","1:1"}, {"resize","",512}, {"convert","jpg",90}}},
    {"", "Historias verticales", "image", {{"crop","9:16"}, {"resize","",1920}, {"convert","jpg",90}}},
    {"", "Muestras con firma", "image", {{"resize","",1600}, {"watermark","Muestra"}, {"convert","jpg",85}}},
    {"", "Álbum en PDF", "image", {{"sort","az"}, {"resize","",1920}, {"images-pdf",""}}},
    {"", "Unir PDF por nombre", "application/pdf", {{"sort","az"}, {"merge-pdf",""}}},
    {"", "Texto de documentos", "application/pdf", {{"pdf-text",""}, {"join",""}, {"clean",""}}},
    {"", "Extraer audio en MP3", "video", {{"audio","mp3"}}},
    {"", "Pistas numeradas", "audio", {{"sort","az"}, {"audio","flac"}, {"rename","{n} - {nombre}"}}},
    {"", "Últimas diez fotos", "folder", {{"contents","image"}, {"sort","date"}, {"limit","",10},
                                              {"resize","",1280}, {"convert","webp",85}, {"archive","zip"}}},
    {"", "Inventario de carpeta", "folder", {{"contents","file"}, {"sort","size"}, {"inventory","size"}}},
    {"", "Lista sin repetidos", "text", {{"join",""}, {"clean",""}, {"unique",""}, {"lines","az"}}},
    {"", "Aviso de descanso", "desktop", {{"notify","Hora de descansar"}, {"bell",""}}},
    {"", "Abrir el editor", "desktop", {{"launch","mousepad.desktop"}, {"wait","",800}, {"type","Notas del {fecha}"}}},
    {"", "Nombre en mayúsculas", "file", {{"javascript","datos.nombre.toUpperCase()"},{"clip","{salida}"}}},
    {"", "Texto al portapapeles", "text", {{"read","{archivo}"},{"clip","{salida}"}}},
    {"", "Contar selección", "any", {{"notify","Seleccionaste {cantidad} elementos"}}},
    {"", "Comprimir con fecha", "any", {{"archive","zip"}, {"rename","{fecha} - {nombre}"}}}
};
inline const List scopeLabels{"Imágenes", "Solo PNG", "Solo JPEG", "Solo WebP", "Documentos PDF",
                              "Archivos", "Carpetas", "Archivos y carpetas", "Texto", "Audio", "Video", "Audio y video", "Escritorio · sin archivos"};
inline const Action &action(const Step &s) {
    return *find_if(catalog.begin(), catalog.end(), [&](const Action &a) { return a.step.kind == s.kind; });
}
inline int pos(const List &list, const string &s) {
    return int(find(list.begin(), list.end(), s) - list.begin());
}
inline W art(string icon, int size = 20) {
    auto pix = gdk_pixbuf_new_from_file_at_scale((base + "compactos/" + icon + ".svg").c_str(),
                                                size, size, true, nullptr);
    if (!pix) return gtk_image_new_from_icon_name("applications-system",GTK_ICON_SIZE_BUTTON);
    auto image = gtk_image_new_from_pixbuf(pix);
    g_clear_object(&pix);
    return image;
}
inline W tool(W row, string title, const char *icon, Fn cb, bool caption = false) {
    auto w = add(row, caption ? button(title, cb) : gtk_button_new());
    if (!caption) on(w, "clicked", cb);
    gtk_button_set_image(GTK_BUTTON(w), gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON));
    gtk_button_set_always_show_image(GTK_BUTTON(w), true);
    gtk_widget_set_tooltip_text(w, title.c_str());
    atk_object_set_name(gtk_widget_get_accessible(w), title.c_str());
    style(w, caption ? "flow-tool" : "flow-icon");
    return w;
}
inline void singleLine(W w) {
    gtk_label_set_single_line_mode(GTK_LABEL(w), true);
    gtk_label_set_ellipsize(GTK_LABEL(w), PANGO_ELLIPSIZE_END);
}

// Un trabajo por paso. El hilo de GTK queda disponible para detener y consultar el registro.
struct Runner {
    unique_ptr<Pipeline> pipe;
    Overlay overlay;
    string source="Editor", report;
    gint64 began=0, startedAt=0;
    bool hidden=false, scheduled=false;
    Fn logChanged;
    W log, view, stop, runButton = nullptr, stepButton = nullptr, editor = nullptr;
    bool running = false, single = false;
    string folder, progressTitle;
    guint timer = 0;
    W reveal = nullptr;
    gint64 started = 0;
    void controls(W row) {
        stop = tool(row, "Detener", "media-playback-stop-symbolic", [this] {
            if (!pipe) return;
            pipe->stopped = true;
            if (!running) finish("Ejecución detenida.");
            else text(status, "Deteniendo al terminar la operación actual…");
        });
        gtk_widget_set_sensitive(stop, false);
    }
    void record(W parent) {
        log = box(true, 3, 6);
        view = add(parent, scroll(log), !editor);
        style(view, "flow-log");
        gtk_widget_set_size_request(view, -1, 78);
        g_signal_connect(log, "size-allocate", G_CALLBACK(+[](W, GtkAllocation *, W view) {
            auto adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(view));
            gtk_adjustment_set_value(adj, gtk_adjustment_get_upper(adj) - gtk_adjustment_get_page_size(adj));
        }), view);
    }
    void line(string title, string extra, const char *icon) {
        auto row = add(log, box(false, 7));
        add(row, gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_MENU));
        auto msg = add(row, label(title), true);
        singleLine(msg);
        gtk_widget_set_tooltip_text(msg, title.c_str());
        style(add(row, label(extra)), "dim-label");
        gtk_widget_show_all(row);
    }
    void update() {
        busy = bool(pipe);
        gtk_widget_set_sensitive(stop, busy);
        if (editor) {
            gtk_widget_set_sensitive(editor, !busy);
            gtk_widget_set_sensitive(runButton, !running);
            gtk_widget_set_sensitive(stepButton, !running);
        }
    }
    void finish(string err) {
        string message = err;
        if (hidden) {
            overlay.close();
            if (editor || !err.empty()) {
                gtk_widget_show(win);
                gtk_window_present(GTK_WINDOW(win));
            }
            hidden=false;
        }
        if (pipe) {
            auto state = err.empty() ? "Listo" : pipe->stopped ? "Detenido" : "Error";
            History().append(startedAt,pipe->rule.name,source,state,(g_get_monotonic_time()-began)/1000,report);
            if (logChanged) logChanged();
            if (err.empty() && pipe->outputs.empty()) message="Flujo completado.";
        }
        if (pipe && !pipe->outputs.empty()) {
            auto &out = pipe->outputs;
            message += (err.empty() ? "" : " ") + (out.size() == 1 ? "Copia guardada en " + display(out.front()) :
                to_string(out.size()) + " copias en " + display(pipe->destination));
        }
        if (reveal && pipe && !pipe->outputs.empty()) {
            folder = pipe->destination;
            gtk_widget_show(reveal);
        }
        text(status, message);
        pipe.reset();
        running = false;
        update();
        if (!editor && (err.empty() || scheduled))
            g_timeout_add(2000, [](gpointer) -> gboolean { gtk_window_close(GTK_WINDOW(win)); return false; }, nullptr);
    }
    void advance(bool one) {
        if (running || !pipe) return;
        single = one;
        running = true;
        update();
        auto i = pipe->index;
        progressTitle = "Paso " + to_string(i + 1) + " de " + to_string(pipe->rule.steps.size()) +
                        " · " + action(pipe->rule.steps[i]).title;
        text(status, progressTitle + "…");
        pipe->progress = 0;
        timer = g_timeout_add(200, [](gpointer data) -> gboolean {
            auto self = static_cast<Runner *>(data);
            auto done = self->pipe->progress.load();
            if (done && !self->pipe->stopped)
                text(status, self->progressTitle + " · " + to_string(done) + " de " + to_string(self->pipe->total.load()));
            return G_SOURCE_CONTINUE;
        }, this);
        started = g_get_monotonic_time();
        auto task = g_task_new(nullptr, nullptr, [](GObject *, GAsyncResult *result, gpointer data) {
            static_cast<Runner *>(data)->complete(G_TASK(result));
        }, this);
        g_task_set_task_data(task, pipe.get(), nullptr);
        g_task_run_in_thread(task, [](GTask *t, gpointer, gpointer data, GCancellable *) {
            auto error = static_cast<Pipeline *>(data)->next();
            if (error.empty()) g_task_return_boolean(t, true);
            else g_task_return_new_error(t, G_IO_ERROR, G_IO_ERROR_FAILED, "%s", error.c_str());
        });
        g_object_unref(task);
    }
    void complete(GTask *task) {
        g_source_remove(timer);
        running = false;
        g_autoptr(GError) err = nullptr;
        string duration = take(g_strdup_printf("%.2f s", (g_get_monotonic_time() - started) / 1e6));
        if (!g_task_propagate_boolean(task, &err)) {
            string reason=pipe->stopped?"Ejecución detenida.":err->message;
            report+=progressTitle+" · "+duration+" · "+(pipe->stopped?"Detenido":"Error");
            line(reason, duration, "dialog-error-symbolic");
            finish(reason);
            return;
        }
        auto count = pipe->files.size();
        auto &step=pipe->rule.steps[pipe->index-1];
        string result=step.desktop() ? (pipe->skipped ? "Omitido" : pipe->desktop.detail) :
            count == 1 ? display(fs::path(pipe->files.front()).filename()) : to_string(count)+" elementos";
        report+=progressTitle+" · "+duration+(pipe->skipped?" · Omitido":"")+"\n";
        line(action(step).title+(result.empty()?"":" · "+result),duration,"emblem-ok-symbolic");
        if (pipe->index == pipe->rule.steps.size()) finish("");
        else if (pipe->stopped) finish("Ejecución detenida.");
        else if (!single) advance(false);
        else {
            if (hidden) {
                overlay.close();
                hidden=false;
                gtk_widget_show(win);
                gtk_window_present(GTK_WINDOW(win));
            }
            update();
            text(status, "En pausa · Usá Paso para avanzar o Ejecutar para terminar.");
        }
    }
    void play(bool one) {
        if (running || !pipe || hidden) return;
        if (!pipe->rule.usesInput()) { advance(one); return; }
        hidden=true;
        update();
        gtk_widget_set_sensitive(stop,false);
        if (!overlay.start(false,false,[this,one]{ advance(one); },[this] {
                pipe->stopped=true;
                if (!running) finish("Ejecución detenida.");
            })) {
            finish("La reproducción necesita X11 con XInput y XTest.");
        }
    }
    void begin(Rule r, List paths, bool one) {
        report.clear();
        began=g_get_monotonic_time();
        startedAt=time(nullptr);
        clear(log);
        if (reveal) gtk_widget_hide(reveal);
        if (r.desktopOnly()) line("Escritorio",source,"computer-symbolic");
        else line("Selección de Archivos", to_string(paths.size()), "folder-symbolic");
        pipe = make_unique<Pipeline>(std::move(r), std::move(paths));
        pipe->desktop.ui=requestUI;
        play(one);
    }
    void contextual(string id, List paths, bool automatic=false) {
        scheduled=automatic;
        source=scheduled?"Agenda":"Archivos";
        Library lib;
        auto ok = lib.load();
        auto it = find_if(lib.rules.begin(), lib.rules.end(), [&](auto &r) { return r.id == id && (automatic || r.enabled); });
        window("Acción de Creator", 490, 255);
        page_header(body, it != lib.rules.end() ? it->name : "Creator");
        record(body);
        auto row = add(body, box(false));
        gtk_widget_set_halign(row, GTK_ALIGN_END);
        controls(row);
        add(row, button("Cerrar", [] { gtk_window_close(GTK_WINDOW(win)); }));
        if (it != lib.rules.end()) {
            if (scheduled) gtk_window_set_focus_on_map(GTK_WINDOW(win),false);
            begin(*it, std::move(paths), false);
        }
        else finish(ok ? "La acción ya no está disponible." : "No se pudieron leer las acciones.");
    }
};

struct Editor {
    Library lib;
    Rule rule;
    Runner runner;
    Planner planner;
    Overlay recorder;
    W recordButton, scheduleButton;
    W tabs, page, name, scope, enabled, flows, remove, saveButton, pane, library, search,
      category, categories, actions, detail, canvas, stack, hint;
    bool loading = false, dirty = false, readable = true;
    int menuIndex = 0;
    vector<W> categoryButtons;
    const List groups{"Todas", "Entrada", "Ventanas", "Control", "Variables", "Datos", "Interacción", "Sistema", "Internet",
                      "Imágenes", "Selección", "Archivos", "PDF", "Multimedia", "Texto"};

    using State = pair<Rule, bool>;
    vector<State> past, future;
    State snapshot;
    W undoButton, redoButton, templateButton;

    void history(bool forward) {
        auto &from = forward ? future : past;
        auto &to = forward ? past : future;
        if (busy || from.empty()) return;
        to.push_back(snapshot);
        snapshot = std::move(from.back());
        from.pop_back();
        loading = true;
        rule = snapshot.first;
        dirty = snapshot.second;
        gtk_entry_set_text(GTK_ENTRY(name), rule.name.c_str());
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(enabled), rule.enabled);
        loading = false;
        draw();
        text(status, "");
    }

    void asNew(Rule draft) {
        draft.id.clear();
        auto original = draft.name;
        for (int n = 2; any_of(lib.rules.begin(), lib.rules.end(),
                [&](const Rule &other) { return norm(other.name) == norm(draft.name); }); ++n) {
            auto shortName = take(g_utf8_substring(original.c_str(), 0,
                min<glong>(50, g_utf8_strlen(original.c_str(), -1))));
            draft.name = shortName + " (" + to_string(n) + ")";
        }
        loadRule(draft);
        dirty = true;
        snapshot.second = true;
        refresh();
        gtk_widget_grab_focus(name);
        gtk_editable_select_region(GTK_EDITABLE(name), 0, -1);
    }

    void transfer(bool exporting) {
        if (busy) return;
        if (exporting && (!rule.problem().empty() || rule.name.empty())) {
            text(status, "Completá el nombre y los pasos antes de exportar.");
            return;
        }
        auto d = gtk_file_chooser_dialog_new(exporting ? "Exportar flujo" : "Importar flujo", GTK_WINDOW(win),
            exporting ? GTK_FILE_CHOOSER_ACTION_SAVE : GTK_FILE_CHOOSER_ACTION_OPEN,
            "Cancelar", GTK_RESPONSE_CANCEL, exporting ? "Exportar" : "Importar", GTK_RESPONSE_ACCEPT, nullptr);
        auto chooser = GTK_FILE_CHOOSER(d);
        gtk_file_chooser_set_local_only(chooser, true);
        if (exporting) {
            gtk_file_chooser_set_do_overwrite_confirmation(chooser, true);
            auto filename = rule.name;
            replace(filename.begin(), filename.end(), '/', '-');
            gtk_file_chooser_set_current_name(chooser, (filename + ".flujo").c_str());
        } else {
            auto filter = gtk_file_filter_new();
            gtk_file_filter_add_pattern(filter, "*.flujo");
            gtk_file_chooser_add_filter(chooser, filter);
        }
        string path;
        if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT)
            path = take(gtk_file_chooser_get_filename(chooser));
        gtk_widget_destroy(d);
        if (path.empty()) return;
        if (exporting) {
            if (!g_str_has_suffix(path.c_str(), ".flujo")) {
                path += ".flujo";
                if (g_file_test(path.c_str(), G_FILE_TEST_EXISTS) &&
                    !confirm("Ya existe ese flujo. ¿Reemplazarlo?", "Reemplazar",true)) return;
            }
            text(status, portable(rule, path) ? "Flujo exportado sin la carpeta de destino." :
                 "No se pudo exportar el flujo.");
        } else {
            Rule imported;
            if (!openPortable(path, imported)) {
                text(status, "El archivo no contiene un flujo compatible.");
                return;
            }
            if (imported.needsReview() && !confirm("Este flujo puede controlar el escritorio o ejecutar programas. Revisá todos los pasos antes de ejecutarlo o programarlo.","Importar para revisar")) return;
            if (!discard()) return;
            asNew(imported);
            text(status, "Revisá los pasos y elegí si querés mostrar el flujo en Archivos.");
        }
    }

    void tools(W row) {
        auto popover = [&](const char *icon, const char *title) {
            auto b = add(row, gtk_menu_button_new());
            gtk_button_set_image(GTK_BUTTON(b), gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON));
            gtk_widget_set_tooltip_text(b, title);
            atk_object_set_name(gtk_widget_get_accessible(b), title);
            style(b, "flow-icon");
            auto pop = gtk_popover_new(b);
            gtk_menu_button_set_popover(GTK_MENU_BUTTON(b), pop);
            return pop;
        };
        auto samples = popover("view-grid-symbolic", "Plantillas");
        templateButton = gtk_popover_get_relative_to(GTK_POPOVER(samples));
        gtk_button_set_always_show_image(GTK_BUTTON(templateButton), true);
        auto root = box(true, 8, 10);
        gtk_container_add(GTK_CONTAINER(samples), root);
        style(add(root, label("Plantillas editables", true)), "settings-title");
        auto items = box(true, 3);
        auto view = add(root, scroll(items), true);
        gtk_widget_set_size_request(view, 300, 320);
        for (auto &sample : templates) {
            auto b = add(items, gtk_button_new());
            auto line = box(false, 10, 3);
            gtk_container_add(GTK_CONTAINER(b), line);
            add(line, art(action(sample.steps.front()).icon, 26));
            auto col = add(line, box(true, 1), true);
            style(add(col, label(sample.name)), "settings-title");
            auto subtitle = scopeLabels[pos(scopes, sample.scope)] + " · " +
                to_string(sample.steps.size()) + (sample.steps.size() == 1 ? " paso" : " pasos");
            style(add(col, label(subtitle)), "flow-detail");
            style(b, "flow-action");
            on(b, "clicked", [this, samples, sample] {
                gtk_popover_popdown(GTK_POPOVER(samples));
                if (!busy && discard()) asNew(sample);
            });
        }
        gtk_widget_show_all(root);
        undoButton = tool(row, "Deshacer · Ctrl + Z", "edit-undo-symbolic", [this] { history(false); });
        redoButton = tool(row, "Rehacer · Ctrl + Mayús + Z", "edit-redo-symbolic", [this] { history(true); });
        auto more = popover("view-more-symbolic", "Opciones del flujo");
        auto list = box(true, 3, 8);
        gtk_container_add(GTK_CONTAINER(more), list);
        auto item = [&](string title, const char *icon, Fn callback) {
            return tool(list, title, icon, [=] {
                gtk_popover_popdown(GTK_POPOVER(more));
                if (!busy) callback();
            }, true);
        };
        item("Duplicar flujo", "edit-copy-symbolic", [this] {
            if (!discard()) return;
            auto draft = rule;
            draft.name = take(g_utf8_substring(rule.name.c_str(), 0, min<glong>(50, g_utf8_strlen(rule.name.c_str(), -1)))) + " · copia";
            asNew(draft);
        });
        item("Importar…", "document-open-symbolic", [this] { transfer(false); });
        item("Exportar…", "document-save-as-symbolic", [this] { transfer(true); });
        remove = item("Eliminar flujo", "user-trash-symbolic", [this] { erase(); });
        gtk_widget_show_all(list);
    }

    void dropped(List paths) {
        if (busy || paths.empty()) return;
        if (rule.desktopOnly()) { text(status,"Este flujo no recibe archivos."); return; }
        auto problem = rule.problem();
        if (!problem.empty()) { text(status, problem); return; }
        if (!confirm("¿Ejecutar el flujo con " + to_string(paths.size()) +
                     (paths.size() == 1 ? " elemento?" : " elementos?"), "Ejecutar")) return;
        trial(std::move(paths), false);
    }

    bool discard() {
        return !dirty || confirm("¿Descartar los cambios del flujo actual?", "Descartar",true);
    }
    void refresh() {
        if (loading) return;
        auto error = rule.problem();
        if (rule.desktopOnly()) {
            rule.enabled=false;
            loading=true;
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(enabled),false);
            loading=false;
        }
        gtk_widget_set_sensitive(enabled,!rule.desktopOnly());
        if (!readable) error = "No se pudo leer acciones.ini. Revisá el archivo antes de guardar.";
        text(hint, error.empty() ? (!rule.producesFiles() ? "Acciones de escritorio · F8 detiene la reproducción." :
            rule.steps.back().kind == "copy" ? "Salida en la carpeta elegida." :
            "Se guardan copias junto a los originales.") : error);
        gtk_widget_set_sensitive(saveButton, readable && error.empty() && !rule.name.empty());
        gtk_button_set_label(GTK_BUTTON(saveButton), dirty ? "Guardar •" : "Guardar");
        gtk_widget_set_sensitive(remove, !rule.id.empty());
        gtk_widget_set_sensitive(undoButton, !past.empty());
        gtk_widget_set_sensitive(redoButton, !future.empty());
    }
    void change() {
        if (loading) return;
        if (past.size() >= 80) past.erase(past.begin());
        past.push_back(snapshot);
        future.clear();
        dirty = true;
        snapshot = {rule, true};
        text(status, "");
        refresh();
    }
    void loadRule(Rule r) {
        loading = true;
        rule = std::move(r);
        gtk_entry_set_text(GTK_ENTRY(name), rule.name.c_str());
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(enabled), rule.enabled);
        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(flows));
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(flows), "Nuevo flujo");
        menuIndex = 0;
        int i = 0;
        for (auto &item : lib.rules) {
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(flows), item.name.c_str());
            ++i;
            if (item.id == rule.id) menuIndex = i;
        }
        gtk_combo_box_set_active(GTK_COMBO_BOX(flows), menuIndex);
        loading = dirty = false;
        past.clear();
        future.clear();
        snapshot = {rule, false};
        text(status, "");
        clear(runner.log);
        gtk_widget_hide(runner.reveal);
        runner.line("Registro de ejecución", "Duración", "view-list-symbolic");
        draw();
    }
    void create(string type) {
        if (busy || !discard()) return;
        gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs), 0);
        Rule r;
        if (includes(scopes, type)) r.scope = type;
        if (r.scope == "image") r.steps = {{"convert", "webp", 85}};
        else if (r.scope == "application/pdf") r.steps = {{"pdf", "", 1}};
        else if (r.scope == "text") r.steps = {{"clean", ""}};
        else if (r.scope == "media") r.steps = {{"audio", "mp3"}};
        else r.steps = {{"archive", "zip"}};
        loadRule(r);
        gtk_widget_grab_focus(name);
    }
    void record() {
        if (busy) return;
        if (planner.launching) { text(status,"Esperá a que termine la tarea de Agenda."); return; }
        auto d=dialog("Grabar el escritorio","Empezar","Tenés 3 segundos para prepararte. Terminá con F8.");
        auto b=modal_body(d);
        add(b,label("Se guardan clics, arrastres y desplazamientos de la rueda con sus tiempos y coordenadas. Evitá usar información privada."));
        auto keys=add(b,check("Incluir teclas de navegación y atajos compatibles"));
        auto append=rule.steps.empty()?nullptr:add(b,check("Agregar al final del flujo actual"));
        style(add(b,label("La escritura queda fuera de la grabación. Podés agregar el paso «Escribir texto» después.")),"modal-hint");
        bool ok=accept(d), shortcuts=active(keys), extend=append && active(append);
        gtk_widget_destroy(d);
        if (!ok || (!extend && !discard())) return;
        if (extend && rule.steps.size()>=maxSteps) { text(status,"El flujo ya tiene 128 pasos."); return; }
        busy=recorder.start(true,shortcuts,[]{},[this,extend] {
            busy=false;
            gtk_widget_show(win);
            gtk_window_present(GTK_WINDOW(win));
            auto &events=recorder.events;
            if (events.empty()) { text(status,"Grabación sin acciones. Conservaste el flujo anterior."); return; }
            if (extend) {
                rule.steps.insert(rule.steps.end(),events.begin(),events.end());
                change();
                draw();
            } else {
                g_autoptr(GDateTime) now=g_date_time_new_now_local();
                asNew({"","Grabación "+take(g_date_time_format(now,"%H.%M.%S")),"desktop",events,false});
            }
            text(status,to_string(events.size())+" pasos grabados · Revisá los tiempos y las posiciones antes de ejecutar.");
        });
        recorder.limit=maxSteps-(extend?rule.steps.size():0);
        if (!busy) text(status,"La grabación necesita una sesión X11 con XInput y XTest.");
    }
    void program(bool choose=false) {
        if (busy || !planner.tasks) return;
        if (!planner.healthy) { text(status,"No se pudo leer la agenda."); return; }
        if (choose && !lib.rules.empty()) {
            auto d=dialog("Programar flujo","Continuar","Elegí una versión guardada.");
            List names;
            for (auto &r:lib.rules) names.push_back(r.name);
            auto select=add(modal_body(d),combo(names,max(0,menuIndex-1)));
            bool ok=accept(d);
            int n=gtk_combo_box_get_active(GTK_COMBO_BOX(select));
            gtk_widget_destroy(d);
            if (ok && n>=0) planner.configure(lib.rules[n]);
            return;
        }
        if (choose) gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),0);
        auto error=rule.problem();
        if (!error.empty()) { text(status,error); return; }
        if (dirty || rule.id.empty()) {
            if (!confirm("Guardá el flujo antes de programarlo.","Guardar y seguir")) return;
            store();
            if (dirty || rule.id.empty()) return;
        }
        planner.configure(rule);
    }
    void newFlow() {
        if (busy) return;
        auto d=dialog("Nuevo flujo","Crear","Elegí cómo querés empezar.");
        auto grid=add(modal_body(d),gtk_grid_new());
        gtk_grid_set_column_homogeneous(GTK_GRID(grid),true);
        gtk_grid_set_column_spacing(GTK_GRID(grid),8);
        gtk_grid_set_row_spacing(GTK_GRID(grid),8);
        List icons{"mouse","files","pictures","apps","calendar","archive"};
        List names{"Grabar","Clic derecho","Imágenes","Escritorio","Programar","Plantillas"};
        int index=-1;
        W first=gtk_radio_button_new_with_label(nullptr,"Empezar en blanco");
        gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(first),false);
        style(first,"flow-choice");
        on(first,"toggled",[&]{if (active(first)) index=-1;});
        gtk_grid_attach(GTK_GRID(grid),first,0,0,3,1);
        for(int i=0;i<6;i++) {
            auto w=gtk_radio_button_new_from_widget(first?GTK_RADIO_BUTTON(first):nullptr);
            style(w,"flow-choice");
            gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(w),false);
            auto b=box(true,6,6);
            gtk_container_add(GTK_CONTAINER(w),b);
            add(b,art(icons[i],48));
            gtk_widget_set_halign(add(b,label(names[i])),GTK_ALIGN_CENTER);
            on(w,"toggled",[&,i,w]{if (active(w)) index=i;});
            gtk_grid_attach(GTK_GRID(grid),w,i%3,1+i/3,1,1);
        }
        bool ok=accept(d);
        gtk_widget_destroy(d);
        if (!ok) return;
        if (index==0) { record(); return; }
        if (index==4) { program(true); return; }
        if (index==5) { gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(templateButton),true); return; }
        if (!discard()) return;
        Rule r;
        if (index<0) { loadRule({}); gtk_widget_grab_focus(name); return; }
        r.scope=index==1?"any":index==2?"image":"desktop";
        r.enabled=index!=3;
        loadRule(r);
        gtk_widget_grab_focus(name);
    }
    void store() {
        if (!readable || busy || !rule.problem().empty()) return;
        if (rule.name.empty()) {
            gtk_widget_grab_focus(name);
            text(status, "Escribí un nombre para el flujo.");
            return;
        }
        if (rule.desktopOnly()) rule.enabled=false;
        if (dirty && rule.enabled && rule.needsReview() && !confirm("Este flujo podrá ejecutar programas o interactuar con tu sesión desde Archivos. ¿Publicarlo en el menú de clic derecho?","Publicar")) return;
        Library next = lib;
        for (auto &r : next.rules)
            if (r.id != rule.id && norm(r.name) == norm(rule.name)) {
                text(status, "Ya tenés un flujo con ese nombre.");
                return;
            }
        if (rule.id.empty()) {
            auto r = rule;
            r.id = take(g_uuid_string_random());
            next.rules.push_back(r);
        } else next.rules[menuIndex - 1] = rule;
        bool paused=false;
        if (dirty && !rule.id.empty() && planner.tasks) {
            paused=any_of(planner.calendar.tasks.begin(),planner.calendar.tasks.end(),[&](auto &t){return t.enabled && t.flow==rule.id;});
            if (paused && !planner.detach(rule.id,false)) return;
        }
        if (!next.save()) {
            text(status, "No se pudo guardar. Revisá el nombre y los permisos.");
            return;
        }
        lib = std::move(next);
        loadRule(menuIndex ? lib.rules[menuIndex - 1] : lib.rules.back());
        planner.refresh();
        text(status, paused ? "Guardado · Revisá y reanudá los horarios en Agenda." :
                     rule.desktopOnly() ? "Flujo de escritorio guardado." : rule.enabled ? "Guardado · Hacé clic derecho en Archivos para usar el flujo." :
                                    "Guardado · El flujo está oculto en Archivos.");
    }
    void erase() {
        if (!menuIndex || busy) return;
        auto d = dialog("Eliminar flujo", "Eliminar");
        auto question = add(modal_body(d),label("¿Querés eliminar «" + lib.rules[menuIndex-1].name + "»?",true));
        gtk_label_set_max_width_chars(GTK_LABEL(question),40);
        auto note = add(modal_body(d),label(dirty ?
            "También se perderán los cambios sin guardar. Esta acción no se puede deshacer." :
            "Esta acción no se puede deshacer."));
        gtk_label_set_max_width_chars(GTK_LABEL(note),42);
        style(note,"modal-hint");
        destructive_dialog(d);
        gtk_window_set_resizable(GTK_WINDOW(d),false);
        bool confirmed = accept(d);
        gtk_widget_destroy(d);
        if (!confirmed) { gtk_widget_grab_focus(flows); return; }
        auto nearby = menuIndex-1;
        Library next = lib;
        next.rules.erase(next.rules.begin() + menuIndex - 1);
        if (planner.tasks && !planner.detach(rule.id,true)) return;
        if (!next.save()) { text(status, "No se pudo eliminar el flujo."); return; }
        lib = std::move(next);
        if (lib.rules.empty()) loadRule({});
        else loadRule(lib.rules[std::min<size_t>(nearby,lib.rules.size()-1)]);
        planner.refresh();
        text(status,"Flujo eliminado.");
        gtk_widget_grab_focus(lib.rules.empty() ? name : flows);
    }
    void execute(bool one) {
        if (planner.launching) { text(status,"Esperá a que termine la tarea de Agenda."); return; }
        if (runner.pipe) { runner.play(one); return; }
        auto error = rule.problem();
        if (!error.empty()) { text(status, error); return; }
        if (rule.desktopOnly()) { trial({},one); return; }
        auto folder = rule.scope == "folder";
        auto d = gtk_file_chooser_dialog_new("Elegí la entrada del flujo", GTK_WINDOW(win),
            folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER : GTK_FILE_CHOOSER_ACTION_OPEN,
            "Cancelar", GTK_RESPONSE_CANCEL, "Ejecutar", GTK_RESPONSE_ACCEPT, nullptr);
        auto chooser = GTK_FILE_CHOOSER(d);
        gtk_file_chooser_set_select_multiple(chooser, true);
        gtk_file_chooser_set_local_only(chooser, true);
        if (!includes({"file","folder","any"}, rule.scope)) {
            auto filter = gtk_file_filter_new();
            if (rule.scope == "media") {
                gtk_file_filter_add_mime_type(filter, "audio/*");
                gtk_file_filter_add_mime_type(filter, "video/*");
            } else gtk_file_filter_add_mime_type(filter, (rule.scope.find('/') == string::npos ?
                    rule.scope + "/*" : rule.scope).c_str());
            gtk_file_chooser_add_filter(chooser, filter);
        }
        List files;
        if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
            auto paths = gtk_file_chooser_get_filenames(chooser);
            for (auto p = paths; p; p = p->next) files.emplace_back(static_cast<char *>(p->data));
            g_slist_free_full(paths, g_free);
        }
        gtk_widget_destroy(d);
        if (files.empty()) return;
        trial(std::move(files), one);
    }
    void trial(List files, bool one) {
        Rule trial = rule;
        if (trial.id.empty()) trial.id = take(g_uuid_string_random());
        if (trial.name.empty()) trial.name = "Prueba";
        runner.begin(trial, std::move(files), one);
    }

    void insert(size_t i, size_t dest) {
        if (i >= catalog.size() || rule.steps.size() >= maxSteps) { text(status, "Podés agregar hasta 128 pasos."); return; }
        auto s = catalog[i].step;
        if (rule.steps.empty() && rule.scope == "image") {
            if (s.desktop() && s.kind!="open") rule.scope="desktop";
            else if (s.textual()) rule.scope = "text";
            else if (s.kind == "audio") rule.scope = "media";
            else if (s.kind == "contents") rule.scope = "folder";
            else if (includes({"pdf","merge-pdf","pdf-text"}, s.kind)) rule.scope = "application/pdf";
            else if (!s.visual()) rule.scope = "file";
        }
        rule.steps.insert(rule.steps.begin() + dest, s);
        if (dest + 1 == rule.steps.size()) {
            gtk_widget_add_tick_callback(canvas, [](W w, GdkFrameClock *, gpointer) -> gboolean {
                auto adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(w));
                gtk_adjustment_set_value(adj, gtk_adjustment_get_upper(adj));
                return G_SOURCE_REMOVE;
            }, nullptr, nullptr);
        }
        change();
        draw();
    }
    void moveStep(size_t i, size_t dest) {
        if (i >= rule.steps.size() || dest >= rule.steps.size() || i == dest) return;
        auto step = rule.steps[i];
        rule.steps.erase(rule.steps.begin() + i);
        rule.steps.insert(rule.steps.begin() + dest, step);
        change();
        draw();
    }
    static GtkTargetEntry *target() {
        static GtkTargetEntry t{const_cast<char *>("application/x-fuyi-creator"), GTK_TARGET_SAME_APP, 0};
        return &t;
    }
    void source(W w, int code) {
        gtk_drag_source_set(w, GDK_BUTTON1_MASK, target(), 1, GDK_ACTION_COPY);
        g_signal_connect(w, "drag-data-get", G_CALLBACK(+[](W, GdkDragContext *, GtkSelectionData *d,
                                                            guint, guint, gpointer data) {
            int code = GPOINTER_TO_INT(data);
            gtk_selection_data_set(d, gtk_selection_data_get_target(d), 8,
                                   reinterpret_cast<guchar *>(&code), sizeof(code));
        }), GINT_TO_POINTER(code));
    }
    void drop(W w, int dest) {
        gtk_drag_dest_set(w, GTK_DEST_DEFAULT_ALL, target(), 1, GDK_ACTION_COPY);
        g_object_set_data(G_OBJECT(w), "dest", GINT_TO_POINTER(dest));
        g_signal_connect(w, "drag-data-received", G_CALLBACK(+[](W w, GdkDragContext *, gint, gint,
            GtkSelectionData *d, guint, guint, Editor *e) {
            if (busy || gtk_selection_data_get_length(d) != sizeof(int)) return;
            int code;
            memcpy(&code, gtk_selection_data_get_data(d), sizeof(code));
            size_t at = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "dest"));
            if (code >= 0) e->insert(code, at);
            else e->moveStep(-code - 1, min(at, e->rule.steps.size() - 1));
        }), this);
    }
    void options(W row, size_t i) {
        auto &s = rule.steps[i];
        auto field = [&](const string &placeholder, bool second = false) {
            auto w = add(row, entry(placeholder), true);
            gtk_entry_set_width_chars(GTK_ENTRY(w), 8);
            gtk_entry_set_text(GTK_ENTRY(w), (second ? s.extra : s.option).c_str());
            on(w, "changed", [=] {
                (second ? rule.steps[i].extra : rule.steps[i].option) = value(w);
                change();
            });
            return w;
        };
        auto spin = [&](W parent, string title, int low, int high) {
            add(parent, label(title));
            auto w = add(parent, gtk_spin_button_new_with_range(low, high, 1));
            atk_object_set_name(gtk_widget_get_accessible(w), title.c_str());
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), s.number);
            on(w, "value-changed", [=] {
                rule.steps[i].number = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w));
                change();
            });
        };
        if (s.desktop()) {
            auto choice=[&](List keys,List names) {
                auto w=add(row,combo(names,pos(keys,s.option)));
                on(w,"changed",[=] {
                    int n=gtk_combo_box_get_active(GTK_COMBO_BOX(w));
                    if (n>=0) { rule.steps[i].option=keys[n]; change(); }
                });
            };
            auto k=s.kind;
            if (s.writesData()) {
                field(k=="download"?"https://…":k=="decode"?"Base64 o {salida}":"Texto o {variable}");
                auto folder=add(row,gtk_file_chooser_button_new("Carpeta de destino",GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER),true);
                gtk_file_chooser_button_set_width_chars(GTK_FILE_CHOOSER_BUTTON(folder),10);
                if (!s.extra.empty()) gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(folder),s.extra.c_str());
                on(folder,"file-set",[=] {
                    rule.steps[i].extra=take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(folder)));
                    change();
                });
            } else if (k=="env") {
                choice({"HOME","USER","LANG","XDG_CURRENT_DESKTOP","XDG_SESSION_TYPE"},
                       {"Carpeta personal","Usuario","Idioma","Escritorio","Tipo de sesión"});
            } else if (includes({"ini","read","binary","waitfile"},k)) {
                auto w=field("Ruta o {archivo}");
                if (k=="ini") field("Sección/Clave",true);
                tool(row,"Elegir archivo","document-open-symbolic",[w] {
                    auto d=gtk_file_chooser_dialog_new("Elegí un archivo",GTK_WINDOW(win),GTK_FILE_CHOOSER_ACTION_OPEN,
                        "Cancelar",GTK_RESPONSE_CANCEL,"Elegir",GTK_RESPONSE_ACCEPT,nullptr);
                    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT)
                        gtk_entry_set_text(GTK_ENTRY(w),take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d))).c_str());
                    gtk_widget_destroy(d);
                });
            } else if (k=="javascript") {
                auto w=field("Expresión de JavaScript");
                tool(row,"Editar código","document-edit-symbolic",[w] {
                    auto d=dialog("JavaScript","Aplicar","Consultá datos.nombre o datos.salida. El resultado queda en {salida}.");
                    auto view=gtk_text_view_new();
                    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view),true);
                    auto buf=gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
                    gtk_text_buffer_set_text(buf,value(w).c_str(),-1);
                    gtk_widget_set_size_request(add(modal_body(d),scroll(view),true),480,220);
                    if (accept(d)) {
                        GtkTextIter a,b;
                        gtk_text_buffer_get_bounds(buf,&a,&b);
                        gtk_entry_set_text(GTK_ENTRY(w),take(gtk_text_buffer_get_text(buf,&a,&b,false)).c_str());
                    }
                    gtk_widget_destroy(d);
                });
            } else if (k=="pointer") {
                choice(buttons,{"Clic","Derecho","Central","Doble clic","Mover","Rueda ↑","Rueda ↓","Arrastrar"});
                gtk_widget_set_tooltip_text(field("X,Y",true),"Posición en píxeles o {punto}. Para arrastrar, escribí el recorrido como 100,100;300,300");
            } else if (k=="window") {
                choice(windowActions,{"Esperar","Activar","Minimizar","Maximizar","Restaurar","Cerrar","Mover","Tamaño"});
                gtk_widget_set_tooltip_text(field("Título o X,Y",true),"Título parcial o dos números separados por coma para mover y cambiar el tamaño.");
            } else if (k=="key" || k=="waitkey") {
                auto w=field("Tecla");
                add(row,button("Elegir…",[w] {
                    auto d=dialog("Elegí una tecla","Aceptar","Pulsá la tecla o el atajo. Esc cancela y F8 está reservado.");
                    modal_sensitive(d,false);
                    g_signal_connect(d,"key-press-event",G_CALLBACK(+[](W d,GdkEventKey *e,W w)->gboolean {
                        if (e->keyval==GDK_KEY_Escape) return false;
                        if (e->is_modifier || e->keyval==GDK_KEY_F8) return true;
                        auto mods=GdkModifierType(e->state & gtk_accelerator_get_default_mod_mask());
                        auto key=take(gtk_accelerator_name(gdk_keyval_to_lower(e->keyval),mods));
                        gtk_entry_set_text(GTK_ENTRY(w),key.c_str());
                        gtk_dialog_response(GTK_DIALOG(d),GTK_RESPONSE_OK);
                        return true;
                    }),w);
                    accept(d);
                    gtk_widget_destroy(d);
                }));
            } else if (k=="wait") spin(row,"Milisegundos",1,3600000);
            else if (k=="repeat") spin(row,"Veces",1,100);
            else if (k=="pixel") { field("X,Y"); field("#RRGGBB",true); }
            else if (k=="condition") { field("Texto o {variable}"); add(row,label("=")); field("Valor",true); }
            else if (k=="set" || k=="prompt") { field("Variable"); field(k=="set"?"Valor":"Pregunta",true); }
            else if (k=="mail") { field("Destinatario"); field("Asunto",true); }
            else if (k=="command") {
                field("Programa y argumentos");
                auto bg=add(row,check("En segundo plano",s.extra=="background"));
                on(bg,"toggled",[=]{rule.steps[i].extra=active(bg)?"background":"";change();});
            } else if (k=="launch") {
                auto w=field("Aplicación.desktop");
                add(row,button("Elegir…",[w] {
                    auto d=dialog("Abrir aplicación","Elegir");
                    map<string,string> apps;
                    auto list=g_app_info_get_all();
                    for(auto l=list;l;l=l->next) {
                        auto a=G_APP_INFO(l->data);
                        if (g_app_info_should_show(a) && g_app_info_get_id(a))
                            apps[ajustes::nombreApp(a)]=g_app_info_get_id(a);
                    }
                    g_list_free_full(list,g_object_unref);
                    List names;
                    for(auto &pair:apps) names.push_back(pair.first);
                    auto c=add(modal_body(d),combo(names));
                    modal_sensitive(d,!names.empty());
                    if (accept(d)) gtk_entry_set_text(GTK_ENTRY(w),apps[selected(c)].c_str());
                    gtk_widget_destroy(d);
                }));
            } else if (k=="sound" || k=="locate") {
                auto file=add(row,gtk_file_chooser_button_new(k=="sound"?"Elegí un sonido":"Elegí un recorte",GTK_FILE_CHOOSER_ACTION_OPEN),true);
                if (!s.option.empty()) gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(file),s.option.c_str());
                on(file,"file-set",[=] {
                    rule.steps[i].option=take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(file)));
                    change();
                });
            } else if (includes({"open","halt","bell","lock"},k)) style(add(row,label(action(s).help)),"flow-detail");
            else field(k=="alarm"?"HH:MM":k=="paste"?"Variable":"Texto o {variable}");
            if (k=="pointer" || k=="key" || k=="type") spin(row,"Espera (ms)",0,3600000);
            return;
        }
        if (s.kind == "copy") {
            auto folder = add(row, gtk_file_chooser_button_new("Carpeta de destino",
                GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER), true);
            if (!s.option.empty()) gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(folder), s.option.c_str());
            on(folder, "file-set", [=] {
                rule.steps[i].option = take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(folder)));
                change();
            });
        } else if (s.kind == "rename") {
            auto input = field("Nombre sin extensión");
            auto menu = add(row, gtk_menu_button_new());
            gtk_button_set_label(GTK_BUTTON(menu), "Variables");
            auto pop = gtk_popover_new(menu);
            auto list = box(true, 3, 6);
            gtk_container_add(GTK_CONTAINER(pop), list);
            for (string var : {"{nombre}", "{fecha}", "{n}"})
                add(list, button(var, [=] {
                    auto edit = GTK_EDITABLE(input);
                    int cursor = gtk_editable_get_position(edit);
                    gtk_editable_insert_text(edit, var.c_str(), -1, &cursor);
                    gtk_editable_set_position(edit, cursor);
                    gtk_popover_popdown(GTK_POPOVER(pop));
                    gtk_widget_grab_focus(input);
                }));
            gtk_widget_show_all(list);
            gtk_menu_button_set_popover(GTK_MENU_BUTTON(menu), pop);
        } else if (s.kind == "replace") {
            field("Buscar");
            add(row, label("→"));
            field("Reemplazar por", true);
        } else if (includes({"suffix","prefix","contains","watermark"}, s.kind)) {
            field(s.kind == "contains" ? "El nombre contiene…" : "Texto");
        } else if (s.kind == "resize" || s.kind == "pdf") {
            bool resize = s.kind == "resize";
            spin(row, resize ? "Lado mayor" : "Página", 1, resize ? 16384 : 9999);
            style(add(row, label(resize ? "px  →  PNG" : "→  PNG")), "dim-label");
        } else if (s.kind == "limit") {
            spin(row, "Primeros archivos", 1, 10000);
        } else {
            auto values = choices(s.kind);
            if (values.keys.empty()) {
                style(add(row, label(action(s).help), true), "flow-detail");
                return;
            }
            auto select = add(row, combo(values.labels, pos(values.keys, s.option)));
            W quality = nullptr;
            if (s.kind == "convert") {
                quality = add(row, box(false, 6), true);
                spin(quality, "Calidad", 10, 100);
                gtk_widget_show_all(quality);
                gtk_widget_set_no_show_all(quality, true);
                gtk_widget_set_visible(quality, s.option == "webp" || s.option == "jpg");
            } else if (s.kind == "border") spin(row, "Ancho en px", 1, 512);
            else if (s.visual()) style(add(row, label("→  PNG")), "dim-label");
            on(select, "changed", [=] {
                auto index = gtk_combo_box_get_active(GTK_COMBO_BOX(select));
                if (index < 0) return;
                rule.steps[i].option = values.keys[index];
                if (quality) gtk_widget_set_visible(quality, index < 2);
                change();
            });
        }
    }
    void draw() {
        clear(stack);
        auto input = add(stack, box(false, 10));
        style(input, "flow-input");
        add(input, art("files"));
        add(input, label("Entrada"), true);
        scope = add(input, combo(scopeLabels, pos(scopes, rule.scope)));
        on(scope, "changed", [this] {
            int n = gtk_combo_box_get_active(GTK_COMBO_BOX(scope));
            if (n >= 0) {
                rule.scope = scopes[n];
                if (rule.desktopOnly()) rule.enabled=false;
                change();
            }
        });
        for (size_t i = 0; i < rule.steps.size(); ++i) {
            auto &a = action(rule.steps[i]);
            add(stack, gtk_image_new_from_icon_name("go-down-symbolic", GTK_ICON_SIZE_MENU));
            auto card = add(stack, box(true, 6));
            style(card, "flow-card");
            drop(card, i);
            auto row = add(card, box(false, 4));
            auto fold = tool(row, "Plegar o desplegar", "pan-down-symbolic", [] {});
            auto drag = add(row, gtk_event_box_new());
            auto head = box(false, 8);
            gtk_container_add(GTK_CONTAINER(drag), head);
            add(head, art(a.icon));
            style(add(head, label(to_string(i + 1) + "  " + a.title)), "settings-title");
            gtk_widget_set_tooltip_text(drag, a.help.c_str());
            source(drag, -int(i) - 1);
            add(row, box(), true);
            tool(row, "Duplicar paso", "edit-copy-symbolic", [=] {
                if (rule.steps.size() >= maxSteps) { text(status, "Podés agregar hasta 128 pasos."); return; }
                auto step = rule.steps[i];
                rule.steps.insert(rule.steps.begin() + i + 1, step);
                change();
                draw();
            });
            auto up = tool(row, "Subir paso", "go-up-symbolic", [=] { moveStep(i, i - 1); });
            auto down = tool(row, "Bajar paso", "go-down-symbolic", [=] { moveStep(i, i + 1); });
            gtk_widget_set_sensitive(up, i > 0);
            gtk_widget_set_sensitive(down, i + 1 < rule.steps.size());
            tool(row, "Quitar paso", "window-close-symbolic", [=] {
                rule.steps.erase(rule.steps.begin() + i);
                change();
                draw();
            });
            auto fields = add(card, box(false, 10));
            options(fields, i);
            on(fold, "clicked", [=] {
                bool open = !gtk_widget_get_visible(fields);
                gtk_widget_set_visible(fields, open);
                gtk_button_set_image(GTK_BUTTON(fold), gtk_image_new_from_icon_name(
                    open ? "pan-down-symbolic" : "pan-end-symbolic", GTK_ICON_SIZE_BUTTON));
            });
        }
        auto end = add(stack, label(rule.steps.empty() ? "Arrastrá una acción o elegila en la biblioteca." :
                                                           "Soltá otra acción acá"));
        style(end, "flow-drop");
        gtk_label_set_xalign(GTK_LABEL(end), .5);
        drop(end, rule.steps.size());
        gtk_widget_show_all(stack);
        refresh();
    }

    void filter() {
        clear(actions);
        auto q = norm(value(search));
        int group = gtk_combo_box_get_active(GTK_COMBO_BOX(category));
        if (group < 0) return;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(categoryButtons[group]), true);
        bool found = false;
        vector<size_t> order;
        for (size_t i = 0; i < catalog.size(); ++i) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) {
            return pos(groups, catalog[a].category) < pos(groups, catalog[b].category);
        });
        string previous;
        for (auto i : order) {
            auto &a = catalog[i];
            if ((group && a.category != groups[group]) ||
                norm(a.title + " " + a.category + " " + a.help).find(q) == string::npos) continue;
            if (!group && a.category != previous) {
                previous = a.category;
                style(add(actions, label(previous)), "field-label");
            }
            auto b = add(actions, gtk_button_new());
            on(b, "clicked", [=] { insert(i, rule.steps.size()); });
            auto content = box(false, 4);
            gtk_container_add(GTK_CONTAINER(b), content);
            add(content, art(a.icon));
            auto title = add(content, label(a.title), true);
            gtk_label_set_max_width_chars(GTK_LABEL(title), 21);
            atk_object_set_name(gtk_widget_get_accessible(b), a.title.c_str());
            style(b, "flow-action");
            gtk_widget_set_tooltip_text(b, a.help.c_str());
            source(b, i);
            g_object_set_data(G_OBJECT(b), "action-index", GINT_TO_POINTER(i));
            auto show = +[](W w, GdkEvent *, Editor *self) -> gboolean {
                auto &a = catalog[GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "action-index"))];
                text(self->detail, a.help);
                return false;
            };
            g_signal_connect(b, "enter-notify-event", G_CALLBACK(show), this);
            g_signal_connect(b, "focus-in-event", G_CALLBACK(show), this);
            found = true;
        }
        text(detail, found ? "Hacé clic o arrastrá una acción al flujo." : "Probá con otra categoría o búsqueda.");
        if (!found) add(actions, label("Sin coincidencias"));
        gtk_widget_show_all(actions);
    }
    void buildLibrary(W parent) {
        library = add(parent, box(true, 8));
        style(library, "flow-library");
        auto top = add(library, box(false, 6));
        style(add(top, label("Biblioteca")), "settings-title");
        search = add(top, entry("Buscar", true), true);
        gtk_entry_set_width_chars(GTK_ENTRY(search), 7);
        auto columns = add(library, box(false, 6), true);
        auto categoryBox = box(true,2);
        categories=add(columns,scroll(categoryBox));
        gtk_widget_set_size_request(categories,108,-1);
        category = add(library, combo(groups));
        gtk_box_reorder_child(GTK_BOX(library), category, 1);
        for (size_t i = 0; i < groups.size(); ++i) {
            auto b = add(categoryBox, gtk_radio_button_new_with_label_from_widget(
                i ? GTK_RADIO_BUTTON(categoryButtons[0]) : nullptr, groups[i].c_str()));
            gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), false);
            style(b, "flow-group");
            on(b, "toggled", [=] {
                if (active(b)) gtk_combo_box_set_active(GTK_COMBO_BOX(category), i);
            });
            categoryButtons.push_back(b);
        }
        actions = box(true, 2);
        auto list = add(columns, scroll(actions), true);
        gtk_widget_set_size_request(list, 212, -1);
        detail = add(library, label(""));
        gtk_label_set_max_width_chars(GTK_LABEL(detail), 25);
        gtk_widget_set_size_request(detail, -1, 78);
        style(detail, "flow-detail");
        gtk_widget_show_all(categories);
        gtk_widget_set_no_show_all(categories, true);
        gtk_widget_set_no_show_all(category, true);
        g_signal_connect(win, "size-allocate", G_CALLBACK(+[](W, GtkAllocation *size, Editor *e) {
            auto caption = size->width >= 900 ? "Plantillas" : "";
            if (g_strcmp0(gtk_button_get_label(GTK_BUTTON(e->templateButton)), caption))
                gtk_button_set_label(GTK_BUTTON(e->templateButton), caption);
            gtk_widget_set_visible(e->categories, size->width >= 960);
            gtk_widget_set_visible(e->category, size->width < 960);
        }), this);
        on(category, "changed", [this] { filter(); });
        on(search, "changed", [this] { filter(); });
        filter();
    }
    void build(W notebook) {
        tabs = notebook;
        page = box(true, 9, 10);
        style(page, "flow-page");
        gtk_notebook_append_page(GTK_NOTEBOOK(tabs), page, label("Flujos"));
        auto row = add(page, box(false, 6));
        auto toggle = tool(row, "Biblioteca", "sidebar-show-symbolic", [this] {
            gtk_widget_set_visible(library, !gtk_widget_get_visible(library));
        });
        gtk_widget_set_tooltip_text(toggle, "Mostrar u ocultar la biblioteca");
        flows = add(row, combo({}));
        gtk_widget_set_tooltip_text(flows, "Abrir flujo guardado");
        auto cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(flows));
        if (cells) g_object_set(cells->data, "ellipsize", PANGO_ELLIPSIZE_END, "width-chars", 13, nullptr);
        g_list_free(cells);
        on(flows, "changed", [this] {
            int n = gtk_combo_box_get_active(GTK_COMBO_BOX(flows));
            if (loading || n < 0 || n == menuIndex) return;
            if (busy || !discard()) { gtk_combo_box_set_active(GTK_COMBO_BOX(flows), menuIndex); return; }
            loadRule(n ? lib.rules[n - 1] : Rule{});
        });
        tool(row, "Nuevo flujo", "list-add-symbolic", [this] {
            newFlow();
        });
        tools(row);
        add(row, box(), true);
        runner.stepButton = tool(row, "Paso", "media-skip-forward-symbolic", [this] { execute(true); }, true);
        runner.controls(row);
        runner.runButton = tool(row, "Ejecutar", "media-playback-start-symbolic", [this] { execute(false); }, true);
        saveButton = add(row, button("Guardar", [this] { store(); }));
        style(saveButton, "modal-primary");
        pane = runner.editor = add(page, box(false, 0), true);
        buildLibrary(pane);
        auto workspace = add(pane, box(true, 8), true);
        style(workspace, "flow-workspace");
        auto properties = add(workspace, box(false, 8));
        recordButton=tool(properties,"Grabar","media-record-symbolic",[this]{record();},true);
        style(recordButton,"creator-red");
        scheduleButton=tool(properties,"Programar","alarm-symbolic",[this]{program();},true);
        name = add(properties, entry("Nombre del flujo"), true);
        gtk_entry_set_max_length(GTK_ENTRY(name), 60);
        gtk_entry_set_width_chars(GTK_ENTRY(name), 12);
        enabled = add(properties, check("En el menú", true));
        gtk_widget_set_tooltip_text(enabled, "Mostrar el flujo en el clic derecho de Archivos");
        on(name, "changed", [this] { rule.name = trim(value(name)); change(); });
        on(enabled, "toggled", [this] { rule.enabled = active(enabled); change(); });
        stack = box(true, 3, 2);
        canvas = add(workspace, scroll(stack), true);
        gtk_drag_dest_set(canvas, GTK_DEST_DEFAULT_ALL, nullptr, 0, GDK_ACTION_COPY);
        gtk_drag_dest_add_uri_targets(canvas);
        g_signal_connect(canvas, "drag-data-received", G_CALLBACK(+[](W, GdkDragContext *, gint, gint,
            GtkSelectionData *data, guint, guint, Editor *e) {
            g_auto(GStrv) uris = gtk_selection_data_get_uris(data);
            List paths;
            for (auto p = uris; p && *p; ++p) {
                g_autoptr(GFile) f = g_file_new_for_uri(*p);
                auto path = take(g_file_get_path(f));
                if (path.empty()) { text(status, "Elegí archivos locales."); return; }
                paths.push_back(path);
            }
            e->dropped(std::move(paths));
        }), this);
        auto output = add(workspace, box(false, 6));
        hint = add(output, label(""), true);
        runner.reveal = tool(output, "Ver resultado", "folder-open-symbolic", [this] {
            auto uri = take(g_filename_to_uri(runner.folder.c_str(), nullptr, nullptr));
            if (uri.empty() || !gtk_show_uri_on_window(GTK_WINDOW(win), uri.c_str(), GDK_CURRENT_TIME, nullptr))
                text(status, "No se pudo abrir la carpeta.");
        }, true);
        gtk_widget_show_all(runner.reveal);
        gtk_widget_set_no_show_all(runner.reveal, true);
        style(hint, "flow-detail");
        runner.record(workspace);
        readable = lib.load();
        if (lib.rules.empty()) {
            loadRule(templates.front());
        } else loadRule(lib.rules.front());
        g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, Editor *self) -> gboolean {
            if (gtk_notebook_get_current_page(GTK_NOTEBOOK(self->tabs)) != 0) return false;
            if (e->keyval == GDK_KEY_Escape && gtk_widget_has_focus(self->search)) {
                gtk_entry_set_text(GTK_ENTRY(self->search), "");
                return true;
            }
            if (!(e->state & GDK_CONTROL_MASK)) return false;
            if (e->keyval == GDK_KEY_f) {
                gtk_widget_show(self->library);
                gtk_widget_grab_focus(self->search);
                gtk_editable_select_region(GTK_EDITABLE(self->search), 0, -1);
            } else if (e->keyval == GDK_KEY_s) self->store();
            else if (e->keyval == GDK_KEY_z || e->keyval == GDK_KEY_Z)
                self->history((e->state & GDK_SHIFT_MASK) != 0);
            else if (e->keyval == GDK_KEY_y) self->history(true);
            else if (e->keyval == GDK_KEY_n) self->newFlow();
            else if (e->keyval == GDK_KEY_r) self->record();
            else if (e->keyval == GDK_KEY_Return) self->execute(false);
            else return false;
            return true;
        }), this);
    }
};
} // namespace creator
