// El flujo gráfico recibe respuestas de prueba sin invocar pkexec ni modificar APT.
#include "../live/native/drivers.hpp"
#include <cassert>
using namespace drivers;
int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    Center center;
    center.open(false);
    assert(!gtk_widget_get_sensitive(center.action));
    gtk_widget_show_all(win);
    center.devices = {{"Gráficos", "1002:1234", "AMD", "amdgpu", {"firmware-amd-graphics"}}};
    center.render(false);
    center.banner(State::checking, "Chequeando controladores…",
                  "Comparando el kernel, los controladores y el firmware con Debian.", "Chequeando…");
    assert(busy && !gtk_widget_get_sensitive(center.action));
    string token = "drivers-" + string(64, 'a');
    string baseReport = token + "\n=\tlinux-image-amd64\t6.12.117-1\n";
    string plan = baseReport + "firmware-amd-graphics\t1\t2\nlibexample\t-\t3\n";
    string current = baseReport + "=\tfirmware-amd-graphics\t2\n";
    center.finish(false, 0, plan);
    assert(!busy && !center.tick && center.token == token && center.showPackages);
    assert(center.state == State::available && center.changes.size() == 2);
    assert(gtk_widget_get_visible(center.retry));
    auto note = [&] { return center.deviceStatus(center.devices.front()); };
    assert(note() == "Actualización");
    gtk_button_clicked(GTK_BUTTON(center.toggle));
    assert(!center.showPackages);
    gtk_button_clicked(GTK_BUTTON(center.toggle));
    assert(center.showPackages);
    center.banner(State::installing, "Instalando y verificando…", "Mantené el equipo encendido y conectado.", "Instalando…");
    assert(busy);
    center.finish(true, 0, plan);
    assert(!busy && center.token.empty() && center.state == State::done);
    assert(note() == "Paquetes al día" && !gtk_widget_get_visible(center.retry));
    for (int code : {65, 66, 67, 68, 70, 126, 127}) {
        center.finish(false, code, "");
        assert(center.state == State::error && center.token.empty() && center.changes.empty());
        assert(gtk_widget_get_sensitive(center.action) && !center.showPackages);
        assert(note() == "Sin verificar");
    }
    for (string out : {string("drivers-incorrecto\n"), token + "\n", baseReport, current + "=\tfirmware-amd-graphics\t3\n"}) {
        center.finish(false, 0, out);
        assert(center.state == State::error);
    }
    center.finish(false, 0, plan);
    center.finish(true, 0, "");
    assert(center.state == State::error && !center.installed);
    center.finish(false, 0, current);
    assert(center.state == State::current && center.current.size() == 2);
    center.devices.front().driver.clear();
    center.finish(false, 0, current);
    assert(center.state == State::partial && note() == "Sin controlador");
    center.finish(false, 0, plan);
    center.finish(true, 0, plan);
    assert(center.state == State::partial && center.installed && note() == "Sin controlador");
    center.devices.front().driver = "amdgpu";
    center.finish(false, 0, baseReport + "?\tfirmware-amd-graphics\n");
    assert(center.state == State::partial && center.missing.size() == 1 && note() == "Sin verificar");
    center.finish(false, 0, token + "\n~\t6.12.117+deb13-amd64\t6.12.118-1\n=\tfirmware-amd-graphics\t2\n");
    assert(center.state == State::partial && !center.kernel.empty() && center.token.empty());
    center.devices.clear();
    center.finish(false, 0, baseReport);
    assert(center.state == State::partial);
    gtk_widget_destroy(win);
    cout << "Estados del Centro de controladores y verificación posterior a la instalación OK\n";
}
