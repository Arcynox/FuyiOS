#include <webp/encode.h>
#define main session_main
#include "../live/imagenes.c"
#undef main

int main(void) {
    g_autofree char *dir = g_dir_make_tmp("fuyi-imagenes-XXXXXX", NULL);
    g_assert_nonnull(dir);
    g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,8,8);
    gdk_pixbuf_fill(pix, 0xff0000ff);
    g_autofree char *png = NULL;
    gsize size;
    g_assert_true(gdk_pixbuf_save_to_buffer(pix,&png,&size,"png",NULL,NULL));
    g_assert_null(image_type((guint8 *)"html",4));
    g_assert_null(image_type((guint8 *)png,LIMIT+1));
    g_assert_cmpstr(image_type((guint8 *)png,size),==,"png");
    g_assert_null(image_type((guint8 *)"<html>página</html>",20));
    g_autofree char *jpeg = NULL;
    gsize bytes;
    g_assert_true(gdk_pixbuf_save_to_buffer(pix,&jpeg,&bytes,"jpeg",NULL,NULL));
    g_assert_cmpstr(image_type((guint8 *)jpeg,bytes),==,"jpg");
    guint8 *webp = NULL;
    bytes = WebPEncodeLosslessRGBA(gdk_pixbuf_get_pixels(pix),8,8,gdk_pixbuf_get_rowstride(pix),&webp);
    g_assert_cmpstr(image_type(webp,bytes),==,"webp");
    WebPFree(webp);
    g_assert_null(download("file:///tmp/documento"));
    g_assert_null(download("https://example.org/a\r\nhttps://example.org/b"));
    g_assert_null(download("https://user@example.org/a"));
    g_autofree char *first = save_image(dir,(guint8 *)png,size,"png");
    g_autofree char *next = save_image(dir,(guint8 *)png,size,"png");
    g_assert_cmpstr(first,==,"Imagen.png");
    g_assert_cmpstr(next,==,"Imagen (2).png");
    g_autofree char *path = g_build_filename(dir,first,NULL);
    g_autofree char *copy = g_build_filename(dir,next,NULL);
    g_autofree char *content = NULL;
    gsize length;
    g_assert_true(g_file_get_contents(path,&content,&length,NULL));
    g_assert_cmpmem(content,length,png,size);
    g_unlink(path);
    g_unlink(copy);
    g_assert_cmpint(g_rmdir(dir),==,0);
}
