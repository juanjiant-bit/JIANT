#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""(V10.9.77) JIANT FM's two cheat sheets, built from the firmware itself so they never go stale:
docs/cheatsheet/controls.html and sound.html (the EAR look of tools/gen_cheatsheets.py), then
tools/render_cheatsheets.mjs (or the Python fallback below) makes the PNGs and PDFs.

  python3 tools/gen_cheatsheets_fw.py FIRMWARE_TREE          (dumps with FIRMWARE_TREE/tools/dump_cheatsheet.c)
  python3 tools/gen_cheatsheets_fw.py FIRMWARE_TREE --render (and renders docs/cheatsheet-controls/sound.png/.pdf)

Facts read from the firmware: every section's pages (web/manual/nav.js, tools/gen_manual.py) with their four knobs as
the screen names them, every engine's EDIT knobs and modes, and every hold layer's keys as its keyboard map names them.
The panel's buttons and combinations are written here (they follow docs/MANUAL.md's "The panel")."""
import html
import json
import os
import re
import subprocess
import sys
import tempfile

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(R, 'docs', 'cheatsheet')
FW = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else R

E = html.escape


def dump():
    ver = re.search(r'#define FELUCCA_VERSION "([^"]+)"', open(os.path.join(FW, 'firmware/src/felucca.c')).read()).group(1)
    with tempfile.TemporaryDirectory() as t:
        exe = os.path.join(t, 'dump')
        subprocess.run(['cc', '-O1', '-w', f'-DFELUCCA_VERSION="{ver}"', '-I' + os.path.join(FW, 'build/gen'),
                        '-I' + os.path.join(FW, 'firmware/src'), '-I' + os.path.join(FW, 'tests'), '-o', exe,
                        os.path.join(FW, 'tools/dump_cheatsheet.c'), '-lm'], check=True)
        out = subprocess.run([exe], check=True, capture_output=True, text=True).stdout
    return json.loads(out)


def nav():
    s = open(os.path.join(R, 'web/manual/nav.js')).read()
    return json.loads(s[s.index('{'):s.rindex('}') + 1])


CSS = re.search(r'CSS = """(.*?)"""', open(os.path.join(R, 'tools/gen_cheatsheets.py')).read(), re.S).group(1) + """
.kb { position: relative; height: 128px; margin: 6px 0 2px; }
.kb .w { position: absolute; top: 0; height: 128px; border-radius: 0 0 9px 9px; background: #e9e2cf; color: #111;
         font: 700 10.5px/1.05 Body, sans-serif; display: flex; align-items: flex-end; justify-content: center; text-align: center;
         padding: 0 1px 7px; overflow-wrap: anywhere; letter-spacing: -.2px; box-shadow: inset -1px 0 0 rgba(0,0,0,.25); }
.kb .w.e { background: #a8a293; }
.kb .b { position: absolute; top: 0; height: 74px; border-radius: 0 0 7px 7px; background: #1f1f25; color: var(--yel); z-index: 2;
         font: 700 10.5px/1.05 Body, sans-serif; display: flex; align-items: flex-end; justify-content: center; text-align: center;
         padding: 0 1px 6px; border: 1.5px solid #3a3a44; border-top: 0; }
.kb .b.e { color: transparent; }
.kn { display: grid; grid-template-columns: repeat(4, 1fr); gap: 3px 8px; font: 600 12.5px/1.3 Mono, monospace; color: var(--mid); }
.kn span { white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.kn span:only-child { grid-column: 1 / -1; white-space: normal; color: var(--dim); }
.pg { font: 800 14px/1.2 var(--display); margin: 9px 0 2px; color: var(--fg); }
.grp { font: 600 11.5px/1.2 Mono, monospace; letter-spacing: 1.4px; color: var(--sky); margin-top: 10px; text-transform: uppercase; }
.small { font-size: 14.5px; }
.modes { font: 600 12px/1.45 Mono, monospace; color: var(--dim); margin-top: 6px; }
"""

COLS = ['#ffd21a', '#ff3d2e', '#ff8fd8', '#17b26a', '#5cc8ff', '#b9a2ff', '#1f3cff', '#f2ecdc']


def page(title, sub, ver, body):
    return f"""<!doctype html><html><head><meta charset="utf-8"><title>{E(title)}</title><style>{CSS}</style></head><body>
<header><img src="signature.png" alt=""><div><h1>{E(title)}</h1><h2>{E(sub)}</h2>
<div class="ver">FIRMWARE {E(ver)} · M-VAVE FM-1 · BUILT FROM THE FIRMWARE ITSELF · JUANJIANT-BIT.GITHUB.IO/JIANT</div></div></header>
<div class="rule"></div>
{body}
</body></html>"""


def sec(t):
    return f'<div class="sec">{E(t)}<span></span></div>'


def card(t, c, inner, cls=''):
    return f'<div class="card {cls}" style="--c:{c}"><h3>{E(t)}</h3>{inner}</div>'


BLK = [1, 2, 3, 5, 6, 8, 9, 10, 12, 13, 15]   # ui_layer.c PK_BLK: a black key left of white key n


def keyboard(m):
    W = 100 / 16.0
    s = '<div class="kb">'
    for i, n in enumerate(m['white']):
        s += f'<div class="w{" e" if not n else ""}" style="left:{i * W:.3f}%;width:{W:.3f}%">{E(n)}</div>'
    for i, n in enumerate(m['black']):
        x = BLK[i] * W - W * 0.34
        s += f'<div class="b{" e" if not n else ""}" style="left:{x:.3f}%;width:{W * 0.68:.3f}%">{E(n) or "·"}</div>'
    return s + '</div>'


def knobs(lbls):
    if not any(l and l != '-' for l in lbls):
        return ''
    return '<div class="kn">' + ''.join(f'<span>{i + 1} {E(l) if l and l != "-" else "·"}</span>' for i, l in enumerate(lbls)) + '</div>'


K = lambda t: f'<span class="k">{E(t)}</span>'


def controls(d, nv):
    ver = d['version']
    lay = d['layers']
    body = sec('The panel')
    body += '<div class="grid g2">'
    body += card('Encoders and knobs', COLS[0], f"""<table>
<tr><td class="n" style="--c:var(--yel)">SELECT</td><td>Walks the section's pages. With a button held: {K('GLO')} tempo, {K('HOME')} the generator, {K('EDIT')} the sound dice, any other section button jumps there.</td></tr>
<tr><td class="n" style="--c:var(--red)">ALGORITHM</td><td>Picks the track T1–T6 from any page.</td></tr>
<tr><td class="n" style="--c:var(--pink)">PRESETS</td><td>The track's sounds, everywhere. On SEQ pages: the step cursor (how you reach steps 17–64). {K('EDIT')} held: the next engine.</td></tr>
<tr><td class="n" style="--c:var(--grn)">KNOB 1–4</td><td>The four cards on screen. Fast sweeps, slow fine-tunes. A step held + a knob: a lock on that step.</td></tr>
<tr><td class="n" style="--c:var(--sky)">OCT− OCT+</td><td>Octave (both: back to 0). On action pages and dialogs: {K('OCT−')} back / no, {K('OCT+')} do it / yes. A note held: vibrato / bend.</td></tr>
</table>""")
    body += card('Buttons: tap and hold', COLS[1], f"""<table>
<tr><th>BUTTON</th><th>TAP</th><th>HOLD</th></tr>
<tr><td class="n" style="--c:var(--yel)">HOME</td><td>ECOSYSTEM → BEING → SONG → GENERATOR</td><td>MENU</td></tr>
<tr><td class="n" style="--c:var(--red)">EDIT</td><td>The sound's pages</td><td>EDIT layer (INIT, RECALL; DRUM: mute sounds)</td></tr>
<tr><td class="n" style="--c:var(--pink)">SEQ</td><td>STEP → PATTERN → EUCLID → …</td><td>SEQ EDIT (see the keys below)</td></tr>
<tr><td class="n" style="--c:var(--grn)">FX</td><td>TRACK → BUSES → DELAY → REVERB → …</td><td>Punch-in FX</td></tr>
<tr><td class="n" style="--c:var(--sky)">GLO</td><td>PADS → MIXER → SETUP → ENV</td><td>Mutes, solos, tap tempo, UNDO</td></tr>
<tr><td class="n" style="--c:var(--lil)">ENV · LFO · ARP</td><td>Their pages</td><td>—</td></tr>
<tr><td class="n" style="--c:var(--yel)">SCL</td><td>KEY → CHORD → HARMONY</td><td>The keys set the root</td></tr>
<tr><td class="n" style="--c:var(--red)">SAVE</td><td>TOOLS → PROJECT → SOUND</td><td>Capture parts A–D, NAME</td></tr>
<tr><td class="n" style="--c:var(--pink)">REC</td><td>Arm / disarm the track</td><td>Write the song; alone and let go: UNDO (MENU › SYSTEM › REC UNDO)</td></tr>
<tr><td class="n" style="--c:var(--grn)">PLAY</td><td>Start / stop</td><td>+ F3–B3 play part A–D; alone: PANIC</td></tr>
</table>""")
    body += '</div>'

    body += sec('Hold a button: the keys become shortcuts')
    body += '<div class="grid g2">'
    show = [('FX held · punch-in effects', 'FX', 'synth', 'The black keys mute; the audio effects (REPEAT … STRETCH) are the PERFORM FX extra.'),
            ('GLO held · mixer', 'GLO', 'synth', ''),
            ('SEQ held · SEQ EDIT', 'SEQ', 'synth', 'Select steps, pick an action with KNOB 3, OCT+ does it. A DRUM track: the black keys pick the lane.'),
            ('SAVE held · parts and names', 'SAVE', 'synth', 'F3–B3 capture the music into part A–D.'),
            ('REC held · write the song', 'REC', 'synth', 'F3–B3 add a pass of part A–D at the end.'),
            ('EDIT held · on a DRUM track', 'EDIT', 'drum', 'The black keys mute the kit\'s sounds.'),
            ('SCL held · the root', 'SCL', 'synth', '')]
    for i, (t, l, ctx, note) in enumerate(show):
        body += card(t, COLS[i % len(COLS)], keyboard(lay[l][ctx]) + (f'<p class="dim small">{E(note)}</p>' if note else ''))
    body += '</div>'

    body += sec('Combinations')
    combos = [('GLO + SELECT', 'Tempo, from any page'), ('GLO + PLAY', 'Restart from the top without stopping'),
              ('SEQ + PLAY (playing)', 'Resync every track on the next bar'), ('GLO + G4', 'UNDO the last big change (again: redo)'),
              ('GLO + A4', 'RESOUND: new sounds for every track, the song kept'), ('OCT+ on GLO › MIXER', 'KNOB 4: BPM or the DJ FILTER (remembered)'),
              ('FX + KNOB 1', 'The master DJ FILTER'), ('EDIT + PRESETS', 'The next / previous engine'),
              ('HOME + SELECT', 'The generator'), ('EDIT + SELECT', 'The sound dice'),
              ('SEQ + G5', 'Clear the cursor step'), ('SEQ + REC', 'Clear all sequences (asks first)'),
              ('REC + a section button', 'Clear that part\'s automation'), ('SAVE + C5', 'Rename'),
              ('SAVE + REC', 'Save every part and the song'), ('Steps held + SELECT / + REC', 'Copy / paste those steps'),
              ('PLAY held', 'PANIC: every note off'), ('OCT− + OCT+ at power-on', 'Hardware calibration')]
    body += '<div class="grid g3">'
    third = (len(combos) + 2) // 3
    for c in range(3):
        rows = ''.join(f'<tr><td class="n" style="--c:{COLS[(c * third + i) % 8]}">{E(a)}</td><td>{E(b)}</td></tr>'
                       for i, (a, b) in enumerate(combos[c * third:(c + 1) * third]))
        body += f'<div class="card"><table>{rows}</table></div>'
    body += '</div>'

    body += sec('Where things are: each button\'s pages and their four knobs')
    syn = {p['title']: p['knobs'] for p in d['synth']}
    drm = {p['title']: p['knobs'] for p in d['drum']}
    body += '<div class="grid g4">'
    for i, ch in enumerate(nv['chains']):
        if ch['ce'] == 'CE_FM6':
            continue
        src = drm if ch['ce'] == 'CE_DRM' else syn
        name = ch['sec'] + (' · ' + ch['label']['en'] if ch.get('label') else '')
        inner, lastg = '', None
        for p in ch['pages']:
            if p['g'] != lastg:
                lastg = p['g']
                inner += f'<div class="grp">{E(ch["groups"][p["g"]])}</div>'
            kn = src.get(p['name'])
            if ch['ce'] == 'CE_SYN' and p['name'] in ('EDIT 1', 'EDIT 2'):
                inner += f'<div class="pg">{E(p["name"])}</div><div class="kn"><span>each engine its own: the Sound sheet</span></div>'
                continue
            kr = knobs(kn) if kn else ''
            if not kr and p['name'] in NOTES:
                kr = f'<div class="kn"><span>{E(NOTES[p["name"]])}</span></div>'
            inner += f'<div class="pg">{E(p["name"])}</div>' + kr
        body += card(name, COLS[i % 8], inner)
    body += '</div>'
    return page('JIANT FM · Controls', 'every button, hold layer, combination and page', ver, body)


EXTRAS = [('DRUM-R', 'Real drums, synthesized: DRUM-X\'s last preset and the REAL voices (SOUND 3 › WAVE).'),
          ('ELÉCTRICA', 'Electric bass and guitar in STRING: presets E.BASS to E.GTR LEAD. OCT− held: palm mute.'),
          ('SAMPLER', 'Record and play samples: 8 slots, USB input or resampling. OCT+ records, saves or empties.'),
          ('MUTANT', 'Talking dubstep basses (TALK, BODY, CHAIN). Without it a MUTANT sound plays as ANALOG.'),
          ('DRONE CLAY', 'The drone with four modulators a track (SEQ › DRONE CLAY).'),
          ('PERFORM FX', 'The FX layer\'s audio effects: REPEAT, REVERSE, FREEZE, TAPE STOP, PITCH, STRETCH.'),
          ('GEN', 'The generator and the dice (on by default; can be left out to free room).')]


EXTRA_ENG = {'MUTANT'}
NOTES = {'MIXER': 'KNOB 1–4 the tracks\' levels; OCT+ turns KNOB 4 BPM / DJ FILTER', 'PADS': 'white keys 1–6 the tracks\' pads',
         'STEP': 'the piano roll: keys write, PRESETS moves the cursor', 'KIT': 'KNOB 1 the kit', 'SOUND': 'KNOB 1 the kit\'s sound, then its knobs',
         'ARRANGE': 'KNOB 1 bar · 2 lane · 3 part · 4 variation', 'PART SLOTS': 'save / load parts A–D', 'PROJECTS': 'save / load projects',
         'USER': 'your saved sounds', 'PRESETS': 'every sound, by type (LIST)', 'KEY': 'the scale and its root (SCL held: the root)',
         'GENERATOR 1': 'HOME + SELECT: generate', 'PUNCH IN': 'the FX layer\'s settings', 'MOD SEQ': 'a step sequence of a parameter'}


def sound(d):
    ver = d['version']
    body = sec('The engines (EDIT: KNOB 1–4 on each page)')
    body += '<div class="grid g4">'
    i = 0
    for e in d['engines']:
        if e['name'] in ('-', '') or not e['pages']:
            continue
        inner = f'<p class="dim small">{e["presets"]} presets</p>'
        modes = ''
        for p in e['pages']:
            if p['title'] == 'FILTER':
                continue
            inner += f'<div class="pg">{E(p["title"])}</div>' + knobs([k['label'] for k in p['knobs']])
            k0 = p['knobs'][0]
            if not modes and k0.get('names') and 2 <= len(k0['names']) <= 30:
                nm = [n for n in k0['names'] if n and n != '-']
                modes = f'<div class="modes">{E(k0["label"])}: ' + ' · '.join(E(n) for n in nm) + '</div>'
        body += card(e['name'] + (' · extra' if e['name'] in EXTRA_ENG else ''), COLS[i % 8], inner + modes)
        i += 1
    body += '</div>'
    body += sec('Extras: add them in JIANT Studio › ENGINES')
    body += '<div class="grid g4">' + ''.join(card(n, COLS[(j + 3) % 8], f'<p class="small">{E(t)}</p>') for j, (n, t) in enumerate(EXTRAS)) + '</div>'
    body += sec('On every track')
    syn = {p['title']: p['knobs'] for p in d['synth']}
    groups = [('Tone', ['LEVEL', 'FILTER', 'FOCUS', 'PLAY', 'MORE']), ('Envelopes', ['ENV', 'ENV DEST', 'ENV 2']),
              ('Modulation', ['MOD', 'LFO', 'LFO 2', 'LFO DEST', 'MSEQ', 'MSEQ 2']),
              ('Effects: track', ['SENDS', 'DIST', 'AUTO PAN', 'OTT']), ('Effects: buses', ['BUSES', 'DLY', 'DLY 2', 'REVERB', 'REVERB 2', 'CHORUS']),
              ('Master', ['MASTER', 'TAPE', 'EQ']), ('Scale and arp', ['SCL', 'CHORD', 'HARMONY', 'ARP']),
              ('Mixer', ['MIXER', 'GLOBAL', 'PADS', 'GLOBAL ENVELOPE'])]
    body += '<div class="grid g4">'
    for j, (g, names) in enumerate(groups):
        inner = ''.join(f'<div class="pg">{E(n)}</div>' + knobs(syn[n]) for n in names if n in syn)
        body += card(g, COLS[j % 8], inner)
    body += '</div>'
    return page('JIANT FM · Sound', 'every engine, extra and sound page', ver, body)


def render(names):
    from playwright.sync_api import sync_playwright
    with sync_playwright() as p:
        b = p.chromium.launch(executable_path=os.environ.get('CHROMIUM', '/usr/bin/google-chrome'))
        for n in names:
            pg = b.new_page(viewport={'width': 1600, 'height': 1000}, device_scale_factor=1.5)
            pg.goto('file://' + os.path.join(OUT, n + '.html'))
            pg.evaluate('document.fonts.ready')
            h = pg.evaluate('document.documentElement.scrollHeight')
            pg.set_viewport_size({'width': 1600, 'height': h})
            pg.screenshot(path=os.path.join(R, f'docs/cheatsheet-{n}.png'), full_page=True)
            pg.pdf(path=os.path.join(R, f'docs/cheatsheet-{n}.pdf'), width='1600px', height=f'{h + 2}px',
                   print_background=True, page_ranges='1')
            print(n, h, 'px')
        b.close()


if __name__ == '__main__':
    d, nv = dump(), nav()
    open(os.path.join(OUT, 'controls.html'), 'w').write(controls(d, nv))
    open(os.path.join(OUT, 'sound.html'), 'w').write(sound(d))
    print('docs/cheatsheet/controls.html, sound.html from', d['version'])
    if '--render' in sys.argv:
        render(['controls', 'sound'])
