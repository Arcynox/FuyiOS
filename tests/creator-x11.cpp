#include "../live/native/escritorio.hpp"
#include <gtk/gtk.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>
#include <cassert>
#include <iostream>

using namespace creator;

// Se ejecuta en un Xvfb propio. Nunca usar la pantalla de la sesión del usuario.
int main(int argc,char **argv) {
    gtk_init(&argc,&argv);
    assert(argc==2 && g_getenv("FUYI_XVFB_TEST"));
    auto d=XOpenDisplay(nullptr);
    assert(d && DisplayWidth(d,0)==640 && DisplayHeight(d,0)==480);
    auto root=DefaultRootWindow(d);
    auto gc=XCreateGC(d,root,0,nullptr);
    XSetForeground(d,gc,0x193aca);
    XFillRectangle(d,root,gc,300,207,16,14);
    XSetForeground(d,gc,0x08e161);
    XFillRectangle(d,root,gc,305,210,3,8);
    XSync(d,False);
    g_autoptr(GdkPixbuf) sample=gdk_pixbuf_get_from_window(gdk_get_default_root_window(),300,207,16,14);
    assert(sample && gdk_pixbuf_save(sample,argv[1],"png",nullptr,nullptr));

    Desktop desktop;
    std::atomic_bool stop=false;
    auto run=[&](Step s) { assert(desktop.run(s,{},stop).empty()); };
    run({"locate",argv[1]});
    assert(desktop.vars["punto"]=="308,214");
    run({"pixel","305,210",0,"#08e161"});

    Capture capture;
    assert(capture.start(true));
    std::vector<Step> events;
    auto poll=[&](bool paused=false) {
        XSync(d,False);
        return capture.poll(5,5,80,30,paused,true,events);
    };
    auto tap=[&](KeySym sym) {
        auto c=XKeysymToKeycode(d,sym);
        XTestFakeKeyEvent(d,c,True,0);
        XTestFakeKeyEvent(d,c,False,0);
    };
    run({"pointer","left",0,"{punto}"});
    assert(poll() && events.size()==1 && events[0].extra=="308,214" && events[0].option=="left");
    run({"pointer","left",0,"20,10"});
    assert(poll() && events.size()==1);
    run({"pointer","right",0,"100,100"});
    assert(poll(true) && events.size()==1);
    tap(XK_a);
    assert(poll() && events.size()==1);
    tap(XK_Return);
    assert(poll() && events.size()==2 && events.back().option=="Return");
    run({"pointer","down",0,"109,100"});
    assert(poll() && events.size()==3 && events.back().option=="down");
    XTestFakeButtonEvent(d,1,True,0);
    assert(poll());
    XTestFakeMotionEvent(d,0,180,230,0);
    XTestFakeButtonEvent(d,1,False,0);
    assert(poll() && events.size()==4 && events.back().option=="drag");
    tap(XK_F8);
    assert(!poll() && events.size()==4);
    assert(capture.start(false));
    events.clear();
    run({"pointer","up",0,"150,100"});
    assert(poll() && events.empty());
    tap(XK_F8);
    assert(!poll() && events.empty());
    XFreeGC(d,gc);
    XCloseDisplay(d);
    std::cout<<"Creator · detección, grabación, pausa y corte con F8 OK\n";
}
