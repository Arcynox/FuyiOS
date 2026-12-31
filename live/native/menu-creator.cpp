#include <gtk/gtk.h>
// ThunarX 4.18 no declara el enlace C de todas las funciones de registro.
extern "C" {
#include <thunarx/thunarx.h>
}
#include "reglas.hpp"

namespace {
using namespace creator;
struct FuyiMenu { GObject parent; };
struct FuyiMenuClass { GObjectClass parent; };

void launch(ThunarxMenuItem *, gpointer data) {
    auto &args = *static_cast<List *>(data);
    std::vector<char *> argv;
    for (auto &s : args) argv.push_back(s.data());
    argv.push_back(nullptr);
    g_autoptr(GError) error = nullptr;
    if (!g_spawn_async(nullptr, argv.data(), nullptr, G_SPAWN_DEFAULT, nullptr, nullptr, nullptr, &error)) {
        auto d = gtk_message_dialog_new(nullptr, GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_ERROR,
                                        GTK_BUTTONS_CLOSE, "No se pudo iniciar Creator. %s", error->message);
        g_signal_connect_swapped(d, "response", G_CALLBACK(gtk_widget_destroy), d);
        gtk_widget_show(d);
    }
}

GList *items(ThunarxMenuProvider *, GtkWidget *, GList *files) {
    if (!files) return nullptr;
    Library lib;
    if (!lib.load()) lib.rules.clear();
    List paths;
    Rule image, pdf;
    pdf.scope = "application/pdf";
    bool allMedia = true, allText = true, allImages = true, allFolders = true, allPdf = true, anyFolder = false;
    for (auto l = files; l; l = l->next) {
        auto info = THUNARX_FILE_INFO(l->data);
        g_autoptr(GFile) location = thunarx_file_info_get_location(info);
        if (!location || !g_file_is_native(location)) return nullptr;
        g_autofree char *path = g_file_get_path(location);
        if (!path) return nullptr;
        paths.emplace_back(path);
        g_autofree char *type = thunarx_file_info_get_mime_type(info);
        string mime = type ? type : "";
        bool dir = thunarx_file_info_is_directory(info);
        allText &= matches("text", dir, mime);
        allMedia &= matches("media", dir, mime);
        allImages &= image.matches(dir, mime);
        allFolders &= dir;
        anyFolder |= dir;
        allPdf &= pdf.matches(dir, mime);
        for (auto &r : lib.rules) r.enabled &= r.matches(dir, mime);
    }
    GList *result = nullptr;
    auto append = [&](string id, string title, const char *icon, List args) {
        // Thunar interpreta un guion bajo como un acelerador de teclado.
        for (size_t i = 0; (i = title.find('_', i)) != string::npos; i += 2) title.insert(i, "_");
        auto item = thunarx_menu_item_new(("FuyiCreator::" + id).c_str(), title.c_str(), "Creator", icon);
        g_signal_connect_data(item, "activate", G_CALLBACK(launch), new List(std::move(args)),
            [](gpointer p, GClosure *) { delete static_cast<List *>(p); }, GConnectFlags(0));
        result = g_list_prepend(result, item);
    };
    for (const auto &r : lib.rules) {
        if (!r.enabled) continue;
        List args{"/usr/local/bin/fuyi-acciones", "ejecutar", r.id};
        args.insert(args.end(), paths.begin(), paths.end());
        append(r.id, r.name, "/usr/local/share/fuyi/compactos/fuyi.svg",
               std::move(args));
    }
    append("new", "Crear acción en Creator…", "/usr/local/share/fuyi/compactos/fuyi.svg",
           {"/usr/local/bin/fuyi", "--nueva-accion", allImages ? "image" : allPdf ? "application/pdf" :
            allFolders ? "folder" : anyFolder ? "any" : allText ? "text" : allMedia ? "media" : "file"});
    return g_list_reverse(result);
}

void menu_init(ThunarxMenuProviderIface *iface) { iface->get_file_menu_items = items; }
THUNARX_DEFINE_TYPE_EXTENDED(FuyiMenu, fuyi_menu, G_TYPE_OBJECT, GTypeFlags(0),
    THUNARX_IMPLEMENT_INTERFACE(THUNARX_TYPE_MENU_PROVIDER, menu_init))
void fuyi_menu_init(FuyiMenu *) {}
void fuyi_menu_class_init(FuyiMenuClass *) {}
} // namespace

extern "C" {
G_MODULE_EXPORT void thunar_extension_initialize(ThunarxProviderPlugin *plugin) {
    fuyi_menu_register_type(plugin);
}
G_MODULE_EXPORT void thunar_extension_shutdown() {}
G_MODULE_EXPORT void thunar_extension_list_types(const GType **types, gint *count) {
    static GType type = fuyi_menu_get_type();
    *types = &type;
    *count = 1;
}
}
