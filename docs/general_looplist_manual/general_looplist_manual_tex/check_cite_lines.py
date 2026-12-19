#!/usr/bin/env python3
"""Stop the build if a source citation names lines that its resolved file does not have.

usage: python3 check_cite_lines.py <md> <body.tex>
       (HF_REPO_ROOT must be the repo root used by hf_filter.lua; build.sh exports it)

The resolved file of each citation is taken from body.tex, i.e. from hf_filter.lua's own
resolution (including the lastpath rule for `:N`); this script does not resolve paths itself.
hf_filter.lua writes a resolved citation as
    \\src[<resolved path>:<first line>]{<citation as written, escaped>}    (\\srcnb for bare ones)
The line numbers are read from the written citation (grammar of is_prov in hf_filter.lua:
[path]:N[-M][, [:]N[-M]]...), and every number and range is checked against the line count of
<HF_REPO_ROOT>/<resolved path>. Line count = number of lines as an editor shows them
(str.splitlines). Unresolved citations (no [..] argument) are not checked here; hf_filter.lua
reports them in its "not linked" line.
As a control, the first line in [..] must equal the first number of the written citation;
otherwise this script and hf_filter.lua read the citation differently and the check stops.

md lines of a failing citation: the k-th occurrence of a written citation in body.tex is matched
with its k-th occurrence in the md (outside fenced code). If the counts differ, every md line
containing it is printed. The repeated longtable header (between \\endfirsthead and \\endhead)
is skipped in body.tex.
Exit code: 0 if every checked citation is within its file, 1 otherwise.
"""
import os
import re
import sys

SRC = re.compile(r'\\src(nb)?\[([^\]]*)\]\{((?:[^{}]|\{\})*)\}')
UNESC = [('\\cbc{}', ''), ('\\cbb{}', ''), ('\\cb{}', ''), ('\\hfhyph{}', '-'), ('\\_', '_')]


def unescape(body):
    for a, b in UNESC:
        body = body.replace(a, b)
    return body


def parse_lines(written):
    """[(first, last), ...] from 'path:N-M, :K, L'; None if the line part does not follow is_prov."""
    m = re.match(r'^[A-Za-z0-9._/+*-]*:(.*)$', written)
    if not m:
        return None
    out = []
    for k, tok in enumerate(m.group(1).split(',')):
        tok = tok.strip()
        if k > 0 and tok.startswith(':'):
            tok = tok[1:]
        r = re.fullmatch(r'([0-9]+)(?:-([0-9]+))?', tok)
        if not r:
            return None
        a = int(r.group(1))
        out.append((a, int(r.group(2)) if r.group(2) else a))
    return out


def md_occurrences(md_path):
    """written citation -> list of md line numbers, one entry per occurrence, in document order."""
    occ = {}
    fence = False
    for no, line in enumerate(open(md_path, encoding='utf-8').read().split('\n'), 1):
        if line.lstrip().startswith('```'):
            fence = not fence
            continue
        if fence:
            continue
        spans = []
        for m in re.finditer(r'`([^`]*)`', line):
            occ.setdefault(m.group(1).strip(), []).append((no, m.start()))
            spans.append((m.start(), m.end()))
        masked = list(line)
        for a, b in spans:
            masked[a:b] = ' ' * (b - a)
        for m in re.finditer(r'(?<![A-Za-z0-9._/+*:-]):[0-9][0-9, :-]*', ''.join(masked)):
            occ.setdefault(m.group(0).rstrip(' ,'), []).append((no, m.start()))
    return {k: [no for no, _ in sorted(v)] for k, v in occ.items()}


def main():
    md_path, tex_path = sys.argv[1], sys.argv[2]
    root = os.environ.get('HF_REPO_ROOT', '')
    if not root:
        print('check_cite_lines: SKIPPED: HF_REPO_ROOT is empty, so hf_filter.lua resolved no citation')
        return 0
    tex = open(tex_path, encoding='utf-8').read()
    tex = re.sub(r'\\endfirsthead.*?\\endhead', '', tex, flags=re.S)
    occ = md_occurrences(md_path)
    seen = {}
    nchecked, bad, nlines = 0, [], {}
    for m in SRC.finditer(tex):
        written = unescape(m.group(3))
        k = seen.get(written, 0)
        seen[written] = k + 1
        target, first = m.group(2).rsplit(':', 1)
        ranges = parse_lines(written)
        if ranges is None or ranges[0][0] != int(first):
            bad.append((k, written, target, None, 'citation not read as hf_filter.lua read it ([..] = %s)' % m.group(2)))
            continue
        if target not in nlines:
            p = os.path.normpath(os.path.join(root, target))
            nlines[target] = len(open(p, encoding='utf-8', errors='replace').read().splitlines()) if os.path.isfile(p) else None
        n = nlines[target]
        nchecked += 1
        if n is None:
            bad.append((k, written, target, n, 'resolved file not found'))
            continue
        wrong = ['%d-%d' % (a, b) if a != b else '%d' % a for a, b in ranges if not 1 <= a <= b <= n]
        if wrong:
            bad.append((k, written, target, n, 'lines out of range: ' + ', '.join(wrong)))
    if not bad:
        print('check_cite_lines: OK (%d resolved citations, every line within its file)' % nchecked)
        return 0
    print('check_cite_lines: NG: %d of %d resolved citations name lines that the resolved file does not have.'
          % (len(bad), nchecked))
    print('  A bare `:N` refers to the file named last before it (MD_CONVENTIONS.md section 4);'
          ' write the full path if the citation belongs to another file.')
    for k, written, target, n, why in bad:
        lines = occ.get(written, [])
        if len(lines) == seen[written]:
            where = 'md line %d' % lines[k]
        else:
            where = 'md line(s) %s (occurrences md %d / tex %d)' % (lines or '(not located)', len(lines), seen[written])
        print('  %s: `%s` -> %s (%s lines): %s' % (where, written, target, n if n is not None else '?', why))
    return 1


if __name__ == '__main__':
    sys.exit(main())
