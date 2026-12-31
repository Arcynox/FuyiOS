#pragma once
#include "ui.hpp"

namespace consultas {
struct Resultado {
    string titulo, detalle, fuente;
    vector<double> serie;
};
inline J indice(J dato, size_t i = 0) {
    return json_object_is_type(dato, json_type_array) && i < json_object_array_length(dato)
               ? json_object_array_get_idx(dato, i)
               : nullptr;
}
inline bool numero(J v) {
    return (json_object_is_type(v, json_type_int) || json_object_is_type(v, json_type_double)) &&
           isfinite(json_object_get_double(v));
}
inline string decimal(double n, int cifras = 2) { return take(g_strdup_printf("%.*f", cifras, n)); }
inline string hora(int64_t t) {
    auto fecha = g_date_time_new_from_unix_local(t);
    if (!fecha)
        return "";
    auto texto = take(g_date_time_format(fecha, "%d/%m · %H:%M"));
    g_date_time_unref(fecha);
    return texto;
}
inline Resultado interpretar(string k, string q, J j) {
    Resultado error{"Sin datos", "Revisá la consulta y volvé a intentar.", "", {}};
    if (!j)
        return error;
    if (k == "translate") {
        string salida;
        for (size_t i = 0; auto fila = indice(indice(j), i); i++) {
            auto texto = indice(fila);
            if (json_object_is_type(texto, json_type_string))
                salida += str(texto);
        }
        if (salida.empty())
            return error;
        return {q, salida, "Google Traductor", {}};
    }
    if (k == "flight") {
        auto ac = get(j, "ac");
        if (!json_object_is_type(ac, json_type_array))
            return error;
        auto a = indice(ac);
        if (!a)
            return {
                "Sin señal ADS-B", "Probá el indicativo ICAO\no consultá los horarios.", "adsb.lol", {}};
        auto alt = get(a, "alt_baro"), vel = get(a, "gs"), lat = get(a, "lat"), lon = get(a, "lon");
        string detalle = str(alt) == "ground" ? "En tierra"
                         : numero(alt)        ? decimal(json_object_get_double(alt) * .3048, 0) + " m"
                                              : "Altitud sin datos";
        if (numero(vel))
            detalle += "   ·   " + decimal(json_object_get_double(vel) * 1.852, 0) + " km/h";
        if (numero(lat) && numero(lon))
            detalle += "\n" + decimal(json_object_get_double(lat), 3) + "°   " +
                       decimal(json_object_get_double(lon), 3) + "°";
        auto now = json_object_get_int64(get(j, "now"));
        if (now > 1000000000000LL)
            now /= 1000;
        return {trim(str(get(a, "flight"))) + "   " + str(get(a, "t")),
                detalle,
                "adsb.lol   " + (now ? hora(now) : ""),
                {}};
    }
    auto item = indice(get(get(j, "chart"), "result"));
    auto meta = get(item, "meta"), precio = get(meta, "regularMarketPrice");
    if (!numero(precio))
        return error;
    auto marca = json_object_get_int64(get(meta, "regularMarketTime"));
    Resultado r{str(get(meta, "symbol")),
                decimal(json_object_get_double(precio)) + " " + str(get(meta, "currency")),
                "Yahoo Finance   " + (marca ? hora(marca) : ""),
                {}};
    auto valores = get(indice(get(get(item, "indicators"), "quote")), "close");
    if (json_object_is_type(valores, json_type_array))
        for (size_t i = 0; i < json_object_array_length(valores); i++)
            if (numero(indice(valores, i)))
                r.serie.push_back(json_object_get_double(indice(valores, i)));
    return r;
}
inline string indicativo(string q) {
    static const map<string, string> aerolineas = {
        {"AR", "ARG"}, {"FO", "FBZ"}, {"JA", "JAT"}, {"LA", "LAN"}, {"AA", "AAL"},
        {"IB", "IBE"}, {"UA", "UAL"}, {"DL", "DAL"}, {"BA", "BAW"}, {"AF", "AFR"},
        {"LH", "DLH"}, {"AV", "AVA"}, {"CM", "CMP"}, {"UX", "AEA"}};
    auto it = aerolineas.find(q.substr(0, 2));
    if (q.size() > 2 && g_ascii_isdigit(q[2]) && it != aerolineas.end())
        return it->second + q.substr(2);
    return q;
}
} // namespace consultas
