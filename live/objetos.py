"""Objetos de FuyiOS. La luz viene de arriba y la base descansa sobre y=92."""
from functools import lru_cache, cached_property


def mix(a, b, t):
    def rgb(color):
        return bytes.fromhex(color[1:])
    return '#' + bytes(round(x+(y-x)*t) for x, y in zip(rgb(a), rgb(b))).hex()


WHITE, INK = '#ffffff', '#0b192e'


def light(c, t=.5):
    return mix(c, WHITE, t)


def dark(c, t=.5):
    return mix(c, INK, t)


def paint(fill, edge='', width=1):
    border = f' stroke="{edge}" stroke-width="{width}"' if edge else ''
    return f'fill="{fill}"{border}'


def path(d, *args):
    return f'<path d="{d}" {paint(*args)}/>'


def line(d, color, width=1):
    return path(d, 'none', color, width)


def rect(x, y, w, h, r, *args):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" {paint(*args)}/>'


def oval(x, y, rx, ry, *args):
    return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" {paint(*args)}/>'


def dot(x, y, r, *args):
    return oval(x, y, r, r, *args)


def group(body, move='', opacity=1):
    return f'<g transform="{move}" opacity="{opacity}">{body}</g>'


class Art:
    def __init__(self, small, palette, accent, ink=WHITE):
        self.small = small
        self.base, self.ink = palette or (accent, ink)
        self.original = not palette
        self.accent = self.ink if self.base in ('#f9f9fb', '#232429') else self.base
        self.defs = []

    @cached_property
    def steel(self):
        return self.grad('#465467', '#d7e0e8', WHITE, '#a8b4c1', '#647184', '#dae0e7', '#556274', axis='h')

    @cached_property
    def edge(self):
        return self.grad(WHITE, '#afb8c2', '#505969', '#d9e1eb')

    @cached_property
    def paper(self):
        return self.grad(WHITE, '#faf9f6', '#ecedf1', '#c0c8d4', axis='d')

    def grad(self, *colors, axis='v'):
        kind = 'radialGradient' if axis == 'r' else 'linearGradient'
        direction = {'v':'x2="0" y2="1"', 'h':'x2="1" y2="0"', 'd':'x2=".7" y2="1"',
                     'r':'cx=".5" cy=".5" r=".5"'}[axis]
        name = f'g{len(self.defs)}'
        stops = []
        for i, val in enumerate(colors):
            color, _, opacity = val.partition('/')
            stops.append(f'<stop offset="{i/(len(colors)-1):.4f}" stop-color="{color}" stop-opacity="{opacity or 1}"/>')
        self.defs.append(f'<{kind} id="{name}" {direction}>' + ''.join(stops) + f'</{kind}>')
        return f'url(#{name})'

    def enamel(self, c):
        return self.grad(light(c,.73), light(c,.28), c, dark(c,.22), dark(c,.4))

    def render(self, body, radius=43, baseline=92):
        # Sombra de contacto elíptica. Evita filtros de desenfoque en Harbour.
        shadow = oval(50, baseline, radius, 6, self.grad('#061021/.55','#061021/.23','#061021/0',axis='r'))
        size = 48 if self.small else 512
        return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" '
                'viewBox="0 0 100 100" stroke-linejoin="round" stroke-linecap="round">'
                '<defs>' + ''.join(self.defs) + '</defs>' + shadow + body + '</svg>')


FOLDERS = {
    'files': '',
    'home': 'M31 58L50 42L69 58H64V74H54V61H46V74H36V58Z',
    'downloads': 'M44 42H56V58H68L50 76L32 58H44Z',
    'documents': 'M37 41H54L64 51V76H37ZM53 44V53H61ZM42 58V61H59V58ZM42 66V69H56V66Z',
    'videos': 'M30 46H57V72H30ZM60 54L72 47V71L60 64Z',
    'pictures': 'M28 45H72V74H28ZM32 49V67L43 55L51 64L56 59L68 69V49ZM60 51A4 4 0 1 1 59.9 51Z',
    'folder-music': 'M42 47L66 41V66A8 6 0 1 1 62 61V51L46 55V70A8 6 0 1 1 42 65Z',
}


def folder(a, key):
    c = a.base
    edge = dark(c,.57)
    back = 'M8 82L5 19Q5 13 11 13H35C41 13 41 21 48 21H88Q94 21 94 27L91 81Z'
    body = path(back, a.grad(light(c,.46), c, dark(c,.5)), edge, 1.4)
    body += line('M7 20Q7 15 12 15H35C40 15 41 23 48 23H88Q92 23 92 27', light(c,.8), 1.3)
    if not a.small:
        body += line('M12 19H33M12 22H36', dark(c,.2), .7)
    body += rect(10, 26, 80, 50, 2, '#ffffff', dark(c,.42), .7)
    body += path('M9 31L88 28L90 57H10Z', a.paper, '#a7b6c1', .65)
    body += line('M10 32L89 29', WHITE, 1.2)
    front = 'M3 39Q2 34 8 34H92Q98 34 97 39L92 84Q91 89 86 89H14Q9 89 8 84Z'
    body += group(path(front, edge, edge, 1.2), 'translate(0 1.5)')
    body += path(front, a.grad(light(c,.64), light(c,.31), light(c,.13), dark(c,.09)), dark(c,.36), 1)
    body += line('M4.6 39Q4 35.5 9 35.5H91Q96 35.5 95.4 39', light(c,.9), 1.5)
    body += group(line('M5 40L10 84Q10 87 15 87H85Q90 87 90 84L95 40', WHITE, 1), opacity=.43)
    if not a.small:
        body += path('M6 42Q28 35 52 48T94 43L91 79Q90 87 84 87H16Q10 87 9 79Z',a.grad('#ffffff/.22','#ffffff/0'))
        body += group(line('M12 82H88', edge, .8), opacity=.33)
        body += group(line('M12 83H88', WHITE, .8), opacity=.45)
    if not a.original:
        body += rect(10,16,23,5,2,a.enamel(a.ink))
        body += line('M8 36H92',a.ink,2.5)
    if FOLDERS[key]:
        badge = FOLDERS[key]
        color = dark(c,.49) if a.original else a.ink
        body += '<g fill-rule="evenodd">' + group(path(badge,light(c,.85)),'translate(0 1.3)',.81)
        body += path(badge, a.grad(dark(color,.23),color),dark(c,.42), .6) + '</g>'
    return a.render(body,49,90)


def basket(a, key):
    full = key == 'trash-full'
    c = '#b9c3cd' if a.original else a.base
    rim = a.grad(dark(c,.7), light(c,.8), WHITE, c, dark(c,.4), light(c,.82), dark(c,.6),axis='h')
    wall = 'M14 23C14 37 86 37 86 23L77 84C76 96 24 96 23 84Z'
    body = oval(50,84,27,9,rim,'#344153',1.4) + oval(50,82,26,7,'#58636e')
    body += oval(50,23,36,11,a.grad('#47525e',c,'#304155',axis='h'),'#4e5661',1.4)
    body += line('M15 23C15 10 85 10 85 23',WHITE,1.4)
    if full:
        for x,y,r in [(24,9,-19),(48,8,14),(33,4,4),(51,15,29)]:
            paper = path('M0 5L8 0L20 3L24 0L29 8L26 32H1Z',a.paper,'#848fa0',1)
            paper += path('M0 5L8 0L12 9L20 3L17 18L26 32L3 30Z',a.grad(WHITE,'#a5afb9',WHITE))
            paper += path('M0 5L12 9L4 19L11 30L0 30ZM20 3L24 0L29 8L21 13Z','#c6cdd4')
            body += group(paper, f'translate({x} {y}) rotate({r} 12 16)')
    body += path(wall, a.grad(dark(c,.6)+'/0.84',WHITE+'/0.48',c+'/0.48',dark(c,.52)+'/0.83',c+'/0.68',axis='h'),dark(c,.54),1)
    a.defs.append('<clipPath id="basket">'+path(wall,WHITE)+'</clipPath>')
    if full:
        body += '<g clip-path="url(#basket)">'+rect(14,27,72,55,0,a.paper)
        body += path('M20 34L39 44L46 29L57 50L74 39L54 72L32 56L62 83H25Z','#b6c2cd')+'</g>'
    # Vidrio esmerilado con tres ranuras, legibles también a 24 px.
    body += path(wall,a.grad(light(c,.45)+'/.65',c+'/.56',dark(c,.3)+'/.82'))
    body += group(line('M32 43L36 76M50 45V78M68 43L64 76',dark(c,.55),4),opacity=.58)
    body += group(line('M34 43L38 76M52 45V78M70 43L66 76',WHITE,2),opacity=.53)
    for curve in ('M14 23C14 37 86 37 86 23','M25 83C26 93 74 93 75 83'):
        body += line(curve,'#3d4958',6.3)+line(curve,rim,4.9)
        body += group(line(curve,WHITE,1.1),'translate(0 -1.3)',.9)
    if not a.original:
        body += line('M14 23C14 37 86 37 86 23', a.ink, 3)
        body += line('M32 43L36 76M50 45V78M68 43L64 76', a.ink, 4)
    return a.render(body,38)


def display(a, key):
    c = a.accent
    body = path('M42 63L38 83L29 89Q27 92 33 92H67Q73 92 71 89L62 83L58 63Z',
                a.grad('#414758','#5a6470','#c9d2de',WHITE,'#909aab'),'#545866',1)
    body += line('M30 90H70',WHITE)
    top,bottom = 10,77
    body += rect(3,top+1,94,bottom-top,6,INK,INK,1.5)
    body += rect(3,top,94,bottom-top,6,a.edge,'#253242')
    body += rect(5,top+2,90,bottom-top-5,4,'#151b24','#373b44')
    body += rect(8,15,84,53,2,a.grad(dark(c,.28),light(c,.52),light(c,.87)))
    body += path('M8 59L30 29L44 48L58 39L92 59V68H8Z',dark(c,.27))
    body += path('M8 62L53 48L92 37V68H8Z',dark(c,.64))
    if key=='panel':
        body += rect(18,54,64,10,2,a.paper)
    if key=='ventanas':
        body += rect(15,21,42,29,3,WHITE,INK)+rect(34,32,46,30,3,a.paper,INK)
    if key=='escritorio':
        body += ''.join(rect(73,y,13,8,1.5,WHITE) for y in (20,33,46))
    body += path(f'M8 {top+6}H92V{top+14}L8 {top+41}Z',a.grad('#fff/.24','#fff/.02'))
    return a.render(body,47,92)


def stationery(a, key):
    c = a.base
    board = rect(13,14,74,78,4,dark(c,.6),'#333846',1.2)
    board += rect(13,12,74,78,4,a.enamel(c),dark(c,.44),1.1)
    paper = a.paper
    board += rect(16,18,68,69,1,paper,'#707887',.9)
    if not a.small:
        board += line('M17 84H83M17 86H83','#9f9c92',.55)
    board += rect(13,10,74,23,4,a.enamel(c),dark(c,.5),1.2)
    board += line('M15 32H85',dark(c,.64))
    for j in range(3):
        for i in range(4):
            if (i,j) in [(0,0),(3,2)]:
                continue
            selected = i==2 and j==1
            board += rect(24+i*15,39+j*15,9,9,2,a.enamel(a.accent) if selected else '#414c5a')
    for x in (26,50,74):
        board += dot(x,19,4,dark(c,.72),light(c,.43),.8)
        board += rect(x-3,5,6,15,3,a.steel,'#515863',.7)
    return a.render(board,46)


def clock(a, key):
    c = a.accent
    body = dot(50,50,45.5,a.steel,'#172138',1.5)+dot(50,50,43,a.edge,'#f8fcff',1)
    body += dot(50,50,39.5,a.grad(WHITE,WHITE,'#e8ebf1','#acb6c6',axis='r'),dark(c,.57),2)
    for i in range(60):
        if i%5 and a.small:
            continue
        tick = line('M50 15V22',INK,3.6) if not i%5 else line('M50 15V17','#374059',.9)
        body += group(tick, f'rotate({6*i} 50 50)')
    body += line('M33 39L50 50L73 34',INK,5)
    body += line('M54 40L38 78',c,2.1)+dot(50,50,4.2,c,INK,.7)
    return a.render(body,38,94)


def hardware(a, key):
    c = a.accent
    if key=='mouse':
        body = oval(50,83,24,10,'#364859')
        body += path('M19 53C19 17 30 4 50 4S81 17 81 53C81 84 66 93 50 93S19 84 19 53Z',
                     a.steel,'#414a57',1.2)
        body += rect(21,5,58,83,29,a.grad(WHITE,'#fafbff','#c5d1dd','#8191a0'), '#778797',.9)
        body += line('M50 6V41M22 42Q50 35 78 42','#939daf',1.2)
        body += rect(44,17,12,23,6,'#465468',WHITE)
        body += rect(46,18,8,19,4,a.enamel(c))
        return a.render(body,35)
    if key=='teclado':
        body = rect(2,23,96,59,5,'#586579',INK,1)+rect(2,20,96,59,5,a.edge,'#48556a')
        for y in range(25,75,13):
            for x in range(7,93,11):
                if y==64 and 29<x<73:
                    continue
                w = 42 if y==64 and x==29 else 9
                color = c if w>9 else '#242935'
                body += rect(x,y,w,10,1.7,a.grad(light(color,.26),color),INK,.8)
                body += line(f'M{x+1} {y+10.5}h{w-2}',WHITE,.65)
        return a.render(body,48,82)
    if key=='energia':
        body = rect(86,41,11,18,3,a.edge,'#424d60',1.2)
        body += rect(4,27,85,46,6,a.grad('#8e9daf',WHITE,'#6a7686','#414956','#b0becb'),INK,1)
        body += rect(9,29,75,42,3,a.grad(dark(c,.4),light(c,.75),light(c,.2),c,dark(c,.6),c),dark(c,.64))
        body += path('M58 16L30 55H45L38 84L68 44H52Z',a.grad(WHITE,WHITE,'#bac6d3'),dark(c,.63),1.3)
        return a.render(body,44,77)
    if key=='drivers':
        pins = ''
        for x in range(26,77,12 if a.small else 8):
            pins += rect(x-2,5,4,19,1,a.steel,'#524b45',.7)
        body = ''.join(group(pins,f'rotate({i} 50 50)') for i in (0,90,180,270))
        body += rect(16,16,68,68,4,a.grad('#768294','#222833','#0a0f16'),INK,1.2)
        body += rect(21,21,58,58,3,a.grad(dark(c,.61),dark(c,.86)),INK,1)
        body += rect(32,32,36,36,1,a.steel) + rect(35,35,30,30,1,a.enamel(c))
        body += dot(27,27,2,'#c8d2da')
        return a.render(body)
    # Cono de aluminio con suspensión de goma.
    body = path('M7 42Q7 36 13 36H23L54 14V86L23 64H13Q7 64 7 58Z',a.edge,INK,1)
    body += rect(8,36,17,28,4,a.enamel(c),dark(c,.55))
    body += oval(54,50,13,36,a.steel,'#38425b',1)
    body += oval(54,50,10,31,a.grad('#5b6676','#1e2630',INK,axis='h'),WHITE,1.1)
    body += oval(50,50,6,13,a.edge)
    for x,h in ((75,15),(84,25)):
        d=f'M{x} {50-h}Q{x+h*.78} 50 {x} {50+h}'
        body += line(d, dark(c,.6),6.5)+line(d,light(c,.42),4.5)
    return a.render(body,36,88)


def wheel(a, key):
    body = dot(50,50,45,a.steel,INK,1.2)+dot(50,50,42,a.edge,WHITE)
    colors = ('#f6414c','#ff9023','#ffdc2b','#a7d929','#22bb62','#0cbbc2','#0a9ae8','#4561e1','#8d4cd3','#e9349c')
    for i,color in enumerate(colors):
        body += group(path('M50 50L50 10A40 40 0 0 1 74.1 18.1Z',color),f'rotate({36*i} 50 50)')
    body += dot(50,50,40,a.grad('#fff/.5','#fff/0','#111d37/.26',axis='r'),INK,.75)
    body += dot(50,50,18,a.steel,INK,1)+dot(50,50,14,a.enamel(a.accent),'#556879')
    return a.render(body,37,94)


def document(a,key):
    pdf = key=='atril'
    c = a.accent
    body = rect(12,10,76,82,5,a.enamel(a.base),dark(a.base,.6),1.3) if not pdf else ''
    body += path('M19 8H60L81 29V89H19Z', a.paper,'#59667a',1.2)
    body += path('M60 8L81 29H60Z',a.edge,'#687687',.8)
    body += line('M26 35H70M26 44H72M26 53H58M26 62H70M26 71H62M26 80H54','#748498',2.4)
    if pdf:
        body += rect(10,45,80,28,3,a.enamel(c),dark(c,.6),1)
        body += line('M22 66V52H34V59H22M43 66V52H49Q61 59 49 66ZM65 66V52H77M66 59H75',WHITE,3.5)
    else:
        body += rect(33,5,34,16,4,a.edge,'#334455',1.3)+rect(39,9,22,5,2,dark(c,.65))
    return a.render(body)


def bell(a,key):
    c = a.base
    body = dot(50,82,10,a.enamel(c),dark(c,.61),1)
    body += dot(50,16,8,'none',dark(c,.74),7)+dot(50,16,8,'none',a.edge,4)
    body += path('M13 76C35 60 12 23 50 18C88 23 65 60 87 76Z',
                 a.grad(dark(c,.57),c,WHITE,light(c,.22),dark(c,.45),light(c,.72),dark(c,.34),axis='h'),dark(c,.69),1.3)
    body += rect(11,73,78,8,4,a.enamel(c),dark(c,.62),1)
    body += line('M26 63H74',dark(c,.6),6)+line('M26 62H74',a.ink,4)
    return a.render(body,36,94)


OBJECTS = {
    'preferences-system-notifications':(bell,'#e0a22e','#854224'),
    'mouse':(hardware,'#65acdd'), 'teclado':(hardware,'#899bad'),
    'drivers':(hardware,'#5c998f'), 'energia':(hardware,'#67ce34'), 'audio-volume-high':(hardware,'#445466'),
    'color':(wheel,'#fafaff'), 'atril':(document,'#df3941'), 'portapapeles':(document,'#be8459'),
    **{name:(folder,'#459fe3') for name in FOLDERS},
    'trash':(basket,'#a1b0c4'), 'trash-full':(basket,'#a1b0c4'),
    'escritorio':(display,'#259adc'), 'video-display':(display,'#408ada'),
    'ventanas':(display,'#526bcf'), 'panel':(display,'#a45abb'),
    'calendar':(stationery,'#e22832'), 'clock':(clock,'#e33c35')
}


# Las apps comparten un cristal de color. Los lugares mantienen su silueta
# para poder distinguir una carpeta de un lanzador a tamaños chicos.
CRISTAL = {
    'apps': '#6754d8', 'store': '#166cde', 'settings': '#405572',
    'preferences-system': '#405572', 'mousepad': '#1378be', 'notes': '#d5790d',
    'xfce4-terminal': '#213551', 'musica': '#d33676', 'buscar': '#247ad4',
    'wall': '#0a988f', 'fondos': '#2579ca', 'fuyi': '#7348cc',
    'utilities-system-monitor': '#0f756f', 'camera': '#5458b0',
}


def cristal(a, key):
    def tile(drawing):
        # Reservar el margen superior incluso en la variante de 32 px.
        return a.render(group(drawing, 'translate(0 4) scale(1 .96)'))
    color = a.base
    ink = WHITE if a.original else a.ink
    # Una base de esmalte mate y un solo borde de luz. En los temas teñidos
    # se conserva el contraste elegido por la persona.
    face = a.grad(light(color,.27),color,dark(color,.19))
    rim = a.grad(light(color,.55),dark(color,.35))
    body = rect(5,6,90,89,21,rim)
    body += rect(6,7,88,85,20,face)
    if not a.small:
        body += group(line('M10 23Q13 9 28 9H72Q87 9 90 23',WHITE,1.4),opacity=.43)
    if a.original:
        # Herramientas reconocibles aun sin texto y a 24 px.
        if key in ('settings','preferences-system'):
            plate = rect(5,6,90,89,21,a.grad('#f7f9fc','#bbc8da','#8093ac'))
            plate += rect(7,8,86,83,19,a.grad('#fafcff','#c7d2e1'))
            for x,y,c in ((61,34,'#078868'),(39,66,'#3855aa')):
                plate += rect(18,y-11,64,23,11,'#f8fafc')
                plate += rect(18,y-12,64,22,11,a.grad(dark(c,.24),c,light(c,.26)))
                plate += dot(x,y,10,'#193e62')+dot(x,y-1,10,a.paper)
            return tile(plate)
        if key == 'xfce4-terminal':
            body += rect(13,17,74,66,10,'#10192a','#617590',1.5)
            body += line('M26 34L42 49L26 64',WHITE,6)
            body += line('M49 65H71','#6fe6bd',6)
            return tile(body)
        if key == 'notes':
            sheet = rect(5,7,90,88,19,a.grad('#ffdf68','#ed9f19'))
            sheet += path('M6 32H94V73Q94 93 74 93H26Q6 93 6 73Z',a.paper)
            sheet += line('M24 48H76M24 62H76M24 76H56','#61728c',4)
            sheet += dot(28,20,4,WHITE)+dot(72,20,4,WHITE)
            return tile(sheet)
        if key in ('wall','fondos'):
            body += dot(68,30,11,'#ffdc84')
            body += path('M6 63L38 25L68 66L94 46V72Q94 92 74 92H26Q6 92 6 72Z',
                         a.grad('#f7ffff','#81d3ed','#2970b1'))
            body += path('M6 70Q35 43 64 67L94 57V72Q94 92 74 92H26Q6 92 6 72Z',
                         a.grad('#4dd7b5','#086e86') if key=='wall' else a.grad('#66b6fc','#2648ac'))
            return tile(body)
        if key == 'mousepad':
            body += rect(21,18,55,65,6,a.paper)
            body += line('M31 32H59M31 44H50M31 56H40','#758ba6',3)
            pencil = rect(56,18,15,49,2,a.grad('#ffdf77','#f99818',axis='h'),'#ad6218',1)
            pencil += path('M56 67H71L63.5 82Z','#f6d2a7')+path('M60 75H67L63.5 82Z',INK)
            pencil += rect(56,18,15,10,2,'#f2746d')+rect(56,28,15,6,0,a.steel)
            return tile(body+group(pencil,'rotate(35 64 50)'))
        if key == 'apps':
            for x,y,c in ((32,32,'#ffe08c'),(68,32,'#83e8d6'),(32,68,'#f7f7ff'),(68,68,'#ffaebc')):
                body += rect(x-13,y-12,26,26,7,dark(color,.32))
                body += rect(x-13,y-14,26,26,7,a.grad(light(c,.6),c))
            return tile(body)
        if key == 'store':
            body += line('M35 44V33A15 15 0 0 1 65 33V44','#cdeaff',6)
            body += path('M24 35H76L81 74Q81 82 73 82H27Q19 82 19 74Z',a.paper)
            body += line('M50 48V70M39 59H61','#1765c8',6)
            return tile(body)
        if key == 'musica':
            body = rect(5,6,90,89,21,a.grad('#fc8176','#e3407a','#87348f',axis='d'))
        if key == 'fuyi':
            body += line('M47 34L52 29A14 14 0 0 1 72 49L63 58Q57 64 50 60','#89f6ed',8)
            body += line('M53 66L48 71A14 14 0 0 1 28 51L37 42Q43 36 50 40',WHITE,8)
            return tile(body)
    def mark(c):
        if key == 'apps':
            return (rect(25,25,21,21,7,c)+dot(65,35,11,c)+rect(54,54,21,21,7,c)
                    +group(rect(26,55,19,19,5,c),'rotate(45 35.5 64.5)'))
        if key in ('settings','preferences-system'):
            return ''.join(line(f'M27 {y}H{x-8}M{x+8} {y}H73',c,5)+dot(x,y,6,'none',c,4)
                           for x,y in ((42,31),(58,50),(42,69)))
        if key == 'xfce4-terminal':
            return line('M28 33L44 49L28 65M51 66H72',c,7)
        if key == 'store':
            return (line('M39 41V35A11 11 0 0 1 61 35V41',c,5)
                    +'<g fill-rule="evenodd">'+path('M29 38H71L75 68Q76 75 68 75H32Q24 75 25 68ZM50 46L39 57H47V66H53V57H61Z',c)+'</g>')
        if key == 'notes':
            return line('M28 33H72M28 50H72M28 67H56',c,7)
        if key == 'mousepad':
            return (path('M26 71L29 57L60 26Q64 22 68 26L73 31Q77 35 73 39L42 70L27 74ZM55 32L68 45L65 48L52 35Z',c)
                    .replace('<path','<path fill-rule="evenodd"')+line('M54 72H73',c,5))
        if key == 'musica':
            return path('M41 60V32L73 24V61A10 8 -20 1 1 68 54V39L46 45V67A10 8 -20 1 1 41 60Z',c)
        if key == 'buscar':
            return dot(45,44,19,'none',c,6)+line('M59 58L74 73',c,7)
        if key == 'camera':
            return (rect(24,34,52,36,10,'none',c,5)+dot(50,52,10,'none',c,5)+line('M40 28H60',c,5))
        if key == 'utilities-system-monitor':
            return line('M21 52H34L43 29L56 71L65 46L70 52H79',c,5)
        if key == 'fuyi':
            return line('M47 34L52 29A14 14 0 0 1 72 49L63 58Q57 64 50 60M53 66L48 71A14 14 0 0 1 28 51L37 42Q43 36 50 40',c,6)
        return dot(65,33,8,c)+path('M20 70L42 30L56 55L63 46L81 70ZM35 52L42 48L49 52L42 39Z',c).replace('<path','<path fill-rule="evenodd"')
    body += group(mark(dark(color,.64)), 'translate(0 2)', .24)
    body += mark(ink)
    return tile(body)


OBJECTS.update({name:(cristal,color) for name,color in CRISTAL.items()})


@lru_cache(maxsize=128)
def svg(key, compact, palette=None):
    draw, *colors = OBJECTS[key]
    return draw(Art(compact, palette, *colors), key)
