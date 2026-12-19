#!/usr/bin/env python3
"""Stop the build if pandoc reads part of the md as raw HTML.

usage: python3 check_md_rawhtml.py <md>

pandoc's markdown reader turns text such as <wdir_base> or <!-- ... --> in plain text into
RawInline / RawBlock elements of format html. The LaTeX writer drops them, and
check_fidelity.py does not see the loss (it does not compare Latin running text).
MD_CONVENTIONS.md asks to write such text as inline code.

Detection uses pandoc's syntax tree, read with the same format string as build.sh. Each
dropped string is then searched in the md lines outside fenced code and inline code, to name
the lines where it occurs.
Exit code: 0 if there is no raw HTML, 1 otherwise.
"""
import json
import re
import subprocess
import sys

FMT = ('markdown+east_asian_line_breaks-smart-auto_identifiers-citations-subscript'
       '-superscript-strikeout-implicit_figures-fancy_lists-example_lists')


def collect_html(x, out):
    if isinstance(x, dict):
        if x.get('t') in ('RawInline', 'RawBlock') and x['c'][0] == 'html':
            out.append((x['t'], x['c'][1]))
        for v in x.values():
            collect_html(v, out)
    elif isinstance(x, list):
        for v in x:
            collect_html(v, out)


def main():
    md_path = sys.argv[1]
    ast = json.loads(subprocess.run(['pandoc', '-f', FMT, '-t', 'json', '--preserve-tabs', md_path],
                                    capture_output=True, text=True, check=True).stdout)
    found = []
    collect_html(ast['blocks'], found)
    if not found:
        print('check_md_rawhtml: OK (no raw HTML)')
        return 0
    print('check_md_rawhtml: NG: %d piece(s) of text in %s are read as raw HTML and would be dropped.'
          ' Write them as inline code (MD_CONVENTIONS.md).' % (len(found), md_path))
    lines = open(md_path, encoding='utf-8').read().split('\n')
    masked, fence = [], False
    for line in lines:
        if line.lstrip().startswith('```'):
            fence = not fence
            masked.append('')
            continue
        masked.append('' if fence else re.sub(r'`[^`]*`', lambda m: ' ' * len(m.group(0)), line))
    for kind, text in found:
        first = text.split('\n')[0]
        where = [no for no, x in enumerate(masked, 1) if first and first in x]
        print('  %s %r: md line(s) %s' % (kind, text, where if where else '(not located)'))
        for no in where[:5]:
            print('    md line %d: %s' % (no, lines[no - 1]))
    return 1


if __name__ == '__main__':
    sys.exit(main())
