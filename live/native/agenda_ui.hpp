#pragma once
#include "agenda.hpp"
#include "historial.hpp"
#include "ui.hpp"

namespace creator {
inline const List repeats{"Una vez","Todos los días","Semanal","Cada cierto tiempo","Al llegar un archivo"};
inline const List weekdays{"Lunes","Martes","Miércoles","Jueves","Viernes","Sábado","Domingo"};
inline string localTime(gint64 unixTime) {
    g_autoptr(GDateTime) dt = g_date_time_new_from_unix_local(unixTime);
    return dt ? take(g_date_time_format(dt,"%d/%m/%Y · %H:%M")) : "";
}

struct Planner {
    Calendar calendar;
    Library *library = nullptr;
    W tasks = nullptr, history = nullptr, scheduleButton = nullptr;
    bool healthy = true, launching = false;
    guint timer = 0;
    vector<GFileMonitor *> monitors;
    map<pair<string,string>, gint64> arrivals;
    ~Planner() {
        if (timer) g_source_remove(timer);
        disconnect();
    }
    void disconnect() {
        for (auto mon : monitors) {
            g_file_monitor_cancel(mon);
            g_object_unref(mon);
        }
        monitors.clear();
    }
    const Rule *lookup(string id) const {
        for (auto &r : library->rules) if (r.id == id) return &r;
        return nullptr;
    }
    void reloadLog() {
        if (!history) return;
        clear(history);
        History db;
        auto rows = db.rows();
        if (rows.empty()) {
            auto msg = db.db ? "Cuando ejecutes un flujo vas a ver el resultado acá." :
                               "No se pudo abrir el historial local.";
            style(add(history,label(msg)),"dim-label");
        }
        for (const auto &row : rows) {
            auto expander = add(history,gtk_expander_new(nullptr));
            auto head = box(false,10);
            auto icon = row[3]=="Listo" ? "emblem-ok-symbolic" : "dialog-warning-symbolic";
            add(head,gtk_image_new_from_icon_name(icon,GTK_ICON_SIZE_MENU));
            auto name = add(head,label(row[1]),true);
            gtk_label_set_ellipsize(GTK_LABEL(name),PANGO_ELLIPSIZE_END);
            style(add(head,label(row[0]+" · "+row[3])),"flow-detail");
            gtk_expander_set_label_widget(GTK_EXPANDER(expander),head);
            auto details = label(row[2]+" · "+row[4]+" ms\n"+row[5]);
            gtk_label_set_selectable(GTK_LABEL(details),true);
            gtk_widget_set_margin_start(details,30);
            gtk_container_add(GTK_CONTAINER(expander),details);
        }
        gtk_widget_show_all(history);
    }
    void exportLog() {
        auto d = gtk_file_chooser_dialog_new("Exportar historial",GTK_WINDOW(win),GTK_FILE_CHOOSER_ACTION_SAVE,
            "Cancelar",GTK_RESPONSE_CANCEL,"Exportar",GTK_RESPONSE_ACCEPT,nullptr);
        gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d),"Historial de Creator.csv");
        gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d),true);
        if (gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT) {
            auto path = take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d)));
            text(status,History().exportCsv(path) ? "Historial exportado." : "No se pudo guardar el historial.");
        }
        gtk_widget_destroy(d);
    }
    void launch(string id, List paths) {
        if (launching || busy) return;
        auto r = lookup(id);
        if (!r) return;
        auto binary = string("/usr/local/bin/fuyi-acciones");
        if (getenv("FUYI_DEMO") || smoke) binary = take(g_find_program_in_path("fuyi-acciones"));
        List args{binary,"programado",id};
        args.insert(args.end(),paths.begin(),paths.end());
        launching=true;
        run(args,[this,id](int code,string) {
            launching=false;
            auto rule = lookup(id);
            if (code<0 && rule) History().append(time(nullptr),rule->name,"Agenda","Error",0,"No se pudo iniciar Creator.");
            reloadLog();
        });
    }
    void watch(const Schedule &s) {
        g_autoptr(GFile) dir = g_file_new_for_path(s.inputs.front().c_str());
        auto mon = g_file_monitor_directory(dir,G_FILE_MONITOR_WATCH_MOVES,nullptr,nullptr);
        if (!mon) {
            text(status,"No se pudo observar la carpeta. Revisá la tarea.");
            return;
        }
        monitors.push_back(mon);
        g_object_set_data_full(G_OBJECT(mon),"task-id",g_strdup(s.id.c_str()),g_free);
        g_signal_connect(mon,"changed",G_CALLBACK(+[](GFileMonitor *m,GFile *file,GFile *other,
                                                    GFileMonitorEvent event,Planner *p) {
            auto target = event == G_FILE_MONITOR_EVENT_RENAMED ? other : file;
            if (!target) return;
            auto path = take(g_file_get_path(target));
            if (path.empty() || fs::path(path).filename().string()[0] == '.') return;
            auto id = static_cast<const char *>(g_object_get_data(G_OBJECT(m),"task-id"));
            auto key = make_pair(string(id),path);
            if (event == G_FILE_MONITOR_EVENT_CREATED || event == G_FILE_MONITOR_EVENT_MOVED_IN ||
                event == G_FILE_MONITOR_EVENT_RENAMED || p->arrivals.count(key))
                p->arrivals[key] = g_get_monotonic_time()+2*G_USEC_PER_SEC;
        }),this);
    }
    void reconnect() {
        disconnect();
        if (timer) { g_source_remove(timer); timer=0; }
        if (!calendar.active() || smoke) return;
        for (auto &s : calendar.tasks) if (s.enabled && s.mode=="watch") watch(s);
        timer = g_timeout_add_seconds(1,[](gpointer data)->gboolean {
            auto p = static_cast<Planner *>(data);
            p->tick(time(nullptr));
            if (!p->calendar.active()) { p->timer=0; return G_SOURCE_REMOVE; }
            return G_SOURCE_CONTINUE;
        },this);
    }
    void tick(gint64 now) {
        if (launching || busy || !healthy || (win && !gtk_widget_get_sensitive(win))) return;
        for (auto &s : calendar.tasks) {
            if (!s.enabled || s.mode=="watch" || now<s.due) continue;
            auto old = s;
            s.advance(now);
            if (!calendar.save()) {
                s=old;
                healthy=false;
                text(status,"La agenda se pausó porque no se pudo guardar.");
                return;
            }
            refresh();
            auto rule=lookup(old.flow);
            if (rule && rule->usesInput() && now-old.due>60) {
                History().append(now,rule->name,"Agenda","Omitido",0,"El escritorio no estaba disponible a la hora indicada.");
                reloadLog();
            } else launch(old.flow,old.inputs);
            return;
        }
        for (auto it=arrivals.begin();it!=arrivals.end();) {
            if (it->second>g_get_monotonic_time()) { ++it; continue; }
            auto key=it->first;
            it=arrivals.erase(it);
            for (auto &s : calendar.tasks) {
                if (s.id!=key.first || s.mode!="watch" || !s.enabled) continue;
                auto rule=lookup(s.flow);
                if (!rule || fs::path(key.second).parent_path()!=fs::path(s.inputs.front())) continue;
                g_autoptr(GFile) f=g_file_new_for_path(key.second.c_str());
                g_autoptr(GFileInfo) info=g_file_query_info(f,"standard::content-type,standard::type",
                    G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,nullptr,nullptr);
                if (!info || g_file_info_get_file_type(info)!=G_FILE_TYPE_REGULAR) continue;
                auto mime=g_file_info_get_content_type(info);
                if (!rule->matches(false,mime?mime:"")) continue;
                if (calendar.watchCycle(*library)) {
                    text(status,"Revisá las carpetas de salida. Hay un ciclo entre tareas de Agenda.");
                    return;
                }
                launch(s.flow,{key.second});
                return;
            }
        }
    }
    bool commit(Calendar next) {
        if (!healthy || !next.save()) { text(status,"No se pudo guardar la agenda."); return false; }
        calendar=std::move(next);
        reconnect();
        refresh();
        return true;
    }
    bool detach(string flow, bool erase) {
        auto next=calendar;
        bool touched=false;
        for (auto &s:next.tasks) if (s.flow==flow && (s.enabled || erase)) {
            s.enabled=false;
            touched=true;
        }
        if (!touched) return true;
        if (erase) next.tasks.erase(remove_if(next.tasks.begin(),next.tasks.end(),
            [&](auto &s){return s.flow==flow;}),next.tasks.end());
        return commit(std::move(next));
    }
    void refresh() {
        if (!tasks) return;
        clear(tasks);
        if (!healthy) add(tasks,label("No se pudo leer agenda.ini. Los horarios están pausados."));
        else if (calendar.tasks.empty())
            style(add(tasks,label("Guardá un flujo y elegí Programar para ejecutarlo automáticamente.")),"dim-label");
        for (size_t i=0;i<calendar.tasks.size();++i) {
            const auto s=calendar.tasks[i];
            auto r=lookup(s.flow);
            auto row=add(tasks,box(false,8));
            style(row,"settings-card");
            auto col=add(row,box(true,3),true);
            style(add(col,label(r?r->name:"Flujo no disponible")),"settings-title");
            string description=s.mode=="watch" ? "Carpeta · "+s.inputs.front() :
                s.mode=="interval" ? "Cada "+to_string(s.minutes)+" min" :
                s.mode=="weekly" ? weekdays[s.weekday-1] : s.mode=="once" ? "Una vez" : "Todos los días";
            if (!s.enabled) description+=s.mode=="once" && s.due<=time(nullptr)?" · Finalizada":" · En pausa";
            else if (s.mode!="watch") description+=" · "+localTime(s.due);
            style(add(col,label(description)),"flow-detail");
            auto edit=add(row,button("Editar",[this,s] { if(auto rule=lookup(s.flow)) configure(*rule,s); }));
            gtk_widget_set_sensitive(edit,r!=nullptr);
            auto toggle=add(row,button(s.enabled?"Pausar":"Reanudar",[this,s,i] {
                auto r=lookup(s.flow);
                if (!r) return;
                if (!s.enabled) { configure(*r,s); return; }
                auto next=calendar;
                next.tasks[i].enabled=false;
                commit(next);
            }));
            gtk_widget_set_sensitive(toggle,r!=nullptr);
            add(row,button("Quitar",[this,s] {
                if (!confirm("¿Quitar esta programación? El flujo se conserva.","Quitar",true)) return;
                auto next=calendar;
                next.tasks.erase(remove_if(next.tasks.begin(),next.tasks.end(),[&](auto &v){return v.id==s.id;}),next.tasks.end());
                commit(next);
            }));
        }
        gtk_widget_show_all(tasks);
    }
    void build(W parent, Library &lib, Fn create) {
        library=&lib;
        healthy=calendar.load();
        auto head=add(parent,box(false,10));
        style(add(head,label("Programaciones",true),true),"section");
        scheduleButton=add(head,button("Programar flujo…",create));
        style(scheduleButton,"modal-primary");
        tasks=add(parent,box(true,8));
        style(add(parent,label("Creator sigue activo al cerrar la ventana si hay tareas. Se ejecutan con tu sesión iniciada.")),"flow-detail");
        auto row=add(parent,box(false,8));
        style(add(row,label("Historial local",true),true),"section");
        add(row,button("Actualizar",[this] { reloadLog(); }));
        add(row,button("Exportar CSV…",[this] { exportLog(); }));
        add(row,button("Vaciar",[this] {
            if (!confirm("¿Borrar el historial de ejecución de Creator?","Borrar",true)) return;
            History h;
            if (h.db) sqlite3_exec(h.db,"DELETE FROM runs",nullptr,nullptr,nullptr);
            reloadLog();
        }));
        history=add(parent,box(true,8));
        refresh();
        reloadLog();
        reconnect();
    }

    void configure(Rule rule, Schedule task={}) {
        if (busy || !healthy) return;
        auto d=dialog("Programar flujo","Programar",rule.name);
        gtk_window_set_default_size(GTK_WINDOW(d),520,300);
        auto body=modal_body(d);
        auto boxrow=add(body,box(false,8));
        add(boxrow,label("Frecuencia"),true);
        bool edit=!task.id.empty();
        auto modes=repeats;
        if (!edit && (rule.desktopOnly() || rule.scope=="folder" ||
            none_of(rule.steps.begin(),rule.steps.end(),[](auto &step){return step.kind=="copy";}))) modes.pop_back();
        auto mode=add(boxrow,combo(modes,edit ? int(find(frequencies.begin(),frequencies.end(),task.mode)-frequencies.begin()):1));
        auto when=add(body,box(false,8));
        auto date=add(when,entry("AAAA-MM-DD"));
        gtk_entry_set_width_chars(GTK_ENTRY(date),11);
        g_autoptr(GDateTime) dt=g_date_time_new_from_unix_local(edit && task.due ? task.due : time(nullptr)+300);
        gtk_entry_set_text(GTK_ENTRY(date),take(g_date_time_format(dt,"%Y-%m-%d")).c_str());
        auto day=add(when,combo(weekdays,task.weekday-1));
        add(when,label("Hora local"),true);
        auto hour=add(when,gtk_spin_button_new_with_range(0,23,1));
        add(when,label("h"));
        auto minute=add(when,gtk_spin_button_new_with_range(0,59,1));
        add(when,label("min"));
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(hour),edit?task.hour:g_date_time_get_hour(dt));
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(minute),edit?task.minute:g_date_time_get_minute(dt));
        auto interval=add(body,box(false,8));
        add(interval,label("Intervalo en minutos"),true);
        auto minutes=add(interval,gtk_spin_button_new_with_range(1,10080,1));
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(minutes),task.minutes);
        auto inputs=add(body,box(false,10));
        auto hint=add(inputs,label(""),true);
        auto pick=add(inputs,button("Elegir…",[&] {
            bool folder=rule.scope=="folder" || selected(mode)==repeats[4];
            auto file=gtk_file_chooser_dialog_new("Elegí la entrada",GTK_WINDOW(d),folder?
                GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER:GTK_FILE_CHOOSER_ACTION_OPEN,
                "Cancelar",GTK_RESPONSE_CANCEL,"Elegir",GTK_RESPONSE_ACCEPT,nullptr);
            auto chooser=GTK_FILE_CHOOSER(file);
            gtk_file_chooser_set_local_only(chooser,true);
            gtk_file_chooser_set_select_multiple(chooser,!folder);
            if (gtk_dialog_run(GTK_DIALOG(file))==GTK_RESPONSE_ACCEPT) {
                auto paths=gtk_file_chooser_get_filenames(chooser);
                task.inputs.clear();
                for(auto l=paths;l;l=l->next) task.inputs.emplace_back(static_cast<char *>(l->data));
                g_slist_free_full(paths,g_free);
                if (!task.inputs.empty()) text(hint,task.inputs.size()==1 ? display(task.inputs[0]) : to_string(task.inputs.size())+" archivos");
            }
            gtk_widget_destroy(file);
        }));
        (void)pick;
        auto warning=add(body,label(rule.usesInput() ? "Va a controlar el escritorio activo. F8 detiene la reproducción." :
            "Los horarios usan la hora local. La sesión debe permanecer iniciada."));
        style(warning,"modal-hint");
        auto error=add(body,label(""));
        gtk_widget_show_all(body);
        for(auto w:{when,date,day,interval,inputs}) gtk_widget_set_no_show_all(w,true);
        auto update=[&] {
            int n=gtk_combo_box_get_active(GTK_COMBO_BOX(mode));
            gtk_widget_set_visible(when,n<3);
            gtk_widget_set_visible(date,n==0);
            gtk_widget_set_visible(day,n==2);
            gtk_widget_set_visible(interval,n==3);
            gtk_widget_set_visible(inputs,!rule.desktopOnly() || n==4);
            if (rule.usesInput()) text(warning,"Controla el escritorio activo. F8 detiene la reproducción. Se omiten los horarios con más de un minuto de atraso.");
            else if (rule.needsReview()) text(warning,"El flujo puede abrir programas o acceder a datos de tu sesión. Revisá sus pasos antes de programarlo.");
            text(hint,task.inputs.empty() ? (n==4?"Carpeta para observar":rule.scope=="folder"?"Carpeta de entrada":"Archivos de entrada") :
                task.inputs.size()==1?display(task.inputs.front()):to_string(task.inputs.size())+" archivos");
            text(error,"");
        };
        on(mode,"changed",[&] { task.inputs.clear(); update(); });
        update();
        while (accept(d)) {
            int n=gtk_combo_box_get_active(GTK_COMBO_BOX(mode));
            task.mode=frequencies[n];
            task.enabled=true;
            task.flow=rule.id;
            if (task.id.empty()) task.id=take(g_uuid_string_random());
            task.hour=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(hour));
            task.minute=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(minute));
            task.minutes=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(minutes));
            task.weekday=gtk_combo_box_get_active(GTK_COMBO_BOX(day))+1;
            auto now=time(nullptr);
            task.due=task.next(now);
            if (n==0) {
                int y,m,dayNum;
                auto v=value(date);
                if (v.size()==10 && sscanf(v.c_str(),"%4d-%2d-%2d",&y,&m,&dayNum)==3 &&
                    y>0 && m>0 && m<=12 && dayNum>0 && dayNum<=31 && g_date_valid_dmy(dayNum,GDateMonth(m),y)) {
                    g_autoptr(GDateTime) at=g_date_time_new_local(y,m,dayNum,task.hour,task.minute,0);
                    if (at) task.due=g_date_time_to_unix(at);
                }
                if (task.due<=now) { text(error,"Elegí una fecha y hora futuras. Usá AAAA-MM-DD."); continue; }
            }
            if (!rule.desktopOnly() && task.inputs.empty()) { text(error,"Elegí la entrada para ejecutar el flujo."); continue; }
            if (n==4) {
                auto copy=find_if(rule.steps.begin(),rule.steps.end(),[](auto &s){ return s.kind=="copy"; });
                if (rule.desktopOnly() || rule.scope=="folder" || task.inputs.empty() ||
                    copy==rule.steps.end() || !g_file_test(task.inputs.front().c_str(),G_FILE_TEST_IS_DIR)) {
                    text(error,"Usá un flujo para archivos con «Copiar a carpeta» y elegí qué carpeta observar."); continue;
                }
                std::error_code ec;
                bool recursive=fs::equivalent(copy->option,task.inputs.front(),ec) || ec;
                for (const auto &step:rule.steps)
                    if (step.writesData() && (fs::equivalent(step.extra,task.inputs.front(),ec) || ec)) recursive=true;
                if (recursive) {
                    text(error,"Elegí un destino existente diferente de la carpeta observada."); continue;
                }
            } else if (!rule.desktopOnly()) {
                bool valid=true;
                for (auto &p:task.inputs) {
                    g_autoptr(GFile) f=g_file_new_for_path(p.c_str());
                    g_autoptr(GFileInfo) info=g_file_query_info(f,"standard::content-type,standard::type",G_FILE_QUERY_INFO_NONE,nullptr,nullptr);
                    auto mime=info?g_file_info_get_content_type(info):nullptr;
                    if (!info || !rule.matches(g_file_info_get_file_type(info)==G_FILE_TYPE_DIRECTORY,mime?mime:"") ||
                        fs::path(p).parent_path()!=fs::path(task.inputs.front()).parent_path()) valid=false;
                }
                if (!valid) { text(error,"Elegí una selección compatible de la misma carpeta."); continue; }
            } else task.inputs.clear();
            auto next=calendar;
            if (edit) {
                for(auto &t:next.tasks) if (t.id==task.id) t=task;
            } else next.tasks.push_back(task);
            if (n==4 && next.watchCycle(*library)) {
                text(error,"La salida volvería a una carpeta de entrada. Elegí otro destino para evitar copias en bucle.");
                continue;
            }
            if (!commit(next)) { text(error,"No se pudo programar la tarea."); break; }
            text(status,"Programado · Consultá los horarios y resultados en Agenda.");
            break;
        }
        gtk_widget_destroy(d);
    }
};
} // namespace creator
