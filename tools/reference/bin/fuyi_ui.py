"""Marco de las ventanas principales y adaptación al monitor activo."""
import cairo
import math
from pathlib import Path
from gi.repository import Gtk, Gdk, GdkPixbuf, GLib, Pango

def original(key, size=48):
    share = Path(__file__).resolve().parents[1] / "share/fuyi"
    for path in (share / "originales" / (key + ".svg"), share / "blank.svg"):
        if not path.is_file():
            continue
        try:
            return GdkPixbuf.Pixbuf.new_from_file_at_scale(str(path), size, size, True)
        except GLib.Error:
            pass
    return None


def limits(area):
    return max(1, area.width - 24), max(1, area.height - 84)


def fit(window, width, height):
    display = window.get_display()
    pointer = display.get_default_seat().get_pointer()
    _, x, y = pointer.get_position()
    monitor = display.get_monitor_at_point(x, y)
    w, h = limits(monitor.get_workarea())
    window.set_default_size(min(width, w), min(height, h))

    def constrain(screen):
        if not window.get_window():
            return
        active = display.get_monitor_at_window(window.get_window())
        if active:
            w, h = limits(active.get_workarea())
            old_w, old_h = window.get_size()
            if old_w > w or old_h > h:
                window.resize(min(w, old_w), min(h, old_h))

    screen = window.get_screen()
    handler = screen.connect("monitors-changed", constrain)
    window.connect("destroy", lambda *_: screen.disconnect(handler))

CSS = b"""
window.fuyi-glass { background: transparent; color: #202630; border-radius: 0 0 24px 24px; }
window.fuyi-glass.dark { color: #f5f7fb; }
window.fuyi-glass .fuyi-name { font-weight: 600; font-size: 11pt; }
window.fuyi-glass .fuyi-name:backdrop { opacity: .62; }
window.fuyi-glass entry { border-radius: 11px; padding: 5px 10px; min-height: 24px;
  background: alpha(@theme_fg_color,.055); border: 1px solid alpha(@theme_fg_color,.10);
  box-shadow: none; transition: border-color 140ms ease-out; }
window.fuyi-glass entry:focus { border-color: @theme_selected_bg_color;
  box-shadow: 0 0 0 2px alpha(@theme_selected_bg_color,.21); }
window.fuyi-glass button { border-radius: 11px; transition: background-color 120ms ease-out; }
window.fuyi-glass list { background: transparent; }
window.fuyi-glass list row { border-radius: 10px; margin: 1px 2px; }
window.fuyi-glass list row:hover:not(:selected) { background: alpha(@theme_fg_color,.06); }
window.fuyi-glass list row:selected { background: @theme_selected_bg_color; color: @theme_selected_fg_color; }
window.fuyi-glass progressbar trough, window.fuyi-glass progressbar progress {
  border-radius: 8px; min-height: 6px; }
window.fuyi-glass decoration {
  border-radius: 24px; border: 0; margin: 8px;
  box-shadow: inset 0 0 0 1px rgba(255,255,255,.72),
    0 1px 3px rgba(0,0,0,.08), 0 8px 24px rgba(0,0,0,.12), 0 24px 64px rgba(0,0,0,.18);
  transition: box-shadow 280ms cubic-bezier(.2,.8,.2,1);
}
window.fuyi-glass:backdrop decoration {
  box-shadow: 0 1px 3px rgba(0,0,0,.05), 0 6px 18px rgba(0,0,0,.10);
}
window.fuyi-glass.maximized, window.fuyi-glass.fullscreen,
window.fuyi-glass.solid-csd, window.fuyi-glass.tiled,
window.fuyi-glass.maximized decoration, window.fuyi-glass.fullscreen decoration,
window.fuyi-glass.solid-csd decoration, window.fuyi-glass.tiled decoration {
  border-radius: 0; box-shadow: none; margin: 0;
}
window.fuyi-glass .fuyi-drag {
  background: transparent; border: 0; padding: 0; margin: 0; box-shadow: none; min-height: 48px;
}
.fuyi-pill {
  background: linear-gradient(165deg,rgba(240,245,255,.75),rgba(210,223,242,.55));
  border: 1px solid rgba(255,255,255,.75); border-radius: 16px; padding: 0 3px;
  box-shadow: inset 0 1px 1px rgba(255,255,255,.95), inset 0 -1px 2px rgba(110,135,175,.15),
    inset 1px 0 2px rgba(255,255,255,.6), 0 2px 4px rgba(60,85,130,.08), 0 4px 12px rgba(60,85,130,.16);
  transition: opacity 150ms ease-out;
}
window.fuyi-glass.dark .fuyi-pill {
  background: linear-gradient(165deg,rgba(93,104,126,.78),rgba(60,67,82,.76));
  border-color: rgba(255,255,255,.21); box-shadow: inset 0 1px rgba(255,255,255,.14); }
window.fuyi-glass.dark .fuyi-pill button, window#fuyi-store.dark .fuyi-pill button { color: #f7f9ff; }
window.fuyi-glass.dark .fuyi-pill button.quit:hover { background-color: #b73340; color: white; }
.fuyi-pill:backdrop { opacity: .62; }
window.fuyi-glass .fuyi-pill button, window#fuyi-store .fuyi-pill button {
  background: transparent; min-height: 0; min-width: 0; border: 0; padding: 0;
  margin: 2px 4px; border-radius: 50%; box-shadow: none; color: #35383d;
  transition: background-color 150ms cubic-bezier(.2,.8,.2,1), color 150ms ease-out;
}
window.fuyi-glass .fuyi-pill button:hover, window#fuyi-store .fuyi-pill button:hover {
  background-color: rgba(120,150,195,.20);
}
window.fuyi-glass .fuyi-pill button.quit:hover, window#fuyi-store .fuyi-pill button.quit:hover {
  background-color: rgba(255,95,90,.19); color: #bf3035;
}
window.fuyi-glass .fuyi-pill button:active, window#fuyi-store .fuyi-pill button:active {
  box-shadow: inset 0 1px 3px rgba(30,56,92,.16);
}
"""
_provider = None


def ease(t):
    # Invertir x de la curva cúbica (.2,.8,.2,1).
    lo, hi = 0., 1.
    for _ in range(12):
        u = (lo + hi) / 2
        if .6*u*(1-u) + u**3 < t:
            lo = u
        else:
            hi = u
    return 1 - (1-u)**3 - .6*u*(1-u)**2


class GlassWindow(Gtk.Window):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        global _provider
        if _provider is None:
            _provider = Gtk.CssProvider()
            _provider.load_from_data(CSS)
            Gtk.StyleContext.add_provider_for_screen(self.get_screen(), _provider, 650)
        style = self.get_style_context()
        style.add_class("fuyi-glass")
        settings = self.get_settings()

        def theme(*_):
            dark = "dark" in settings.get_property("gtk-theme-name").lower()
            self.dark = dark
            self.queue_draw()
            (style.add_class if dark else style.remove_class)("dark")

        theme()
        handler = settings.connect("notify::gtk-theme-name", theme)
        self.connect("destroy", lambda *_: settings.disconnect(handler))
        self.motion = None
        self.progress = 1.
        self.bar = Gtk.Box()
        self.bar.get_style_context().add_class("fuyi-drag")
        self.pill = Gtk.Box(margin_top=8, margin_bottom=8, margin_end=8)
        self.pill.get_style_context().add_class("fuyi-pill")
        name = Gtk.Label(label=self.get_title().split(" · ")[0].removesuffix(" de FuyiOS"),
                         xalign=0, margin_start=20, margin_end=10, ellipsize=Pango.EllipsizeMode.END)
        name.get_style_context().add_class("fuyi-name")
        self.bar.pack_start(name, True, True, 0)
        self.bar.pack_end(self.pill, False, False, 0)
        self.set_titlebar(self.bar)
        for role, name, action in (("hide", "Minimizar", self.minimize),
                                   ("maximize", "Maximizar", self.toggle_max),
                                   ("close", "Cerrar", self.close)):
            button = Gtk.Button(can_focus=True)
            button.get_accessible().set_name(name)
            button.set_tooltip_text(name)
            if role == "close":
                button.get_style_context().add_class("quit")
            if role == "maximize":
                self.zoom_button = button
            canvas = Gtk.DrawingArea(width_request=28 if role == "maximize" else 26, height_request=26)
            canvas.connect("draw", self.draw_icon, button, role)
            button.add(canvas)
            button.connect("clicked", lambda _, fn=action: fn())
            self.pill.add(button)
        self.bar.show_all()
        self.connect("window-state-event", self.state_changed)
        self.connect("map", self.appear)
        self.connect_after("delete-event", self.dismiss)
        self.connect("unmap", self.stop_motion)

    def bind_search(self, entry, reveal=None):
        entry.set_tooltip_text("Buscar · Ctrl+F")
        def shortcut(_, event):
            if event.state & Gdk.ModifierType.CONTROL_MASK and event.keyval == Gdk.KEY_f:
                if reveal:
                    reveal()
                entry.grab_focus()
                entry.select_region(0, -1)
                return True
            if event.keyval == Gdk.KEY_Escape and entry.has_focus() and entry.get_text():
                entry.set_text("")
                return True
            return False
        self.connect("key-press-event", shortcut)

    def draw_icon(self, area, cr, button, role):
        state = button.get_state_flags()
        Gdk.cairo_set_source_rgba(cr, button.get_style_context().get_color(state))
        cr.translate(area.get_allocated_width()/2, area.get_allocated_height()/2)
        if state & Gtk.StateFlags.ACTIVE:
            cr.scale(.92, .92)
        cr.set_line_width(1.5)
        cr.set_line_cap(cairo.LINE_CAP_ROUND)
        cr.set_line_join(cairo.LINE_JOIN_ROUND)
        if role == "close":
            cr.move_to(-5, -5)
            cr.line_to(5, 5)
            cr.move_to(-5, 5)
            cr.line_to(5, -5)
        elif role == "hide":
            cr.move_to(-5.5, 3)
            cr.line_to(5.5, 3)
        elif self.is_maximized():
            cr.rectangle(-5.5, -2.5, 8, 8)
            cr.move_to(-2.5, -3)
            cr.line_to(-2.5, -5.5)
            cr.line_to(5.5, -5.5)
            cr.line_to(5.5, 2.5)
            cr.line_to(3, 2.5)
        else:
            cr.rectangle(-5.5, -5.5, 11, 11)
        cr.stroke()

    def state_changed(self, _, event):
        if event.changed_mask & Gdk.WindowState.ICONIFIED:
            self.stop_motion()
        if event.changed_mask & Gdk.WindowState.MAXIMIZED:
            button = self.zoom_button
            name = "Restaurar" if event.new_window_state & Gdk.WindowState.MAXIMIZED else "Maximizar"
            button.set_tooltip_text(name)
            button.get_accessible().set_name(name)
            button.queue_draw()

    def toggle_max(self):
        if self.is_maximized():
            self.unmaximize()
        else:
            self.maximize()

    def enabled(self):
        return self.is_composited() and self.get_settings().get_property("gtk-enable-animations")

    def appear(self, *_):
        if self.enabled():
            self.progress = 0.
            self.animate("open")

    def minimize(self):
        if self.enabled():
            self.animate("dock")
        else:
            self.iconify()

    def dismiss(self, *_):
        if not self.enabled() or not self.get_mapped():
            return False
        self.animate("close")
        return True

    def stop_motion(self, *_):
        if self.motion:
            self.remove_tick_callback(self.motion)
        self.motion = None
        self.progress = 1.
        self.set_opacity(1.)

    def animate(self, mode):
        if self.motion:
            self.remove_tick_callback(self.motion)
        start = self.get_frame_clock().get_frame_time()
        initial = self.progress
        self.mode = mode
        target = float(mode == "open")

        def frame(_, clock):
            t = min(1., (clock.get_frame_time()-start)/280000.)
            self.progress = initial + (target-initial)*ease(t) if t < 1 else target
            self.set_opacity(self.progress)
            self.queue_draw()
            if t < 1:
                return True
            self.motion = None
            if mode == "close":
                self.destroy()
            elif mode == "dock":
                self.iconify()
            return False

        self.motion = self.add_tick_callback(frame)

    def do_draw(self, cr):
        cr.save()
        if getattr(self, "progress", 1.) < 1:
            dock = self.mode == "dock"
            scale = 1 - (.32 if dock else .04)*(1-self.progress)
            cr.translate(self.get_allocated_width()*(1-scale)/2,
                         self.get_allocated_height()*(1-scale)*(1 if dock else .5))
            cr.scale(scale, scale)
        top = self.bar.get_allocation()
        x, y, width = top.x, top.y, top.width
        height = top.height
        if self.get_child():
            child = self.get_child()
            body = child.get_allocation()
            height = body.y + body.height + child.get_margin_bottom() - y
        radius = 0 if self.is_maximized() or not self.is_composited() else 24
        cr.new_path()
        for i, (cx, cy) in enumerate(((x+width-radius, y+radius),
                                     (x+width-radius, y+height-radius),
                                     (x+radius, y+height-radius), (x+radius, y+radius))):
            cr.arc(cx, cy, radius, (i-1)*math.pi/2, i*math.pi/2)
        cr.close_path()
        cr.set_source_rgb(*((.145, .157, .18) if self.dark else (1, 1, 1)))
        cr.fill_preserve()
        cr.save()
        cr.clip_preserve()
        cr.set_source_rgba(1, 1, 1, .55 if not self.dark else .16)
        cr.set_line_width(2)
        cr.stroke()
        cr.restore()
        result = Gtk.Window.do_draw(self, cr)
        cr.restore()
        return result
