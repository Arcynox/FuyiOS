#pragma once
#include "acciones.hpp"
#include <fstream>
#include <cmath>

namespace acciones {
struct Vista {
    string path, content;
    Pix pix{nullptr, g_object_unref};
    bool plain = false;
    double zoom = 0;
    W canvas = nullptr, viewport, tools;
    unique_ptr<cairo_surface_t,decltype(&cairo_surface_destroy)> surface{nullptr,cairo_surface_destroy};
    string info;

    void copyPath() {
        if (!g_utf8_validate(path.c_str(),-1,nullptr)) {
            text(status,"La ruta contiene caracteres que no se pueden copiar.");
            return;
        }
        auto clipboard=gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
        gtk_clipboard_set_text(clipboard,path.c_str(),-1);
        gtk_clipboard_store(clipboard);
        text(status,"Ruta copiada");
    }
    void showFolder() {
        string folder=fs::path(path).parent_path().string();
        if (!g_file_test(folder.c_str(),G_FILE_TEST_IS_DIR)) {
            text(status,"La carpeta ya no está disponible.");
            return;
        }
        start("thunar -- "+take(g_shell_quote(folder.c_str())));
    }
    void dimensions() {
        int w=gdk_pixbuf_get_width(pix.get()), h=gdk_pixbuf_get_height(pix.get());
        // Evitar duplicar en memoria las fotos grandes.
        surface.reset(int64_t(w)*h<=8000000 ? gdk_cairo_surface_create_from_pixbuf(pix.get(),1,nullptr) : nullptr);
        text(status,to_string(w)+" × "+to_string(h)+" px   ·   "+info);
    }

    void layout() {
        int w = gdk_pixbuf_get_width(pix.get()), h = gdk_pixbuf_get_height(pix.get());
        gtk_widget_set_size_request(canvas, zoom ? int(w*zoom) : 1, zoom ? int(h*zoom) : 1);
        gtk_widget_queue_draw(canvas);
    }
    double scale() const {
        if (zoom) return zoom;
        return min({1., double(gtk_widget_get_allocated_width(canvas))/gdk_pixbuf_get_width(pix.get()),
                    double(gtk_widget_get_allocated_height(canvas))/gdk_pixbuf_get_height(pix.get())});
    }
    void magnify(double factor) {
        double next = factor ? clamp(scale()*factor, .01, 4.) : 0;
        if (next==zoom && factor) return;
        zoom=next;
        layout();
    }
    void loaded() {
        auto action=[this](const char *icon,const char *name,Fn fn) {
            auto b=add(tools,gtk_button_new_from_icon_name(icon,GTK_ICON_SIZE_BUTTON));
            describe(b,name);
            on(b,"clicked",fn);
        };
        action("folder-open-symbolic","Abrir carpeta",[this]{showFolder();});
        action("edit-copy-symbolic","Copiar ruta · Ctrl + Shift + C",[this]{copyPath();});
        gtk_widget_show_all(tools);
        if (plain) {
            W view = gtk_text_view_new();
            gtk_text_view_set_editable(GTK_TEXT_VIEW(view),false);
            gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view),false);
            gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view),GTK_WRAP_WORD_CHAR);
            gtk_text_view_set_left_margin(GTK_TEXT_VIEW(view),20);
            gtk_text_view_set_top_margin(GTK_TEXT_VIEW(view),16);
            gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(view)),content.c_str(),-1);
            gtk_container_add(GTK_CONTAINER(viewport),view);
            gtk_widget_show_all(viewport);
            text(status,info);
            return;
        }
        if (!pix) {
            text(status,"No se pudo mostrar el archivo. Probá con una imagen o un texto local.");
            return;
        }
        dimensions();
        canvas = gtk_drawing_area_new();
        gtk_container_add(GTK_CONTAINER(viewport),canvas);
        g_signal_connect(canvas,"draw",G_CALLBACK(+[](W w,cairo_t *cr,gpointer data)->gboolean {
            auto &v = *static_cast<Vista *>(data);
            double z = v.scale();
            cairo_translate(cr,(gtk_widget_get_allocated_width(w)-z*gdk_pixbuf_get_width(v.pix.get()))/2,
                            (gtk_widget_get_allocated_height(w)-z*gdk_pixbuf_get_height(v.pix.get()))/2);
            cairo_scale(cr,z,z);
            if (v.surface) cairo_set_source_surface(cr,v.surface.get(),0,0);
            else {
                // Con fotos grandes, convertir solo el área expuesta más el
                // margen que usa la interpolación al desplazar la imagen.
                double x1; double y1; double x2; double y2;
                cairo_clip_extents(cr,&x1,&y1,&x2,&y2);
                int x=max(0,int(floor(x1))-2);
                int y=max(0,int(floor(y1))-2);
                int right=min(gdk_pixbuf_get_width(v.pix.get()),int(ceil(x2))+2);
                int bottom=min(gdk_pixbuf_get_height(v.pix.get()),int(ceil(y2))+2);
                if (right<=x || bottom<=y) return true;
                Pix crop(gdk_pixbuf_new_subpixbuf(v.pix.get(),x,y,right-x,bottom-y),g_object_unref);
                gdk_cairo_set_source_pixbuf(cr,crop.get(),x,y);
            }
            cairo_paint(cr);
            return true;
        }),this);
        g_signal_connect(canvas,"scroll-event",G_CALLBACK(+[](W,GdkEventScroll *e,gpointer data)->gboolean {
            if (!(e->state&GDK_CONTROL_MASK)) return false;
            double dy=0; double dx=0;
            if (!gdk_event_get_scroll_deltas(reinterpret_cast<GdkEvent *>(e),&dx,&dy))
                dy=e->direction==GDK_SCROLL_UP ? -1 : e->direction==GDK_SCROLL_DOWN ? 1 : 0;
            if (!dy) return false;
            static_cast<Vista *>(data)->magnify(std::pow(1.25,clamp(-dy,-1.,1.)));
            return true;
        }),this);
        gtk_widget_add_events(canvas,GDK_SCROLL_MASK|GDK_SMOOTH_SCROLL_MASK);
        add(tools,button("−",[this]{ magnify(.8); }));
        add(tools,button("Ajustar",[this]{ magnify(0); }));
        add(tools,button("+",[this]{ magnify(1.25); }));
        add(tools,button("Girar",[this]{
            auto rotated = gdk_pixbuf_rotate_simple(pix.get(),GDK_PIXBUF_ROTATE_CLOCKWISE);
            if (rotated) { pix.reset(rotated); dimensions(); magnify(0); }
        }));
        add(tools,box(),true);
        for (string mode : {"reducir","convertir"})
            add(tools,button(mode == "reducir" ? "Reducir peso…" : "Convertir…",[this,mode]{
                start("fuyi-acciones " + mode + " " + take(g_shell_quote(path.c_str())));
            }));
        gtk_widget_show_all(viewport);
        gtk_widget_show_all(tools);
    }
};

inline void preview(string path) {
    window("Vista rápida",920,680,true);
    gtk_container_set_border_width(GTK_CONTAINER(body),16);
    auto name = add(body,label(take(g_filename_display_basename(path.c_str())),true));
    reserve_controls(name);
    gtk_label_set_ellipsize(GTK_LABEL(name),PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_single_line_mode(GTK_LABEL(name),true);
    auto v = new Vista;
    v->path = take(g_canonicalize_filename(path.c_str(),nullptr));
    v->viewport = add(body,gtk_scrolled_window_new(nullptr,nullptr),true);
    style(v->viewport,"quick-canvas");
    v->tools = add(body,box(false,6));
    gtk_widget_set_halign(status,GTK_ALIGN_CENTER);
    gtk_widget_set_margin_bottom(status,12);
    style(status,"dim-label");
    text(status,"Cargando…");
    g_signal_connect(win,"key-press-event",G_CALLBACK(+[](W w,GdkEventKey *e,gpointer data)->gboolean {
        auto v = static_cast<Vista *>(data);
        auto mods=e->state & gtk_accelerator_get_default_mod_mask();
        if (mods==(GDK_CONTROL_MASK|GDK_SHIFT_MASK) && gdk_keyval_to_lower(e->keyval)==GDK_KEY_c)
            v->copyPath();
        else if (e->keyval == GDK_KEY_Escape || (e->keyval == GDK_KEY_space &&
                 !GTK_IS_BUTTON(gtk_window_get_focus(GTK_WINDOW(w)))))
            gtk_window_close(GTK_WINDOW(w));
        else if (v->canvas && mods==GDK_CONTROL_MASK && e->keyval==GDK_KEY_0) v->magnify(0);
        else if (v->canvas && mods==GDK_CONTROL_MASK && e->keyval==GDK_KEY_1) {
            v->zoom=1; v->layout();
        }
        else if (v->canvas && (e->keyval == GDK_KEY_plus || e->keyval == GDK_KEY_equal)) v->magnify(1.25);
        else if (v->canvas && e->keyval == GDK_KEY_minus) v->magnify(.8);
        else return false;
        return true;
    }),v);
    auto task = g_task_new(win,nullptr,[](GObject *root,GAsyncResult *res,gpointer) {
        auto v = static_cast<Vista *>(g_task_propagate_pointer(G_TASK(res),nullptr));
        if (!gtk_widget_get_visible(GTK_WIDGET(root))) { delete v; return; }
        g_object_set_data_full(root,"vista",v,[](gpointer p){ delete static_cast<Vista *>(p); });
        v->loaded();
    },nullptr);
    g_task_set_task_data(task,v,nullptr);
    g_task_run_in_thread(task,[](GTask *task,gpointer,gpointer data,GCancellable *) {
        auto v = static_cast<Vista *>(data);
        std::error_code ec;
        if (fs::is_regular_file(v->path,ec)) {
            auto bytes=fs::file_size(v->path,ec);
            v->info=ec ? "" : take(g_format_size(bytes));
            v->pix = Job{{v->path},"","",""}.readImage();
            if (!v->pix) {
                std::ifstream file(v->path,std::ios::binary);
                string sample(262144,0);
                file.read(sample.data(),sample.size());
                sample.resize(file.gcount());
                if (sample.size() == 262144) {
                    const char *end = nullptr;
                    if (!g_utf8_validate(sample.data(),sample.size(),&end) && sample.data()+sample.size()-end < 4)
                        sample.resize(end-sample.data());
                }
                if (file.is_open() && sample.find('\0') == string::npos &&
                    g_utf8_validate(sample.data(),sample.size(),nullptr)) {
                    if (!ec && bytes>262144) v->info+=" · Primeros 256 KiB";
                    v->plain = true;
                    v->content = std::move(sample);
                }
            }
        }
        g_task_return_pointer(task,v,[](gpointer p){delete static_cast<Vista *>(p);});
    });
    g_object_unref(task);
}
} // namespace acciones
