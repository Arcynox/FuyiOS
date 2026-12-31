#include "escritorio.hpp"
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <gio/gdesktopappinfo.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/XTest.h>
#include <sstream>
#include <future>
#include <unistd.h>

namespace creator {
using std::to_string;

// Solicitar el cierre al gestor sin enviar Alt+F4 a otra ventana que tome el foco.
bool requestClose(GdkWindow *w) {
    if (!GDK_IS_X11_WINDOW(w)) return false;
    auto d=GDK_WINDOW_XDISPLAY(w);
    XEvent event{};
    event.xclient.type=ClientMessage;
    event.xclient.window=GDK_WINDOW_XID(w);
    event.xclient.message_type=XInternAtom(d,"_NET_CLOSE_WINDOW",False);
    event.xclient.format=32;
    event.xclient.data.l[0]=CurrentTime;
    event.xclient.data.l[1]=2;
    return XSendEvent(d,DefaultRootWindow(d),False,SubstructureRedirectMask|SubstructureNotifyMask,&event);
}

static string xy(int x, int y) { return to_string(x) + "," + to_string(y); }

struct Capture::Connection {
    Display *d = XOpenDisplay(nullptr);
    int xi = 0;
    bool recording = false;
    KeyCode stop = 0;
    gint64 last = g_get_monotonic_time(), motion = 0;
    std::map<int,string> navigation, shortcuts;
    Step held;
    int x = 0, y = 0;
    ~Connection() { if (d) XCloseDisplay(d); }
};

Capture::Capture() = default;
Capture::Capture(Capture &&) noexcept = default;
Capture &Capture::operator=(Capture &&) noexcept = default;
Capture::~Capture() = default;
bool Capture::start(bool record) {
    connection = std::make_unique<Connection>();
    auto &c = *connection;
    auto d = c.d;
    int a, b, major = 2, minor = 0;
    if (!d || !XQueryExtension(d, "XInputExtension", &c.xi, &a, &b) ||
        XIQueryVersion(d, &major, &minor) != Success || !XTestQueryExtension(d,&a,&b,&major,&minor)) return false;
    c.stop = XKeysymToKeycode(d, XK_F8);
    c.recording = record;
    unsigned char mask[XIMaskLen(XI_LASTEVENT)]{};
    XISetMask(mask, XI_RawKeyPress);
    if (record) {
        XISetMask(mask, XI_RawButtonPress);
        XISetMask(mask, XI_RawButtonRelease);
        for (const char *name : {"Tab","Return","Escape","Left","Right","Up","Down","Home","End","Page_Up","Page_Down","F5"})
            c.navigation[XKeysymToKeycode(d,XStringToKeysym(name))] = name;
        for (const char *name : {"a","c","v","x","s","f","n","o","p","w","t","z","y","l"})
            c.shortcuts[XKeysymToKeycode(d,XStringToKeysym(name))] = name;
    }
    XIEventMask events{XIAllMasterDevices, int(sizeof(mask)), mask};
    if (XISelectEvents(d, DefaultRootWindow(d), &events, 1) != Success) return false;
    XSync(d, False);
    return true;
}

bool Capture::poll(int left, int top, int width, int height, bool paused, bool shortcuts, std::vector<Step> &events) {
    auto &c = *connection;
    auto d = c.d;
    if (paused) { c.held = {}; c.last = g_get_monotonic_time(); }
    auto delay = [&] {
        auto now = g_get_monotonic_time();
        int ms = std::clamp<int64_t>((now-c.last)/1000, 0, 60000);
        c.last = now;
        return ms;
    };
    auto cursor = [&](int &x, int &y, unsigned &state) {
        Window root, child;
        int a,b;
        return XQueryPointer(d, DefaultRootWindow(d), &root, &child, &x, &y, &a, &b, &state);
    };
    while (XPending(d)) {
        XEvent e;
        XNextEvent(d, &e);
        if (e.type != GenericEvent || e.xcookie.extension != c.xi || !XGetEventData(d,&e.xcookie)) continue;
        int type = e.xcookie.evtype;
        int code = static_cast<XIRawEvent *>(e.xcookie.data)->detail;
        XFreeEventData(d,&e.xcookie);
        if (type == XI_RawKeyPress && code == c.stop) return false;
        if (!c.recording || paused || events.size() >= maxSteps) continue;
        int x, y;
        unsigned mask;
        if (!cursor(x,y,mask)) continue;
        if (type == XI_RawKeyPress) {
            // Lista cerrada de navegación y atajos. No se transcriben teclas de escritura.
            if (!shortcuts) continue;
            string key;
            if (c.navigation.count(code)) key = c.navigation.at(code);
            else if ((mask & ControlMask) && c.shortcuts.count(code)) key = c.shortcuts.at(code);
            if (key.empty()) continue;
            if (mask & ShiftMask) key = "<Shift>" + key;
            if (mask & Mod1Mask) key = "<Alt>" + key;
            if (mask & ControlMask) key = "<Control>" + key;
            events.push_back({"key", key, delay()});
        } else if (type == XI_RawButtonPress && code >= 1 && code <= 5) {
            if (x >= left && x < left+width && y >= top && y < top+height) continue;
            const char *names[] = {"","left","middle","right","up","down"};
            Step step{"pointer", names[code], delay(), xy(x,y)};
            if (code != 1) events.push_back(step);
            else { c.held = step; c.x = x; c.y = y; c.motion = c.last; }
        } else if (type == XI_RawButtonRelease && code == 1 && !c.held.kind.empty()) {
            if (abs(x-c.x)+abs(y-c.y) > 4 || c.held.option == "drag") {
                c.held.option = "drag";
                c.held.extra += ";" + xy(x,y);
                c.last = g_get_monotonic_time();
            }
            events.push_back(c.held);
            c.held = {};
        }
    }
    if (!c.held.kind.empty() && c.held.extra.size() < 995 && g_get_monotonic_time()-c.motion > 30000) {
        unsigned mask;
        int x,y;
        if (cursor(x,y,mask) && abs(x-c.x)+abs(y-c.y) > 5) {
            c.held.option = "drag";
            c.held.extra += ";" + xy(x,y);
            c.x=x; c.y=y; c.motion=g_get_monotonic_time();
        }
    }
    return events.size() < maxSteps;
}

static bool waitMs(int ms, const std::atomic_bool &stop) {
    for (; ms > 0 && !stop; ms -= 25) g_usleep(1000*std::min(ms,25));
    return !stop;
}
static bool stroke(Display *d, KeySym key, unsigned modifiers) {
    auto target = XKeysymToKeycode(d,key);
    if (!target || target == XKeysymToKeycode(d,XK_F8)) return false;
    std::vector<KeyCode> held;
    for (auto [flag,sym] : std::vector<std::pair<unsigned,KeySym>>{
        {ControlMask,XK_Control_L},{Mod1Mask,XK_Alt_L},{ShiftMask,XK_Shift_L},{Mod4Mask,XK_Super_L}}) {
        if (modifiers & flag) {
            auto code = XKeysymToKeycode(d,sym);
            if (code) { XTestFakeKeyEvent(d,code,True,0); held.push_back(code); }
        }
    }
    XTestFakeKeyEvent(d,target,True,0);
    XTestFakeKeyEvent(d,target,False,0);
    for (auto i=held.rbegin(); i!=held.rend(); ++i) XTestFakeKeyEvent(d,*i,False,0);
    XFlush(d);
    return true;
}
static string keyboard(Display *d, const Step &s, const std::atomic_bool &stop) {
    if (s.kind == "type") {
        for (auto p = s.option.c_str(); *p && !stop; p = g_utf8_next_char(p)) {
            auto ch = g_utf8_get_char(p);
            KeySym sym = ch == '\n' ? XK_Return : ch == '\t' ? XK_Tab : gdk_unicode_to_keyval(ch);
            auto key = XKeysymToKeycode(d,sym);
            bool shifted = key && XkbKeycodeToKeysym(d,key,0,1) == sym;
            if (key && (shifted || XkbKeycodeToKeysym(d,key,0,0) == sym)) {
                if (!stroke(d,sym,shifted ? ShiftMask : 0)) return "No se pudo escribir la tecla.";
            } else {
                // Entrada Unicode de GTK sin modificar el portapapeles.
                std::ostringstream code;
                code << std::hex << ch;
                stroke(d, XK_u, ControlMask|ShiftMask);
                for (char digit : code.str()) stroke(d,digit,0);
                stroke(d,XK_Return,0);
            }
            waitMs(10,stop);
        }
        return "";
    }
    guint key = 0;
    GdkModifierType mods{};
    gtk_accelerator_parse(s.option.c_str(), &key, &mods);
    auto code = XKeysymToKeycode(d,key);
    if (!key || !code) return "Revisá la tecla o combinación elegida.";
    unsigned mask = mods & (ControlMask|Mod1Mask|ShiftMask|Mod4Mask);
    if (mods & GDK_SUPER_MASK) mask |= Mod4Mask;
    if (s.kind == "waitkey") {
        char states[32];
        for (int i = 0; i < 1200 && !stop; ++i) {
            XQueryKeymap(d,states);
            if (states[code/8] & (1 << (code%8))) {
                Window root,child;
                int x,y,a,b;
                unsigned current;
                if (XQueryPointer(d,DefaultRootWindow(d),&root,&child,&x,&y,&a,&b,&current) && (current&mask)==mask)
                    return "";
            }
            waitMs(25,stop);
        }
        return "No se pulsó la tecla en 30 segundos.";
    }
    return stroke(d,key,mask) ? "" : "F8 está reservado para detener.";
}
static string pointer(Display *d, const Step &s, const std::atomic_bool &stop) {
    std::istringstream path(s.extra);
    int x,y,screen = DefaultScreen(d);
    bool dragging = false;
    for (string pointText; std::getline(path,pointText,';') && !stop;) {
        if (!point(pointText,x,y) || x >= DisplayWidth(d,screen) || y >= DisplayHeight(d,screen)) {
            if (dragging) XTestFakeButtonEvent(d,1,False,0);
            return "El punto está fuera de la pantalla. Revisá las coordenadas.";
        }
        XTestFakeMotionEvent(d,screen,x,y,0);
        if (s.option == "drag") {
            if (!dragging) XTestFakeButtonEvent(d,1,True,0);
            dragging = true;
            XFlush(d);
            waitMs(30,stop);
        }
    }
    if (dragging) XTestFakeButtonEvent(d,1,False,0);
    else if (s.option != "move" && !stop) {
        unsigned button = s.option == "up" ? 4 : s.option == "down" ? 5 :
                          s.option == "right" ? 3 : s.option == "middle" ? 2 : 1;
        for (int i=0; i < (s.option=="double" ? 2 : 1); ++i) {
            XTestFakeButtonEvent(d,button,True,0);
            XTestFakeButtonEvent(d,button,False,0);
        }
    }
    XSync(d,False);
    return "";
}

// Coincidencia exacta, en memoria y solo durante la reproducción visible.
// Primero se busca una fila con contraste para evitar comparar fondos completos.
static string locate(Display *d, const string &path, string &position, const std::atomic_bool &stop) {
    int w=0,h=0;
    if (!gdk_pixbuf_get_file_info(path.c_str(),&w,&h) || w<2 || h<2 || w>512 || h>512)
        return "Elegí un recorte de entre 2 y 512 píxeles por lado.";
    g_autoptr(GdkPixbuf) sample=gdk_pixbuf_new_from_file(path.c_str(),nullptr);
    if (!sample || gdk_pixbuf_get_width(sample)!=w || gdk_pixbuf_get_height(sample)!=h)
        return "No se pudo abrir el recorte.";
    std::vector<uint32_t> pattern(w*h);
    int row=0, contrast=0;
    for (int y=0;y<h;++y) {
        auto p=gdk_pixbuf_read_pixels(sample)+gdk_pixbuf_get_rowstride(sample)*y;
        int changes=0;
        for (int x=0;x<w;++x,p+=gdk_pixbuf_get_n_channels(sample)) {
            pattern[y*w+x]=p[0]*65536+p[1]*256+p[2];
            if (x && pattern[y*w+x]!=pattern[y*w+x-1]) ++changes;
        }
        if (changes>contrast) { row=y; contrast=changes; }
    }
    auto line=pattern.data()+row*w;
    std::boyer_moore_horspool_searcher search(line,line+w);
    auto until=g_get_monotonic_time()+30*G_USEC_PER_SEC;
    while (!stop && g_get_monotonic_time()<until) {
        XWindowAttributes a{};
        auto root=DefaultRootWindow(d);
        if (!XGetWindowAttributes(d,root,&a) || w>a.width || h>a.height) return "El recorte no cabe en la pantalla.";
        auto frame=XGetImage(d,root,0,0,a.width,a.height,AllPlanes,ZPixmap);
        if (!frame) return "No se pudo consultar la pantalla.";
        std::vector<uint32_t> pixels(a.width*a.height);
        for(int y=0;y<a.height && !stop;++y)
            for(int x=0;x<a.width;++x) pixels[y*a.width+x]=XGetPixel(frame,x,y)&0xffffff;
        XDestroyImage(frame);
        for (int y=0;y<=a.height-h && !stop;++y) {
            auto begin=pixels.data()+(y+row)*a.width;
            auto end=begin+a.width;
            for(auto it=begin; !stop && (it=std::search(it,end,search))!=end; ++it) {
                int x=it-begin;
                int j=0;
                while(j<h && !memcmp(pixels.data()+(y+j)*a.width+x,pattern.data()+j*w,w*sizeof(uint32_t))) ++j;
                if(j==h) { position=xy(x+w/2,y+h/2); return ""; }
            }
        }
        waitMs(400,stop);
    }
    return "No apareció la imagen en 30 segundos.";
}

static string screen(const Step &s, const std::atomic_bool &stop) {
    std::unique_ptr<Display,decltype(&XCloseDisplay)> handle(XOpenDisplay(nullptr),XCloseDisplay);
    auto d = handle.get();
    if (!d) return "Esta acción necesita una sesión X11.";
    if (!waitMs(s.number,stop)) return "Ejecución detenida.";
    if (s.kind == "pointer") return pointer(d,s,stop);
    if (s.kind == "pixel") {
        int x,y,screen = DefaultScreen(d);
        if (!point(s.option,x,y) || x >= DisplayWidth(d,screen) || y >= DisplayHeight(d,screen))
            return "El píxel está fuera de la pantalla.";
        auto target = strtoul(s.extra.c_str()+1,nullptr,16);
        for (int i=0; i<300 && !stop; ++i) {
            auto im = XGetImage(d,DefaultRootWindow(d),x,y,1,1,AllPlanes,ZPixmap);
            if (!im) break;
            auto rgb = XGetPixel(im,0,0) & 0xffffff;
            XDestroyImage(im);
            if (rgb == target) return "";
            waitMs(100,stop);
        }
        return "El color no apareció en 30 segundos.";
    }
    return keyboard(d,s,stop);
}

string Desktop::expand(const string &value) const {
    string result;
    for (size_t i=0;i<value.size();) {
        auto end = value[i]=='{' ? value.find('}',i+1) : string::npos;
        if (end != string::npos) {
            auto it = vars.find(value.substr(i+1,end-i-1));
            if (it != vars.end()) {
                result += it->second;
                i = end+1;
                if (result.size() > 65536) break;
                continue;
            }
        }
        result += value[i++];
    }
    return result;
}

static string process(List args, bool detached, string &output, const std::atomic_bool &stop, const string &input={}) {
    std::vector<const char *> argv;
    for (const auto &arg : args) argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    g_autoptr(GSubprocess) proc = g_subprocess_newv(argv.data(), GSubprocessFlags(G_SUBPROCESS_FLAGS_STDERR_SILENCE |
        (input.empty()?G_SUBPROCESS_FLAGS_NONE:G_SUBPROCESS_FLAGS_STDIN_PIPE) |
        (detached ? G_SUBPROCESS_FLAGS_STDOUT_SILENCE : G_SUBPROCESS_FLAGS_STDOUT_PIPE)), nullptr);
    if (!proc) return "No se pudo iniciar el programa.";
    output.clear();
    if (detached) return "";
    if (!input.empty()) {
        auto pipe=g_subprocess_get_stdin_pipe(proc);
        bool ok=g_output_stream_write_all(pipe,input.data(),input.size(),nullptr,nullptr,nullptr);
        g_output_stream_close(pipe,nullptr,nullptr);
        if (!ok) { g_subprocess_force_exit(proc); return "No se pudo enviar el programa."; }
    }
    auto stream = g_subprocess_get_stdout_pipe(proc);
    if (!G_IS_POLLABLE_INPUT_STREAM(stream)) { g_subprocess_force_exit(proc); return "No se pudo leer la salida."; }
    gint64 until = g_get_monotonic_time()+120*G_USEC_PER_SEC;
    while (!stop && g_get_monotonic_time() < until) {
        char data[4096];
        g_autoptr(GError) err = nullptr;
        auto n = g_pollable_input_stream_read_nonblocking(G_POLLABLE_INPUT_STREAM(stream), data, sizeof(data),nullptr,&err);
        if (n == 0) {
            auto exit=std::async(std::launch::async,[&]{return g_subprocess_wait_check(proc,nullptr,nullptr);});
            while (exit.wait_for(std::chrono::milliseconds(25))!=std::future_status::ready) {
                if (stop || g_get_monotonic_time()>=until) { g_subprocess_force_exit(proc); break; }
            }
            if (!exit.get()) return "El programa terminó con un error.";
            if (!g_utf8_validate(output.data(),output.size(),nullptr)) output.clear();
            return "";
        }
        if (n > 0) {
            if (output.size() < 65536) output.append(data,std::min<size_t>(n,65536-output.size()));
        } else if (g_error_matches(err,G_IO_ERROR,G_IO_ERROR_WOULD_BLOCK)) waitMs(25,stop);
        else break;
    }
    g_subprocess_force_exit(proc);
    return stop ? "Ejecución detenida." : "El programa tardó demasiado o no se pudo leer la salida.";
}

string Desktop::run(const Step &step, const List &files, std::atomic_bool &stop) {
    auto s = step;
    auto &k = s.kind;
    detail.clear();
    vars["cantidad"] = to_string(files.size());
    vars["archivo"] = files.empty() ? "" : files.front();
    g_autofree char *base = files.empty() ? nullptr : g_filename_display_basename(files.front().c_str());
    vars["nombre"] = base ? base : "";
    if (k != "javascript" && k != "command" && k != "set" && k != "prompt") s.option = expand(s.option);
    if (!s.writesData()) s.extra = expand(s.extra);
    if (k=="pointer" && s.extra=="{punto}") return "Agregá Buscar en pantalla antes de usar {punto}.";
    if (!s.valid()) return "Revisá los datos del paso y sus variables.";
    if (k=="env") {
        auto value=g_getenv(s.option.c_str());
        if (!value || !g_utf8_validate(value,-1,nullptr)) return "La variable de sesión no está disponible.";
        vars["salida"]=value;
        return "";
    }
    if (k=="waitfile") {
        for (int i=0;i<150 && !stop;++i) {
            if (g_file_test(s.option.c_str(),G_FILE_TEST_IS_REGULAR)) return "";
            waitMs(200,stop);
        }
        return "No apareció el archivo en 30 segundos.";
    }
    if (k=="read" || k=="binary" || k=="ini") {
        g_autoptr(GFile) file=g_file_new_for_path(s.option.c_str());
        if (g_file_query_file_type(file,G_FILE_QUERY_INFO_NONE,nullptr)!=G_FILE_TYPE_REGULAR)
            return "Elegí un archivo local.";
        g_autoptr(GFileInputStream) stream=g_file_read(file,nullptr,nullptr);
        size_t limit=k=="binary"?49152:65536;
        std::vector<char> data(limit+1);
        gsize size=0;
        if (!stream || !g_input_stream_read_all(G_INPUT_STREAM(stream),data.data(),data.size(),&size,nullptr,nullptr)
            || size>limit) return "No se pudo leer el archivo o supera el tamaño permitido.";
        if (k=="binary") {
            g_autofree char *encoded=g_base64_encode(reinterpret_cast<guchar *>(data.data()),size);
            vars["salida"]=encoded;
        } else if (!g_utf8_validate(data.data(),size,nullptr)) return "El archivo debe ser texto UTF-8.";
        else if (k=="ini") {
            auto split=s.extra.find('/');
            g_autoptr(GKeyFile) ini=g_key_file_new();
            if (!g_key_file_load_from_data(ini,data.data(),size,G_KEY_FILE_NONE,nullptr)) return "No es un archivo INI válido.";
            g_autofree char *value=g_key_file_get_string(ini,s.extra.substr(0,split).c_str(),s.extra.c_str()+split+1,nullptr);
            if (!value) return "No existe esa sección o clave.";
            vars["salida"]=value;
        } else vars["salida"].assign(data.data(),size);
        return "";
    }
    if (k=="javascript") {
        g_autofree char *exe=g_file_read_link("/proc/self/exe",nullptr);
        g_autofree char *bin=exe?g_path_get_dirname(exe):nullptr;
        string helper=bin ? string(bin)+"/../libexec/fuyi-js" : "/usr/local/libexec/fuyi-js";

        string input=s.option+'\0';
        for (auto &[name,value]:vars) input+=name+'\0'+value+'\0';
        auto error=process({helper},false,vars["salida"],stop,input);
        return error.empty()?error:"Revisá el JavaScript y los datos. El límite es de 5 segundos de CPU y 64 KiB de salida.";
    }
    if (k=="write" || k=="decode" || k=="download") {
        g_autofree char *tmp=g_build_filename(s.extra.c_str(),".creator-XXXXXX",nullptr);
        int fd=g_mkstemp(tmp);
        if (fd<0) return "No se pudo crear el archivo de salida.";
        close(fd);
        string error;
        if (k=="download") {
            string ignored;
            error=process({"/usr/bin/curl","-q","--fail","--silent","--location","--proto","=https",
                           "--max-time","110","--max-filesize","67108864","--output",tmp,"--",s.option},false,ignored,stop);
            if (!error.empty()) error="No se pudo descargar el archivo por HTTPS.";
        } else {
            string bytes=s.option;
            if (k=="decode") {
                gsize len=0;
                g_autofree guchar *data=g_base64_decode(bytes.c_str(),&len);
                g_autofree char *check=g_base64_encode(data,len);
                if (!len || bytes!=check) error="Se esperaba una cadena Base64.";
                else bytes.assign(reinterpret_cast<char *>(data),len);
            }
            if (error.empty() && !g_file_set_contents(tmp,bytes.data(),bytes.size(),nullptr)) error="No se pudo escribir el archivo.";
        }
        if (error.empty() && !stop) {
            string path=string(tmp)+ (k=="write"?".txt":k=="decode"?".bin":".descarga");
            path.replace(path.find_last_of('/')+1,9,"Creator-");
            g_autoptr(GFile) src=g_file_new_for_path(tmp);
            g_autoptr(GFile) dst=g_file_new_for_path(path.c_str());
            if (!g_file_move(src,dst,G_FILE_COPY_NONE,nullptr,nullptr,nullptr,nullptr)) error="No se pudo guardar el resultado.";
            else vars["ruta"]=detail=path;
        }
        if (!error.empty() || stop) g_unlink(tmp);
        return error;
    }
    if (k == "wait") return waitMs(s.number,stop) ? "" : "Ejecución detenida.";
    if (k == "alarm") {
        while (!stop) {
            g_autoptr(GDateTime) now = g_date_time_new_now_local();
            g_autofree char *time = g_date_time_format(now,"%H:%M");
            if (time == s.option) return "";
            waitMs(1000,stop);
        }
        return "Ejecución detenida.";
    }
    if (k == "set") { vars[s.option] = s.extra; return ""; }
    if (k == "log") { detail = s.option; return ""; }
    if (k == "halt") return "Flujo detenido por un paso.";
    if (k=="locate") {
        std::unique_ptr<Display,decltype(&XCloseDisplay)> d(XOpenDisplay(nullptr),XCloseDisplay);
        if (!d) return "Esta acción necesita una sesión X11.";
        auto error=locate(d.get(),s.option,vars["punto"],stop);
        if (error.empty()) detail=vars["punto"];
        return error;
    }
    if (k == "key" || k == "type" || k == "waitkey" || k == "pixel" || k == "pointer") return screen(s,stop);
    if (k == "notify" || k == "speak" || k == "lock") {
        List argv = k == "notify" ? List{"/usr/bin/notify-send","--","Creator",s.option} :
                    k == "speak" ? List{"/usr/bin/spd-say","--",s.option} : List{"/usr/bin/xflock4"};
        string ignored;
        return process(argv,false,ignored,stop);
    }
    if (k == "command") {
        g_auto(GStrv) words = nullptr;
        if (!g_shell_parse_argv(s.option.c_str(),nullptr,&words,nullptr)) return "Revisá los argumentos del programa.";
        List args;
        for (int i=0; words[i]; ++i) args.push_back(i ? expand(words[i]) : words[i]);
        auto error = process(args,s.extra == "background",vars["salida"],stop);
        if (error.empty()) detail = vars["salida"];
        return error;
    }
    if (k == "launch") {
        g_autoptr(GDesktopAppInfo) app = g_desktop_app_info_new(s.option.c_str());
        if (!app || !g_app_info_launch(G_APP_INFO(app),nullptr,nullptr,nullptr)) return "La aplicación no está disponible.";
        return "";
    }
    if (k == "url" || k == "mail" || k == "open") {
        List targets;
        if (k == "open") {
            for (auto &file : files) {
                g_autofree char *uri = g_filename_to_uri(file.c_str(),nullptr,nullptr);
                if (!uri) return "La ruta no es válida.";
                targets.emplace_back(uri);
            }
        } else if (k == "mail") {
            g_autofree char *to = g_uri_escape_string(s.option.c_str(),"@,.",false);
            g_autofree char *subject = g_uri_escape_string(s.extra.c_str(),nullptr,false);
            targets.push_back(string("mailto:")+to+"?subject="+subject);
        } else targets.push_back(s.option);
        for (auto &uri : targets)
            if (!g_app_info_launch_default_for_uri(uri.c_str(),nullptr,nullptr)) return "No se pudo abrir con la aplicación predeterminada.";
        return "";
    }
    if (k == "sound") {
        g_autofree char *path = g_find_program_in_path("paplay");
        if (!path) return "No está disponible el reproductor de sonido.";
        string ignored;
        return process({path,"--",s.option},false,ignored,stop);
    }
    if (!ui) return "Esta acción necesita el escritorio.";
    for (int n=0; n<150 && !stop; ++n) {
        auto result = ui(s,detail);
        if (result != "pending") {
            if (result.empty() && (k == "prompt" || k == "paste")) {
                vars[s.option] = detail;
                detail.clear();
            }
            return result;
        }
        waitMs(200,stop);
    }
    return "No apareció la ventana en 30 segundos.";
}
} // namespace creator
