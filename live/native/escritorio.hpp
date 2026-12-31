#pragma once
#include "reglas.hpp"
#include <atomic>
#include <functional>
#include <map>
#include <memory>

struct _GdkWindow;
namespace creator {
bool requestClose(_GdkWindow *w);
struct Capture {
    struct Connection;
    std::unique_ptr<Connection> connection;
    Capture();
    Capture(Capture &&) noexcept;
    Capture &operator=(Capture &&) noexcept;
    ~Capture();
    bool start(bool record);
    // Solo durante una sesión visible. El editor pasa su rectángulo para excluir los controles.
    bool poll(int left, int top, int width, int height, bool paused, bool shortcuts, std::vector<Step> &events);
};

struct Desktop {
    std::map<string, string> vars;
    std::function<string(const Step &, string &)> ui;
    string expand(const string &value) const;
    string run(const Step &step, const List &files, std::atomic_bool &stop);
    string detail;
};
} // namespace creator
