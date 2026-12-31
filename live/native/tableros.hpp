#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <glib.h>
#include <string>

struct Mosaico {
    std::array<int, 9> piezas{0, 1, 2, 3, 4, 5, 6, 7, 8};
    int hueco = 8, pasos = 0;
    bool completo() const { return std::is_sorted(piezas.begin(), piezas.end()); }
    void mover(int i) {
        if (i >= 0 && i < 9 && std::abs(i % 3 - hueco % 3) + std::abs(i / 3 - hueco / 3) == 1) {
            std::swap(piezas[i], piezas[hueco]);
            hueco = i;
            pasos++;
        }
    }
    Mosaico() {
        // Sólo movimientos legales para que siempre exista solución.
        do {
            for (int i = 0; i < 400; i++)
                mover(g_random_int_range(0, 9));
        } while (completo());
        pasos = 0;
    }
};

struct Minas {
    bool mina[25]{}, abierta[25]{}, marca[25]{};
    bool banderas = false, perdida = false;
    int faltan = 20, libres = 5;
    bool fin() const { return perdida || !faltan; }
    bool cerca(int a, int b) const {
        return std::abs(a / 5 - b / 5) <= 1 && std::abs(a % 5 - b % 5) <= 1;
    }
    int vecinas(int i) const {
        int n = 0;
        for (int j = 0; j < 25; j++)
            n += mina[j] && cerca(i, j);
        return n;
    }
    void tocar(int i) {
        if (i < 0 || i >= 25 || fin() || abierta[i])
            return;
        if (banderas) {
            if (marca[i] || libres) {
                libres += marca[i] ? 1 : -1;
                marca[i] = !marca[i];
            }
            return;
        }
        if (marca[i])
            return;
        if (faltan == 20) {
            for (int n = 0; n < 5;) {
                int j = g_random_int_range(0, 25);
                if (!cerca(i, j) && !mina[j]) {
                    mina[j] = true;
                    n++;
                }
            }
        }
        if (mina[i]) {
            perdida = true;
            return;
        }
        abierta[i] = true;
        faltan--;
        if (!vecinas(i))
            for (int j = 0; j < 25; j++)
                if (cerca(i, j))
                    tocar(j);
    }
};

struct Cuenta {
    std::string visor = "0", op;
    double previo = 0;
    bool nuevo = true;
    void pulsar(std::string tecla) {
        if (tecla == "AC" || visor == "Error") {
            *this = Cuenta{};
            if (tecla == "AC")
                return;
        }
        if (tecla == "." || g_ascii_isdigit(tecla[0])) {
            if (nuevo)
                visor = "0";
            nuevo = false;
            if (tecla == "." && visor.find('.') != std::string::npos)
                return;
            if (visor == "0" && tecla != ".")
                visor.clear();
            if (visor.size() < 12)
                visor += tecla;
            return;
        }
        if (nuevo && !op.empty()) {
            if (tecla != "=")
                op = tecla;
            return;
        }
        double x = g_ascii_strtod(visor.c_str(), nullptr);
        if (op == "+")
            x = previo + x;
        if (op == "−")
            x = previo - x;
        if (op == "×")
            x = previo * x;
        if (op == "÷")
            x = x ? previo / x : NAN;
        char buf[G_ASCII_DTOSTR_BUF_SIZE];
        visor = std::isfinite(x) ? g_ascii_formatd(buf, sizeof buf, "%.10g", x) : "Error";
        previo = x;
        nuevo = true;
        op = tecla == "=" ? "" : tecla;
    }
};
