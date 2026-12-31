#include "../live/native/archivos.hpp"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace acciones;

static void checkArchive(const fs::path &path, string password) {
    auto proc = g_subprocess_new(GSubprocessFlags(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_SILENCE),
                                 nullptr, "7z", "t", "--", path.c_str(), nullptr);
    assert(proc);
    password += "\n";
    assert(g_subprocess_communicate_utf8(proc, password.c_str(), nullptr, nullptr, nullptr, nullptr));
    assert(g_subprocess_get_successful(proc));
    g_object_unref(proc);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    fs::path dir = fs::absolute(argv[1]) / "Prueba con espacios";
    fs::create_directory(dir);
    auto source = dir / "-foto con ñ [1]*.png";
    Pix input(gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, 12, 8), g_object_unref);
    gdk_pixbuf_fill(input.get(), 0xff000000);
    assert(gdk_pixbuf_save(input.get(), source.c_str(), "png", nullptr, nullptr));
    for (string fmt : {"png", "jpg", "bmp", "tiff", "webp"}) {
        Job job{{source}, "copia", fmt, ""};
        assert(job.suggestedName()=="copia");
        assert(job.run().empty());
        assert(job.suggestedName()=="copia (2)");
        assert(!job.run().empty());
        job.files = {dir / ("copia." + fmt)};
        auto output = job.readImage();
        assert(output && gdk_pixbuf_get_width(output.get()) == 12 && gdk_pixbuf_get_height(output.get()) == 8);
        auto rgb = gdk_pixbuf_get_pixels(output.get());
        if (fmt == "jpg" || fmt == "bmp")
            assert(rgb[0] > 250 && rgb[1] > 250 && rgb[2] > 250);
        else
            assert(gdk_pixbuf_get_has_alpha(output.get()) && rgb[3] == 0);
    }
    Job small{{source}, "chica", "webp", "", 80, 6, true};
    assert(small.run().empty());
    assert(fs::file_size(dir / "chica.webp") < fs::file_size(source));
    small.files = {dir / "chica.webp"};
    auto resized = small.readImage();
    assert(resized && gdk_pixbuf_get_width(resized.get()) == 6 && gdk_pixbuf_get_height(resized.get()) == 4);
    small.format = "jpg";
    assert(!small.run().empty() && !fs::exists(dir / "chica.jpg"));
    auto folder = dir / "carpeta";
    fs::create_directory(folder);
    std::ofstream(folder / "texto") << "texto";
    Job job{{source, folder}, "grupo", "tar.gz", ""};
    assert(job.run().empty());
    assert(job.suggestedName()=="grupo (2)");
    fs::create_symlink("destino ausente",dir/"grupo (2).tar.gz");
    assert(job.suggestedName()=="grupo (3)");
    job.name = "../fuera";
    assert(job.suggestedName().empty());
    assert(!job.run().empty());
    job = {{folder / "texto"}, "error", "png", ""};
    assert(!job.run().empty() && !fs::exists(folder / "error.png"));
    if (auto program = g_find_program_in_path("7z")) {
        g_free(program);
        for (string fmt : {"7z", "zip", "gz"}) {
            bool gzip = fmt == "gz";
            job = {{source}, "comprimido", fmt, ""};
            if (!gzip)
                job.files.push_back(folder);
            assert(job.run().empty());
            checkArchive(dir / ("comprimido." + fmt), "");
            if (gzip)
                continue;
            job.name = "privado";
            job.password = fmt == "7z" ? "pruéba 1" : "prueba 2";
            assert(job.run().empty());
            checkArchive(dir / ("privado." + fmt), job.password);
        }
        job.password = "ñ";
        assert(!job.validate().empty());
        std::cout << "7z, ZIP, GZ y contraseñas OK\n";
    }
    assert(fs::exists(source) && fs::exists(folder / "texto"));
    for (const auto &e : fs::directory_iterator(dir))
        assert(e.path().filename().string().find(".fuyi-") != 0);
    std::cout << "Conversión de imágenes, TAR.GZ y protección de originales OK\n";
}
