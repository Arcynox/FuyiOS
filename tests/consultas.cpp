#include "../live/native/consultas.hpp"
#include <cassert>
using namespace consultas;

int main() {
    auto leer = [](string k, const char *json) {
        auto j = json_tokener_parse(json);
        auto r = interpretar(k, "texto", j);
        if (j)
            json_object_put(j);
        return r;
    };
    assert(leer("translate", R"([[["Buen "],["día"]]])").detalle == "Buen día");
    assert(leer("translate", "{}").titulo == "Sin datos");
    assert(indicativo("AR1302") == "ARG1302");
    assert(indicativo("ARG1302") == "ARG1302");
    assert(leer("flight", R"({"ac":[]})").titulo == "Sin señal ADS-B");
    assert(leer("flight", R"({"ac":[{"flight":"ARG123","alt_baro":"ground"}]})").detalle == "En tierra");
    assert(leer("flight", R"({"ac":[{"flight":"ARG123","alt_baro":10000}]})").detalle == "3048 m");
    auto precio = leer(
        "stock",
        R"({"chart":{"result":[{"meta":{"symbol":"TEST","regularMarketPrice":4,"currency":"USD"},"indicators":{"quote":[{"close":[2,null,4]}]}}]}})");
    assert(precio.serie.size() == 2 && precio.detalle == "4.00 USD");
    assert(leer("stock", R"({"chart":{"result":null}})").titulo == "Sin datos");
}
