#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""(v1.1b12) web/emu/funclib-help.js: FUNC's library (firmware/src/fvm_lib.c FVM_LIB) as the emulator's editor shows it
beside its text (web/emu/func-ui.js, the owner's mock-up): each call's signature (the device's own, ui_name.c NM_LIB:
one text for both), what it does (HELP, here: the device shows the signature alone), its family, its state words and its
cost (cycles a sample, the design's estimate).

  tools/gen_funclib_help.py         writes web/emu/funclib-help.js"""
import json, pathlib, re

ROOT = pathlib.Path(__file__).resolve().parent.parent
LIB = (ROOT / "firmware/src/fvm_lib.c").read_text()
NAME = (ROOT / "firmware/src/ui_name.c").read_text()
OUT = ROOT / "web/emu/funclib-help.js"
FAM = {"nw": "OSC", "sw": "OSC", "pl": "OSC", "ss": "OSC", "hm": "OSC", "fm": "OSC", "fo": "OSC", "cr": "OSC",
       "ev": "ENV", "du": "ENV", "pe": "ENV", "ag": "SEQ", "hx": "SEQ", "sq": "SEQ", "sx": "SEQ", "cd": "SEQ", "hz": "SEQ",
       "rf": "FILT", "rh": "FILT", "rb": "FILT", "sl": "FILT", "ds": "FILT", "th": "SAT", "at": "SAT", "ks": "SPACE",
       "dl": "SPACE", "wt": "SMP", "y": "FEEDBACK", "tw": "FEEDBACK", "fb": "BITS", "ca": "BITS", "lg": "CHAOS", "lz": "CHAOS", "dk": "SEQ", "bt": "SWARM", "bn": "SWARM", "bh": "SWARM"}
HELP = {"nw": "fase de la nota MIDI n, en vueltas (desde el t de la voz)", "sw": "sierra sin aliasing (polyBLEP)",
        "pl": "pulso, ancho d 0..1 (PWM)", "ss": "supersaw: 7 sierras a +-d semitonos, en una voz",
        "hm": "aditivo: k armónicos 1/j (hasta 32)", "fm": "FM de 2 operadores: sin(x + i sin(r x))", "fo": "wavefold, ganancia g",
        "cr": "bitcrush: k niveles por unidad", "ev": "decaimiento (1 - min(a r, 1))^c; a edad en beats",
        "du": "subida / ducking min(a r, 1)^c", "pe": "fase de un pitch-env (bombo, tom): la integral de ev",
        "ag": "edad (beats) desde el último paso encendido de la máscara hex m; r pasos por beat",
        "hx": "bit i (0..15) de la máscara m", "sq": "nota base 36 del texto por el reloj (r por beat); otro carácter: silencio",
        "sx": "nota base 36 del texto en el índice i", "cd": "tono j del acorde tipo k (0..7)", "hz": "nota MIDI a Hz",
        "rf": "pasa bajos resonante de 2 polos (Hz, q 0..0.98)", "rh": "pasa altos resonante de 2 polos",
        "rb": "pasa banda resonante de 2 polos", "sl": "slew: r por muestra a lo sumo", "ds": "sample and hold a hz",
        "th": "tanh", "at": "atan x 2/pi", "ks": "Karplus-Strong en la línea de la parte (nota n, feedback g)",
        "dl": "comb corto, ms <= 34 (la línea de la parte)", "wt": "tabla k de DRUM-W, fase x, m entre sus 4 cuadros",
        "y": "la salida anterior de la voz (feedback: sin(w+y*2)); la voz muestra a muestra",
        "tw": "un t propio de la voz que avanza r por muestra (r = 1 normal; con y, tiempo realimentado); INT",
        "fb": "x como float32: se borran los 23-b bits bajos de su mantisa (b 0: sólo octavas); el glitch de bits",
        "lg": "mapa logístico x r (1 - x), un paso por muestra; 0..1 (r 3.57..4 caos)",
        "lz": "Lorenz integrado por muestra: s velocidad, a sigma, b rho, c beta (un número del texto); x / 20",
        "ca": "autómata celular elemental regla r (0..255): la celda x&31, una generación cada 32 x; 0 / 1",
        "dk": "devuelve a; cada vez que la edad a vuelve a empezar (un golpe) dispara el DUCK de MASTER, como el bombo de DRUM; su parte no se duckea (dk(1): sólo eso)",
        "bt": "cercanía 0..1 del dispositivo Bluetooth i (0..3; bt() el más cercano), suavizada; BLUETOOTH AIR",
        "bn": "cuántos dispositivos hay cerca (0..4); INT", "bh": "un número propio 0..1 del dispositivo i (timbre, escala); 0 sin él"}
COST = {"nw": 35, "sw": 55, "pl": 75, "ss": 360, "hm": 30, "fm": 70, "fo": 32, "cr": 40, "ev": 45, "du": 40, "pe": 60,
        "ag": 40, "sq": 32, "sx": 30, "hx": 20, "cd": 24, "hz": 30, "rf": 55, "rh": 58, "rb": 58, "sl": 25, "ds": 30,
        "th": 30, "at": 35, "ks": 60, "dl": 50, "wt": 45, "y": 220, "tw": 22, "fb": 30, "lg": 30, "lz": 90, "ca": 28, "dk": 14, "bt": 26, "bn": 12, "bh": 22}

EXAMPLES = [  # the owner's 'definitiva' (87 BPM future funk), ported to the library: a part each, RUN PLAY
    ('DEF KICK', 'func{let z=ag(0x8888,4);return at(sin(39.5*z+670*pe(z,4.83,12))*ev(z,4.83,.5)*1.44)*1.3;}'),
    ('DEF SNARE', 'func{let q=ag(0x0808,4);return at((rh(rnd(T),1700,.5)*(ev(q,27.6,3)/3+ev(q,3.45,2)*du(q,10.4,1.5))*2+sin(69*q+1380*pe(q,34.5,6)+138*pe(q,17.3,2))*ev(q,6.9,2)*1.7)*1.2)*1.3;}'),
    ('DEF HAT', 'func{let h=(sqr(T*400)+sqr(T*270)+sqr(T*261.5)+sqr(T*185)+sqr(T*152)+sqr(T*102.5))*.5+rnd(T)*.2;let k=1+(int(P*4)%4==2);return (rh(h,7000,.4)+rb(h,4570,.7)*.2)*ev(ag(0x7777,4),3.45/k,6)*1.04*k;}'),
    ('DEF BASS', 'func{let m=18.4+sx("aaaaaaaa666666883333555566666688",P*2);let u=P*4%1;let g=nw(m);let q=fix(int((g-.75)*256)^153)/384;return at((sin(g*.5)-.5)*2.4+(q-lp(q,.2)+rf(q,9000/(1+u*20)+30,.67))*1.2/(1+u))*du(ag(0x8888,4),4,3);}'),
    ('DEF BASS PW', 'func{let u=P*4%1;return at(lp(pl(30.05+sx("aaaaaaaa666666883333555566666688",P*2)-12*(int(P*2)&1),1-u*.2)+u*.4-1,.9/(1+u*14))*.84/(1+u))*du(ag(0x8888,4),4,3)*.8;}'),
    ('DEF LEAD', 'func{let F=ag(0x0D550D00+(P%32<16)*87,2);let i=P*2%64;let j=ph(hz(54.4+sin(T*1.43)*.22+sx("aaaahaaff88dd6655555haaff88ddiha88aaaaaaaaa",i<32?i:i-(i<53)*11-21)));return hp(sqr(j)/(2+F*27)+(sqr(j*2)+sqr(j*4)/2)/(4+F*21),.17)*du(ag(0x8888,4),4,3)*.6;}'),
]


def main():
    names = re.findall(r"\{\{'(\w)',(?:'(\w)'|0)\},(\d+),(\d+),(\d+)\}", LIB)
    body = re.search(r'static const char NM_LIB\[\] = (.*?);\n', NAME, re.S).group(1)
    text = "".join(eval(s) for s in re.findall(r'"(?:[^"\\]|\\.)*"', body))   # (C's adjacent strings, ASCII escapes)
    helps = text.split("\0")
    assert len(names) == len(helps) == 37, (len(names), len(helps))
    rows = []
    for (a, b, ar, st, fl), sig in zip(names, helps):
        nm = a + b
        desc = HELP[nm]
        assert sig.startswith(nm + "(") or sig == nm, (nm, sig)
        rows.append(f'  {{ name: "{nm}", sig: {json.dumps(sig)}, help: {json.dumps(desc, ensure_ascii=False)}, fam: "{FAM[nm]}", state: {st}, line: {int(fl) >> 3 & 1}, cost: {COST[nm]} }},')
    OUT.write_text("// SPDX-License-Identifier: GPL-3.0-only\n// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)\n"
                   "// (v1.1b12) FUNC's library for the editor: written by tools/gen_funclib_help.py from firmware/src/fvm_lib.c and\n"
                   "// ui_name.c NM_LIB (the device's own help). Do not edit by hand.\n"
                   "export const FUNCLIB_FAMS = [\"OSC\", \"ENV\", \"SEQ\", \"FILT\", \"SAT\", \"SPACE\", \"SMP\", \"FEEDBACK\", \"BITS\", \"CHAOS\", \"SWARM\"];\n"
                   "export const FUNCLIB = [\n" + "\n".join(rows) + "\n];\n"
                   "// the owner's 'definitiva' (87 BPM): a part each, RUN PLAY (the delay and the reverb its space)\n"
                   "export const FUNCLIB_EXAMPLES = [\n" + "\n".join(f"  {{ name: {json.dumps(n)}, text: {json.dumps(t)} }}," for n, t in EXAMPLES) + "\n];\n")
    print(f"funclib help: {len(rows)} calls -> {OUT.relative_to(ROOT)}")


main()
