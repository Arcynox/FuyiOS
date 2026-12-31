#include "../live/native/tableros.hpp"
#include <cassert>

int main() {
    g_random_set_seed(42);
    for (int i = 0; i < 25; i++) {
        Minas m;
        m.tocar(i);
        assert(!m.perdida && m.abierta[i] && !m.vecinas(i));
        assert(std::count(m.mina, m.mina + 25, true) == 5);
        for (int j = 0; j < 25; j++)
            if (!m.mina[j])
                m.tocar(j);
        assert(m.fin() && !m.perdida);
    }
    Minas m;
    m.banderas = true;
    m.tocar(1);
    assert(m.libres == 4 && m.marca[1]);
    m.banderas = false;
    m.tocar(1);
    assert(!m.abierta[1]);
    Mosaico p;
    assert(!p.completo());
    auto original = p.piezas;
    int h = p.hueco;
    p.mover(h % 3 == 0 ? h + 1 : h - 1);
    p.mover(h);
    assert(p.piezas == original && p.pasos == 2);
    Cuenta c;
    for (auto k : {"1", ".", "5", "×", "2", "="})
        c.pulsar(k);
    assert(c.visor == "3");
    for (auto k : {"÷", "0", "="})
        c.pulsar(k);
    assert(c.visor == "Error");
    c.pulsar("8");
    assert(c.visor == "8");
}
