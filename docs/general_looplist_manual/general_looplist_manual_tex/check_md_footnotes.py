#!/usr/bin/env python3
"""Stop the build if the md contains a Markdown footnote.

usage: python3 check_md_footnotes.py <md>

Footnotes of the manual are made only from provenance parentheses. A Markdown footnote
that contains provenance parentheses becomes a footnote inside a footnote, and its text is
lost without any LaTeX error; MD_CONVENTIONS.md therefore forbids Markdown footnotes.

Detection uses pandoc's syntax tree (Note elements), read with the same format string as
build.sh. The md lines are located by a text scan outside fenced code and inline code, for
the two footnote syntaxes of pandoc: references/definitions "[^id]" and inline notes "^[".
Exit code: 0 if there is no Note, 1 otherwise.
"""
import json
import re
import subprocess
import sys

FMT = ('markdown+east_asian_line_breaks-smart-auto_identifiers-citations-subscript'
       '-superscript-strikeout-implicit_figures-fancy_lists-example_lists')
NOTE_SYNTAX = re.compile(r'\[\^[^\]\s]+\]|\^\[')


def count_notes(x):
    if isinstance(x, dict):
        return (1 if x.get('t') == 'Note' else 0) + sum(count_notes(v) for v in x.values())
    if isinstance(x, list):
        return sum(count_notes(v) for v in x)
    return 0


def main():
    md_path = sys.argv[1]
    ast = json.loads(subprocess.run(['pandoc', '-f', FMT, '-t', 'json', '--preserve-tabs', md_path],
                                    capture_output=True, text=True, check=True).stdout)
    n = count_notes(ast['blocks'])
    if n == 0:
        print('check_md_footnotes: OK (no Markdown footnote)')
        return 0
    print('check_md_footnotes: NG: %d Markdown footnote(s) in %s. Footnotes are for provenance only;'
          ' write the text in the body (MD_CONVENTIONS.md).' % (n, md_path))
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
