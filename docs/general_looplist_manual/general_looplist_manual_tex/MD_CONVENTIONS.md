# How to write the Markdown of the manual

Manual language: English.

This sheet is for the author of `../general_looplist_manual.md`. If the md follows these rules, the conversion by `build.sh` drops no text and no structure. The conversion rules are in `hf_filter.lua`, a copy of the filter of the TeX version of the hadron_force manual. The copy differs in four points: the resolution of citation paths, the removal of the appendix-B rules, the English forms of headings, references and marks, and the equation numbers with the references to them. `sample/sample.md` is a sample that uses every construct once, except the equation reference.

## 1. Building

```
bash docs/general_looplist_manual/general_looplist_manual_tex/build.sh   # from the repo root; builds ../general_looplist_manual.md
bash docs/general_looplist_manual/general_looplist_manual_tex/build.sh docs/general_looplist_manual/general_looplist_manual_tex/sample/sample.md
```

The second command builds the sample. Its products go to `sample/` (`sample/body.tex`, `sample/sample.pdf`); the products of the manual are not touched. `build.sh` runs seven steps. Each step stops the build when it fails.

1. `check_md_footnotes.py` checks that no Markdown footnote of the md contains a citation (section 6).
2. `check_md_rawhtml.py` checks that no part of the md is read as HTML (section 7).
3. pandoc and `hf_filter.lua` convert the md to `body.tex`.
4. `check_fidelity.py` compares inline code, code blocks, math, citations, references and marks of the md and `body.tex`. It also checks the equation numbers of the md (section 6).
5. `check_cite_lines.py` checks that every line number of every resolved citation exists in the file that the filter resolved it to (section 4).
6. `check_latin.py` compares the words and punctuation of the prose of the md and `body.tex`.
7. `latexmk -lualatex` makes `general_looplist_manual.pdf`.

Steps 4 and 6 compare `body.tex` with the md as pandoc reads it. Text that pandoc itself drops while reading the md (the `*` and `\gamma` rows of section 7) is therefore not detected.

By default the citations in the PDF have no links, so that no absolute path enters the PDF or the generated files. For links while reading locally, build with `HF_VSCODE_LINKS=1 bash .../build.sh` (section 4). That PDF contains the absolute path of the repo on the machine that built it; do not commit it.

Page design: line length 440pt, body 10pt, tables 9pt.

## 2. Title block and contents

Line 1 of the md is the `#` title, followed by a bullet list. These two make the title page. The following `## Contents` section is replaced by the automatic table of contents; its bullet list is not output.

```
# Title

- Code covered: ...
- Date: ...

## Contents

- Chapter 0: ...
```

The automatic table of contents lists chapters and sections (N.M).

## 3. Headings

The filter reads a number only from the following forms. Every space is one ASCII space.

| md | PDF |
|---|---|
| `## Chapter 3: Title` | chapter, heading "Chapter 3 Title" |
| `### 3.2 Title` | section 3.2 |
| `#### 3.2.1 Title` | subsection 3.2.1 |
| `#### Title` (no number) | unnumbered heading; not in the contents, only in the bookmarks. The same holds for `###` |

- The number in the md is printed as it is. The filter does not check that numbers are consecutive.
- `## Chapter 3 Title` (no colon) or `## Chapter3: Title` becomes an unnumbered chapter. In the first form, `Chapter 3` is printed as a reference (section 6).
- Do not use `#####` or deeper.
- Headings may contain inline code and math. The filter makes the bookmark text.
- The manual has no appendix. `## Appendix A: Title` would make an appendix chapter; do not use it.

## 4. Source citations

A source citation is inline code that says from which line of which file of the code a statement was read. The filter takes inline code of the following forms as citations.

| md | meaning |
|---|---|
| `` `include/General/Chi.hxx:40` `` | one line |
| `` `include/General/Chi.hxx:40-52` `` | a range of lines |
| `` `include/General/Chi.hxx:40, :61` `` | several lines of one file; the `:` may be omitted after the first |
| `` `:61` `` | line 61 of `lastpath` |

- Write the path relative to the repo root. A path may contain ASCII letters, digits and `. _ / + - *`.
- `lastpath` is a variable of the filter: the file of the last resolved citation in the same section. It is updated by a resolved citation and by inline code that resolves as a file name (e.g. `` `Chi.hxx` ``). It is emptied at each heading.
- A citation by file name only (e.g. `` `Perms.hxx:1` ``) is resolved when exactly one file of that name exists in the repo (outside `.git/` and `refs/`). With two or more it is not resolved.

The typesetting depends on the place.

| place in the md | PDF |
|---|---|
| ASCII parentheses containing only citations, separated by `,` | footnote; one pair of parentheses is one footnote |
| such parentheses in a table cell | stays in the cell, small grey monospace |
| parentheses mixed with other words, or outside parentheses | stays in the text, small grey monospace |
| a blank line after a code block, then a line with only citation parentheses | small, at the bottom right of the block |

```
A footnote (`include/General/Chi.hxx:1-5`). Two citations in one footnote (`include/General/Chi.hxx:1`, `:3`).
Stays in the text (defined in `include/General/Chi.hxx:2`).
```

- No space is printed between the last word and the footnote mark.
- By default citations have no links. Only with `HF_VSCODE_LINKS=1` does a resolved citation link to `vscode://file<repo root>/<path>:<first line>`. `build.sh` finds `<repo root>` from its own location.
- Paths are resolved in both modes. `body.tex` contains only paths relative to the repo root.
- `check_cite_lines.py` checks every line and range of every resolved citation, including the second and later numbers of `` `path:40, :61` ``, against the number of lines of the resolved file. If a number is beyond the end of the file, the build stops and prints the md line, the citation, the resolved path and the file's line count.
- After inline code that names a file (e.g. `` `progs/gen_lst.cxx` ``), a bare `:N` refers to that file. When the citation belongs to another file, write its full path. The check cannot catch a wrong file whose lines happen to exist.
- The number of unresolved citations is printed per reason in the line `[hf_filter] HF_REPO_ROOT: ...; not linked: ...`. The reasons are `nofile` (no such file), `ambiguous` (several files of that name), `pattern` (contains `*`) and `no previous file` (`lastpath` is empty).
- `(:4)` without backquotes is also taken as a citation. Always write the backquotes anyway.

## 5. Statement marks

The model manual (section 0.3 of the hadron_force manual) marks where a statement comes from. This manual uses the following English spellings.

| mark | meaning in the model | PDF |
|---|---|---|
| citation `path:line` | read directly from the cited line of the code | section 4 |
| `(code comment)` | written only in a code comment, not checked in the implementation | small coloured sans serif |
| `(guess)` | a guess of the author | same |
| `(general knowledge)` | a general rule of C++ etc., not written in the code or documents | same |
| a form like `(grep output)` | read from the output of a command | plain text |

- Only the three spellings above are coloured. Write ASCII parentheses, lower case, one space inside `(code comment)` and `(general knowledge)`.
- Text may follow directly, e.g. `is ignored (guess).`
- `(guess: ...)` and `(code comment: ...)` colour the whole parenthesis.
- The model has no coloured mark for statements checked by running the code. If a plain-text mark is used for them, define its spelling and meaning in the first section of the manual.

## 6. Body constructs

| construct | md example | PDF and notes |
|---|---|---|
| inline code | `` `build_loop_list()` `` | monospace. Code of display width 20 or more can break after `/` `_` `.` `,` `::` `(`. In tables any length can break. No break falls inside a run of `_` (only after its last `_`) |
| code block | fenced by ```` ``` ```` | box with a light background; content unchanged. Box-drawing characters (`├─` etc.) count as one column |
| table | pipe table | 9pt, horizontal rules only. The filter sets the column widths. The header row repeats on each page |
| inline math | `$\chi_{a}(x)$` | cannot break across lines |
| display math | `$$C(t)=\sum_{\vec x}... \tag{3.3.2}$$` as its own paragraph | the number (3.3.2) is at the right end of the line. If the formula, 1em of space and the number are together wider than the line, the formula is shrunk |
| reference | `Section 1.2`, `Chapter 3`, `Section 0.1.1`, `Appendix A`, `Equation (3.3.2)` | coloured link |
| bullet list | `- item`, nested by two spaces | compact |
| numbered list | `1. step` | only the `1.` form makes a list |
| bold | `**text**` | at most one per section (writing rule) |

- Every display math has a number S.k, written `\tag{S.k}` at the end of the formula, right before the closing `$$` (spaces between them are allowed). In a formula with `aligned`, the `\tag` comes after `\end{aligned}`. The number contains only digits and `.`, e.g. `\tag{3.3.2}` or `\tag{4.7.10}`. S is the number of the `###` heading above the formula, also under a `####` heading. k counts the display math of that section from 1.
- `check_fidelity.py` stops the build and prints the md line in these four cases. (9): a display math does not have exactly one `\tag{S.k}` at its end. (9b): S is not the number of the `###` heading above it, or there is no numbered `###` heading above it. (9c): the k of a section are not 1, 2, 3, ... in this order. (10): a reference `Equation (S.k)` names a number that no `\tag` has.
- The numbers in the md are printed as they are. After a display math is inserted, removed or moved, renumber by hand the later `\tag` of the section and every `Equation (S.k)` that refers to them. A reference that was not renumbered and now names another existing formula is not detected.
- A reference is the word `Section`, `Chapter` or `Appendix`, one ASCII space, and the number, on the same line. Ranges and lists repeat the word: `Section 1.1 and Section 1.2`. `Sections 1.1-1.2` and `section 1.2` stay plain text.
- A reference to a display math is the word `Equation`, one ASCII space, and the number in ASCII parentheses, on the same line. The link goes to the line of the formula. Lists repeat the word: `Equation (3.3.3) and Equation (3.3.4)`. Punctuation or `)` may follow directly: `(Equation (3.3.2)).` `Equations (3.3.3)` and `equation (3.3.3)` stay plain text. `Equation (N)` is always read as a reference to a `\tag` of this manual: with a number that no `\tag` has, as for a formula of another document, the build stops at (10).
- References to other documents are written `Sec. N.M` and `App. X`, e.g. `the note, Sec. 7.2` and `the hadron_force manual, App. A`. They stay plain text (no colour, no link). The space after `Sec.` or `App.` is set as an inter-word space with no line break.
- If no heading carries the number of a `Section`, `Chapter` or `Appendix` reference, the reference is coloured but has no link.
- A Markdown footnote (`[^id]` with the definition `[^id]: text`, or `^[text]`) is set as a footnote, in the same numbering as the footnotes made from citation parentheses. It must not contain a citation, in parentheses or not. Citation parentheses inside a footnote would become a footnote inside a footnote and lose their text. If a Markdown footnote contains a citation, `build.sh` prints the md lines with footnote syntax and stops.
- Table width: a table of 8 or more columns is set on a landscape page. A table of 7 or fewer columns is also set landscape when the sum over columns of the widest unbreakable word exceeds 440pt. A page break comes before the landscape page, so the previous page may end short.
- The font size of a code block is min(8.5, 427/(0.5 w)) pt, where w is the number of columns of its longest line. Up to 100 columns it is 8.5pt. From 143 columns it is below 6.0pt and the block is set on a landscape page.
- To put `|` in inline code inside a table cell, write it as is between the backquotes. `\|` prints the `\` as well.

## 7. Forms that break, and what to write instead

| md | what happens | write instead |
|---|---|---|
| full-width parentheses around a citation or mark | no footnote, no colour | ASCII `(` `)` |
| `*` in prose (e.g. `*.C and *.h`) | read as emphasis; the `*` disappear, not detected by steps 4 and 6 | `` `*.C` `` as inline code |
| `<name>` in prose | read as HTML; `build.sh` prints the lost text and its md line, and stops | `` `<name>` `` as inline code |
| `\gamma` outside math | passed to TeX and lost from the PDF, not detected by steps 4 and 6 | `$\gamma$` |
| inline code with spaces at its ends (`` `ln ` ``) | the end spaces disappear | a form that needs no end spaces |
| `>` quotation | `check_latin.py` stops with `RESULT: scanner problems` | code block |
| a citation inside a Markdown footnote (`[^id]: ...`, `^[...]`) | `build.sh` stops; otherwise citation parentheses inside the footnote would lose their text without notice | the citation in the text, the footnote without it |
| `(:12. :13-14)` | not a citation; plain text | `` (`:12`, `:13-14`) `` |
| `(:1, 2, :3)` without backquotes (`:` mixed) | not converted; stderr shows a `mixed` line | `` (`:1, 2, :3`) `` |
| `Section1.2`, or `Section` and `1.2` on two lines | no link | `Section 1.2` on one line |
| `Equation(3.3.2)`, `Equation 3.3.2`, `Eq. (3.3.2)`, the second number of `Equation (3.3.3), (3.3.4)`, or `Equation` and `(3.3.2)` on two lines | no link, and the number is not checked | `Equation (3.3.2)` on one line, with the word before every number |
| `a)`, `(1)` lists | plain text, not a list | `1.` |
| long inline math | cannot break; the line overflows | display math |
| display math that is, together with its number, wider than the line | shrunk; the log shows `HFWIDE:` | split into two lines with `aligned` |
| code block wider than 100 columns | smaller font; from 143 columns landscape | shorter lines |
| ASCII `"quoted"` | both marks print as closing quotes | `“quoted”` |
| Greek letters (`χ`), U+2212 `−` in prose | set in the Japanese font with wide spacing | `$\chi$`, `$-1$` |

Characters that print in the Latin font in prose: ASCII `'` (straight) and `’` (curly), `--` and `–` (en dash), `---` and `—` (em dash), `...` and `…` (the latter as `\ldots`), `×`.

## 8. Lines to check after building

In the output of `build.sh` and in `general_looplist_manual.log`, check these lines.

- `[hf_filter] provenance refs: N (linked L)`: N citations, of which L have a resolved path. L does not depend on the link mode. N - L is the number of unresolved citations.
- `[hf_filter] HF_REPO_ROOT: ...; not linked: ...`: the unresolved citations per reason (section 4).
- `[hf_filter] landscape range: ...`: tables and code blocks set on landscape pages.
- `NG` lines of `check_fidelity`: mismatches. `md only` and `tex only` show the strings found on one side only. Below an `NG` line of (9), (9b), (9c) or (10), each line `md line N: ...` shows one display math or reference to correct.
- `check_cite_lines: NG` and the lines below it: citations with line numbers beyond the end of the resolved file (section 4).
- `RESULT:` line of `check_latin`: `no residual difference` is the pass. Otherwise `W md only` / `P md only` (and `tex only`) list the words and punctuation found on one side only, with md and tex lines.
- `Overfull \hbox`, `HFWIDE:`, `HFFN:` in the log: overflowing lines, shrunk display math, pages whose footnotes exceed the reserved space.
- `HFWIDE: display math (S.k) A + B > linewidth C`: the formula with the number (S.k) was shrunk. A is its width before shrinking, B the width of the number and the 1em of space before it, C the width of the line. The last `HFWIDE:` line gives the number of shrunk display math.
