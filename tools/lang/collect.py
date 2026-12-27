#!/usr/bin/env python3
"""Step 1 of the screen's language (docs/ENGINE_MODULES.md): every text the FM-1 can show, in one file.
Writes tools/lang/strings_en.tsv (kind, file:line, length, text) and prints how many bytes each kind takes.
kind: phrase (words a person reads: menus, notices, help), label (short labels: knobs, modes, mostly synth terms
(DECAY, LFO, POLY) that stay as they are in Spanish too), name (sounds, presets, engines: not translated),
skip (console, debug, file names, formats). A first sort by file and shape; the table gets checked by hand."""
import re, glob, os, collections, sys
SRC = os.path.join(os.path.dirname(__file__), '..', '..', 'firmware', 'src')
SKIP_FILES = {'console.c', 'ota.c', 'ota_hw.c', 'bt.c', 'bt_hw.c', 'midi_uart.c', 'libc.c', 'cpu_safe.c', 'icons.c', 'main.c',
              'lcd.c', 'usb.c', 'flash.c', 'editor.c', 'editor_backup.c', 'editor_fm6.c', 'editor_menu.c', 'editor_preferences.c',
              'editor_screen.c', 'editor_wt.c'}
NAME_FILES_RE = re.compile(r'^(presets|preset_|factory|kits?|wt_|gen_tables|fm6_vbank|eng_)')
lit = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
rows = []
for f in sorted(glob.glob(os.path.join(SRC, '*.[ch]'))):
    b = os.path.basename(f)
    lines = open(f, errors='ignore').read().split('\n'); inc = False
    for n, L in enumerate(lines, 1):
        code = L
        if inc:
            if '*/' in code: code = code.split('*/', 1)[1]; inc = False
            else: continue
        code = re.sub(r'/\*.*?\*/', '', code)
        if '/*' in code: code, inc = code.split('/*', 1)[0], True
        code = code.split('//')[0]
        if re.match(r'\s*#\s*(include|error|warning|pragma)', code) or 'FELUCCA_VERSION' in code: continue
        for m in lit.finditer(code):
            t = m.group(1)
            if not re.search(r'[A-Za-z]{2}', t): continue
            if t.startswith('.') or re.search(r'[a-z]{3}', t) or '\\x' in t or re.search(r'\\0[0-7]{2}', t) or 'github' in t or 'section(' in code[max(0, m.start() - 12):m.start()] or re.fullmatch(r'[a-z0-9_.]+', t):
                kind = 'skip'
            elif b in SKIP_FILES or re.search(r'%[-0-9.]*[a-z]', t) and not re.search(r'[a-z]{3} ', t) or re.search(r'\.(c|h|bin|wav|fwsc)$', t):
                kind = 'skip'
            elif NAME_FILES_RE.match(b) or re.fullmatch(r"[A-Z0-9 .+\-#'/]{1,10}", t) and ('PRESET' in L.upper() or 'NAME' in L.upper()):
                kind = 'name'
            else:
                w = t.replace('\\0', ' ').strip()
                kind = 'phrase' if re.search(r'[A-Za-z]{2,} +[A-Za-z]{2,}', w) or len(w) > 9 else 'label'
            rows.append((kind, f'{b}:{n}', len(t), t))
out = os.path.join(os.path.dirname(__file__), 'strings_en.tsv')
with open(out, 'w') as o:
    o.write('kind\twhere\tlen\ttext\n')
    for r in rows: o.write('\t'.join(map(str, r)) + '\n')
by = collections.defaultdict(dict)
for k, w, l, t in rows: by[k][t] = l + 1
for k in ('phrase', 'label', 'name', 'skip'):
    print(f'{k:5s} {sum(1 for r in rows if r[0] == k):5d} literals, {len(by[k]):5d} distinct, {sum(by[k].values()):6d} B')
ui = by['phrase']
print('phrase texts by length:', {f'<={x}': sum(1 for l in ui.values() if l - 1 <= x) for x in (4, 6, 8, 12, 20, 40)}, 'longer:', sum(1 for l in ui.values() if l > 41))
print('wrote', os.path.relpath(out))
