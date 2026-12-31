#include "../live/native/flujo.hpp"
#include "../live/native/agenda.hpp"
#include "../live/native/historial.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <cairo-pdf.h>

using namespace creator;
int main(int argc, char **argv) {
    assert(argc == 2);
    auto dir = fs::absolute(argv[1]) / "Acciones de Creator";
    fs::create_directory(dir);
    auto src = dir / "-foto á $(prueba).png";
    auto second = dir / "otra.png";
    acciones::Pix pix(gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, 30, 20), g_object_unref);
    gdk_pixbuf_fill(pix.get(), 0x11c2aaff);
    assert(gdk_pixbuf_save(pix.get(), src.c_str(), "png", nullptr, nullptr));
    fs::copy_file(src, second);
    Rule r{"597c5108-e228-4335-9b8a-a0111e150b78", "Fotos para la web", "image",
           {{"resize", "", 15}, {"rotate", "right"}, {"convert", "webp", 80}, {"suffix", " - lista"}}};
    assert(r.valid() && r.matches(false, "image/png") && !r.matches(true, "image/jpeg"));
    assert(!r.matches(false, "text/plain"));
    {
        Rule actions{r.id,"Automatización","desktop",{{"set","base",0,"ejemplo"},{"repeat","",3},
            {"set","valor",0,"{base} {vuelta}"},{"condition","{valor}",0,"otro"},{"halt",""},
            {"command","printf '%s' {valor}"},{"log","{salida}"}},false};
        assert(actions.valid() && actions.needsReview() && !actions.matches(false,"image/png"));
        Pipeline flow(actions,{});
        while (flow.index<actions.steps.size()) {
            assert(flow.next().empty());
            if (flow.index==5) assert(flow.skipped);
        }
        assert(flow.outputs.empty() && flow.desktop.detail=="ejemplo 3");
        Desktop data;
        std::atomic_bool stop{false};
        auto ini=dir/"preferencias.ini";
        std::ofstream(ini)<<"[General]\nNombre=Fuyi\n";
        assert(data.run({"ini",ini,0,"General/Nombre"},{},stop).empty() && data.vars["salida"]=="Fuyi");
        if (g_getenv("FUYI_TEST_JS")) {
            assert(data.run({"javascript","datos.salida + (2+3)"},{},stop).empty());
            assert(data.vars["salida"]=="Fuyi5");
            assert(!data.run({"javascript","("},{},stop).empty());
        }
        assert(data.run({"binary",src},{},stop).empty());
        assert(data.run({"decode","{salida}",0,dir},{},stop).empty());
        assert(fs::file_size(data.vars["ruta"])==fs::file_size(src));
        assert(data.run({"write","Ejemplo",0,dir},{},stop).empty());
        assert(data.run({"read","{ruta}"},{},stop).empty() && data.vars["salida"]=="Ejemplo");
        assert(data.run({"waitfile","{ruta}"},{},stop).empty());
        assert(data.run({"env","HOME"},{},stop).empty());
        assert(!data.run({"env","COMANDO"},{},stop).empty());
        actions.steps={{"pointer","drag",25,"3,2;10,100"},{"key","<Control>s",20}};
        assert(actions.valid() && actions.usesInput());
        Library macros{{actions},dir/"macros.ini"};
        assert(macros.save() && macros.load());
        assert(macros.rules[0].steps[0].extra=="3,2;10,100");
        actions.steps[0].extra="21,";
        assert(!actions.valid());
        actions.steps={{"repeat","",2}};
        assert(!actions.valid());
        actions.steps={{"alarm","25:00"}};
        assert(!actions.valid());
        actions.scope="image";
        actions.steps={{"log","{nombre}"}};
        Pipeline original(actions,{src});
        assert(original.next().empty() && original.outputs.empty() && original.desktop.detail==src.filename());
        Schedule timer;
        g_autofree char *id=g_uuid_string_random();
        timer.id=id;
        timer.flow=r.id;
        timer.mode="interval";
        timer.inputs={src};
        auto now=time(nullptr);
        timer.advance(now);
        assert(timer.valid() && timer.due==now+900);
        Calendar calendar{{timer},dir/"agenda.ini"};
        assert(calendar.save() && calendar.load() && calendar.active());
        assert(calendar.tasks[0].inputs==timer.inputs);
        timer.mode="weekly";
        timer.weekday=5;
        g_autoptr(GDateTime) date=g_date_time_new_from_unix_local(timer.next(now));
        assert(date && g_date_time_get_day_of_week(date)==5 && g_date_time_get_hour(date)==9);
        timer.mode="daily";
        assert(timer.next(now)>now && timer.next(now)<=now+25*3600);
        timer.mode="once";
        timer.advance(now);
        assert(!timer.enabled);
        timer.mode="watch";
        timer.inputs.clear();
        assert(!timer.valid());
        auto inbox=dir/"Entrada", outbox=dir/"Destino", alias=dir/"Alias";
        fs::create_directory(inbox);
        fs::create_directory(outbox);
        fs::create_directory_symlink(inbox,alias);
        timer.inputs={inbox};
        timer.enabled=true;
        auto reverse=timer;
        reverse.flow=timer.id;
        reverse.inputs={outbox};
        Library watched{{{timer.flow,"Ida","image",{{"copy",outbox}}},
                         {reverse.flow,"Vuelta","image",{{"copy",alias}}}}};
        calendar.tasks={timer,reverse};
        assert(calendar.watchCycle(watched));
        calendar.tasks[1].enabled=false;
        assert(!calendar.watchCycle(watched));
        watched.rules[0].steps.push_back({"write","hola",0,alias});
        assert(calendar.watchCycle(watched));
        g_setenv("XDG_STATE_HOME",dir.c_str(),true);
        History db;
        db.append(now,"=prueba","Agenda","Listo",12,"Paso 1");
        assert(db.rows().size()==1 && db.rows()[0][2]=="Agenda");
        assert(db.exportCsv(dir/"registro.csv"));
    }
    Library lib{{r}, dir / "acciones.ini"};
    assert(lib.save() && lib.load() && lib.rules.size() == 1);
    r = lib.rules.front();
    assert(r.enabled && r.steps.size() == 4 && r.steps[3].option == " - lista");
    auto output = dir / "-foto á $(prueba) - lista.webp";
    for (int i = 0; i < 2; ++i) {
        Pipeline flow(r, {src, second});
        for (size_t j = 0; j < 4; ++j) {
            assert(flow.next().empty());
            assert(flow.index == j + 1);
            if (j != 3) assert(flow.outputs.empty());
        }
        assert(flow.outputs.size() == 2 && flow.outputs[0] == numbered(output, i));
        auto img = acciones::Job{{flow.outputs[0]}, "", "webp", ""}.readImage();
        assert(img && gdk_pixbuf_get_width(img.get()) == 10 && gdk_pixbuf_get_height(img.get()) == 15);
    }
    assert(fs::exists(src) && fs::exists(second));
    Pipeline cancel(r, {src});
    assert(cancel.next().empty());
    cancel.stopped = true;
    assert(!cancel.next().empty() && cancel.outputs.empty());
    auto bad = dir / "mala.png";
    std::ofstream(bad) << "No es una imagen";
    Pipeline corrupt(r, {src, bad});
    assert(!corrupt.next().empty() && corrupt.outputs.empty());
    r.steps.push_back({"archive", "zip"});
    r.steps.push_back({"convert", "png", 90});
    assert(!r.valid());
    r.steps = {{"suffix", "/otra"}};
    assert(!r.valid());
    r.steps = {{"copy", dir}, {"resize", "", 1}};
    assert(!r.valid());
    r.steps = {{"convert", "bogus", 80}};
    assert(!r.valid());
    auto pdf = dir / "prueba.pdf";
    auto surface = cairo_pdf_surface_create(pdf.c_str(), 20, 10);
    cairo_surface_finish(surface);
    cairo_surface_destroy(surface);
    auto dest = dir / "Salida";
    fs::create_directory(dest);
    r.scope = "application/pdf";
    r.steps = {{"pdf", "", 1}, {"resize", "", 100}, {"archive", "tar.gz"}, {"copy", dest}};
    Pipeline docs(r, {pdf});
    for (size_t n = 0; n < r.steps.size(); ++n) assert(docs.next().empty());
    assert(fs::exists(dest / "prueba.png.tar.gz"));
    r.scope = "any";
    r.steps = {{"archive", "tar.gz"}};
    Pipeline bundle(r, {src, dest});
    assert(bundle.next().empty() && fs::exists(dir / "Archivo.tar.gz"));
    auto batch = dir / "Fotos";
    fs::create_directory(batch);
    fs::copy_file(src, batch / "02.png");
    fs::copy_file(src, batch / "01.png");
    fs::copy_file(src, batch / ".oculta.png");
    fs::create_symlink(src, batch / "enlace.png");
    std::ofstream(batch / "texto.txt") << "bolsa\n";
    auto execute = [&](string scope, std::vector<Step> steps, List files) {
        r.scope = scope;
        r.steps = std::move(steps);
        assert(r.valid());
        Pipeline flow(r, files);
        for (size_t i = 0; i < r.steps.size(); ++i) {
            auto err = flow.next();
            if (!err.empty()) std::cerr << r.steps[i].kind << " · " << err << "\n";
            assert(err.empty());
        }
        return flow.outputs;
    };
    auto photos = execute("folder", {{"contents","image"},{"sort","az"},{"crop","1:1"},{"effect","sepia"},
        {"border","white",2},{"watermark","Fuyi"},{"rename","{n} - {nombre}"}}, {batch});
    assert(photos.size() == 2 && fs::path(photos[0]).filename() == "001 - 01.png");
    auto decorated = acciones::Job{{photos.front()}, "", "png", ""}.readImage();
    assert(decorated && gdk_pixbuf_get_width(decorated.get()) == 24 && gdk_pixbuf_get_height(decorated.get()) == 24);
    auto report = execute("folder", {{"contents","file"},{"filter","image"},{"contains",".PNG"},{"sort","za"},
        {"limit","",1},{"inventory","names"}}, {batch});
    string content;
    assert(readText(report.front(), content).empty() && content == "02.png\n");
    auto book = execute("image", {{"images-pdf",""}}, photos);
    assert(fs::exists(book.front()));
    auto merged = execute("application/pdf", {{"merge-pdf",""},{"pdf","",3}}, {book.front(),pdf});
    assert(fs::exists(merged.front()));
    auto textPdf = dir / "texto.pdf";
    surface = cairo_pdf_surface_create(textPdf.c_str(), 200, 100);
    auto cr = cairo_create(surface);
    cairo_move_to(cr, 8, 20);
    cairo_show_text(cr, "FuyiOS");
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    auto extracted = execute("application/pdf", {{"pdf-text",""}}, {textPdf});
    assert(readText(extracted.front(), content).empty() && content.find("FuyiOS") != string::npos);
    auto a = dir / "uno.txt", b = dir / "dos.txt";
    std::ofstream(a) << "  Río  \n\nCasa\nCasa\n";
    std::ofstream(b) << "Patio";
    auto result = execute("text", {{"join",""},{"clean",""},{"unique",""},{"case","lower"},
        {"replace","patio",0,"patios"},{"lines","az"},{"prefix","OK - "}}, {a,b});
    assert(readText(result.front(), content).empty() && content == "casa\npatios\nrío");
    auto counts = execute("text", {{"count",""}}, result);
    assert(readText(counts.front(), content).empty() && content.find("Palabras\t3") != string::npos);
    assert(!matches("media", false, "image/jpeg") && matches("media", false, "video/mp4"));
    r.steps = {{"replace","a",0,"b"},{"copy",dest}};
    auto exchange = dir / "texto.flujo";
    assert(portable(r, exchange) && readText(exchange, content).empty() && content.find(dest.string()) == string::npos);
    Rule imported;
    assert(openPortable(exchange, imported) && !imported.enabled && imported.id.empty());
    assert(imported.steps.back().option.empty() && imported.steps.front().extra == "b" && !imported.problem().empty());
    r.steps = {{"copy","../destino"}};
    assert(!r.valid());
    r.scope = "folder";
    r.steps = {{"contents","image"},{"audio","mp3"}};
    assert(!r.valid());
    r.steps = {{"contents","video"}};
    Pipeline empty(r, {batch});
    assert(!empty.next().empty() && empty.outputs.empty());
    if (getenv("FUYI_TEST_AUDIO")) {
        auto wav = dir / "Silencio.wav";
        // 1 s de silencio PCM mono a 8 kHz.
        unsigned char header[] = {82,73,70,70,164,62,0,0,87,65,86,69,102,109,116,32,16,0,0,0,1,0,1,0,
                                  64,31,0,0,128,62,0,0,2,0,16,0,100,97,116,97,128,62,0,0};
        std::ofstream(wav, std::ios::binary).write(reinterpret_cast<char *>(header), sizeof(header)) << string(16000, 0);
        for (string fmt : {"mp3","flac","wav","ogg"}) {
            auto track = execute("media", {{"audio",fmt}}, {wav});
            assert(fs::file_size(track.front()) > 44 && fs::path(track.front()).extension() == "." + fmt);
        }
        std::cout << "Conversión local a MP3, WAV, FLAC y Ogg OK\n";
    }
    lib.rules[0].enabled = false;
    assert(lib.save() && lib.load() && !lib.rules[0].enabled);
    std::ofstream(lib.file) << "[invalido]\nsteps=3";
    assert(!lib.load() && lib.rules.empty());
    assert(lib.save() && lib.load() && lib.rules.empty());
    std::cout << "Creator · flujos, filtros, copias y validación OK\n";
}
