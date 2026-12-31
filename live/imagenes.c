// Destino temporal para imágenes ofrecidas por el navegador en X11.
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <libsoup/soup.h>
#include <webp/decode.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <unistd.h>

#define LIMIT (24 * 1024 * 1024)
static GtkWidget *popup, *label, *desktop;
static guint timer;
static gboolean busy, accepting;

static gboolean hide_popup(gpointer unused) {
    timer = 0;
    gtk_widget_hide(desktop);
    accepting = FALSE;
    gtk_widget_hide(popup);
    return G_SOURCE_REMOVE;
}

static void notice(const char *message, gboolean drop, guint ms) {
    accepting = drop;
    if (timer) g_source_remove(timer);
    timer = ms ? g_timeout_add(ms, hide_popup, NULL) : 0;
    gtk_label_set_text(GTK_LABEL(label), message);
    gtk_widget_show_all(popup);
    gdk_window_set_pass_through(gtk_widget_get_window(popup), !drop);
    GdkDisplay *display = gtk_widget_get_display(popup);
    GdkDevice *pointer = gdk_seat_get_pointer(gdk_display_get_default_seat(display));
    int x, y, width;
    GdkRectangle area;
    gdk_device_get_position(pointer, NULL, &x, &y);
    gdk_monitor_get_workarea(gdk_display_get_monitor_at_point(display,x,y), &area);
    gtk_widget_get_preferred_width(popup, NULL, &width);
    gtk_window_move(GTK_WINDOW(popup), area.x + (area.width-width)/2, area.y+68);
}

// Xdnd no exige una lista de aplicaciones. Solo importa lo que el origen
// puede entregar. Nunca pedir el contenido antes de soltar.
enum { PIXELS, LINK };
static GtkTargetEntry targets[] = {
    {"image/png",0,PIXELS}, {"image/jpeg",0,PIXELS}, {"image/gif",0,PIXELS},
    {"image/webp",0,PIXELS}, {"text/uri-list",0,LINK}
};

static guint generation;

static void offers(GtkClipboard *clip, GdkAtom *atoms, gint count, gpointer serial) {
    if (GPOINTER_TO_UINT(serial) != generation || busy || accepting) return;
    gboolean pixels = FALSE, html = FALSE, link = FALSE;
    for (int i=0; i<count; ++i) {
        if (atoms[i] == gdk_atom_intern_static_string("text/html")) html = TRUE;
        for (guint j=0; j<G_N_ELEMENTS(targets); ++j) {
            if (atoms[i] != gdk_atom_intern(targets[j].target,FALSE)) continue;
            if (targets[j].info == LINK) link = TRUE;
            else pixels = TRUE;
        }
    }
    if (!pixels && !(html && link)) return;
    // No tapar los destinos de Thunar ni las demás ventanas. XFWM ubica
    // esta superficie en la capa del escritorio, detrás de las apps.
    gboolean background = pixels && gdk_screen_is_composited(gtk_widget_get_screen(desktop));
    if (background) {
        GdkWindow *root = gdk_get_default_root_window();
        gtk_window_move(GTK_WINDOW(desktop),0,0);
        gtk_window_resize(GTK_WINDOW(desktop),gdk_window_get_width(root),gdk_window_get_height(root));
        gtk_widget_show(desktop);
    }
    notice(background ? "Soltá la imagen acá o en el escritorio" :
                        "Soltá acá para guardar la imagen en el escritorio", TRUE, 60000);
}

static void changed(GtkClipboard *clip, GdkEventOwnerChange *event, gpointer unused) {
    ++generation;
    gtk_widget_hide(desktop);
    if (accepting) {
        accepting = FALSE;
        gtk_widget_hide(popup);
    }
    if (busy || !event->owner) return;
    gpointer serial = GUINT_TO_POINTER(generation);
    // Chromium publica XdndTypeList. Otros orígenes permiten consultar TARGETS.
    GdkAtom type;
    gint format, size;
    g_autofree guchar *list = NULL;
    if (gdk_property_get(event->owner, gdk_atom_intern_static_string("XdndTypeList"),
                         GDK_SELECTION_TYPE_ATOM, 0, 4096, FALSE, &type, &format, &size, &list)
            && type == GDK_SELECTION_TYPE_ATOM && format == 32)
        offers(clip, (GdkAtom *)list, size/sizeof(GdkAtom), serial);
    if (!accepting) gtk_clipboard_request_targets(clip,offers,serial);
}

// El tipo se determina por los bytes, nunca por el nombre o el servidor.
static const char *image_type(const guint8 *data, gsize size) {
    if (!data || size < 12 || size > LIMIT) return NULL;
    if (!memcmp(data,"RIFF",4) && !memcmp(data+8,"WEBP",4)) {
        int w,h;
        return WebPGetInfo(data,size,&w,&h) ? "webp" : NULL;
    }
    const char *type = !memcmp(data,"\x89PNG\r\n\x1a\n",8) ? "png" :
                       !memcmp(data,"\xff\xd8\xff",3) ? "jpeg" :
                       !memcmp(data,"GIF87a",6) || !memcmp(data,"GIF89a",6) ? "gif" : NULL;
    if (!type) return NULL;
    g_autoptr(GdkPixbufLoader) loader = gdk_pixbuf_loader_new_with_type(type,NULL);
    if (!loader) return NULL;
    gdk_pixbuf_loader_set_size(loader,1,1);
    gboolean written = gdk_pixbuf_loader_write(loader,data,size,NULL);
    if (!gdk_pixbuf_loader_close(loader,NULL) || !written) return NULL;
    return !strcmp(type,"jpeg") ? "jpg" : type;
}

static char *save_image(const char *folder, const guint8 *data, gsize size, const char *ext) {
    if (!folder || !ext) return NULL;
    for (int i=1; i<=1000; i++) {
        g_autofree char *name = i == 1 ? g_strdup_printf("Imagen.%s",ext) :
                                         g_strdup_printf("Imagen (%d).%s",i,ext);
        g_autofree char *path = g_build_filename(folder, name, NULL);
        int fd = g_open(path, O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC, 0600);
        if (fd < 0) {
            if (errno == EEXIST) continue;
            return NULL;
        }
        gsize offset = 0;
        while (offset < size) {
            ssize_t n = write(fd, data+offset, size-offset);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) break;
            offset += n;
        }
        if (close(fd) || offset != size) {
            g_unlink(path);
            return NULL;
        }
        return g_steal_pointer(&name);
    }
    return NULL;
}

// Solo si el navegador ofrece un enlace web en lugar de píxeles.
// Sin cookies del usuario ni acceso a rutas locales.
static GBytes *download(const char *text) {
    g_auto(GStrv) uris = g_uri_list_extract_uris(text);
    if (!uris || !uris[0] || uris[1]) return NULL;
    g_autoptr(GUri) uri = g_uri_parse(uris[0],G_URI_FLAGS_NONE,NULL);
    if (!uri || !g_uri_get_host(uri) || g_uri_get_userinfo(uri) ||
        (strcmp(g_uri_get_scheme(uri),"https") && strcmp(g_uri_get_scheme(uri),"http"))) return NULL;
    g_autoptr(SoupSession) session = soup_session_new();
    soup_session_set_timeout(session,12);
    g_autoptr(SoupMessage) msg = soup_message_new_from_uri("GET",uri);
    if (!msg) return NULL;
    soup_message_headers_replace(soup_message_get_request_headers(msg),"Accept","image/*");
    g_autoptr(GInputStream) stream = soup_session_send(session,msg,NULL,NULL);
    if (!stream || soup_message_get_status(msg)!=SOUP_STATUS_OK) return NULL;
    g_autoptr(GByteArray) body = g_byte_array_new();
    guint8 buf[32768];
    while (body->len <= LIMIT) {
        gssize n = g_input_stream_read(stream,buf,sizeof buf,NULL,NULL);
        if (n < 0) break;
        if (!n) return g_byte_array_free_to_bytes(g_steal_pointer(&body));
        g_byte_array_append(body,buf,n);
    }
    return NULL;
}

static void store(GTask *task, gpointer source, gpointer input, GCancellable *cancel) {
    gsize size;
    const guint8 *data = g_bytes_get_data(input, &size);
    g_autoptr(GBytes) remote = NULL;
    if (g_task_get_source_tag(task) == download) {
        g_autofree char *text = g_strndup((const char *)data,size);
        remote = download(text);
        if (!remote) {
            g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_FAILED,"No se pudo descargar la imagen. Probá guardarla desde el navegador.");
            return;
        }
        data = g_bytes_get_data(remote,&size);
    }
    const char *ext = image_type(data,size);
    if (!ext) {
        g_task_return_new_error(task,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,
                                "Soltá una imagen PNG, JPEG, GIF o WebP de hasta 24 MiB.");
        return;
    }
    const char *folder = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
    g_task_return_pointer(task, save_image(folder, data, size, ext), g_free);
}

static void finish(GObject *source, GAsyncResult *result, gpointer unused) {
    g_autoptr(GError) error = NULL;
    g_autofree char *name = g_task_propagate_pointer(G_TASK(result), &error);
    g_autofree char *message = name ? g_strdup_printf("Se guardó %s en el escritorio",name) : NULL;
    busy = FALSE;
    notice(error ? error->message : message ? message : "No se pudo guardar. Revisá los permisos y el espacio disponible.", FALSE, 3500);
}

static void dropped(GtkWidget *widget, GdkDragContext *context, int x, int y,
                    GtkSelectionData *selection, guint info, guint timestamp, gpointer unused) {
    ++generation;
    gtk_widget_hide(desktop);
    int size = gtk_selection_data_get_length(selection);
    if (busy) return;
    if (size <= 0 || size > LIMIT || (info == LINK && size > 65536)) {
        notice("Elegí una imagen de hasta 24 MiB.", FALSE, 3500);
        return;
    }
    busy = TRUE;
    notice("Guardando imagen…", FALSE, 0);
    g_autoptr(GTask) task = g_task_new(NULL, NULL, finish, NULL);
    if (info == LINK) g_task_set_source_tag(task,download);
    g_task_set_task_data(task, g_bytes_new(gtk_selection_data_get_data(selection), size),
                         (GDestroyNotify)g_bytes_unref);
    g_task_run_in_thread(task, store);
}

int main(int argc, char **argv) {
    if (!gtk_init_check(&argc,&argv) || !GDK_IS_X11_DISPLAY(gdk_display_get_default())) return 0;
    popup = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_window_set_accept_focus(GTK_WINDOW(popup), FALSE);
    gtk_window_set_resizable(GTK_WINDOW(popup), FALSE);
    label = gtk_label_new(NULL);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 48);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_justify(GTK_LABEL(label), GTK_JUSTIFY_CENTER);
    gtk_container_add(GTK_CONTAINER(popup), label);
    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css, "label { padding:16px 22px; background:#145cc4; color:white; font:600 15px Inter; }", -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(label), GTK_STYLE_PROVIDER(css), 600);
    desktop = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWindow *w = GTK_WINDOW(desktop);
    gtk_window_set_type_hint(w,GDK_WINDOW_TYPE_HINT_DESKTOP);
    gtk_window_set_accept_focus(w,FALSE);
    gtk_window_set_focus_on_map(w,FALSE);
    gtk_window_set_decorated(w,FALSE);
    gtk_window_set_skip_pager_hint(w,TRUE);
    gtk_window_set_skip_taskbar_hint(w,TRUE);
    gtk_window_stick(w);

    gtk_widget_set_opacity(desktop,0);
    GtkWidget *destinations[] = {popup,desktop};
    for (guint i=0;i<G_N_ELEMENTS(destinations);i++) {
        gtk_drag_dest_set(destinations[i],GTK_DEST_DEFAULT_MOTION|GTK_DEST_DEFAULT_DROP,
                          targets,G_N_ELEMENTS(targets),GDK_ACTION_COPY);
        g_signal_connect(destinations[i],"drag-data-received",G_CALLBACK(dropped),NULL);
    }
    GtkClipboard *selection = gtk_clipboard_get(gdk_atom_intern_static_string("XdndSelection"));
    g_signal_connect(selection, "owner-change", G_CALLBACK(changed), NULL);
    gtk_main();
    return 0;
}
