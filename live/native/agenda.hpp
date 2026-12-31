#pragma once
#include "reglas.hpp"
#include <map>

namespace creator {
inline const List frequencies{"once","daily","weekly","interval","watch"};
struct Schedule {
    string id, flow, mode;
    List inputs;
    gint64 due = 0;
    int minutes = 15, hour = 9, minute = 0, weekday = 1;
    bool enabled = true;

    bool valid() const {
        return g_uuid_string_is_valid(id.c_str()) && g_uuid_string_is_valid(flow.c_str()) &&
            includes(frequencies,mode) && minutes >= 1 && minutes <= 10080 &&
            hour >= 0 && hour < 24 && minute >= 0 && minute < 60 && weekday >= 1 && weekday <= 7 &&
            (mode == "watch" ? inputs.size() == 1 : due > 0) &&
            std::all_of(inputs.begin(),inputs.end(),[](auto &s){return g_path_is_absolute(s.c_str());});
    }
    gint64 next(gint64 now) const {
        if (mode == "interval") return now+minutes*60;
        if (mode == "watch" || mode == "once") return 0;
        g_autoptr(GDateTime) local = g_date_time_new_from_unix_local(now);
        if (!local) return 0;
        for (int n=0; n<=8; ++n) {
            g_autoptr(GDateTime) day = g_date_time_add_days(local,n);
            if (mode=="weekly" && g_date_time_get_day_of_week(day) != weekday) continue;
            g_autoptr(GDateTime) at = g_date_time_new_local(g_date_time_get_year(day),g_date_time_get_month(day),
                g_date_time_get_day_of_month(day),hour,minute,0);
            if (at && g_date_time_to_unix(at)>now) return g_date_time_to_unix(at);
        }
        return 0;
    }
    void advance(gint64 now) {
        if (mode=="once") enabled=false;
        else due=next(now);
    }
};

struct Calendar {
    std::vector<Schedule> tasks;
    string file = string(g_get_user_config_dir()) + "/fuyi/agenda.ini";

    // Una cadena de observadores puede reutilizar salidas, pero no volver a su
    // origen. Identificar los directorios por dispositivo e inodo incluye alias.
    bool watchCycle(const Library &library) const {
        using Directory = std::pair<dev_t,ino_t>;
        std::map<Directory,std::vector<Directory>> edges;
        std::map<Directory,size_t> incoming;
        auto directory=[](const string &path, Directory &key) {
            GStatBuf st;
            if (g_stat(path.c_str(),&st) || !S_ISDIR(st.st_mode)) return false;
            key={st.st_dev,st.st_ino};
            return true;
        };
        for (auto &task:tasks) {
            Directory from;
            if (!task.enabled || task.mode!="watch" || task.inputs.empty() ||
                !directory(task.inputs.front(),from)) continue;
            auto rule=std::find_if(library.rules.begin(),library.rules.end(),
                [&](auto &r){return r.id==task.flow;});
            if (rule==library.rules.end()) continue;
            incoming.try_emplace(from,0);
            for (auto &s:rule->steps) {
                if (s.kind!="copy" && !s.writesData()) continue;
                Directory to;
                if (!directory(s.kind=="copy"?s.option:s.extra,to)) continue;
                edges[from].push_back(to);
                ++incoming[to];
            }
        }
        std::vector<Directory> ready;
        for (auto &[dir,count]:incoming) if (!count) ready.push_back(dir);
        for (size_t i=0;i<ready.size();++i)
            for (auto &to:edges[ready[i]]) if (!--incoming[to]) ready.push_back(to);
        return ready.size()!=incoming.size();
    }

    bool load() {
        g_autoptr(GKeyFile) ini = g_key_file_new();
        g_autoptr(GError) error = nullptr;
        tasks.clear();
        if (!g_key_file_load_from_file(ini,file.c_str(),G_KEY_FILE_NONE,&error))
            return g_error_matches(error,G_FILE_ERROR,G_FILE_ERROR_NOENT);
        g_auto(GStrv) groups = g_key_file_get_groups(ini,nullptr);
        std::vector<Schedule> parsed;
        for (auto p=groups; *p; ++p) {
            Schedule s;
            s.id = *p;
            g_autofree char *flow = g_key_file_get_string(ini,*p,"flow",nullptr);
            g_autofree char *mode = g_key_file_get_string(ini,*p,"mode",nullptr);
            if (!flow || !mode) return false;
            s.flow=flow; s.mode=mode;
            s.enabled=g_key_file_get_boolean(ini,*p,"enabled",nullptr);
            s.due=g_key_file_get_int64(ini,*p,"due",nullptr);
            s.hour=g_key_file_get_integer(ini,*p,"hour",nullptr);
            s.minute=g_key_file_get_integer(ini,*p,"minute",nullptr);
            s.minutes=g_key_file_get_integer(ini,*p,"minutes",nullptr);
            s.weekday=g_key_file_get_integer(ini,*p,"weekday",nullptr);
            g_auto(GStrv) paths = g_key_file_get_string_list(ini,*p,"inputs",nullptr,nullptr);
            for (auto q=paths; q && *q; ++q) s.inputs.emplace_back(*q);
            if (!s.valid()) return false;
            parsed.push_back(s);
        }
        tasks.swap(parsed);
        return true;
    }
    bool save() const {
        g_autoptr(GKeyFile) ini = g_key_file_new();
        for (auto &s : tasks) {
            if (!s.valid()) return false;
            auto id=s.id.c_str();
            g_key_file_set_string(ini,id,"flow",s.flow.c_str());
            g_key_file_set_string(ini,id,"mode",s.mode.c_str());
            g_key_file_set_boolean(ini,id,"enabled",s.enabled);
            g_key_file_set_int64(ini,id,"due",s.due);
            g_key_file_set_integer(ini,id,"hour",s.hour);
            g_key_file_set_integer(ini,id,"minute",s.minute);
            g_key_file_set_integer(ini,id,"minutes",s.minutes);
            g_key_file_set_integer(ini,id,"weekday",s.weekday);
            std::vector<const char *> paths;
            for (auto &path : s.inputs) paths.push_back(path.c_str());
            if (!paths.empty()) g_key_file_set_string_list(ini,id,"inputs",paths.data(),paths.size());
        }
        return g_key_file_save_to_file(ini,file.c_str(),nullptr);
    }
    bool active() const {
        return std::any_of(tasks.begin(),tasks.end(),[](auto &s){ return s.enabled; });
    }
};
} // namespace creator
