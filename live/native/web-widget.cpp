// Se carga sólo al solicitar una página. La sesión se descarta al cerrar la tarjeta.
#include <webkit2/webkit2.h>

static gboolean politica(WebKitWebView *, WebKitPolicyDecision *decision, WebKitPolicyDecisionType tipo,
                         gpointer) {
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION) {
        auto accion = webkit_navigation_policy_decision_get_navigation_action(
            WEBKIT_NAVIGATION_POLICY_DECISION(decision));
        auto uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(accion));
        if (uri && g_str_has_prefix(uri, "https://"))
            return FALSE;
    } else if (tipo == WEBKIT_POLICY_DECISION_TYPE_RESPONSE &&
               webkit_response_policy_decision_is_mime_type_supported(
                   WEBKIT_RESPONSE_POLICY_DECISION(decision)))
        return FALSE;
    webkit_policy_decision_ignore(decision);
    return TRUE;
}
extern "C" GtkWidget *pagina(const char *uri, GtkWidget *estado, GtkWidget *atras) {
    auto contexto = webkit_web_context_new_ephemeral();
    webkit_web_context_set_sandbox_enabled(contexto, TRUE);
    auto widget = webkit_web_view_new_with_context(contexto);
    g_object_unref(contexto);
    auto vista = WEBKIT_WEB_VIEW(widget);
    webkit_web_view_set_zoom_level(vista, .78);
    g_signal_connect(vista, "decide-policy", G_CALLBACK(politica), nullptr);
    g_signal_connect_object(
        vista, "load-changed", G_CALLBACK(+[](WebKitWebView *v, WebKitLoadEvent evento, GtkLabel *l) {
            if (evento == WEBKIT_LOAD_STARTED)
                gtk_label_set_text(l, "Cargando…");
            if (evento == WEBKIT_LOAD_COMMITTED) {
                auto u = g_uri_parse(webkit_web_view_get_uri(v), G_URI_FLAGS_NONE, nullptr);
                gtk_label_set_text(l, u ? g_uri_get_host(u) : "");
                if (u)
                    g_uri_unref(u);
            }
        }),
        estado, G_CONNECT_DEFAULT);
    g_signal_connect_object(vista, "load-failed",
                            G_CALLBACK(+[](WebKitWebView *, WebKitLoadEvent, const gchar *, GError *,
                                           GtkLabel *l) -> gboolean {
                                gtk_label_set_text(l, "No se pudo cargar");
                                return TRUE;
                            }),
                            estado, G_CONNECT_DEFAULT);
    g_signal_connect_object(atras, "clicked", G_CALLBACK(webkit_web_view_go_back), vista,
                            G_CONNECT_SWAPPED);
    webkit_web_view_load_uri(vista, uri);
    return widget;
}
