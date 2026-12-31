// Un solo temporizador y un solo cuadro visible, respetando el ritmo del archivo.
struct Animacion {
    GdkPixbufAnimation *datos = nullptr;
    GdkPixbufAnimationIter *iter = nullptr;
    guint reloj = 0;
    string archivo, aviso;
    void detener() {
        if (reloj)
            g_source_remove(reloj);
        reloj = 0;
        g_clear_object(&iter);
        g_clear_object(&datos);
        archivo.clear();
        aviso.clear();
    }
    void pausa() {
        if (reloj) {
            g_source_remove(reloj);
            reloj = 0;
        } else if (iter)
            avanzar();
    }
    void avanzar() {
        int demora = gdk_pixbuf_animation_iter_get_delay_time(iter);
        if (demora < 0)
            demora = 100;
        reloj = g_timeout_add(
            clamp(demora, 20, 60000),
            [](gpointer p) -> gboolean {
                auto &a = *static_cast<Animacion *>(p);
                a.reloj = 0;
                if (gdk_pixbuf_animation_iter_get_delay_time(a.iter) < 0) {
                    g_clear_object(&a.iter);
                    a.iter = gdk_pixbuf_animation_get_iter(a.datos, nullptr);
                } else
                    gdk_pixbuf_animation_iter_advance(a.iter, nullptr);
                redraw("gif");
                a.avanzar();
                return G_SOURCE_REMOVE;
            },
            this);
    }
    void cargar(string nombre, bool reproducir) {
        if (nombre == archivo && (!datos || reproducir == bool(iter)))
            return;
        detener();
        archivo = nombre;
        if (nombre.empty())
            return;
        aviso = "Elegí otro GIF";
        error_code ec;
        if (!fs::is_regular_file(nombre, ec) || fs::file_size(nombre, ec) > 12 * 1024 * 1024)
            return;
        int w = 0, h = 0;
        auto formato = gdk_pixbuf_get_file_info(nombre.c_str(), &w, &h);
        if (!formato || take(gdk_pixbuf_format_get_name(formato)) != "gif" || w <= 0 || h <= 0 ||
            w > 2048 || h > 2048)
            return;
        datos = gdk_pixbuf_animation_new_from_file(nombre.c_str(), nullptr);
        if (!datos)
            return;
        aviso.clear();
        if (reproducir && !gdk_pixbuf_animation_is_static_image(datos)) {
            iter = gdk_pixbuf_animation_get_iter(datos, nullptr);
            avanzar();
        }
    }
    GdkPixbuf *cuadro() {
        return iter    ? gdk_pixbuf_animation_iter_get_pixbuf(iter)
               : datos ? gdk_pixbuf_animation_get_static_image(datos)
                       : nullptr;
    }
} gif;
