#!/usr/bin/env python3
"""Compare Latin words (W) and symbols (P) in running text between md and generated tex.

usage: python3 check_latin.py <md> <tex>

W: maximal runs of [A-Za-z0-9].
P: ASCII symbols (U+0021-U+007E, not alnum) and chars U+0080-U+2E7F, one per char.
Running text = outside inline code, code blocks, math.
md side: pandoc JSON AST (no filter), Str + spaces.
tex side: own scanner over the tex string (see TEX_* tables below).
Exit code: 0 if no residual difference, 1 otherwise, 2 on scanner problems.
(copy of hadron_force_manual_tex/tools/check_latin.py; changed: pandoc taken from PATH, English contents
heading and heading numbers in rules a and b, rule descriptions name functions instead of line numbers,
equation number of \\hfdisplay and references \\hfeqref)
"""
import sys, re, json, subprocess, collections, bisect, difflib

PANDOC = 'pandoc'
# same reader format string as build.sh
FMT = ('markdown+east_asian_line_breaks-smart-auto_identifiers-citations-subscript'
       '-superscript-strikeout-implicit_figures-fancy_lists-example_lists')

SEP = None          # separator marker in char streams


def is_alnum(c):
    return ('A' <= c <= 'Z') or ('a' <= c <= 'z') or ('0' <= c <= '9')


def is_p(c):
    o = ord(c)
    if 0x21 <= o <= 0x7E:
        return not is_alnum(c)
    return 0x80 <= o <= 0x2E7F


def tokenize(stream):
    """stream: list of (char or SEP, pos, tag). returns list of (kind, tok, pos, tag).
    A W run also ends where the tag changes (a rule boundary acts as a separator)."""
    out = []
    i, n = 0, len(stream)
    while i < n:
        c, pos, tag = stream[i]
        if c is not SEP and is_alnum(c):
            j = i
            buf = []
            while j < n and stream[j][0] is not SEP and is_alnum(stream[j][0]) and stream[j][2] == tag:
                buf.append(stream[j][0]); j += 1
            out.append(('W', ''.join(buf), pos, tag))
            i = j
            continue
        if c is not SEP and is_p(c):
            out.append(('P', c, pos, tag))
        i += 1
    return out


# ---------------------------------------------------------------- md side
def md_stream(md_path):
    ast = json.loads(subprocess.run([PANDOC, '-f', FMT, '-t', 'json', '--preserve-tabs', md_path],
                                    capture_output=True, text=True, check=True).stdout)
    blocks = ast['blocks']
    stream = []
    raw_tex = []
    excluded = collections.Counter()
    INLINE_CONT = {'Emph', 'Strong', 'Span', 'Link', 'Quoted', 'Cite', 'Underline', 'SmallCaps',
                   'Superscript', 'Subscript', 'Strikeout'}

    def plain(inls):
        return ''.join(x['c'] if x['t'] == 'Str' else ' ' for x in inls if x['t'] in ('Str', 'Space'))

    def walk(x, tag, bidx):
        if isinstance(x, list):
            for v in x:
                walk(v, tag, bidx)
            return
        if not isinstance(x, dict):
            return
        t = x.get('t')
        if t == 'Str':
            for ch in x['c']:
                stream.append((ch, bidx, tag))
        elif t in ('Space', 'SoftBreak', 'LineBreak'):
            stream.append((SEP, bidx, tag))
        elif t in ('Code', 'Math', 'RawInline', 'CodeBlock', 'RawBlock'):
            key = t if t != 'Math' else x['c'][0]['t']
            if t == 'RawInline' and x['c'][0] in ('tex', 'latex'):
                raw_tex.append(x['c'][1])
            excluded[key] += 1
            stream.append((SEP, bidx, tag))
        elif t in INLINE_CONT:
            walk(x.get('c'), tag, bidx)
        else:
            stream.append((SEP, bidx, tag))
            walk(x.get('c'), tag, bidx)
            stream.append((SEP, bidx, tag))

    for k, b in enumerate(blocks):
        tag = None
        # rule a: md "## Contents" header + following BulletList (hf_filter.lua drop_md_toc)
        if b['t'] == 'Header' and b['c'][0] == 2 and plain(b['c'][2]) == 'Contents':
            walk(b, 'a', k)
            if k + 1 < len(blocks) and blocks[k + 1]['t'] == 'BulletList':
                blocks[k + 1]['_rule_a'] = True
            continue
        if b.get('_rule_a'):
            walk(b, 'a', k)
            continue
        if b['t'] == 'Header':
            # rule b: header numbers (hf_filter.lua strip_number)
            lvl, c = b['c'][0], b['c'][2]
            ndrop = 0
            def S(i):
                return c[i]['t'] == 'Str'
            if lvl == 2 and len(c) >= 4 and S(0) and c[0]['c'] == 'Chapter' and c[1]['t'] == 'Space' \
                    and S(2) and re.fullmatch(r'[0-9]+:', c[2]['c']) and c[3]['t'] == 'Space':
                ndrop = 4
            elif lvl == 2 and len(c) >= 4 and S(0) and c[0]['c'] == 'Appendix' and c[1]['t'] == 'Space' \
                    and S(2) and re.fullmatch(r'[A-Z]:', c[2]['c']) and c[3]['t'] == 'Space':
                ndrop = 4
            elif lvl >= 3 and len(c) >= 2 and S(0) and c[1]['t'] == 'Space' and \
                    (re.fullmatch(r'[0-9]+\.[0-9.]*[0-9]', c[0]['c']) or re.fullmatch(r'[A-Z]\.[0-9.]*[0-9]', c[0]['c'])):
                ndrop = 2
            stream.append((SEP, k, None))
            walk(c[:ndrop], 'b', k)
            stream.append((SEP, k, None))
            walk(c[ndrop:], None, k)
            stream.append((SEP, k, None))
            continue
        walk(b, None, k)
    return stream, excluded, raw_tex


# ---------------------------------------------------------------- tex side
# macros that produce one character (pandoc LaTeX writer and hf_filter.lua ESC / esc_code)
TEX_CHAR = {'textbackslash': '\\', 'textasciitilde': '~', 'textasciicircum': '^', 'textasciigrave': '`',
            'textquotesingle': "'", 'textless': '<', 'textgreater': '>', 'textbar': '|', 'ldots': '…',
            'textquotedbl': '"', 'textunderscore': '_', 'hfhyph': '-'}
# macros without arguments and without text
TEX_NOOP = {'cb', 'cbb', 'cbc', 'tightlist', 'item', 'toprule', 'midrule', 'bottomrule', 'hfrowrule',
            'endfoot', 'endlastfoot', 'tableofcontents', 'appendix', 'raggedright',
            'arraybackslash', 'selectfont', 'LTright', 'hftagcolor', 'centering', 'noindent', 'par', 'newpage', 'clearpage'}
# argument specs: T = text, N = non-text (label, length, counter, ...), O = optional [..] non-text,
# S = optional star, R = restored code (\srcnb), D = bookmark string (rule d), L = secref / hfeqref label (rule c)
TEX_ARGS = {'chapter': 'ST', 'section': 'ST', 'subsection': 'ST', 'subsubsection': 'ST',
            'label': 'N', 'setcounter': 'NN', 'hfth': 'T', 'textbf': 'T', 'emph': 'T', 'textit': 'T',
            'fontsize': 'NN', 'setlength': 'NN', 'Needspace': 'SN',
            'texorpdfstring': 'TD', 'hfbookmark': 'ND', 'secref': 'LTT', 'hfeqref': 'LT',
            'srcnb': 'OR'}
TEX_ENV_ARGS = {'hftable': 'N', 'longtable': 'N', 'hftitlepage': 'T', 'itemize': '', 'enumerate': '',
                'hflandscape': ''}
# macros removed with their argument as inline code / math (counted as instances).
# The optional argument of \hfdisplay is the number of \tag{..}, which is part of the math on the md side
TEX_CODE = {'code': 'C', 'src': 'OC', 'hfdisplay': 'OC'}


class TexScanner:
    def __init__(self, s):
        self.s = s
        self.stream = []
        self.unknown = collections.Counter()
        self.unknown_pos = {}
        self.excluded = collections.Counter()
        self.mode_e = False

    def emit(self, ch, pos, tag):
        if self.mode_e and (tag is None or tag.startswith('g_')):   # repeated header row, incl. restored chars
            tag = 'e'
        self.stream.append((ch, pos, tag))

    def unk(self, name, pos):
        self.unknown[name] += 1
        self.unknown_pos.setdefault(name, pos)

    def skip_sp(self, i):
        while i < len(self.s) and self.s[i] in ' \t\n':
            i += 1
        return i

    def group_end(self, i):              # s[i] == '{' ; returns index after matching '}'
        s, d = self.s, 0
        while True:
            c = s[i]
            if c == '\\':
                i += 2; continue
            if c == '{':
                d += 1
            elif c == '}':
                d -= 1
                if d == 0:
                    return i + 1
            i += 1

    def read_arg(self, i):
        """returns (start, end, next): content s[start:end]."""
        i = self.skip_sp(i)
        if self.s[i] == '{':
            j = self.group_end(i)
            return i + 1, j - 1, j
        if self.s[i] == '\\':
            m = re.compile(r'\\([A-Za-z@]+|.)').match(self.s, i)
            return i, m.end(), m.end()
        return i, i + 1, i + 1

    def read_opt(self, i):
        j = self.skip_sp(i)
        if j < len(self.s) and self.s[j] == '[':
            d, k = 0, j
            while True:
                c = self.s[k]
                if c == '{': d += 1
                elif c == '}': d -= 1
                elif c == ']' and d == 0:
                    return j + 1, k, k + 1
                k += 1
        return None, None, i

    def math_end(self, i, closer):       # i after opener; returns index after closer
        s = self.s
        while True:
            if s.startswith(closer, i):
                return i + 2
            if s[i] == '\\':
                i += 2
            else:
                i += 1

    def run(self, a, b, tag):
        """scan s[a:b] as text, emitting chars with tag."""
        s = self.s
        i = a
        while i < b:
            c = s[i]
            if c == '\\':
                if i + 1 >= b:
                    self.unk('\\<end>', i); i += 1; continue
                d = s[i + 1]
                if d.isalpha() and d.isascii():
                    m = re.compile(r'[A-Za-z@]+').match(s, i + 1)
                    name = m.group(0)
                    i = self.macro(name, i, m.end(), b, tag)
                    continue
                # control symbols
                if d in '_&%#${}':
                    self.emit(d, i, tag); i += 2; continue
                if d == '/':
                    i += 2; continue
                if d == '^':
                    self.emit('^', i, tag); i += 2; continue
                if d == '\\':                       # line break / row end
                    self.emit(SEP, i, tag); i += 2
                    _, _, i = self.read_opt(i); continue
                if d in ' ,;:!':
                    self.emit(SEP, i, tag); i += 2; continue
                if d == '(':
                    j = self.math_end(i + 2, '\\)')
                    self.excluded['inline math \\(..\\)'] += 1
                    self.emit(SEP, i, tag); i = j; continue
                if d == '[':
                    j = self.math_end(i + 2, '\\]')
                    self.excluded['display math \\[..\\]'] += 1
                    self.emit(SEP, i, tag); i = j; continue
                self.unk('\\' + d, i); i += 2; continue
            if c in '{}':
                i += 1; continue
            if c in ' \t\n&~':
                self.emit(SEP, i, tag); i += 1; continue
            if c == '%':
                self.unk('% (comment)', i)
                j = s.find('\n', i, b)
                i = b if j < 0 else j + 1
                continue
            if c == '$':
                self.unk('$ (math)', i); i += 1; continue
            if c == '-':
                if s.startswith('---', i):
                    self.emit('—', i, tag); i += 3; continue
                if s.startswith('--', i):
                    self.emit('–', i, tag); i += 2; continue
            # pandoc writes the md characters “ ” ‘ ’ as `` '' ` ' (ASCII ' and ` become \textquotesingle and
            # \textasciigrave), so a bare ` or ' in body.tex stands for a curly quote of the md.
            if c == '`':
                if s.startswith('``', i):
                    self.emit('“', i, tag); i += 2; continue
                self.emit('‘', i, tag); i += 1; continue
            if c == "'":
                if s.startswith("''", i):
                    self.emit('”', i, tag); i += 2; continue
                self.emit('’', i, tag); i += 1; continue
            self.emit(c, i, tag)
            i += 1

    def args(self, spec, name, start, i, b, tag):
        for a in spec:
            if a == 'S':
                j = self.skip_sp(i)
                if j < b and self.s[j] == '*':
                    i = j + 1
                continue
            if a == 'O':
                x, y, i = self.read_opt(i)
                if x is not None:
                    self.run(x, y, 'nontext:\\' + name + '[]')
                continue
            x, y, i = self.read_arg(i)
            if a == 'T':
                self.run(x, y, tag)
            elif a == 'N':
                self.run(x, y, 'nontext:\\' + name)
            elif a == 'D':
                self.run(x, y, 'd')
            elif a == 'L':
                self.run(x, y, 'c')
            elif a == 'R':
                self.run(x, y, 'g_srcnb')
            elif a == 'C':
                pass
        return i

    def macro(self, name, start, i, b, tag):
        s = self.s
        if name in TEX_CHAR:
            ch = TEX_CHAR[name]
            if name == 'hfhyph':
                pass
            self.emit(ch, start, tag)
            j = i
            if j < b and s[j] == '{' and s[j + 1] == '}':
                return j + 2
            return self.skip_sp(j) if j < b and s[j] == ' ' else j
        if name in ('endfirsthead',):
            self.mode_e = True
            return i
        if name == 'endhead':
            self.mode_e = False
            return i
        if name in TEX_NOOP:
            return self.skip_sp(i) if i < b and s[i] == ' ' else i
        if name == 'srcsep':
            self.emit(',', start, 'g_sep'); return self.skip_sp(i)
        if name == 'srcsepj':
            self.emit('、', start, 'g_sep'); return self.skip_sp(i)
        if name in ('srcgroup', 'srcgroupinline', 'hfcodesrc'):
            x, y, j = self.read_arg(i)
            self.emit('(', start, 'g_group')
            self.run(x, y, tag)
            self.emit(')', j - 1, 'g_group')
            return j
        if name == 'footnote':            # Markdown footnote (pandoc Note): text, separated from the words around it
            x, y, j = self.read_arg(i)
            self.emit(SEP, start, tag)
            self.run(x, y, tag)
            self.emit(SEP, j - 1, tag)
            return j
        if name == 'hftag':
            x, y, j = self.read_arg(i)
            self.emit('(', start, 'g_tag')
            self.run(x, y, tag)
            self.emit(')', j - 1, 'g_tag')
            return j
        if name in TEX_CODE:
            self.excluded['\\' + name] += 1
            self.emit(SEP, start, tag)
            return self.args(TEX_CODE[name], name, start, i, b, tag)
        if name in TEX_ARGS:
            return self.args(TEX_ARGS[name], name, start, i, b, tag)
        if name in ('begin', 'end'):
            x, y, j = self.read_arg(i)
            env = s[x:y]
            if name == 'begin' and env == 'hfcode':
                k = s.index('\\end{hfcode}', j) + len('\\end{hfcode}')
                self.excluded['code block (hfcode)'] += 1
                self.emit(SEP, start, tag)
                return k
            if env not in TEX_ENV_ARGS:
                self.unk('\\' + name + '{' + env + '}', start)
                return j
            self.emit(SEP, start, tag)
            if name == 'begin':
                j = self.args(TEX_ENV_ARGS[env], 'begin{' + env + '}', start, j, b, tag)
            return j
        for r in self.raw_md:
            if s.startswith(r, start):
                self.excluded['md RawInline (tex) passed through'] += 1
                self.emit(SEP, start, tag)
                return start + len(r)
        self.unk('\\' + name, start)
        return i


def tex_stream(tex_path, raw_md=()):
    s = open(tex_path, encoding='utf-8').read()
    sc = TexScanner(s)
    # longest first, so that '\\gamma5' is tried before '\\gamma'
    sc.raw_md = sorted(set(raw_md), key=len, reverse=True)
    sc.run(0, len(s), None)
    return s, sc


# ---------------------------------------------------------------- report
RULES = [
    ('a', 'md', "md '## Contents' header and following bullet list not output (hf_filter.lua drop_md_toc)"),
    ('b', 'md', 'header numbers stripped from header text (hf_filter.lua strip_number)'),
    ('c', 'tex', '\\secref, \\hfeqref first argument = label, not text (hf_filter.lua inl_fn, references)'),
    ('d', 'tex', 'bookmark strings: \\texorpdfstring arg 2, \\hfbookmark arg 2 (hf_filter.lua render_header)'),
    ('e', 'tex', 'longtable header row repeated between \\endfirsthead and \\endhead (hf_filter.lua render_table)'),
    ('g_group', 'tex', 'parentheses of \\srcgroup/\\srcgroupinline/\\hfcodesrc restored (hf_filter.lua inl_fn; sty \\srcgroupinline)'),
    ('g_sep', 'tex', 'separators \\srcsep -> "," and \\srcsepj -> U+3001 restored (hf_filter.lua inl_fn; sty \\srcsep)'),
    ('g_srcnb', 'tex', 'bare provenance \\srcnb{..} restored as text (md has it as Str) (hf_filter.lua make_src)'),
    ('g_tag', 'tex', 'parentheses of \\hftag{..} restored (hf_filter.lua split_tags; sty \\hftag)'),
]


def main():
    md_path, tex_path = sys.argv[1], sys.argv[2]
    md_src = open(md_path, encoding='utf-8').read()
    ms, md_excl, md_raw = md_stream(md_path)
    tex_src, sc = tex_stream(tex_path, md_raw)
    mt = tokenize(ms)
    tt = tokenize(sc.stream)
    print('== check_latin: %s -> %s' % (md_path, tex_path))
    print('md excluded elements (not counted):', dict(md_excl))
    if md_raw:
        print('md RawInline (tex) strings (skipped verbatim in tex):', dict(collections.Counter(md_raw)))
    print('tex excluded elements (not counted):', dict(sc.excluded))
    status = 0
    if sc.unknown:
        status = 2
        print('SCANNER: unknown tex constructs in text (ignored, output nothing):')
        for k, v in sc.unknown.most_common():
            p = sc.unknown_pos[k]
            print('   %-30s %5d  first at tex line %d' % (k, v, tex_src.count('\n', 0, p) + 1))
    else:
        print('SCANNER: no unknown tex constructs')

    def cnt(toks, kind, tag):
        return sum(1 for t in toks if t[0] == kind and t[3] == tag)
    print('\n-- rules (excluded from md side / tex side, or restored on tex side)')
    for tag, side, desc in RULES:
        toks = mt if side == 'md' else tt
        print('  (%s) [%s] W %d, P %d : %s' % (tag, side, cnt(toks, 'W', tag), cnt(toks, 'P', tag), desc))
        if tag in ('a', 'b', 'c', 'd', 'e'):
            ws = collections.Counter(t[1] for t in toks if t[3] == tag)
            print('        tokens: %s' % (', '.join('%s x%d' % kv for kv in sorted(ws.items())) [:600]))
    nontext = collections.Counter()
    for t in tt:
        if t[3] and t[3].startswith('nontext:'):
            nontext[(t[3], t[0])] += 1
    print('  non-text arguments on tex side (not counted):')
    for (tg, kind), v in sorted(nontext.items()):
        print('        %s %s %d' % (tg[8:], kind, v))

    # comparison set: md tokens with tag None; tex tokens with tag None or restored (g_*)
    mcmp = [t for t in mt if t[3] is None]
    tcmp = [t for t in tt if t[3] is None or t[3].startswith('g_')]
    print('\n-- totals compared: md W %d P %d / tex W %d P %d' % (
        sum(1 for t in mcmp if t[0] == 'W'), sum(1 for t in mcmp if t[0] == 'P'),
        sum(1 for t in tcmp if t[0] == 'W'), sum(1 for t in tcmp if t[0] == 'P')))

    tex_lines = [0] + [m.end() for m in re.finditer('\n', tex_src)]
    def tline(p):
        return bisect.bisect_right(tex_lines, p)
    def tctx(p):
        return tex_src[max(0, p - 60):p + 60].replace('\n', '\\n')
    # md lines for locating only: fenced code removed, inline code and $..$ masked
    md_lines = md_src.split('\n')
    md_mask = []
    incode = False
    for ln in md_lines:
        if ln.lstrip().startswith('```'):
            incode = not incode; md_mask.append(''); continue
        if incode:
            md_mask.append(''); continue
        x = re.sub(r'`[^`]*`', lambda m: '\x00' * len(m.group(0)), ln)
        x = re.sub(r'\$\$.*?\$\$|\$[^$]*\$', lambda m: '\x00' * len(m.group(0)), x)
        md_mask.append(x)
    def md_occ(kind, tok):
        pat = re.compile(r'(?<![A-Za-z0-9])' + re.escape(tok) + r'(?![A-Za-z0-9])') if kind == 'W' else re.compile(re.escape(tok))
        res = []
        for k, x in enumerate(md_mask):
            for m in pat.finditer(x):
                res.append((k + 1, md_lines[k][max(0, m.start() - 30):m.end() + 30]))
                if len(res) >= 5:
                    return res
        return res

    # alignment of the two token sequences (to place differences in the tex)
    ka = [(t[0], t[1]) for t in mcmp]
    kb = [(t[0], t[1]) for t in tcmp]
    sm = difflib.SequenceMatcher(None, ka, kb, autojunk=False)
    where = collections.defaultdict(list)     # (side, kind, tok) -> tex positions
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            continue
        anchor = tcmp[j1][2] if j1 < len(tcmp) else len(tex_src) - 1
        for t in mcmp[i1:i2]:
            where[('md', t[0], t[1])].append(anchor)
        for t in tcmp[j1:j2]:
            where[('tex', t[0], t[1])].append(t[2])

    for kind in ('W', 'P'):
        a = collections.Counter(t[1] for t in mcmp if t[0] == kind)
        b = collections.Counter(t[1] for t in tcmp if t[0] == kind)
        for side, d in (('md only', a - b), ('tex only', b - a)):
            print('\n-- %s %s: %d distinct, %d total' % (kind, side, len(d), sum(d.values())))
            if d:
                status = max(status, 1)
            for tok, v in sorted(d.items(), key=lambda kv: (-kv[1], kv[0])):
                print('  %r x%d  (md %d / tex %d)' % (tok, v, a[tok], b[tok]))
                for ln, cx in md_occ(kind, tok):
                    print('     md  line %d: %s' % (ln, cx))
                key = ('md' if side == 'md only' else 'tex', kind, tok)
                ps = where.get(key, [])
                for p in ps[:5]:
                    print('     tex line %d (alignment): %s' % (tline(p), tctx(p)))
    print('\nRESULT: %s' % ('no residual difference' if status == 0 else
                           ('residual differences' if status == 1 else 'scanner problems')))
    sys.exit(status)


if __name__ == '__main__':
    main()
