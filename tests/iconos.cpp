#include "../live/native/iconos.hpp"
#include <cassert>

int main() {
    using namespace iconos;
    auto dir = g_dir_make_tmp("fuyi-iconos-XXXXXX", nullptr);
    assert(dir);
    g_setenv("XDG_CONFIG_HOME", dir, true);
    assert(!fuyi_icon_path("../fuera"));
    assert(take(fuyi_icon_key("#11", nullptr)) == "harbour.apps");
    Ficha ficha{"harbour.apps", "Aplicaciones", "", ""};
    string archivo = string(dir) + "/prueba.png", detalle;
    auto fuente = imagen(gdk_pixbuf_new(GDK_COLORSPACE_RGB, false, 8, 64, 32));
    gdk_pixbuf_fill(fuente.get(), 0xff0000ff);
    assert(gdk_pixbuf_save(fuente.get(), archivo.c_str(), "png", nullptr, nullptr));
    auto nueva = importar(archivo, detalle);
    assert(nueva && gdk_pixbuf_get_height(nueva.get()) == 64);
    assert(gdk_pixbuf_get_pixels(nueva.get())[3] == 0);
    assert(aplicar(ficha, nueva));
    auto icono = imagen(fuyi_icon_custom("harbour.apps", 32));
    assert(icono && gdk_pixbuf_get_width(icono.get()) == 32);
    gdk_pixbuf_fill(nueva.get(), 0x0000ffff);
    assert(aplicar(ficha, nueva));
    auto previa = importar(ficha.anterior(), detalle);
    assert(previa && gdk_pixbuf_get_pixels(previa.get())[3] == 0);
    assert(aplicar(ficha, {}) && !ficha.cambiado());
    assert(aplicar(ficha, importar(ficha.anterior(), detalle)));
    assert(g_file_set_contents(archivo.c_str(), "error", -1, nullptr));
    assert(!importar(archivo, detalle));
    fs::remove_all(dir);
    g_free(dir);
}
