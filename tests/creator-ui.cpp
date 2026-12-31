#include "../live/native/creator.hpp"
#include <cassert>

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    assert(argc == 3);
    base = argv[1];
    conf = string(g_get_user_config_dir()) + "/fuyi/";
    g_mkdir_with_parents(conf.c_str(), 0700);
    window("Creator", 900, 640);
    auto tabs = add(body, gtk_notebook_new(), true);
    creator::Editor editor;
    editor.build(tabs);
    auto agenda=box();
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs),agenda,label("Agenda"));
    editor.planner.build(agenda,editor.lib,[] {});
    gtk_widget_show_all(win);
    for (auto sample : creator::templates) {
        sample.id = take(g_uuid_string_random());
        assert(sample.valid());
        editor.loadRule(sample);
    }
    for (size_t i = 0; i < creator::catalog.size(); ++i) {
        editor.loadRule({});
        editor.insert(i, 0);
        assert(editor.rule.steps.size() == 1);
        assert(editor.rule.problem().empty() || creator::includes({"copy","sound","locate","mail","condition","repeat","write","decode","download"},editor.rule.steps[0].kind));
        editor.history(false);
        assert(editor.rule.steps.empty() && !editor.dirty);
        editor.history(true);
        assert(editor.rule.steps.size() == 1 && editor.dirty);
    }
    editor.loadRule({});
    assert(!gtk_widget_is_sensitive(editor.saveButton));
    editor.insert(0, 0);
    editor.insert(2, 1);
    editor.moveStep(1, 0);
    assert(editor.rule.steps.front().kind == "convert");
    editor.moveStep(0, 1);
    gtk_entry_set_text(GTK_ENTRY(editor.name), "Prueba");
    editor.store();
    assert(editor.menuIndex == 1 && !editor.dirty);
    auto src = fs::path(argv[2]) / "Prueba con espacios/copia.png";
    auto &runner = editor.runner;
    auto wait = [&] { while (runner.running) g_main_context_iteration(nullptr, true); };
    runner.begin(editor.rule, {src}, true);
    wait();
    assert(busy && runner.pipe && runner.pipe->index == 1);
    gtk_button_clicked(GTK_BUTTON(runner.stop));
    assert(!busy && !runner.pipe);
    runner.begin(editor.rule, {src}, true);
    wait();
    editor.execute(false);
    wait();
    assert(!busy && fs::exists(src.parent_path() / "copia (2).webp"));
    runner.begin(editor.rule, {src.string() + ".no-existe"}, false);
    wait();
    assert(!busy && gtk_widget_get_visible(status));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(editor.enabled), false);
    editor.store();
    assert(!editor.lib.rules[0].enabled);
    editor.create("application/pdf");
    assert(editor.rule.steps.front().kind == "pdf");
    gtk_combo_box_set_active(GTK_COMBO_BOX(editor.flows), 1);
    assert(editor.rule.name == "Prueba" && !editor.rule.enabled);
    editor.loadRule({"","Prueba sin archivos","desktop",{{"set","saludo",0,"Hola"},{"log","{saludo}"}},false});
    editor.store();
    assert(editor.menuIndex==2 && !gtk_widget_is_sensitive(editor.enabled));
    editor.execute(false);
    wait();
    assert(!busy && !runner.pipe);
    editor.planner.reloadLog();
    assert(!creator::History().rows().empty());
    auto erase = [&](int response) {
        g_idle_add([](gpointer data) -> gboolean {
            GList *windows = gtk_window_list_toplevels();
            for (auto i = windows; i; i = i->next) {
                if (!GTK_IS_DIALOG(i->data) || !gtk_widget_get_visible(GTK_WIDGET(i->data))) continue;
                auto cancel = g_object_get_data(G_OBJECT(i->data), "modal-cancel");
                assert(cancel && gtk_window_get_default_widget(GTK_WINDOW(i->data)) == cancel);
                assert(gtk_window_get_focus(GTK_WINDOW(i->data)) == cancel);
                assert(gtk_style_context_has_class(gtk_widget_get_style_context(modal_action(GTK_WIDGET(i->data))),"destructive-action"));
                gtk_dialog_response(GTK_DIALOG(i->data), GPOINTER_TO_INT(data));
                g_list_free(windows);
                return G_SOURCE_REMOVE;
            }
            g_list_free(windows);
            g_error("No se abrió el diálogo de eliminación");
        }, GINT_TO_POINTER(response));
        editor.erase();
    };
    erase(GTK_RESPONSE_CANCEL);
    assert(editor.menuIndex == 2 && editor.lib.rules.size() == 2);
    erase(GTK_RESPONSE_OK);
    assert(editor.menuIndex == 1 && editor.rule.name == "Prueba");
    erase(GTK_RESPONSE_OK);
    assert(!editor.menuIndex && editor.lib.rules.empty() && editor.rule.name.empty());
    gtk_widget_destroy(win);
    cout << "Editor de Creator, pausa, ejecución y recuperación de errores OK\n";
}
