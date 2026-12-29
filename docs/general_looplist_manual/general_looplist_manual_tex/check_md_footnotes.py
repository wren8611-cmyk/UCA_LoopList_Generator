#!/usr/bin/env python3
"""Stop the build if a Markdown footnote of the md contains a citation.

usage: python3 check_md_footnotes.py <md>

Citation parentheses become footnotes. A Markdown footnote that contains citation parentheses
becomes a footnote inside a footnote, and its text is lost without any LaTeX error.
MD_CONVENTIONS.md therefore allows a Markdown footnote only if it contains no citation.

Detection uses pandoc's syntax tree (Note elements), read with the same format string as
build.sh. A citation inside a Note is inline code of the form of PROV (the same condition as
is_prov in hf_filter.lua), in parentheses or not, or the form "(:N" without backquotes. The md lines are located by a
text scan outside fenced code and inline code, for the two footnote syntaxes of pandoc:
references/definitions "[^id]" and inline notes "^[".
Exit code: 0 if no Note contains a citation, 1 otherwise.
"""
import json
import re
import subprocess
import sys

FMT = ('markdown+east_asian_line_breaks-smart-auto_identifiers-citations-subscript'
       '-superscript-strikeout-implicit_figures-fancy_lists-example_lists')
NOTE_SYNTAX = re.compile(r'\[\^[^\]\s]+\]|\^\[')
PROV = re.compile(r'^(?:[A-Za-z0-9._/+\-*]*[A-Za-z][A-Za-z0-9._/+\-*]*)?:[0-9]+(?:-[0-9]+)?(?:, *:?[0-9]+(?:-[0-9]+)?)*$')   # same condition as PROV in check_fidelity.py
BARE = re.compile(r'\(:\d')


def notes(x, out):
    if isinstance(x, dict):
        if x.get('t') == 'Note':
            out.append(x)
        for v in x.values():
            notes(v, out)
    elif isinstance(x, list):
        for v in x:
            notes(v, out)
    return out


def has_citation(x):
    if isinstance(x, dict):
        if x.get('t') == 'Code' and PROV.match(x['c'][1].strip()):
            return True
        if x.get('t') == 'Str' and BARE.search(x['c']):
            return True
        return any(has_citation(v) for v in x.values())
    if isinstance(x, list):
        return any(has_citation(v) for v in x)
    return False


def main():
    md_path = sys.argv[1]
    ast = json.loads(subprocess.run(['pandoc', '-f', FMT, '-t', 'json', '--preserve-tabs', md_path],
                                    capture_output=True, text=True, check=True).stdout)
    all_notes = notes(ast['blocks'], [])
    bad = [n for n in all_notes if has_citation(n)]
    if not bad:
        print('check_md_footnotes: OK (%d Markdown footnote(s), none contains a citation)' % len(all_notes))
        return 0
    print('check_md_footnotes: NG: %d of %d Markdown footnote(s) in %s contain a citation.'
          ' A citation inside a footnote would lose its text; write the citation in the body'
          ' (MD_CONVENTIONS.md). Lines with footnote syntax:' % (len(bad), len(all_notes), md_path))
    fence = False
    for no, line in enumerate(open(md_path, encoding='utf-8').read().split('\n'), 1):
        if line.lstrip().startswith('```'):
            fence = not fence
            continue
        if fence:
            continue
        masked = re.sub(r'`[^`]*`', lambda m: ' ' * len(m.group(0)), line)
        if NOTE_SYNTAX.search(masked):
            print('  md line %d: %s' % (no, line))
    return 1


if __name__ == '__main__':
    sys.exit(main())
