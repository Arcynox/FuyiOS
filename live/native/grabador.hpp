#pragma once
#include "escritorio.hpp"
#include "ui.hpp"
#include <future>

namespace creator {
inline string desktopUI(const Step &s,string &value) {
    if (s.kind=="bell") { gdk_display_beep(gdk_display_get_default()); return ""; }
    if (s.kind=="clip" || s.kind=="paste") {
        auto clipboard=gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
        if (s.kind=="clip") {
            gtk_clipboard_set_text(clipboard,s.option.c_str(),-1);
            gtk_clipboard_store(clipboard);
        } else {
            auto content=take(gtk_clipboard_wait_for_text(clipboard));
            if (content.empty() || content.size()>65536) return "El portapapeles no tiene texto de hasta 64 KiB.";
            value=content;
        }
        return "";
    }
    if (s.kind=="message" || s.kind=="prompt") {
        auto d=dialog("Creator","Continuar");
        add(modal_body(d),label(s.kind=="message"?s.option:s.extra));
        W input=nullptr;
        if (s.kind=="prompt") input=add(modal_body(d),entry("Tu respuesta"));
        bool ok=accept(d);
        if (input && ok) value=gtk_entry_get_text(GTK_ENTRY(input));
        gtk_widget_destroy(d);
        return ok?"":"Cancelado.";
    }
    if (s.kind!="window") return "El escritorio no admite este paso.";
    auto screen=gdk_screen_get_default();
    if (s.option=="position" || s.option=="size") {
        auto w=gdk_screen_get_active_window(screen);
        int x,y;
        if (!w || !point(s.extra,x,y)) { if(w)g_object_unref(w); return "No hay una ventana activa."; }
        if (s.option=="position") gdk_window_move(w,x,y);
        else gdk_window_resize(w,max(80,x),max(60,y));
        g_object_unref(w);
        return "";
    }
    auto windows=gdk_screen_get_window_stack(screen);
    string result="pending";
    for(auto l=g_list_last(windows);l;l=l->prev) {
        auto w=GDK_WINDOW(l->data);
        guchar *raw=nullptr;
        gint size=0;
        if (!gdk_property_get(w,gdk_atom_intern_static_string("_NET_WM_NAME"),
                gdk_atom_intern_static_string("UTF8_STRING"),0,4096,false,nullptr,nullptr,&size,&raw)) continue;
        string title(reinterpret_cast<char *>(raw),size);
        g_free(raw);
        if (norm(title).find(norm(s.extra))==string::npos) continue;
        result="";
        if (s.option=="focus") gdk_window_focus(w,GDK_CURRENT_TIME);
        if (s.option=="min") gdk_window_iconify(w);
        if (s.option=="max") gdk_window_maximize(w);
        if (s.option=="restore") { gdk_window_deiconify(w); gdk_window_unmaximize(w); }
        if (s.option=="close" && !requestClose(w)) result="No se pudo solicitar el cierre.";
        break;
    }
    g_list_free_full(windows,g_object_unref);
    return result;
}

// El hilo de trabajo espera la respuesta sin acceder a GTK.
inline string requestUI(const Step &s, string &value) {
    auto call=new packaged_task<string()>([&] { return desktopUI(s,value); });
    auto result=call->get_future();
    g_main_context_invoke(nullptr,[](gpointer data)->gboolean {
        unique_ptr<packaged_task<string()>> task(static_cast<packaged_task<string()> *>(data));
        (*task)();
        return G_SOURCE_REMOVE;
    },call);
    return result.get();
}

struct Overlay {
    Capture capture;
    W panel=nullptr, state=nullptr, pause=nullptr;
    guint timer=0;
    bool recording=false, paused=false, shortcuts=false;
    gint64 countdown=0;
    size_t shown=0, limit=maxSteps;
    vector<Step> events;
    Fn ready, stop;

    void close() {
        if (timer) { g_source_remove(timer); timer=0; }
        if (panel) { gtk_widget_destroy(panel); panel=nullptr; }
        capture=Capture();
    }
    bool start(bool record, bool keys, Fn begin, Fn end) {
        if (!capture.start(record)) { close(); return false; }
        recording=record; shortcuts=keys; paused=false; shown=0;
        ready=std::move(begin); stop=std::move(end);
        events.clear();
        panel=gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(panel),record?"Grabación de Creator":"Reproducción de Creator");
        gtk_window_set_decorated(GTK_WINDOW(panel),false);
        gtk_window_set_keep_above(GTK_WINDOW(panel),true);
        gtk_window_set_skip_taskbar_hint(GTK_WINDOW(panel),true);
        gtk_window_set_accept_focus(GTK_WINDOW(panel),false);
        gtk_window_stick(GTK_WINDOW(panel));
        gtk_window_move(GTK_WINDOW(panel),18,48);
        style(panel,"fuyi"); style(panel,"creator-strip");
        auto row=box(false,10,8);
        gtk_container_add(GTK_CONTAINER(panel),row);
        auto icon=add(row,gtk_image_new_from_icon_name(record?"media-record-symbolic":"media-playback-start-symbolic",GTK_ICON_SIZE_BUTTON));
        style(icon,record?"creator-red":"device-icon");
        state=add(row,label("Empieza en 3…",true));
        if (record) {
            pause=add(row,button("Pausar",[this] {
                paused=!paused;
                gtk_button_set_label(GTK_BUTTON(pause),paused?"Seguir":"Pausar");
                if (!countdown) updateLabel();
            }));
        }
        auto done=add(row,button(record?"Terminar · F8":"Detener · F8",[this] { cancel(); }));
        style(done,"destructive-action");
        g_signal_connect(panel,"delete-event",G_CALLBACK(+[](W,GdkEvent *,Overlay *p)->gboolean {
            p->cancel(); return true;
        }),this);
        gtk_widget_show_all(panel);
        gtk_widget_hide(win);
        countdown=g_get_monotonic_time()+3*G_USEC_PER_SEC;
        timer=g_timeout_add(16,[](gpointer data)->gboolean {
            auto p=static_cast<Overlay *>(data);
            return p->tick();
        },this);
        return true;
    }
    void cancel() {
        auto cb=stop;
        close();
        if (cb) cb();
    }
    void updateLabel() {
        shown=events.size();
        text(state,paused?"En pausa":recording?"Grabando · "+to_string(shown)+" / "+to_string(limit):"Ejecutando");
    }
    gboolean tick() {
        int x,y,w,h;
        gtk_window_get_position(GTK_WINDOW(panel),&x,&y);
        gtk_window_get_size(GTK_WINDOW(panel),&w,&h);
        if (!capture.poll(x,y,w,h,paused || countdown,shortcuts,events) || events.size()>=limit) {
            if (events.size()>limit) events.resize(limit);
            timer=0;
            cancel();
            return G_SOURCE_REMOVE;
        }
        if (countdown) {
            auto left=countdown-g_get_monotonic_time();
            if (left<=0) {
                countdown=0;
                updateLabel();
                if (ready) ready();
            } else {
                auto msg="Empieza en "+to_string(1+left/G_USEC_PER_SEC)+"…";
                if (msg!=gtk_label_get_text(GTK_LABEL(state))) text(state,msg);
            }
        } else if (recording && shown!=events.size()) updateLabel();
        return G_SOURCE_CONTINUE;
    }
};
} // namespace creator
