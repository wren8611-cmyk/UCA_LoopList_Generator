#!/usr/bin/env python3
"""Check that the text of an md file and of the body tex generated from it agree.
usage: python3 check_fidelity.py <md> <body.tex>
(copy of hadron_force_manual_tex/check_fidelity.py; changed: appendix-B section numbers "B.n" are not counted in (7);
 language-dependent forms switched to English: contents heading, heading numbers, references (7), marks (8), messages;
 equation numbers added in (4), (9)-(10b))
Items checked:
 (1) number of inline code = number of \\code + number of \\src
 (2) the multisets of provenance strings (form `path:line`) agree
 (3) code blocks agree, including order
 (4) the multisets of pairs (equation number, display-math contents) agree, and the numbers of inline math agree (md side counted
     from pandoc's syntax tree). Equation number: S.k of a \\tag{S.k} at the end of the md formula, and the optional argument of
     \\hfdisplay
 (5) the multisets of Japanese characters (U+2E80 and above) agree (excluding the repeated table header rows of the tex).
     For an English md this compares almost nothing; Latin prose is compared by check_latin.py
 (6) number of provenance parentheses = number of \\srcgroup + \\srcgroupinline + \\hfcodesrc.
     Provenance parentheses: on one line, "(" item ("," or U+3001 and zero or more spaces, item)* ")". An item is a provenance inline code or ":N" ":N-M".
     Or "(" ":N[-M]" ("," and zero or more spaces, "N[-M]" without ":")+ ")" (the whole parentheses are one provenance)
 (6b) multiset of provenance without backquotes (":N" inside provenance parentheses) = multiset of the contents of \\srcnb
 (6c) number of places "closing fence line, blank line, line of provenance parentheses with provenance inline code only" = number of \\hfcodesrc
 (7) section references: multiset of numbers found in the md = multiset of first arguments of \\secref. md-side rule:
     drop inline code and math, split the line into words at spaces, and find a word ending in "Section", "Chapter" or
     "Appendix" (not preceded by a letter) followed by a word starting with the number (digits and dots without trailing
     dots; for Appendix one capital letter), as in hf_filter.lua. Appendix references are not counted on heading lines.
     Heading numbers ("## Chapter N: ", "## Appendix X: ", "### N.M ") are excluded.
 (8) number of kind-of-statement marks that continue with a sentence (TAGRE below) = number of {\\hftagcolor (... in the tex (per form)
 (9) every display math of the md has exactly one \\tag, of the form \\tag{S.k} (digits and dots), at its end
 (9b) S is the number of the "### S ..." heading above the display math. A display math before the first "###" heading of a chapter, or
     under a "###" heading without a number, is NG
 (9c) k is the position of the display math (1, 2, 3, ...) among all display math under the headings "### S ..."
 (10) every equation reference of the md has the number of an existing \\tag{S.k}. md-side rule: as in (7), for a word ending in
     "Equation" followed by a word starting with "(S.k)"
 (10b) multiset of the numbers of these references = multiset of first arguments of \\hfeqref
     (9)-(10) print one line per failing display math or reference, with its md line.
Range not output: the md heading "## Contents" and the list under it are not output by the filter
(it puts \\tableofcontents there). The md side finds this range independently and drops it before comparing.
Bookmark strings on the tex side (2nd argument of \\texorpdfstring, 2nd argument of \\hfbookmark) are copies of
heading text, so they are dropped before comparing. The number dropped is printed.
Exit code: 0 if everything agrees, 1 otherwise."""
import re, sys, collections
md = open(sys.argv[1], encoding='utf-8').read()
tex = open(sys.argv[2], encoding='utf-8').read()

# drop the md table-of-contents heading (level 2) and the list under it (blank lines, lines starting with "- ", indented lines)
# lineno: line numbers in the md file of the lines that are kept
def drop_md_toc(text):
    lines, out, dropped, lineno, i = text.split('\n'), [], [], [], 0
    while i < len(lines):
        if lines[i].rstrip() == '## Contents':
            dropped.append(lines[i]); i += 1
            while i < len(lines) and (lines[i].strip() == ''
                                      or re.match(r'^[-*+] ', lines[i])
                                      or lines[i].startswith('  ')):
                dropped.append(lines[i]); i += 1
            continue
        out.append(lines[i]); lineno.append(i + 1); i += 1
    return '\n'.join(out), '\n'.join(dropped), lineno
md, md_dropped, md_lineno = drop_md_toc(md)
print('md contents section (not output): %d lines, %d inline code, %d Japanese characters' % (
    len(md_dropped.split('\n')) if md_dropped else 0,
    len(re.findall(r'`([^`\n]+)`', md_dropped)),
    sum(1 for c in md_dropped if ord(c) >= 0x2E80)))
ok = True
def report(name, cond, detail=''):
    global ok
    ok = ok and cond
    print(('OK  ' if cond else 'NG  ') + name + (' : ' + detail if detail else ''))

# --- md side ---
md_blocks = [m.group(1).rstrip('\n') for m in re.finditer(r'(?ms)^```[^\n]*\n(.*?)^```[ \t]*$', md)]
md_body = re.sub(r'(?ms)^```[^\n]*\n.*?^```[ \t]*$', '', md)
md_codes = re.findall(r'`([^`\n]+)`', md_body)
PROV = re.compile(r'^(?:[A-Za-z0-9._/+\-*]*[A-Za-z][A-Za-z0-9._/+\-*]*)?:[0-9]+(?:-[0-9]+)?(?:, *:?[0-9]+(?:-[0-9]+)?)*$')   # same condition as is_prov in hf_filter.lua
md_prov = [c for c in md_codes if PROV.match(c)]
# math is hard to count with regexes ("$a$$b$" etc.), so take it from pandoc's syntax tree without the filter
import json, subprocess
FMT = 'markdown+east_asian_line_breaks-smart-auto_identifiers-citations-subscript-superscript-strikeout-implicit_figures-fancy_lists-example_lists'
ast = json.loads(subprocess.run(['pandoc', '-f', FMT, '-t', 'json', '--preserve-tabs', sys.argv[1]], capture_output=True, text=True, check=True).stdout)
md_disp, md_inl = [], []
def walk(x):
    if isinstance(x, dict):
        if x.get('t') == 'Math':
            (md_disp if x['c'][0]['t'] == 'DisplayMath' else md_inl).append(x['c'][1].strip())
        for v in x.values(): walk(v)
    elif isinstance(x, list):
        for v in x: walk(v)
def plain(inls):
    return ''.join(x['c'] if x['t'] == 'Str' else ' ' for x in inls if x['t'] in ('Str', 'Space'))
blocks = ast['blocks']
for k, b in enumerate(blocks):
    if b['t'] == 'Header' and b['c'][0] == 2 and plain(b['c'][2]) == 'Contents':
        n = 2 if k + 1 < len(blocks) and blocks[k + 1]['t'] == 'BulletList' else 1
        before = len(md_disp) + len(md_inl)
        walk(blocks[k:k + n])
        print('md contents section (syntax tree): %d blocks, %d math' % (n, len(md_disp) + len(md_inl) - before))
        md_disp, md_inl = [], []
        del blocks[k:k + n]
        break
walk(ast)
# for each element of md_disp, the number S of the "### S ..." heading above it (None: no such heading)
def n_disp(x):
    if isinstance(x, dict): return (x.get('t') == 'DisplayMath') + sum(n_disp(v) for v in x.values())
    if isinstance(x, list): return sum(n_disp(v) for v in x)
    return 0
md_disp_sec, sec = [], None
for b in blocks:
    if b['t'] == 'Header' and b['c'][0] <= 3:
        m = re.match(r'([0-9]+\.[0-9.]*[0-9]) ', plain(b['c'][2]))
        sec = m.group(1) if b['c'][0] == 3 and m else None
    md_disp_sec += [sec] * n_disp(b)
def split_tag(t):             # 'formula \tag{S.k}' -> ('S.k', 'formula'); (None, t) if t does not end in a \tag of this form
    m = re.fullmatch(r'(?s)(.*?)\s*\\tag\{([0-9][0-9.]*)\}', t)
    return (m.group(2), m.group(1)) if m else (None, t)

# --- tex side ---
def balanced0(s, i):          # s[i] == '{' ; returns the position after the matching '}'
    d = 0
    while True:
        c = s[i]
        if c == '\\': i += 2; continue
        if c == '{': d += 1
        elif c == '}':
            d -= 1
            if d == 0: return i + 1
        i += 1
def drop_bookmarks(s):        # \texorpdfstring{A}{B} -> A,  \hfbookmark{n}{B} -> (nothing)
    out, pos, n, nc = [], 0, 0, 0
    for m in re.finditer(r'\\texorpdfstring\{|\\hfbookmark\{', s):
        if m.start() < pos: continue
        a1 = balanced0(s, m.end() - 1)
        a2 = balanced0(s, a1)
        if m.group(0).startswith('\\texorpdfstring'):
            out.append(s[pos:m.start()]); out.append(s[m.end():a1 - 1])
        else:
            out.append(s[pos:m.start()])
        n += 1; nc += sum(1 for c in s[a1:a2] if ord(c) >= 0x2E80)
        pos = a2
    out.append(s[pos:])
    return ''.join(out), n, nc
tex, nbm, nbmc = drop_bookmarks(tex)
print('tex bookmark strings (dropped): %d, %d Japanese characters' % (nbm, nbmc))
tex_blocks = [m.group(1) for m in re.finditer(r'(?s)\\begin\{Verbatim\}\n(.*?)\n\\end\{Verbatim\}', tex)]
tex_body = re.sub(r'(?s)\\begin\{Verbatim\}.*?\\end\{Verbatim\}', '', tex)
tex_body = re.sub(r'(?s)\\endfirsthead\n.*?\\endhead', '', tex_body)   # do not count the repeated table header rows
def balanced(s, i):          # s[i] == '{' ; returns the position after the matching '}'
    d = 0
    while True:
        c = s[i]
        if c == '\\': i += 2; continue
        if c == '{': d += 1
        elif c == '}':
            d -= 1
            if d == 0: return i + 1
        i += 1
UNESC = [('\\cb{}', ''), ('\\cbb{}', ''), ('\\cbc{}', ''), ('\\hfhyph{}', '-'), ('\\textbackslash{}', '\\'),
         ('\\textasciicircum{}', '^'), ('\\textasciitilde{}', '~'), ('\\textasciigrave{}', '`'),
         ('\\{', '{'), ('\\}', '}'), ('\\$', '$'), ('\\&', '&'), ('\\#', '#'), ('\\%', '%'), ('\\_', '_')]
def unesc(s):
    for a, b in UNESC: s = s.replace(a, b)
    return s
tex_code, tex_src = [], []
for m in re.finditer(r'\\(code|src)(?:\[[^\]]*\])?\{', tex_body):
    j = balanced(tex_body, m.end() - 1)
    (tex_code if m.group(1) == 'code' else tex_src).append(unesc(tex_body[m.end():j - 1]))
tex_disp = []
for m in re.finditer(r'\\hfdisplay(?:\[([^\]]*)\])?\{', tex_body):
    j = balanced(tex_body, m.end() - 1)
    tex_disp.append((m.group(1), tex_body[m.end():j - 1].strip()))
tex_inl = re.findall(r'\\\((.*?)\\\)', tex_body, flags=re.S)

report('(1) number of inline code', len(md_codes) == len(tex_code) + len(tex_src),
       f'md {len(md_codes)} / tex \\code {len(tex_code)} + \\src {len(tex_src)}')
a, b = collections.Counter(md_prov), collections.Counter(tex_src)
report('(2) provenance strings', a == b, f'md {len(md_prov)} / tex {len(tex_src)} / md only {list((a - b).items())[:5]} / tex only {list((b - a).items())[:5]}')
a, b = collections.Counter(c for c in md_codes if not PROV.match(c)), collections.Counter(tex_code)
a = collections.Counter(c.strip() for c in a.elements())   # pandoc drops spaces at both ends of inline code
report('(2b) other inline code strings (spaces at both ends ignored)', a == b, f'md only {list((a - b).items())[:5]} / tex only {list((b - a).items())[:5]}')
report('(3) code blocks', md_blocks == tex_blocks, f'md {len(md_blocks)} / tex {len(tex_blocks)}')
a, b = collections.Counter(split_tag(t) for t in md_disp), collections.Counter(tex_disp)
report('(4) display math', a == b, f'md {len(md_disp)} / tex {len(tex_disp)} / mismatched {sum(((a - b) + (b - a)).values())}')
report('(4b) number of inline math', len(md_inl) == len(tex_inl), f'md {len(md_inl)} / tex {len(tex_inl)}')

cjk = lambda s: collections.Counter(c for c in s if ord(c) >= 0x2E80)
md_c = md                                                             # English heading words are Latin, nothing to drop
tex_c = re.sub(r'(?s)\\endfirsthead\n.*?\\endhead', '', tex)          # repeated table header rows
tex_c = tex_c.replace('\\srcsepj', '、')                               # the U+3001 separator between provenance items is output by a macro
a, b = cjk(md_c), cjk(tex_c)
d1, d2 = a - b, b - a
report('(5) Japanese characters', not d1 and not d2, f'md {sum(a.values())} / tex {sum(b.values())} / md only {dict(list(d1.items())[:12])} / tex only {dict(list(d2.items())[:12])}')

# --- (6)-(8), (10) md side: read the lines outside code blocks one by one ---
BARE = r':[0-9]+(?:-[0-9]+)?'
# the form without ":" on the second and later items (":N, N-M, N") is one provenance for the whole parentheses
KBARE = r':[0-9]+(?:-[0-9]+)?(?:, *[0-9]+(?:-[0-9]+)?)+'
GROUP = re.compile(r'\((' + KBARE + r')\)|\((?:\x01|' + BARE + r')(?:[,、] *(?:\x01|' + BARE + r'))*\)')
CODEGROUP = re.compile(r'\(\x01(?:[,、] *\x01)*\)')
TAGRE = re.compile(r'\((guess|code comment):')
md_ngroup, md_bare, md_codesrc, md_sec, md_tag = 0, [], 0, [], collections.Counter()
md_eqref = []                 # (md line, number) of the references "Equation (S.k)"
md_lines = md.split('\n')
incode, after_fence = False, 0
for idx, line in enumerate(md_lines):
    if line.lstrip().startswith('```'):
        incode = not incode
        after_fence = 0 if incode else 1
        continue
    if incode: continue
    head = re.match(r'#{1,6} ', line) is not None
    if head:
        line = re.sub(r'^(#{2}) (?:Chapter [0-9]+|Appendix [A-Z]): ', r'\1 ', line)
        line = re.sub(r'^(#{3,6}) [0-9]+\.[0-9.]*[0-9] ', r'\1 ', line)
    # replace inline code by \x01 (provenance) / \x02 (other), and math by \x02
    flat = re.sub(r'`([^`]+)`', lambda m: '\x01' if PROV.match(m.group(1)) else '\x02', line)
    flat = re.sub(r'\$\$.*?\$\$', '\x02', flat)
    flat = re.sub(r'\$[^$]*\$', '\x02', flat)
    for gm in GROUP.finditer(flat):
        md_ngroup += 1
        md_bare += [gm.group(1)] if gm.group(1) else re.findall(BARE, gm.group(0))
    if after_fence == 2 and CODEGROUP.fullmatch(flat.strip()): md_codesrc += 1
    after_fence = 2 if (after_fence == 1 and line.strip() == '') else 0
    for t in TAGRE.finditer(flat): md_tag[t.group(0)] += 1
    words = re.split(r' +', flat)
    # references "Section N.M", "Chapter N", "Appendix X", "Equation (S.k)", same rule as hf_filter.lua inl_fn; Appendix not on heading lines.
    # The rest of the number word (after the number) is examined as the first word of the next pair.
    sw = list(words)
    for j in range(len(sw) - 1):
        a, c = sw[j], sw[j + 1]
        m = re.match(r'^(?:.*[^A-Za-z])?(Section|Chapter|Appendix|Equation)$', a)
        if not m:
            continue
        num = rest = None
        if m.group(1) == 'Appendix':
            mm = re.match(r'^([A-Z])(.*)$', c)
            if not head and mm and not re.match(r'^[A-Za-z0-9]|^\.[0-9]', mm.group(2)):
                num, rest = mm.group(1), mm.group(2)
        elif m.group(1) == 'Equation':
            mm = re.match(r'^\(([0-9][0-9.]*)\)(.*)$', c)
            if mm:
                num, rest = mm.group(1), mm.group(2)
        else:
            mm = re.match(r'^([0-9][0-9.]*)(.*)$', c)
            if mm:
                num, rest = mm.group(1), mm.group(2)
                t = re.search(r'\.+$', num)
                if t:
                    num, rest = num[:t.start()], t.group(0) + rest
                if re.match(r'^[A-Za-z0-9]', rest):
                    num = None
        if num is not None:
            if m.group(1) == 'Equation': md_eqref.append((md_lineno[idx], num))
            else: md_sec.append(num)
            sw[j + 1] = rest
tex_nb = []
for m in re.finditer(r'\\srcnb(?:\[[^\]]*\])?\{', tex_body):
    j = balanced(tex_body, m.end() - 1)
    tex_nb.append(unesc(tex_body[m.end():j - 1]))
tex_ngroup = len(re.findall(r'\\(?:srcgroup|srcgroupinline|hfcodesrc)\{', tex_body))
tex_codesrc = len(re.findall(r'\\hfcodesrc\{', tex_body))
tex_sec = re.findall(r'\\secref\{([^}]*)\}', tex_body)
tex_tag = collections.Counter(re.findall(r'\{\\hftagcolor (\((?:guess|code comment):)', tex_body))
report('(6) number of provenance parentheses', md_ngroup == tex_ngroup, f'md {md_ngroup} / tex {tex_ngroup}')
a, b = collections.Counter(md_bare), collections.Counter(tex_nb)
report('(6b) provenance without backquotes', a == b, f'md {len(md_bare)} / tex \\srcnb {len(tex_nb)} / md only {list((a - b).items())[:5]} / tex only {list((b - a).items())[:5]}')
report('(6c) provenance parentheses after code blocks', md_codesrc == tex_codesrc, f'md {md_codesrc} / tex \\hfcodesrc {tex_codesrc}')
a, b = collections.Counter(md_sec), collections.Counter(tex_sec)
report('(7) section references', a == b, f'md {len(md_sec)} / tex \\secref {len(tex_sec)} / md only {list((a - b).items())[:8]} / tex only {list((b - a).items())[:8]}')
report('(8) marks continuing with a sentence', md_tag == tex_tag, f'md {dict(md_tag)} / tex {dict(tex_tag)}')

# --- (9)-(10b) equation numbers and references to them ---
# md line of each element of md_disp: search the formulas in order in the md with code blocks and inline code masked
# nocode: code blocks masked. masked: inline code masked as well, by strings of the same length, so that a position is the same in both
nocode, masked, incode = [], [], False
for line in md_lines:
    fence = line.lstrip().startswith('```')
    if fence: incode = not incode
    nocode.append('' if fence or incode else line)
    masked.append(re.sub(r'`[^`]*`', lambda m: '\x00' * len(m.group(0)), nocode[-1]))
nocode, masked, pos, md_disp_line = '\n'.join(nocode), '\n'.join(masked), 0, []
for t in md_disp:
    pat = re.compile(r'\$\$\s*' + r'\s+'.join(re.escape(w) for w in t.split()) + r'\s*\$\$')
    # a formula whose line holds two backquotes is hidden by the inline-code mask; it is then searched in nocode
    m = pat.search(masked, pos) or pat.search(nocode, pos)
    if m is None:
        raise ValueError(f'display math not found in the md text after md line {md_lineno[masked.count(chr(10), 0, pos)]}: $${t}$$')
    md_disp_line.append(md_lineno[masked.count('\n', 0, m.start())])
    pos = m.end()
def report_lines(name, total, bad):       # bad: list of (md line, message)
    report(name, not bad, f'{total} / NG {len(bad)}')
    for no, msg in bad: print(f'      md line {no}: {msg}')
bad1, bad2, bad3, tags, count = [], [], [], [], collections.Counter()
for t, no, sec in zip(md_disp, md_disp_line, md_disp_sec):
    count[sec] += 1
    num, ntag = split_tag(t)[0], len(re.findall(r'\\tag(?![A-Za-z])', t))
    if num is None or ntag != 1:
        bad1.append((no, f'{ntag} \\tag, ' + (f'\\tag{{{num}}}' if num else 'no \\tag{S.k}') + f' at the end: $${t}$$'))
    if num is None: continue
    tags.append(num)
    s, _, k = num.rpartition('.')
    if s != sec: bad2.append((no, f'\\tag{{{num}}} is in section {sec}' if sec else f'\\tag{{{num}}} is not under a numbered ### heading'))
    elif k != str(count[sec]): bad3.append((no, f'\\tag{{{num}}}, expected \\tag{{{sec}.{count[sec]}}}'))
report_lines('(9) one \\tag{S.k} at the end of every display math', f'display math {len(md_disp)}', bad1)
report_lines('(9b) S of \\tag{S.k} = number of the ### heading', f'\\tag{{S.k}} {len(tags)}', bad2)
report_lines('(9c) k of \\tag{S.k} = 1, 2, 3, ... in each section', f'\\tag{{S.k}} {len(tags)}', bad3)
report_lines('(10) equation references have a \\tag', f'md {len(md_eqref)}',
             [(no, f'Equation ({num}): no display math has \\tag{{{num}}}') for no, num in md_eqref if num not in tags])
a, b = collections.Counter(num for _, num in md_eqref), collections.Counter(re.findall(r'\\hfeqref\{([^}]*)\}', tex_body))
report('(10b) equation references', a == b, f'md {sum(a.values())} / tex \\hfeqref {sum(b.values())} / md only {list((a - b).items())[:8]} / tex only {list((b - a).items())[:8]}')
sys.exit(0 if ok else 1)
