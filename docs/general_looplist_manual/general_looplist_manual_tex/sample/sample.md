# Sample manual (conversion test)

- This document is a sample for testing the TeX conversion. It has no content.
- The line numbers in the source citations are placeholders and do not point at meaningful code.

## Contents

- Chapter 0: Headings and references
- Chapter 1: Tables, code and math

## Chapter 0: Headings and references

### 0.1 Heading forms

This section tests the forms of chapter, section and subsection headings. Reference examples: Chapter 1, Section 1.1, Section 0.1.1, and Section 1.1 and Section 1.2. A reference to Appendix A is coloured but has no link, because this sample has no appendix.

#### 0.1.1 A numbered subsection

Body of a numbered subsection. **At most one bold phrase per section.**

#### An unnumbered heading

An unnumbered heading is not in the table of contents; it appears only in the bookmarks.

### 0.2 Source citations and statement marks

Parentheses that contain only citations become a footnote (`include/General/Chi.hxx:1-5`). Several citations in one pair of parentheses give one footnote (`include/General/Chi.hxx:1`, `:3`).

Parentheses mixed with other words (defined in `include/General/Chi.hxx:2`) stay small in the text. A citation outside parentheses, `include/General/Ordering.hxx:1`, also stays in the text. One inline code with several lines, `include/General/Ordering.hxx:1, :3`, stays in the text as well. A citation by file name only, `Perms.hxx:1`, is resolved only if the name is unique in the repository. A line number without backquotes is a citation only inside parentheses (:4).

A function name is written as inline code, such as `build_loop_list()`. A long inline code such as `include/General/HadronCatalog.hxx` can break after `/`.

The statement marks are: a sample sentence (guess). A sample sentence (code comment). A sample sentence (general knowledge). The colon forms colour the whole parenthesis (guess: a sample sentence) and (code comment: a sample sentence).

## Chapter 1: Tables, code and math

### 1.1 Tables

A sample table. Citations inside a table do not become footnotes; they stay small in the cell.

| Name | Role | Source |
|---|---|---|
| `Chi.hxx` | sample text | (`include/General/Chi.hxx:1`) |
| `Flavor.hxx` | sample text. A long cell wraps at the column width. A long cell wraps at the column width. | `include/General/Flavor.hxx:2` |

A table with 8 or more columns is set on a landscape page.

| c1 | c2 | c3 | c4 | c5 | c6 | c7 | c8 |
|---|---|---|---|---|---|---|---|
| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |

### 1.2 A heading with `Generate.hxx`

A sample code block. Box-drawing characters count as one column.

```
progs/                     sample tree
├─ gen_lst_general.cxx     sample text
└─ test_general.cxx        sample text
```

(`progs/gen_lst_general.cxx:1`)

A line with only citation parentheses right after a code block is placed at the bottom right of the block.

### 1.3 Math and lists

Inline math is written as $\chi_{a}(x)$. Display math is written as follows.

$$C(t)=\sum_{\vec x}\langle 0|\,O(\vec x,t)\,\bar O(0)\,|0\rangle$$

A sample bullet list:

- item 1
  - nested item
- item 2

A sample numbered list:

1. step 1
2. step 2
