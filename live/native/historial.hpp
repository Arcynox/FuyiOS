#pragma once
#include "reglas.hpp"
#include <sqlite3.h>

namespace creator {
// No se registra el contenido de archivos, portapapeles, teclas ni argumentos.
struct History {
    sqlite3 *db = nullptr;
    History() {
        string dir = string(g_get_user_state_dir()) + "/fuyi";
        if (g_mkdir_with_parents(dir.c_str(),0700)) return;
        if (sqlite3_open((dir+"/creator.db").c_str(), &db) != SQLITE_OK) {
            sqlite3_close(db);
            db = nullptr;
            return;
        }
        sqlite3_busy_timeout(db,1000);
        sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS runs (id INTEGER PRIMARY KEY, started INTEGER, name TEXT,"
            "source TEXT, state TEXT, duration INTEGER, steps TEXT)",nullptr,nullptr,nullptr);
    }
    ~History() { sqlite3_close(db); }
    void append(gint64 started, const string &name, const string &source, const string &state,
                gint64 duration, const string &steps) {
        if (!db) return;
        sqlite3_stmt *q = nullptr;
        if (sqlite3_prepare_v2(db,"INSERT INTO runs VALUES(NULL,?,?,?,?,?,?)",-1,&q,nullptr) != SQLITE_OK) return;
        sqlite3_bind_int64(q,1,started);
        sqlite3_bind_text(q,2,name.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(q,3,source.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(q,4,state.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int64(q,5,duration);
        sqlite3_bind_text(q,6,steps.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_step(q);
        sqlite3_finalize(q);
        sqlite3_exec(db,"DELETE FROM runs WHERE id <= (SELECT max(id)-500 FROM runs)",nullptr,nullptr,nullptr);
    }
    std::vector<List> rows() {
        std::vector<List> result;
        sqlite3_stmt *q = nullptr;
        if (!db || sqlite3_prepare_v2(db,"SELECT datetime(started,'unixepoch','localtime'),name,source,state,"
            "duration,steps FROM runs ORDER BY id DESC LIMIT 500",-1,&q,nullptr) != SQLITE_OK) return result;
        while (sqlite3_step(q)==SQLITE_ROW) {
            List row;
            for(int i=0;i<6;++i) {
                auto s = reinterpret_cast<const char *>(sqlite3_column_text(q,i));
                row.emplace_back(s ? s : "");
            }
            result.emplace_back(std::move(row));
        }
        sqlite3_finalize(q);
        return result;
    }
    bool exportCsv(const string &path) {
        if (!db) return false;
        string csv = "Fecha,Flujo,Origen,Estado,Milisegundos,Pasos\r\n";
        for (const auto &row : rows()) {
            for (auto &v : row) {
                csv += '"';
                if (!v.empty() && strchr("=+-@\t\r",v.front())) csv += "'";
                for (char c : v) { if (c=='"') csv += '"'; csv += c; }
                csv += "\",";
            }
            csv.pop_back();
            csv += "\r\n";
        }
        return g_file_set_contents(path.c_str(),csv.data(),csv.size(),nullptr);
    }
};
} // namespace creator
