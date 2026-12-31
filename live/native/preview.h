#pragma once
#include <gtk/gtk.h>

// Thunar proporciona estas funciones mediante su interfaz de extensiones.
extern GFile *thunarx_file_info_get_location(gpointer file) __attribute__((weak));

typedef struct {
    GtkWidget *image, *title, *details, *copy, *open;
    guint count;
    GCancellable *pending;
    GFile *file;
} Preview;

typedef struct {
    GdkPixbuf *picture;
    GIcon *icon;
    char *details;
    gboolean regular;
} PreviewResult;

static void result_free(gpointer ptr) {
    PreviewResult *r = ptr;
    g_clear_object(&r->picture);
    g_clear_object(&r->icon);
    g_free(r->details);
    g_free(r);
}

static void read_preview(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    GFile *file = data;
    GFileInfo *info = g_file_query_info(file,
        "standard::type,standard::size,standard::content-type,standard::icon,time::modified,thumbnail::path",
        G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,cancel,NULL);
    if (!info) {
        g_task_return_pointer(task,NULL,NULL);
        return;
    }
    PreviewResult *r = g_new0(PreviewResult,1);
    const char *mime = g_file_info_get_content_type(info);
    char *kind = mime ? g_content_type_get_description(mime) : g_strdup("Archivo");
    GString *text = g_string_new(kind);
    g_free(kind);
    GIcon *icon = g_file_info_get_icon(info);
    if (icon) r->icon = g_object_ref(icon);
    if (g_file_info_get_file_type(info)==G_FILE_TYPE_REGULAR) {
        r->regular = TRUE;
        goffset bytes = g_file_info_get_size(info);
        char *size = g_format_size(bytes);
        g_string_append_printf(text," · %s",size);
        g_free(size);
        const char *thumb = g_file_info_get_attribute_byte_string(info,G_FILE_ATTRIBUTE_THUMBNAIL_PATH);
        if (thumb && !g_cancellable_is_cancelled(cancel))
            r->picture = gdk_pixbuf_new_from_file_at_scale(thumb,196,190,TRUE,NULL);
        if (mime && g_str_has_prefix(mime,"image/") && bytes < 32*1024*1024 &&
            !g_cancellable_is_cancelled(cancel)) {
            char *path = g_file_get_path(file);
            int w=0,h=0;
            if (path && gdk_pixbuf_get_file_info(path,&w,&h) && w>0 && h>0) {
                g_string_append_printf(text,"\n%d × %d px",w,h);
                if (!r->picture && (gint64)w*h<=48000000) {
                    GFileInputStream *stream = g_file_read(file,cancel,NULL);
                    if (stream) {
                        GdkPixbuf *pix = gdk_pixbuf_new_from_stream_at_scale(G_INPUT_STREAM(stream),
                            196,190,TRUE,cancel,NULL);
                        if (pix) {
                            r->picture = gdk_pixbuf_apply_embedded_orientation(pix);
                            g_object_unref(pix);
                        }
                        g_object_unref(stream);
                    }
                }
            }
            g_free(path);
        }
    }
    GDateTime *date = g_file_info_get_modification_date_time(info);
    if (date) {
        char *stamp = g_date_time_format(date,"%d/%m/%Y · %H:%M");
        g_string_append_printf(text,"\n\nModificado\n%s",stamp);
        g_free(stamp);
        g_date_time_unref(date);
    }
    r->details = g_string_free(text,FALSE);
    g_object_unref(info);
    g_task_return_pointer(task,r,result_free);
}

static void preview_loaded(GObject *panel, GAsyncResult *async, gpointer unused) {
    Preview *p = g_object_get_data(panel,"preview");
    if (!p || p->pending != g_task_get_cancellable(G_TASK(async))) return;
    PreviewResult *r = g_task_propagate_pointer(G_TASK(async),NULL);
    g_clear_object(&p->pending);
    if (!r) {
        gtk_label_set_text(GTK_LABEL(p->details),"No se pudo leer el archivo.");
        return;
    }
    gtk_widget_set_sensitive(p->open,r->regular);
    if (r->picture) gtk_image_set_from_pixbuf(GTK_IMAGE(p->image),r->picture);
    else if (r->icon) gtk_image_set_from_gicon(GTK_IMAGE(p->image),r->icon,GTK_ICON_SIZE_DIALOG);
    gtk_label_set_text(GTK_LABEL(p->details),r->details);
    result_free(r);
}

static void refresh_preview(GtkWidget *panel) {
    Preview *p = g_object_get_data(G_OBJECT(panel),"preview");
    if (!p) return;
    if (p->pending) g_cancellable_cancel(p->pending);
    g_clear_object(&p->pending);
    gtk_image_set_from_icon_name(GTK_IMAGE(p->image),"text-x-generic-symbolic",GTK_ICON_SIZE_DIALOG);
    gtk_button_set_label(GTK_BUTTON(p->copy),"Copiar ruta");
    gboolean local = p->file && g_file_is_native(p->file);
    gtk_widget_set_sensitive(p->open,FALSE);
    gtk_widget_set_sensitive(p->copy,local);
    if (p->count>1) {
        g_autofree char *count = g_strdup_printf("%u elementos",p->count);
        gtk_label_set_text(GTK_LABEL(p->title),count);
        gtk_label_set_text(GTK_LABEL(p->details),"Seleccioná uno para ver los detalles");
        return;
    }
    char *name = p->file ? g_file_get_basename(p->file) : NULL;
    char *display = name ? g_filename_display_name(name) : g_strdup("Vista previa");
    gtk_label_set_text(GTK_LABEL(p->title),display);
    gtk_label_set_text(GTK_LABEL(p->details),!name ? "Seleccioná un archivo" : local ? "Cargando…" : "Vista previa solo para archivos locales");
    g_free(display);
    g_free(name);
    if (!p->file || !gtk_widget_get_visible(panel) || !g_file_is_native(p->file)) return;
    p->pending = g_cancellable_new();
    GTask *task = g_task_new(panel,p->pending,preview_loaded,NULL);
    g_task_set_task_data(task,g_object_ref(p->file),g_object_unref);
    g_task_run_in_thread(task,read_preview);
    g_object_unref(task);
}

static void selection_changed(GtkWidget *view, GParamSpec *pspec, gpointer unused) {
    if (!gtk_widget_get_mapped(view)) return;
    GtkWidget *root = gtk_widget_get_toplevel(view);
    GtkWidget *panel = g_object_get_data(G_OBJECT(root),"files-preview");
    if (!panel) return;
    Preview *p = g_object_get_data(G_OBJECT(panel),"preview");
    GValue value = G_VALUE_INIT;
    g_object_get_property(G_OBJECT(view),"selected-files",&value);
    GList *files = G_VALUE_HOLDS_BOXED(&value) ? g_value_get_boxed(&value) : NULL;
    g_clear_object(&p->file);
    if (files && !files->next) p->file = thunarx_file_info_get_location(files->data);
    p->count = g_list_length(files);
    refresh_preview(panel);
    g_value_unset(&value);
}

static void preview_map(GtkWidget *view, gpointer unused) {
    selection_changed(view,NULL,NULL);
}

static void preview_destroy(GtkWidget *panel, Preview *p) {
    if (p->pending) g_cancellable_cancel(p->pending);
    g_clear_object(&p->pending);
    g_clear_object(&p->file);
    g_object_set_data(G_OBJECT(panel),"preview",NULL);
    g_free(p);
}

static void toggle_preview(GtkToggleButton *button, GtkWidget *panel) {
    gtk_widget_set_visible(panel,gtk_toggle_button_get_active(button));
    refresh_preview(panel);
}

static gboolean open_preview(Preview *p) {
    if (!p->file) return FALSE;
    g_autofree char *path = g_file_get_path(p->file);
    if (!path || !g_file_test(path,G_FILE_TEST_IS_REGULAR)) return FALSE;
    char *args[] = {"/usr/local/bin/fuyi-acciones","vista",path,NULL};
    if (g_spawn_async(NULL,args,NULL,0,NULL,NULL,NULL,NULL)) return TRUE;
    gtk_label_set_text(GTK_LABEL(p->details),"No se pudo abrir Vista rápida.");
    return FALSE;
}

static void copy_preview_path(GtkButton *button, Preview *p) {
    if (!p->file) return;
    g_autofree char *path = g_file_get_path(p->file);
    if (!path || !g_utf8_validate(path,-1,NULL)) {
        gtk_label_set_text(GTK_LABEL(p->details),"No se pudo copiar la ruta.");
        return;
    }
    GtkClipboard *clipboard = gtk_widget_get_clipboard(GTK_WIDGET(button),GDK_SELECTION_CLIPBOARD);
    gtk_clipboard_set_text(clipboard,path,-1);
    gtk_clipboard_store(clipboard);
    gtk_button_set_label(button,"Ruta copiada");
}

static gboolean quick_look(GtkWidget *root, GdkEventKey *event, GtkWidget *panel) {
    if (event->keyval != GDK_KEY_space || (event->state & gtk_accelerator_get_default_mod_mask()))
        return FALSE;
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(root));
    if (!focus || GTK_IS_EDITABLE(focus) || GTK_IS_BUTTON(focus)) return FALSE;
    Preview *p = g_object_get_data(G_OBJECT(panel),"preview");
    if (!p || !p->file) return FALSE;
    if (!g_file_is_native(p->file)) return FALSE;
    if (gtk_widget_get_visible(panel) && !p->pending && !gtk_widget_get_sensitive(p->open)) return FALSE;
    return open_preview(p);
}

static void install_preview(GtkWidget *root, GtkWidget *body, GtkWidget *bar) {
    if (!thunarx_file_info_get_location) return;
    if (!GTK_IS_GRID(body)) return;
    // Conservar la jerarquía de Thunar y el foco de la vista activa.
    GList *children = gtk_container_get_children(GTK_CONTAINER(body));
    GtkWidget *split = NULL;
    for (GList *it = children; it; it = it->next)
        if (GTK_IS_PANED(it->data)) split = it->data;
    g_list_free(children);
    if (!split) return;
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL,12);
    gtk_grid_attach_next_to(GTK_GRID(body),panel,split,GTK_POS_RIGHT,1,1);
    g_object_set_data(G_OBJECT(root),"files-preview",panel);
    g_signal_connect_object(root,"key-press-event",G_CALLBACK(quick_look),panel,0);
    Preview *p = g_new0(Preview,1);
    g_object_set_data(G_OBJECT(panel),"preview",p);
    g_signal_connect(panel,"destroy",G_CALLBACK(preview_destroy),p);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel),"files-preview");
    p->image = gtk_image_new();
    gtk_widget_set_size_request(p->image,196,190);
    gtk_box_pack_start(GTK_BOX(panel),p->image,FALSE,FALSE,0);
    p->title = gtk_label_new(NULL);
    p->details = gtk_label_new(NULL);
    GtkWidget *labels[] = {p->title,p->details};
    for (int i=0;i<2;i++) {
        GtkLabel *label = GTK_LABEL(labels[i]);
        gtk_label_set_max_width_chars(label,21);
        gtk_label_set_line_wrap(label,TRUE);
        gtk_label_set_line_wrap_mode(label,PANGO_WRAP_WORD_CHAR);
        gtk_label_set_lines(label, i ? 6 : 2);
        gtk_label_set_ellipsize(label,PANGO_ELLIPSIZE_END);
        gtk_label_set_justify(label,GTK_JUSTIFY_CENTER);
        gtk_box_pack_start(GTK_BOX(panel),labels[i],FALSE,FALSE,0);
    }
    gtk_style_context_add_class(gtk_widget_get_style_context(p->title),"preview-name");
    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_VERTICAL,6);
    gtk_box_pack_start(GTK_BOX(panel),actions,FALSE,FALSE,0);
    p->open = gtk_button_new_with_label("Vista rápida");
    p->copy = gtk_button_new_with_label("Copiar ruta");
    gtk_container_add(GTK_CONTAINER(actions),p->open);
    gtk_container_add(GTK_CONTAINER(actions),p->copy);
    gtk_widget_set_sensitive(p->open,FALSE);
    gtk_widget_set_sensitive(p->copy,FALSE);
    g_signal_connect_swapped(p->open,"clicked",G_CALLBACK(open_preview),p);
    g_signal_connect(p->copy,"clicked",G_CALLBACK(copy_preview_path),p);
    GtkWidget *toggle = gtk_toggle_button_new();
    gtk_button_set_image(GTK_BUTTON(toggle),gtk_image_new_from_icon_name("view-reveal-symbolic",GTK_ICON_SIZE_MENU));
    describe(toggle,"Mostrar u ocultar vista previa");
    gtk_box_pack_end(GTK_BOX(bar),toggle,FALSE,FALSE,0);
    gtk_widget_set_valign(toggle,GTK_ALIGN_CENTER);
    gtk_widget_show_all(toggle);
    gtk_widget_show_all(panel);
    gtk_widget_set_no_show_all(panel,TRUE);
    g_signal_connect_object(toggle,"toggled",G_CALLBACK(toggle_preview),panel,0);
    GdkWindow *native = gtk_widget_get_window(root);
    GdkMonitor *monitor = native ? gdk_display_get_monitor_at_window(gtk_widget_get_display(root),native) : NULL;
    GdkRectangle area;
    if (monitor) gdk_monitor_get_workarea(monitor,&area);
    if (monitor && area.width < 940)
        gtk_widget_hide(panel);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(toggle),TRUE);
}
