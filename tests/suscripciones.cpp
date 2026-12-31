#include "../live/native/suscripciones.hpp"
#include <cassert>

int main() {
    using namespace cobros;
    assert(importe("12,99") == 1299 && importe("0.1") == 10 && importe("7") == 700);
    for (auto s : {"", "-1", "0", "1.234", "1,2,3", "2e3", "9999999999"})
        assert(!importe(s));
    conf = take(g_dir_make_tmp("fuyi-cobros-XXXXXX", nullptr)) + "/";
    assert(conf != "/");
    assert(guardar({{"A", "ARS", 31, 1234, true, "ayer"}, {"B", "USD", 5, 900, false, ""},
                    {"C", "ARS", 28, 1, true, ""}}));
    cargar();
    assert(legible && planes.size() == 3 && !planes[1].avisar && planes[0].ultimo == "ayer");
    assert(planes[0].vence(2024, 2) == 29 && planes[0].vence(2025, 2) == 28);
    assert(planes[0].vence(2025, 3) == 31 && planes[0].vence(2025, 4) == 30);
    assert(total(orden(2026, 12, 5)) == "ARS 12,35   ·   USD 9,00");
    assert(total(orden(2026, 12, 29)) == "ARS 12,34");
    assert(orden(2026, 12, 1).front() == 1);
    ofstream(archivo()) << "incompleto";
    cargar();
    assert(!legible && !guardar({}) && readfile(archivo()) == "incompleto");
    fs::remove(archivo());
    fs::remove(conf);
}
