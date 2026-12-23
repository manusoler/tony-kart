#!/usr/bin/env python3
"""Dibuja los mapas de la guía de GitHub con los datos exportados por el motor."""
import csv
from html import escape
from math import atan2, degrees
from pathlib import Path

GUIA = Path(__file__).resolve().parents[1] / "guia"
NOMBRES = ("zapillo", "cable", "puerto", "feria", "purchena", "catedral", "chanca", "alcazaba")
FONDO, TINTA, MENTA = "#0e2648", "#061a34", "#48f7db"
NARANJA, AZUL, ORO = "#ff963d", "#49b8ff", "#ffda39"


def icono(tipo, x, y):
    figura = {
        "meta": f'<path fill="{ORO}" d="M-10-12 14 0-10 12Z"/>',
        "salto": f'<path fill="{NARANJA}" d="M0-13 13 10H-13Z"/>',
        "turbo": f'<rect x="-10" y="-10" width="20" height="20" rx="4" fill="{AZUL}"/>',
        "atajo": f'<circle r="10" stroke="{MENTA}" stroke-width="6" fill="none"/>',
    }[tipo]
    return (f'<g transform="translate({x:.1f} {y:.1f})">'
            f'<circle r="18" fill="{TINTA}"/>{figura}</g>')


def mapa(indice, datos):
    def clase(tipo):
        return [v for v in datos if v["tipo"] == tipo]

    def punto(v):
        return float(v["x"]), float(v["z"])

    eje = clase("eje")
    meta, = clase("meta")
    cartel, = clase("señal")
    atajo, = [v for v in clase("turbo") if abs(float(v["lateral"])) > float(v["ancho"])]
    assert len(clase("salto")) == len(clase("turbo")) == 3
    assert float(atajo["lateral"]) * float(cartel["lateral"]) > 0
    lado = "Izquierda" if float(cartel["lateral"]) < 0 else "Derecha"
    nombre = escape(meta["nombre"])
    largo = f'{int(meta["metro"]):,}'.replace(",", ".")
    entrada = int(cartel["metro"])
    xs, ys = zip(*(punto(p) for p in eje))
    escala = min(436 / (max(xs) - min(xs)), 297 / (max(ys) - min(ys)))

    def posicion(p):
        x, y = punto(p)
        return (258 + (x - (min(xs) + max(xs))/2) * escala,
                251 + (y - (min(ys) + max(ys))/2) * escala)

    curva = " ".join(f"{x:.1f},{y:.1f}" for x, y in map(posicion, eje))
    partes = [f"""<svg xmlns="http://www.w3.org/2000/svg" width="800" height="450" viewBox="0 0 800 450" role="img" aria-labelledby="nombre descripcion">
<title id="nombre">{indice+1:02d} · {nombre} · {largo} m</title>
<desc id="descripcion">Una vuelta en el sentido de las flechas. {lado} en la señal del atajo a {entrada} m. El aro turquesa indica el turbo del desvío.</desc>
<defs>
<pattern id="puntos" width="22" height="22" patternUnits="userSpaceOnUse"><circle cx="11" cy="11" r="1.5" fill="#294567"/></pattern>
<pattern id="bandera" width="20" height="20" patternUnits="userSpaceOnUse"><path d="M0 0h10v10H0zM10 10h10v10H10z" fill="#b0d1ee"/></pattern>
<path id="pista" d="M{curva}Z"/>
</defs>
<rect width="800" height="450" rx="22" fill="{FONDO}"/>
<rect x="14" y="74" width="488" height="356" rx="16" fill="url(#puntos)"/>
<g font-family="Inter,DejaVu Sans,sans-serif" font-weight="700" fill="#fff">
<rect x="20" y="15" width="62" height="46" rx="13" fill="{ORO}"/>
<text x="51" y="48" font-size="29" fill="{TINTA}" text-anchor="middle">{indice+1:02d}</text>
<text x="100" y="49" font-size="33">{nombre}</text>
<rect x="526" y="24" width="60" height="30" fill="url(#bandera)"/>
<text x="766" y="49" text-anchor="end" fill="#cee4ff" font-size="30">{largo} m</text>
<g fill="none" stroke-linejoin="round">
<use href="#pista" stroke="{TINTA}" stroke-width="27"/>
<use href="#pista" stroke="#f4faff" stroke-width="13"/>
</g>"""]
    # Repartir las flechas sin tapar las marcas de las rampas y los aceleradores.
    marcas = clase("turbo") + clase("salto") + [meta]
    for cuarto in range(4):
        t = (cuarto + .52) / 4
        candidatos = [i for i in range(len(eje)) if abs(i / len(eje) - t) < .108]
        for j in sorted(candidatos, key=lambda i: abs(i / len(eje) - t)):
            x, y = posicion(eje[j])
            if min((x - a)**2 + (y - b)**2 for a, b in map(posicion, marcas)) < 37**2:
                continue
            a, b = posicion(eje[(j + 1) % len(eje)])
            giro = degrees(atan2(b - y, a - x))
            partes.append(f'<path d="M-5-7 3 0-5 7" transform="translate({x:.1f} {y:.1f}) rotate({giro:.1f})" stroke="#2b567e" fill="none" stroke-width="4" stroke-linecap="round"/>')
            break
    for v in marcas:
        partes.append(icono("atajo" if v is atajo else v["tipo"], *posicion(v)))
    partes.append(f"""<rect x="519" y="75" width="260" height="354" rx="18" fill="#17395e"/>
<text x="544" y="111" font-size="19" letter-spacing="2" fill="{MENTA}">ATAJO</text>
<text x="544" y="156" font-size="37">{lado}</text>
<text x="544" y="190" font-size="23" fill="#cae2ff">Señal a {entrada} m</text>
<path d="M542 212H755" stroke="#47688a" stroke-width="2"/>""")
    for j, (tipo, titulo) in enumerate((("meta", "Salida y meta"), ("salto", "Rampa"),
                                       ("turbo", "Turbo"), ("atajo", "Turbo del atajo"))):
        y = 247 + j * 47
        partes.append(icono(tipo, 554, y))
        partes.append(f'<text x="585" y="{y+7}" font-size="22">{titulo}</text>')
    return "\n".join(partes + ["</g>", "</svg>", ""])


if __name__ == "__main__":
    with (GUIA / "pistas.csv").open(encoding="utf-8") as file:
        datos = list(csv.DictReader(file))
    for i, nombre in enumerate(NOMBRES):
        destino = GUIA / f"mapa-{nombre}.svg"
        destino.write_text(mapa(i, [v for v in datos if int(v["pista"]) == i]), encoding="utf-8")
