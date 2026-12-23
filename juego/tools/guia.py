#!/usr/bin/python3
"""Genera la guía apaisada con capturas y muestras del mismo trazado que usa la carrera."""
import csv
import math
from pathlib import Path
import cairo
import gi
for library, version in (("Pango","1.0"), ("PangoCairo","1.0"), ("GdkPixbuf","2.0")):
    gi.require_version(library, version)
from gi.repository import Pango, PangoCairo, GdkPixbuf

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "juego/guia"
W,H = 960,540
OUT = ROOT / "build/guia.pdf"
DARK, NAVY, INK = "081830","102545","16365a"
SOFT, PALE, WHITE = "406184","e5edf7","ffffff"
PAPER, TEAL, MINT, YELLOW = "f3f7fc","00786e","4af9e6","ffda33"
RED, BLUE = "f83b45","1374da"
PI=math.pi
pdf=cairo.PDFSurface(str(OUT),W,H)
pdf.set_metadata(cairo.PDF_METADATA_TITLE, "Tony Kart · Almería | Guía de juego")
pdf.set_metadata(cairo.PDF_METADATA_AUTHOR, "Tony Kart · Almería")
pdf.set_metadata(cairo.PDF_METADATA_SUBJECT, "Mandos, personajes, objetos, campeonatos y mapas de los ocho circuitos")
ctx=cairo.Context(pdf)
page=0
issues=[]
photos={}
with (SRC/"pistas.csv").open(encoding="utf-8") as file:
    rows=list(csv.DictReader(file))
courses=[[v for v in rows if int(v["pista"])==i] for i in range(8)]
def color(hexcode):
    ctx.set_source_rgb(*(v/255 for v in bytes.fromhex(hexcode)))
def path(x,y,w,h,r=0):
    ctx.new_path()
    if not r:
        ctx.rectangle(x,y,w,h)
        return
    r=min(r,h/2,w/2)
    for dx,dy,a in ((w-r,r,-.5),(w-r,h-r,0),(r,h-r,.5),(r,r,1)):
        ctx.arc(x+dx,y+dy,r,PI*a,PI*(a+.5))
    ctx.close_path()
def rect(x,y,w,h,c,r=0):
    path(x,y,w,h,r)
    color(c)
    ctx.fill()
def dot(x,y,r,c):
    ctx.new_path()
    ctx.arc(x,y,r,0,2*PI)
    color(c)
    ctx.fill()
def polygon(points,c):
    ctx.new_path()
    ctx.move_to(*points[0])
    for v in points[1:]:
        ctx.line_to(*v)
    ctx.close_path()
    color(c)
    ctx.fill()
def line(points,width,c):
    ctx.new_path()
    ctx.move_to(*points[0])
    for v in points[1:]:
        ctx.line_to(*v)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    ctx.set_line_width(width)
    color(c)
    ctx.stroke()
def label(x,y,w,txt,sz=18,c=INK,weight=500,align="left",limit=1,spacing=2,slant=False):
    lay=PangoCairo.create_layout(ctx)
    desc=Pango.FontDescription()
    desc.set_family("Inter Display" if weight>=700 else "Inter")
    desc.set_weight(weight)
    if slant:
        desc.set_style(Pango.Style.ITALIC)
    desc.set_absolute_size(round(Pango.SCALE*sz))
    lay.set_font_description(desc)
    lay.set_width(int(w*Pango.SCALE))
    lay.set_wrap(Pango.WrapMode.WORD_CHAR)
    lay.set_alignment({"left":Pango.Alignment.LEFT,"right":Pango.Alignment.RIGHT,"center":Pango.Alignment.CENTER}[align])
    lay.set_text(txt,-1)
    lay.set_spacing(int(Pango.SCALE*spacing))
    _,height=lay.get_pixel_size()
    if lay.get_line_count()>limit or y+height>H+.1:
        issues.append((page,txt,lay.get_line_count(),height))
    color(c)
    ctx.move_to(x,y)
    PangoCairo.show_layout(ctx,lay)
    return y+height
def photo(name,x,y,width,r=14):
    if name not in photos:
        source=SRC/(name+".jpg")
        if source.exists():
            _,iw,ih=GdkPixbuf.Pixbuf.get_file_info(str(source))
            pic=cairo.ImageSurface(cairo.FORMAT_RGB24,iw,ih)
            pic.set_mime_data(cairo.MIME_TYPE_JPEG,source.read_bytes())
        else:
            pic=cairo.ImageSurface.create_from_png(str(SRC/(name+".png")))
        photos[name]=pic
    pic=photos[name]
    height=width*pic.get_height()/pic.get_width()
    ctx.save()
    ctx.translate(x,y)
    radius=r if r>0 else width*.5
    path(0,0,width,height,radius)
    ctx.clip()
    ctx.scale(width/pic.get_width(),height/pic.get_height())
    ctx.set_source_surface(pic,0,0)
    ctx.paint()
    ctx.restore()
    return height
def link(x,y,w,h,n):
    ctx.tag_begin(cairo.TAG_LINK,f"page={n} rect=[{x} {y} {w} {h}]")
    ctx.tag_end(cairo.TAG_LINK)
def checks(x,y,size,c1=WHITE,c2=NAVY):
    for k in range(3):
        for j in range(6):
            rect(x+j*size-k*1.6,y+k*size,size+.15,size+.15,c2 if (k+j)%2 else c1)
def start(title,section):
    global page
    page+=1
    pdf.add_outline(cairo.PDF_OUTLINE_ROOT,title,f"page={page}",0)
    rect(0,0,W,H,PAPER)
    if page>1:
        rect(0,0,W,7,TEAL if page>=13 else BLUE)
        label(34,21,535,section.upper(),13,TEAL,800)
        label(32,40,866,title,38,NAVY,900)
        checks(884,31,7,NAVY,YELLOW)
        rect(32,500,896,1,"d4dfef")
        label(34,510,169,"TONY KART · ALMERÍA",13,INK,800)
        label(225,510,132,"Índice general",13,TEAL,700)
        link(218,503,123,33,2)
        label(361,510,138,"Ver circuitos",13,TEAL,700)
        link(350,503,136,33,8)
        if page>2:
            label(635,510,88,"Anterior",13,TEAL,700,"center")
            link(635,503,88,33,page-1)
        if page<17:
            label(735,510,88,"Siguiente",13,TEAL,700,"center")
            link(735,503,88,33,page+1)
        label(835,510,90,f"{page:02d} / 17",13,SOFT,700,"right")
def end():
    ctx.show_page()
def bullet(idx,y,title,text,x=36,w=398,limit=3):
    dot(x+16,y+17,16,NAVY)
    label(x,y+5,32,str(idx),18,YELLOW,900,"center")
    label(x+45,y+1,w-45,title,21,NAVY,800)
    return label(x+45,y+33,w-45,text,16,SOFT,500,"left",limit,3)
def tag(x,y,w,name,bg=NAVY,fg=WHITE):
    rect(x,y,w,32,bg,16)
    label(x+4,y+6,w-8,name,16,fg,800,"center")
def bar(x,y,w,title,desc,c=TEAL):
    label(x,y,w,title,21,c,800)
    return label(x,y+31,w,desc,16,INK,500,limit=4,spacing=3)
def tip(text):
    rect(32,433,896,53,"daeeed",12)
    label(51,448,852,text,17,TEAL,700,"center")

start("Tony Kart · Almería","")
rect(0,0,W,H,DARK)
polygon([(455,0),(960,0),(960,540),(307,540)],"12488e")
polygon([(465,0),(565,0),(421,540),(320,540)],"116ec8")
checks(45,34,11)
label(125,40,280,"GUÍA DE JUEGO",18,MINT,800)
label(27,87,381,"TONY",106,WHITE,900,slant=True)
label(23,177,390,"KART",113,YELLOW,900,slant=True)
rect(43,312,253,45,RED,22)
label(48,317,244,"A L M E R Í A",26,WHITE,900,"center")
photo("grupo",352,92,582,21)
label(377,438,544,"Ocho pilotos. Dos copas. Toda la ciudad por delante.",18,WHITE,700,"center")
tag(44,431,214,"Abrir el índice",MINT,NAVY)
link(43,426,222,48,2)
label(45,484,310,"ANDROID   /   1.2.0   /   SIN CONEXIÓN",13,"a8c6e8",800)
end()

start("De la instalación a la salida","Primeros pasos")
bullet(1,111,"Copia TonyKart.apk","Abre el archivo en tu teléfono Android 6 o posterior con OpenGL ES 3.0.",w=416)
bullet(2,219,"Instala el juego","Si Android lo solicita, permite a esa aplicación instalar el APK. Puedes desactivar el permiso al terminar.",w=416,limit=4)
bullet(3,355,"Juega en horizontal","El juego guarda los datos en el móvil. Para actualizar, instala el nuevo APK firmado con la misma clave sobre el anterior.",w=416,limit=4)
rect(476,91,452,399,NAVY,20)
label(505,110,380,"Índice",26,WHITE,900)
for j,(title,n) in enumerate([("Tu primera carrera",3),("Pilotos, coches y pinturas",4),("Giro, derrape y salto",5),("Los seis objetos",6),("Copas y contrarreloj",7),("Mapa de circuitos",8),("Premios y guardado",17)]):
    y=153+j*46
    label(505,y,342,title,18,WHITE,700)
    label(854,y,45,f"{n:02d}",18,YELLOW,900,"right")
    if j<6:rect(505,y+34,394,1,"30517a")
    link(491,y-6,424,43,n)
end()

start("Tu primera carrera","Ponte al volante")
photo("seleccion",32,102,526)
bullet(1,100,"Jugar", "En la portada, pulsa Jugar y elige Carrera rápida. Deja el gas automático y la ayuda alta.",x=584,w=346)
bullet(2,211,"El Zapillo", "Toca la pista, elige Paseo y pulsa «¡A correr!». Puedes saltar el tutorial y la panorámica.",x=584,w=346)
bullet(3,322,"¡Ya!", "El kart arranca tras la cuenta atrás. Sigue las flechas de la pista durante tres vueltas.",x=584,w=346)
tip("Toca «?» en la portada para repetir el tutorial en cualquier momento.")
end()

start("Elige en el garaje","48 combinaciones disponibles desde el inicio")
for j,name in enumerate(("Tony","Bruno","Vega","Manu","Camu","Gavi","Pita","Indalín")):
    x=34+j*113
    photo(f"cara{j}",x+17,99,69,-1)
    label(x,170,102,name,17,NAVY,800,"center")
photo("garaje",31,208,416)
label(49,450,381,"Arrastra el kart para girarlo y pulsa Listo.",15,SOFT,600,"center")
cols=(478,652,749,849)
for j,title in enumerate(["Modelo","Velocidad","Aceleración","Agarre"]):
    label(cols[j],211,165 if not j else 82,title,14,TEAL,800,"left" if not j else "center")
for i,row in enumerate([("Clásico",7,7,7),("Buggy",6,9,6),("Fórmula",10,5,6),("Todoterreno",5,7,9),("Retro",9,7,5),("Lancha",7,5,9)]):
    y=239+i*33
    if not i%2: rect(469,y-2,462,33,PALE,8)
    for j,value in enumerate(row):
        label(cols[j],y+3,165 if not j else 82,str(value),17,NAVY,800 if not j else 600,"left" if not j else "center")
label(476,450,458,"Valores sobre 10. Solo el modelo cambia la conducción.",15,SOFT,600)
end()

start("Las manos en el volante","Conducción")
photo("derrape",32,99,454)
photo("gas",501,99,427)
bar(36,367,427,"Derrape y turbo","Mantén una flecha y Derrape. Al ver «¡Suelta!», levanta el pulgar derecho. El destello rosa da un turbo más largo.")
bar(506,353,417,"Gas y freno","En manual, mantén Gas o Derrape. Pulsa Freno para parar. Las rampas naranjas dan un impulso al aterrizar y las flechas azules aceleran.")
end()

start("Seis objetos para cambiar la carrera","Cajas azules con interrogación")
powers=[
 ("Turbo de levante","Acelera durante 2,6 s. Guárdalo para una recta o una salida de curva."),
 ("Escudo solar","Absorbe un ataque durante 6,5 s. Actívalo si aparece el aviso de tomate."),
 ("Tomate teledirigido","Persigue al rival más cercano que tengas delante. Si no encuentra objetivo, sigue la pista."),
 ("Charco de aceite","Deja una mancha detrás del kart. Colócala tras una curva o a la salida del atajo."),
 ("Onda de bocina","Hace trompear a los rivales que estén a menos de 13 m y destruye los tomates cercanos."),
 ("Rebufo magnético","Aprovecha la estela de los karts que van por delante, incluso en otro carril.")]
for i,(title,desc) in enumerate(powers):
    x=32+(i%2)*454
    y=98+(i//2)*111
    rect(x,y,442,103,WHITE,17)
    photo("objeto"+str(i+1),x+12,y+17,68,-1)
    label(x+93,y+8,338,title,19,NAVY,800)
    label(x+93,y+34,335,desc,15,SOFT,500,limit=3)
tip("Recoge una caja y toca el icono de la derecha. Tras un golpe tienes 2,65 s de protección.")
end()

start("Puntos y mejores tiempos","Campeonato y contrarreloj")
photo("continuar",32,101,432)
photo("fantasma",496,101,432)
bar(33,357,432,"Campeonato","Cada carrera de la copa reparte 15, 12, 10, 8, 6, 4, 2 y 1 puntos. En caso de empate cuentan las victorias y después el puesto en la cuarta carrera.")
bar(497,357,430,"Contrarreloj","Tres vueltas a solas, sin objetos. Tu mejor carrera crea un fantasma. La cifra bajo el crono indica cuántos metros le sacas o te faltan para alcanzarlo.")
end()

start("Ocho recorridos por Almería","Toca el nombre de una pista para abrir su ficha")
for col,(name,c) in enumerate([("Copa del Mar",BLUE),("Copa de la Alcazaba",TEAL)]):
    x=32+col*456
    rect(x,100,438,53,c,14)
    label(x+22,112,368,name,23,WHITE,800)
    for j in range(4):
        i=col*4+j
        course=courses[i]
        y=165+j*63
        rect(x,y,438,56,WHITE,12)
        dot(x+30,y+28,17,NAVY)
        label(x+10,y+16,40,str(i+1),18,YELLOW,900,"center")
        label(x+60,y+15,244,course[0]["nombre"],19,NAVY,800)
        label(x+313,y+18,100,course[-1]["metro"]+" m",15,c,700,"right")
        link(x,y,438,56,9+i)
tip("Las distancias indican una vuelta. Las calles se han adaptado para correr y tomar atajos.")
end()

def circuit_map(data,x,y,w,h):
    def coords(item):
        return float(item["x"]),float(item["z"])
    axis=[coords(m) for m in data if m["tipo"]=="eje"]
    left=min(pt[0] for pt in axis)
    right=max(pt[0] for pt in axis)
    low=min(pt[1] for pt in axis)
    high=max(pt[1] for pt in axis)
    k=min((w-43)/(right-left),(h-43)/(high-low))
    def xy(pt):
        return x+w/2+(pt[0]-(left+right)/2)*k,y+h/2+(pt[1]-(low+high)/2)*k
    rect(x,y,w,h,NAVY,20)
    line([xy(pt) for pt in axis+[axis[0]]],12,DARK)
    line([xy(pt) for pt in axis+[axis[0]]],6,WHITE)
    for v in data:
        if v["tipo"] not in ("turbo","salto","meta"): continue
        a,b=xy(coords(v))
        dot(a,b,9,DARK)
        if v["tipo"]=="salto":
            polygon([(a-7,b+5),(a,b-7),(a+7,b+5)],"ff9039")
        elif v["tipo"]=="meta":
            polygon([(a-7,b-8),(a+8,b),(a-7,b+8)],YELLOW)
        elif abs(float(v["lateral"]))>float(v["ancho"]):
            dot(a,b,8,MINT)
            dot(a,b,4,DARK)
        else:
            rect(a-5,b-5,10,10,"3cbcff",2)
    for j,(s,c) in enumerate([("Meta",YELLOW),("Salto","ff9039"),("Turbo","3cbcff"),("Atajo",MINT)]):
        a,b=x+16+j*(w-20)/4,y+h+23
        dot(a,b,7,NAVY)
        if j==0:polygon([(a-3,b-4),(a+4,b),(a-3,b+4)],c)
        if j==1:polygon([(a-4,b+3),(a,b-4),(a+4,b+3)],c)
        if j==2:rect(a-3,b-3,6,6,c)
        if j==3:
            dot(a,b,5,c)
            dot(a,b,2,NAVY)
        label(a+12,b-10,63,s,14,INK,700)
def card(i,spot,scene,hint,advice):
    data=courses[i]
    name=data[0]["nombre"]
    dist=int(data[-1]["metro"])
    sign=next(v for v in data if v["tipo"]=="señal")
    side="derecha" if float(sign["lateral"])>0 else "izquierda"
    section="Copa del Mar" if i<4 else "Copa de la Alcazaba"
    main=f"{i+1:02d}   {name}"
    start(main,section + "   /   Circuito "+str(i%4+1)+" de 4")
    tag(537,40,148,"3 vueltas",PALE,INK)
    tag(695,40,154,f"{dist} m por vuelta",NAVY,WHITE)
    photo(f"viaje{i}-1",32,97,475)
    circuit_map(data,523,97,405,231)
    photo(f"barrio{i}-{scene}",32,377,196)
    label(241,378,269,spot,19,NAVY,800)
    label(241,405,265,hint,15,SOFT,500,limit=4)
    label(525,378,398,"Atajo por la "+side,19,TEAL,800)
    label(525,405,398,f"Señal verde a {int(sign['metro'])} m de la salida. "+advice,15,SOFT,500,limit=4)
    end()
card(0,"Maestro Padilla",0,"El auditorio de ladrillo queda a la izquierda. Busca la rampa en la curva de Nueva Almería.",
     "Sigue por la izquierda tras el salto y pisa las flechas del ramal. Una vez fuera, cruza a la derecha para encadenar el siguiente turbo.")
card(1,"Estación de Almería",0,"Cruza bajo el Cable Inglés y sigue el muelle. Una rampa marca la curva junto a la estación.",
     "Al pasar la estación, cambia de lado. Entra por el bordillo turquesa de la derecha y mantén ese lado para el turbo de los 797 m.")
card(2,"Faro de San Telmo",1,"El faro del dique anuncia el giro de la dársena. En la subida verás la torre blanca de San Telmo.",
     "Hay dos impulsos a la izquierda en apenas 68 m. El primero está en el atajo. Céntrate después del segundo para saltar antes de la meta.")
card(3,"Recinto ferial y estadio",0,"Pasa bajo la portada iluminada. En la recta de la noria, busca la rampa del lado derecho.",
     "La rampa y el desvío están en lados opuestos. Para entrar con margen, evita el salto y arrímate a la izquierda antes de la señal.")
card(4,"Plaza Vieja",3,"Entra en la plaza entre soportales. Busca el Pingurucho y la torre del Ayuntamiento.",
     "Muévete a la derecha tras la primera rampa. Al salir del ramal conserva el carril derecho para coger el siguiente impulso camino de la plaza.")
card(5,"Catedral y Almedina",1,"Junto a las palmeras, fíjate en el Sol de Portocarrero. Guarda un turbo para la cuesta.",
     "El turbo de la derecha llega justo antes del desvío. Si buscas el atajo, deja pasar esas flechas y apunta al bordillo turquesa de la izquierda.")
card(6,"Ladera de La Chanca",0,"Tras San Roque llegan las casas de colores. Corrige el giro antes de bajar hacia Pescadería.",
     "Cuando veas las cuevas, toma el carril izquierdo. Evita la rampa de la derecha y aprovecha las flechas del ramal en la bajada.")
card(7,"Muralla de Jayrán",2,"En la subida, apunta a la rampa bajo el arco. La muralla se ve desde el otro lado de La Hoya.",
     "En el fondo de La Hoya elige entre saltar a la izquierda o tomar el desvío de la derecha. Si vas por el atajo, sal con turbo hacia San Cristóbal.")

start("Tu palmarés se queda en el móvil","Pinturas y guardado")
photo("trofeos",32,100,431)
label(36,359,422,"Tus mejores resultados",21,NAVY,800)
label(36,390,416,"Trofeos reúne el mejor puesto de cada pista, el tiempo de contrarreloj y las medallas de cada copa y dificultad.",16,INK,500,limit=4,spacing=3)
label(498,100,390,"Pinturas especiales",23,NAVY,800)
for j,(name,task,c) in enumerate([("Noche","Gana una carrera.","392469"),("Perla","Acaba un contrarreloj.","fffceb"),("Oro","Gana una copa.","ffc124"),("Aurora","Haz podio en las dos copas.","eb4cde")]):
    y=154+42*j
    dot(514,y,14,NAVY)
    dot(514,y,12,c)
    label(543,y-11,87,name,17,NAVY,800)
    label(627,y-11,295,task,16,SOFT,500)
rect(490,320,439,159,NAVY,17)
label(510,337,394,"Antes de salir",21,MINT,800)
label(510,369,389,"El campeonato se guarda entre pruebas. Para seguir, elige la misma copa y pulsa Continuar. Borrar los datos de la app o desinstalarla elimina el progreso.",16,WHITE,500,limit=5,spacing=3)
end()
assert page==17
pdf.finish()
if issues:
    for issue in issues: print("Revisar el ajuste de texto",issue)
    raise SystemExit(1)
OUT.replace(ROOT/"Guia-Tony-Kart.pdf")
print(f"{page} páginas, {len(photos)} imágenes en Guia-Tony-Kart.pdf")
