"""Tema Xcursor. Cada tamaño se dibuja a su escala, con el mismo punto activo."""
import struct
import cairo

SIZES = (20, 24, 28, 32, 36, 40, 48, 56, 64, 72, 96)
IMAGE = 0xfffd0002
SHAPES = {
    "left_ptr": ((3, 2), "default arrow top_left_arrow left-arrow"),
    "hand2": ((10, 3), "pointer hand hand1 pointing_hand e29285e634086352946a0e7090d73106"),
    "xterm": ((12, 12), "text ibeam"),
}


def draw(name, size):
    surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, size, size)
    c = cairo.Context(surface)
    c.scale(size / 24, size / 24)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    if name == "xterm":
        for w, col in [(3.5, (1,1,1)), (1.6, (.06,.11,.19))]:
            c.set_line_width(w)
            c.set_source_rgb(*col)
            for a,b,x,y in [(12,3,12,21),(9,3,15,3),(9,21,15,21)]:
                c.move_to(a,b)
                c.line_to(x,y)
            c.stroke()
        return surface
    if name == "left_ptr":
        c.move_to(3,2)
        c.line_to(18,13)
        c.curve_to(19,14,18.5,14.7,17.4,14.7)
        c.line_to(12,14.7)
        c.line_to(15.1,20.6)
        c.line_to(11.6,22)
        c.line_to(8.7,16.1)
        c.line_to(4.4,20)
        c.curve_to(3.4,20.7,3,20,3,19)
        c.close_path()
    else:
        c.move_to(8.4,13)
        c.line_to(8.4,4)
        c.curve_to(8.4,1.5,12,1.5,12,4)
        for x,y in [(12,8),(15.3,9),(18.6,10.5)]:
            c.line_to(x,y)
            c.curve_to(x+.7,y-1,x+3.3,y-.8,x+3.3,y+1)
        c.curve_to(22,17,20,19,19,21.5)
        c.line_to(10,21.5)
        c.line_to(3.3,12.2)
        c.curve_to(2.2,10,5,9.3,6.3,10.7)
        c.close_path()
    c.set_source_rgba(0,.03,.1,.4)
    c.set_line_width(2.8)
    c.stroke_preserve()
    c.set_source_rgb(1,1,1)
    c.set_line_width(1.65)
    c.stroke_preserve()
    fill = cairo.LinearGradient(0,2,0,22)
    fill.add_color_stop_rgb(0,.055,.095,.16)
    fill.add_color_stop_rgb(1,.13,.25,.40)
    c.set_source(fill)
    c.fill()
    return surface


def words(*values):
    return struct.pack('<'+'I'*len(values), *values)


def install(root):
    folder = root / "usr/share/icons/FuyiCursor"
    cursors = folder / "cursors"
    cursors.mkdir(parents=True)
    (folder / "index.theme").write_text("[Icon Theme]\nName=Fuyi\nInherits=Adwaita\n")
    for name, ((x,y), aliases) in SHAPES.items():
        header = words(0x72756358, 16, 0x10000, len(SIZES))
        offset = len(header) + len(SIZES)*12
        chunks = bytearray()
        for size in SIZES:
            header += words(IMAGE,size,offset+len(chunks))
            chunks += words(
                36, IMAGE, size, 1, size, size, round(x*size/24), round(y*size/24), 0)
            chunks += draw(name,size).get_data()
        (cursors / name).write_bytes(header+chunks)
        for alias in aliases.split():
            (cursors / alias).symlink_to(name)
