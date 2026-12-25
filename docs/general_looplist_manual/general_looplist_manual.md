# Manual of the general loop-list generator `gen_lst_general`

- Code: commit `f6d0045` of the branch `general-listgen` of this repository (2026-12-25)
- Date of this document: 2026-12-25

## Contents

- Chapter 0: About this document
- Chapter 1: Notation
- Chapter 2: Overview and scope
- Chapter 3: Formulas
- Chapter 4: Hadron catalog
- Chapter 5: Channel table
- Chapter 6: Usage
- Chapter 7: Output
- Chapter 8: Tests and reference data
- Chapter 9: Extending the code

## Chapter 0: About this document

### 0.1 Purpose and readers

This document describes the program `gen_lst_general` and the headers it is built from. The program writes the loop lists of two-hadron correlation functions in the file format that hadron_force reads. A loop list is the list of the non-zero elements of the coefficient $\mathcal C_{\lambda'}$ of Section 3.1, one list for each channel and each source spin.

The document covers four subjects:

- the formulas that the code evaluates, and the function that evaluates each formula (Chapter 3);
- the tables of hadrons and channels, and how to edit them (Chapter 4 and Chapter 5);
- the command line, the output and the conditions under which the program stops (Chapter 6 and Chapter 7);
- the tests, the reference data and the places to edit for extensions (Chapter 8 and Chapter 9).

The reader is assumed to know the HAL QCD method, the Wick contraction of quark fields, and the hadron blocks of hadron_force.

### 0.2 Code revision, paths and external material

The described code is commit `f6d0045` (full hash `f6d0045c8deee7f7b2d8b7dcfb6b1cd8f9effe7f`) of the branch `general-listgen` (`git log --oneline -1`). Line numbers in citations are those of this commit. Paths are relative to the root of the repository.

The code consists of the following files:

| File | Content |
|---|---|
| `include/General/Flavor.hxx` | quark flavors |
| `include/General/Chi.hxx` | index packing, kinds of hadron operator, source coefficients $\chi$ |
| `include/General/Ordering.hxx` | sign of a permutation, orderings, the group $G$ |
| `include/General/Hadron.hxx` | the class `Hadron` and its checks |
| `include/General/HadronCatalog.hxx` | the hadron constants |
| `include/General/TwoHadron.hxx` | sink and source pairs, the class `Channel` |
| `include/General/Channels.hxx` | the channel table |
| `include/General/WTensor.hxx` | the source in slot order, $W$ |
| `include/General/Perms.hxx` | the permutation table |
| `include/General/BuildLoopList.hxx` | the list elements |
| `include/General/HalFormat.hxx` | the file format and its checksums |
| `include/General/Generate.hxx` | paths, generation of one channel, `info.txt` |
| `progs/gen_lst_general.cxx` | the program |
| `progs/test_general.cxx` | the tests |
| `progs/make_legacy_reference.sh` | rebuild of the reference files of the legacy program |
| `Makefile` | the targets that build and test the program |

The headers also use three files of `include/Core/`: `Invariants.hxx` (gamma matrices), `Permutation.hxx` and `LoopList.hxx`.

Two external documents are cited by name and section number:

- the note `hidden_charm_operator_nbs.tex`, “Interpolating operators and NBS correlation functions for the hidden-charm meson-baryon sector”, cited as “the note”;
- the hadron_force manual (Japanese), cited as “the hadron_force manual”.

The symbols of the note are used in this document. Files of hadron_force are named relative to the hadron_force tree.

The hadron_force manual describes commit `ddaf11e` of hadron_force. Its table of the kinds of block has no bottom hadron (the hadron_force manual, Sec. 7.4). For the bottom hadrons and for the names of the lists, this document cites the source code of the branch `BM_nondiag_extension` of hadron_force, commit `7e63201` (full hash `7e63201037d6361055a1ac10350944935eed9ada`, 2026-12-25). This version is called “the extended hadron_force”. It is cited with the path and the line numbers of its own tree.

A section of one of these documents is cited as “Sec.” with its number, and an appendix as “App.” with its letter, for example “the note, Sec. 7.2”, “the note, App. A” and “the hadron_force manual, Sec. 7.4”. The words “Section” and “Chapter” followed by a number refer only to this document.

### 0.3 Kinds of statement

Each statement carries a mark for its source.

| Mark | Meaning |
|---|---|
| a citation `path:line` | read directly from those lines of the code |
| (code comment) | written only in a comment of the code; not confirmed in the implementation |
| (guess) | a guess of the writer of this document |
| (general knowledge) | a rule of C++, of POSIX or of a common definition that is not written in the code |
| (output of `command`) | read from the output of the command; Section 0.4 gives the conditions of the runs |
| (script outside the repository) | read from the output of a short Python script that is not part of the repository; the sentence says what the script compared |
| (comparison by reading) | the writer of this document read the cited lines of the code and the cited place of an external document, and compared them entry by entry |
| “the note, Sec. N” | written in the note |
| “the hadron_force manual, Sec. N” | written in that manual |
| “the extended hadron_force” with `path:line` | read directly from those lines of the source code of hadron_force at the commit named in Section 0.2 |

A citation that gives only a colon and line numbers refers to the file cited last in the same section.

A paragraph without a mark defines notation or describes a procedure.

### 0.4 Runs quoted in this document

All runs were made on 2026-12-25 in a clone of the repository at commit `f6d0045`, on a machine where `g++` is Apple clang 21.0.0 (output of `g++ --version`). The executables were built with `make -B gen_lst_general test_general`. The working tree had no modified tracked file. Therefore the `revision` line of every `info.txt` has no `-dirty` suffix (Section 6.1).

Commands that write loop lists were run in an empty working directory outside the repository, with the relative output path `out` (`out4` for the run with a name given twice). The paths in the quoted output therefore start with `out/`.

Long lines of quoted output are broken in this document. A continuation line starts with four spaces. The files and the terminal output have one line where this document has two.

The runs are:

| Command | Quoted in |
|---|---|
| `g++ --version` | Section 0.4 |
| `make -B gen_lst_general test_general` | Section 6.1 |
| `make -n -W include/General/HadronCatalog.hxx general` and the same with `check` | Section 4.6 |
| `make -n -W include/General/Channels.hxx general` | Section 5.4 |
| `make -n -B`, `make -n clean`, and `make -n gen_lst_general` in a copy of `Makefile`, `include/` and `progs/` outside any git checkout | Section 6.1 |
| `make check` | Section 8.1 |
| `./test_general --legacy-dir <legacy> --hf-dir <dir>`, with `<legacy>` the directory written by the script of Section 8.4 and `<dir>` the directory `loop.lst.BM` of hadron_force (Section 8.5) | Section 8.1 |
| `./test_general --hf-dir` with the path of `loop.lst.BM/loop.2b_______.lst` of hadron_force, with which two tests fail | Section 8.5 |
| `./test_general --write-small-list <dir>` with a missing `<dir>` | Section 8.2 |
| `./gen_lst_general`, `./gen_lst_general --list` and the error cases of Section 6.5 | Chapter 5, Chapter 6 |
| `./gen_lst_general out4` with one name given twice | Section 6.2 |
| `./gen_lst_general out` | Section 3.7, Chapter 7 |
| `diff -rq` of the directories `spinor_rela` of four pairs of channels in `out/` | Section 5.1 |
| `bash progs/make_legacy_reference.sh <outdir>`, without environment variables, with `CXX=g++-16`, and with `CXX=g++-16` and `BOOST_INC` | Section 8.4 |
| `ls` of a directory of hadron_force | Section 8.5 |
| `git show e698fc9:include/LoadCore.hxx` | Section 2.5 |
| the command of Section 8.6, and `xxd` of the file `small.hal` | Section 8.6 |

The reference files of the legacy program are not part of the repository. For these runs, the script of Section 8.4 wrote them into a directory outside the repository. This document calls that directory `<legacy>`.

### 0.5 Rebuilding the PDF

The PDF is made from `docs/general_looplist_manual/general_looplist_manual.md` by the scripts in `docs/general_looplist_manual/general_looplist_manual_tex/`. The rules for writing the Markdown are in `MD_CONVENTIONS.md` of that directory.

1. From the root of the repository, run `bash docs/general_looplist_manual/general_looplist_manual_tex/build.sh`.
2. Read the PDF `general_looplist_manual.pdf` in the directory of the scripts.

The default build puts no links on the source citations and writes no absolute path into the PDF. With `HF_VSCODE_LINKS=1`, every resolved citation becomes a link to the file on the building machine. That PDF contains the absolute path of the repository and is not to be committed.

## Chapter 1: Notation

### 1.1 Indices and their packing

Indices are numbered from 1 in formulas, as in the note. The code numbers them from 0. The column “Code” of the tables gives the correspondence.

| Symbol | Definition | Code |
|---|---|---|
| $a$, $\alpha$ | color index $a=0,1,2$ and Dirac index $\alpha=0,\dots,3$ of a quark field | `color`, `dirac` |
| $\xi=(a,\alpha)$ | color-spin index; a primed index $\xi'$ belongs to the source, an unprimed index to the sink (the note, Sec. 2) | |
| $n_c$, $n_d$ | $n_c=3$, $n_d=4$ | `nc`, `nd` (`include/General/Chi.hxx:18`) |
| $d_{\rm cd}$ | $d_{\rm cd}=n_c n_d=12$ | `dim` (`include/General/Chi.hxx:18`) |
| ${\rm cd}(\xi)$ | packed index ${\rm cd}(\xi)=a+n_c\,\alpha$, $0\le{\rm cd}<12$ | `cd = color + nc*dirac` (`include/General/Chi.hxx:17`) |

The packed index is the form in which a loop list stores each $\xi'$. hadron_force unpacks it as $a'={\rm cd}\bmod 3$ and $\alpha'=\lfloor{\rm cd}/3\rfloor$ (the hadron_force manual, Sec. 7.7).

### 1.2 Hadrons, slots and operator terms

| Symbol | Definition | Code |
|---|---|---|
| $H_1$, $H_2$ | the two sink hadrons; the sink operator is $O=H_1H_2$ | `TwoHadronSink::h1()`, `h2()` |
| $H'_1$, $H'_2$ | the two source hadrons | `TwoHadronSource::h1()`, `h2()` |
| $m_h$ | number of slots of $H_h$ ($h=1,2$): 3 for a baryon, 2 for a meson | `Hadron::slots().size()` |
| $n_q$ | $n_q=m_1+m_2$, the number of source indices $\xi'_1,\dots,\xi'_{n_q}$ of one list element | `nq` |
| slot $i$ | position $i$ ($1\le i\le n_q$) of the source index $\xi'_i$ in the product of the two sink blocks; the slots of $H_1$ come first | index `i-1` of `LoopList::idx(k)` |
| $f_i$ | flavor of slot $i$, named by the constituent of the sink hadron: `u`, `d`, `s`, `c`, `b` for quarks, `ubar`, `dbar`, `sbar`, `cbar`, `bbar` for antiquarks | `TwoHadronSink::slots()[i-1]` (`include/General/TwoHadron.hxx:24-29`) |
| $n_{H}$ | prefactor of the block of hadron $H$, defined in Section 3.3 | `Hadron::n()` |
| $c$, $q_j$ | coefficient of one term of a source operator, and flavor of the source field with index $\xi'_j$ in that term, written like $f_i$ | `OperatorTerm::coef_`, `OperatorTerm::flavors_[j-1]` (`include/General/Hadron.hxx:19-23`) |
| $\lambda'=(\lambda'_1,\lambda'_2)$ | source spin index; $\lambda'_h=\alpha'$ for a baryon, $\lambda'_h=k'$ ($k'=1,2,3$) for a vector meson, no index for a pseudoscalar meson | `i_spin1`, `i_spin2` |
| `i_spin` | the integer that labels $\lambda'_h$: `i_spin` $=\alpha'$ for `baryon_Cg5`, `i_spin` $=k'-1$ for `meson_gk`, `i_spin` $=0$ for `meson_g5` | (`include/General/Chi.hxx:36`, `:63-65`, `:79`) |

The flavor names are the enumerators of `Flavor` (`include/General/Flavor.hxx:9`). The function `is_antiquark` is true for the five antiquark names (`include/General/Flavor.hxx:15-18`).

### 1.3 Orderings, signs and permutations

| Symbol | Definition | Code |
|---|---|---|
| ${\rm sgn}(\sigma)$ | sign of a permutation $\sigma$ of $1,\dots,N$: $(-1)^{\nu}$, with $\nu$ the number of pairs $j<k$ with $\sigma_j>\sigma_k$ | `sign_of` (`include/General/Ordering.hxx:13-19`) |
| $\tilde\ell$ | an ordering of $1,\dots,n_q$ with $f_{\tilde\ell_j}=q_j$ for all $j$, for one source term | `WRow::ltilde`, with `ltilde[j-1]` $=\tilde\ell_j-1$ |
| $\ell$ | the inverse of $\tilde\ell$; it satisfies $q_{\ell_i}=f_i$, the condition of the note, App. A | not stored |
| $G$ | the group of the permutations $\pi$ of the slots with $f_{\pi(i)}=f_i$ for all $i$ | `enumerate_G(sink.slots())` (`include/General/Ordering.hxx:42-44`) |
| $G_H$ | the group of the permutations of the slots of hadron $H$ alone that preserve its slot flavors | `Hadron::G()`; $\lvert G_H\rvert$ is `Hadron::size_G()` (`include/General/Hadron.hxx:53-54`) |
| $\kappa$ | $\kappa=1/(n_{H_1}\lvert G_{H_1}\rvert\,n_{H_2}\lvert G_{H_2}\rvert)$ | `TwoHadronSink::kappa()` (`include/General/TwoHadron.hxx:30-33`) |
| $p$ | the ordering $p_j=\pi(\tilde\ell_j)$, for one row of $W$ and one $\pi\in G$ | `Permutation::idx`, with `idx[j-1]` $=p_j-1$ |
| $v$ | the weight of one ordering $p$: $v=\kappa\,c\,{\rm sgn}(\tilde\ell)\,{\rm sgn}(\pi)$ | `Permutation::value` |

The struct `Permutation` has the members `idx` and `value` (`include/Core/Permutation.hxx:8-10`). Its comment states the convention `out[i] = in[idx[i]]` (code comment: `include/Core/Permutation.hxx:9`). In this code, `out` is the tuple $\eta$ of packed indices in the order of the source operator, and `in` is the list element $\xi'$ (Section 3.6). The relation is $\eta_j=\xi'_{p_j}$.

### 1.4 Coefficients and lists

| Symbol | Definition | Code |
|---|---|---|
| $\chi_{\lambda'}$ | color-spin coefficient of the source operator, defined in Section 3.2 | `chi_nonzeros` |
| $W_{\lambda'}$ | source coefficient in slot order, defined in Section 3.4 | `WTensor` |
| $\{s_1s_2\cdots s_{n_q}\}$ | $\chi_{\lambda'}(\xi'_{s_1},\xi'_{s_2},\dots,\xi'_{s_{n_q}})$ for an ordering $s$ of $1,\dots,n_q$ (the note, Sec. 7.1) | in a row printed by `to_string(const WTensor&)`, the digits are $\tilde\ell_1\cdots\tilde\ell_{n_q}$ (Section 3.4) |
| $\mathcal C_{\lambda'}$ | coefficient of the product of the sink blocks, defined in Section 3.5 | `LoopList::value(k)` |
| `eps_coef` | $10^{-12}$; an element with $\lvert\mathcal C_{\lambda'}\rvert$ below this value is not written | (`include/General/BuildLoopList.hxx:21`) |

### 1.5 Names of channels and files

| Name | Definition | Code |
|---|---|---|
| `abbr` | five-character name of a hadron, used in channel names | `Hadron::abbr()` |
| $K_{\rm uca}$ | name of a channel; the list directory is `loop.<K_uca>.lst` | `Channel::uca_name()` (Section 5.2) |
| `spin_str` | the digits after `loop_lst.` in a file name (Section 7.2) | `spin_str` |
| `opath` | the output directory given on the command line | `opath` |

## Chapter 2: Overview and scope

### 2.1 What the program computes

For each row of the channel table, the program computes the coefficient $\mathcal C_{\lambda'}$ of Section 3.5 for every source spin $\lambda'$. It writes the non-zero elements of $\mathcal C_{\lambda'}$ as one file per $\lambda'$, in the format that hadron_force reads (Chapter 7). It also writes one file `info.txt` per channel with the inputs and the results of the computation (Section 7.4).

The program has no input file. The hadrons are constants in `include/General/HadronCatalog.hxx` (Chapter 4). The channels are rows of `include/General/Channels.hxx` (Chapter 5). The command line selects the output directory and, optionally, a subset of the rows (Section 6.2).

The coefficients do not depend on a gauge configuration. The program does not read propagators.

### 2.2 Kinds of hadron operator

The enumeration `ChiKind` has three values (`include/General/Chi.hxx:20`). Each value fixes the color-spin structure of the source operator of one hadron, the number of source spins, and the digits that the spin adds to a file name.

| `ChiKind` | Hadron | Number of `i_spin` | Source coefficient (Section 3.2) | Digits in `spin_str` |
|---|---|---|---|---|
| `baryon_Cg5` | spin-1/2 baryon with $C\gamma_5$ | 4 | $\epsilon\,(C\gamma_5)\,\delta_{\alpha'_3\alpha'}$ | one spinor digit $\alpha'$ |
| `meson_g5` | pseudoscalar meson | 1 | $\delta\,(\gamma_5)$ | none |
| `meson_gk` | vector meson | 3 | $\delta\,(\gamma_{k'})$ | one vector digit $k'-1$ |

The function `chi_n_spin` returns the number of values of `i_spin` (`include/General/Chi.hxx:33-41`). The function `chi_spin_digits` returns the digits (`include/General/Chi.hxx:92-101`). A `Hadron` gets its `ChiKind` from the function that creates it: `Hadron::baryon` gives `baryon_Cg5`, `Hadron::meson_ps` gives `meson_g5`, and `Hadron::meson_vec` gives `meson_gk` (`include/General/Hadron.hxx:29-43`).

### 2.3 Hadrons and channels in the tables

The catalog defines 4 baryons and 13 mesons (`include/General/HadronCatalog.hxx:17-39`). Chapter 4 lists them.

The channel table has 26 rows (`include/General/Channels.hxx:12-42`). Chapter 5 lists them. The rows are:

- six channels that the legacy program `gen_lst` also writes (Section 2.5): `Proton DM <- Proton DM`, `Neutron Dbar0 <- Proton DM`, `rho rho <- rho rho`, `Jpsi pi <- Jpsi pi`, `Proton Proton <- Proton Proton`, `Proton Neutron <- Proton Neutron` (sink on the left, source on the right);
- six more channels of a nucleon and an anticharmed meson: `Proton DstarM <- Proton DstarM`, `Neutron Dstarbar0 <- Proton DstarM`, and four channels with a pseudoscalar meson at one end and a vector meson at the other end;
- ten hidden-charm channels with LambdaC or SigmaCPP and one of Dbar0, DM, Dstarbar0, DstarM;
- four bottom channels with the same pair at the sink and at the source: `Proton EtaB`, `Proton Upsilon`, `EtaB EtaB`, `BstarP BP`.

hadron_force uses the lists of these rows for more bottom channels than the four of the last item. Section 5.5 lists them.

### 2.4 What the code does not treat

- Quark annihilation is not treated. Every contraction connects each sink slot with a source field of the same flavor (Section 3.5). The note makes this assumption for the hidden-charm channels (the note, Sec. 1, assumption 2). A source term whose flavors are not a rearrangement of the sink slot flavors gives no contribution (Section 3.4).
- A source is one product $H'_1H'_2$ (`include/General/TwoHadron.hxx:40-44`). A linear combination of two such products cannot be written as a row. The lists of the isospin-0 channels of two mesons are therefore not produced (Section 5.5).
- Spin-3/2 baryons are not included. `ChiKind` has no value for them (Section 2.2). Chapter 9 lists what an extension needs.
- Only the full form of a list is produced: every non-zero element of $\mathcal C_{\lambda'}$ is written. The key `list_form` of `info.txt` has the value `full` (`include/General/Generate.hxx:167`). The compressed form of Section 9.3 is not produced.
- The program writes only into the directory `spinor_rela` (`include/General/Generate.hxx:48-51`). hadron_force reads this directory for the relativistic source and `spinor_nonrela` for the non-relativistic source (the hadron_force manual, Sec. 7.7). The directory `spinor_nonrela` is not written.

### 2.5 Relation to the legacy program `gen_lst`

The legacy program `progs/gen_lst.cxx` is not in the repository at the described commit. It is in commit `e698fc9` of this repository. The command `git show e698fc9:progs/gen_lst.cxx` prints it. The script `progs/make_legacy_reference.sh` builds it in a temporary worktree of that commit, runs it, and copies the files that it writes into `uca_lst/` (`progs/make_legacy_reference.sh:39-49`). Section 8.4 describes the script. The test `against_legacy_files` reads 52 files of six channels from such a directory (`progs/test_general.cxx:801-806`, `:825`). Its files use the format of `LoopList::save_binary`: a header with the bytes `LOOPLST` and the version 2, then 32-bit indices and two doubles per element, in the byte order of the machine (`include/Core/LoopList.hxx:117-153`). The script compiles the legacy program with `-fopenmp` (`progs/make_legacy_reference.sh:43`). The file `include/LoadCore.hxx` of commit `e698fc9` includes `boost/format.hpp` (output of `git show e698fc9:include/LoadCore.hxx`).

The general generator differs in four points:

- it writes the format of hadron_force directly, with the directory layout of hadron_force (Chapter 7);
- its channels are rows of a table, and its permutation tables are computed by a general rule (Chapter 3), whereas the legacy code takes them from the file `include/PermutationTables.hxx` of commit `e698fc9`;
- it needs a C++17 compiler and no other library, and the flags in `CXXFLAGS_GENERAL` contain no OpenMP option (`Makefile:10`);
- it writes `info.txt` with the inputs and the code revision.

For the six common channels, the lists of the two programs agree within $10^{-12}$ in every coefficient (output of `./test_general --legacy-dir <legacy> --hf-dir <dir>`). Here `<legacy>` is the directory of Section 0.4. The test `against_legacy_files` makes this comparison (Section 8.4).

## Chapter 3: Formulas

The chapter goes from the correlation function to the list element. Each formula is tied to the function that evaluates it. The note derives the rule for one baryon and one meson (the note, App. A). The code evaluates the form given here for any two hadrons of the catalog.

### 3.1 The coefficient $\mathcal C_{\lambda'}$

The note writes each correlation function as a sum over the source indices (the note, Sec. 7):

$$F[O\,\bar O']=\sum_{\xi'}\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})\,\bigl(1\cdots m_1\,\big|\,m_1{+}1\cdots n_q\bigr)$$

Here $(1\cdots m_1|m_1{+}1\cdots n_q)$ is the product of the sink block of $H_1$ with the arguments $(\xi'_1,\dots,\xi'_{m_1})$ and the sink block of $H_2$ with the arguments $(\xi'_{m_1+1},\dots,\xi'_{n_q})$, summed over the sink positions as in the note, Sec. 7. The sum $\sum_{\xi'}$ runs over all $\xi'_1,\dots,\xi'_{n_q}$. The coefficient $\mathcal C_{\lambda'}$ does not depend on the gauge configuration. A loop list is the list of its non-zero elements for one $\lambda'$.

### 3.2 Source coefficient $\chi_{\lambda'}$

The source coefficient of the pair is the product of one coefficient per source hadron:

$$\chi_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\chi^{H'_1}_{\lambda'_1}(\xi'_1,\dots,\xi'_{m_1})\;\chi^{H'_2}_{\lambda'_2}(\xi'_{m_1+1},\dots,\xi'_{n_q})$$

The product is formed in `build_looplist` as `e1.value * e2.value` over pairs of non-zero elements of the two factors (`include/General/BuildLoopList.hxx:61-65`). The function `chi_nonzeros(kind, i_spin)` returns the non-zero elements of one factor as pairs (packed indices, value) (`include/General/Chi.hxx:51-90`). The factors are:

$$\chi^{\rm baryon\_Cg5}_{\alpha'}(\xi'_1,\xi'_2,\xi'_3)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_5)_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'}$$

$$\chi^{\rm meson\_g5}(\xi'_1,\xi'_2)=\delta_{a'_1a'_2}\,(\gamma_5)_{\alpha'_1\alpha'_2},\qquad \chi^{\rm meson\_gk}_{k'}(\xi'_1,\xi'_2)=\delta_{a'_1a'_2}\,(\gamma_{k'})_{\alpha'_1\alpha'_2}$$

The baryon factor is the note's coefficient of the baryon (the note, Sec. 7). The meson factors are the note's $\delta_{a'_4a'_5}(\Gamma')_{\alpha'_4\alpha'_5}$ with the quark slot first and the antiquark slot second. Here $\Gamma'=\gamma_5$ for `meson_g5` and $\Gamma'=\gamma_{k'}$ for `meson_gk` (the note, Sec. 7).

| Quantity | Code | Lines |
|---|---|---|
| $\epsilon_{a'_1a'_2a'_3}$ | `Invariants::eps(a1, a2, a3)` | `include/General/Chi.hxx:61`, `include/Core/Invariants.hxx:47-57` |
| $(C\gamma_5)_{\alpha'_1\alpha'_2}$ | `zgm[C_gamma5][alp1]` with `alp2 = igm[C_gamma5][alp1]` | `include/General/Chi.hxx:63-66` |
| $\delta_{\alpha'_3\alpha'}$ | third packed index `a3 + nc * i_spin` | `include/General/Chi.hxx:65` |
| $(\Gamma')_{\alpha'_1\alpha'_2}$ for a meson | `zgm[g][alp4]` with `alp3 = igm[g][alp4]`; the element is `{a + nc*alp4, a + nc*alp3}` | `include/General/Chi.hxx:84-88` |
| $\gamma_{k'}$, $k'=$ `i_spin` $+1$ | `g = gamma1 + i_spin` | `include/General/Chi.hxx:79` |

Each gamma matrix is stored as one non-zero column per row: $\Gamma_{\alpha,\beta}$ is `zgm[g][alpha]` for $\beta=$ `igm[g][alpha]` and zero otherwise (`include/Core/Invariants.hxx:25-45`). The entries of the tables for $\gamma_1,\dots,\gamma_5$ and $C\gamma_5$ agree with the Dirac representation and with $C\gamma_5$ of the note, Sec. 2 (comparison by reading). A `static_assert` requires `gamma1`, `gamma2`, `gamma3` to be consecutive in `Invariants::Gamma` (`include/General/Chi.hxx:76-78`).

The number of non-zero elements is 24 for `baryon_Cg5` (6 color orders times 4 values of $\alpha'_1$) and 12 for each meson kind (3 colors times 4 values of $\alpha'_1$) (test `chi_counts`, `progs/test_general.cxx:125-131`).

### 3.3 Slots and the prefactor $n_H$

The prefactor $n_H$ of hadron $H$ is defined by its sink block, for a baryon and for a meson (code comment: `include/General/HadronCatalog.hxx:13-14`, `:23-25`). For a baryon with slot flavors $(f_1,f_2,f_3)$, the relation is

$$\mathcal B^{H}(x;\xi'_1,\xi'_2,\xi'_3)=n_H\,\bigl\langle H(x)\,\bar f_3(\xi'_3)\,\bar f_2(\xi'_2)\,\bar f_1(\xi'_1)\bigr\rangle_F$$

For a meson with slot flavors $(f_1,f_2)$, the slot $f_1$ is a quark flavor and the slot $f_2$ is the antiquark of the quark flavor $\hat f_2$. The relation is

$$\mathcal B^{H}(x;\xi'_1,\xi'_2)=n_H\,\bigl\langle H(x)\,\bar f_1(\xi'_1)\,\hat f_2(\xi'_2)\bigr\rangle_F$$

The symbols in the two relations are:

- $\mathcal B^{H}$ is the sink block of $H$: the sink operator contracted with the propagators, with the source indices left open (the note, Sec. 6). The spin index of the sink is not written.
- $H(x)$ is the sink operator of $H$ at the sink position $x$.
- For a quark flavor $r$, $r(\xi')$ is the quark field of flavor $r$ at the source, and $\bar r(\xi')$ is its conjugate field, both with the color-spin index $\xi'$ (the note, Sec. 2). $\bar f_i(\xi')$ is $\bar r(\xi')$ with $r=f_i$, and $\hat f_2(\xi')$ is $r(\xi')$ with $r=\hat f_2$.
- $\langle\cdots\rangle_F$ is the Wick contraction on one gauge configuration (the note, Sec. 2).

The note fixes the meson relation only for a meson whose quark slot is `u` or `d` and whose antiquark slot is `cbar`. It defines the blocks of $\bar D$ and $\bar D^{*}$ by this relation with $f_1$ = `u` or `d`, $\hat f_2$ = `c` and the prefactor 1 (the note, Sec. 6). Its meson operators are $\bar D^{0}$, $D^{-}$, $\bar D^{*0}$ and $D^{*-}$, with these slots (the note, Sec. 3). In the relation for two hadrons it uses a meson factor of the same form for these mesons (the note, App. A, step 1). In the catalog they are `Dbar0`, `DM`, `Dstarbar0` and `DstarM` (`include/General/HadronCatalog.hxx:26-29`).

The note also evaluates the contractions of the two blocks (the note, Sec. 6). With $\xi'_i=(a'_i,\alpha'_i)$, and with the slot numbers 4 and 5 of the note written as 1 and 2, the results are

$$\mathcal B^{\bar D}(x;\xi'_1,\xi'_2)=-\sum_{a,\alpha,\beta}(\gamma_5)_{\alpha'_2\beta}\,S_c(x;a\alpha|a'_2\beta)^{*}\,S_l(x;a\alpha|\xi'_1)$$

$$\mathcal B^{\bar D^{*}}_{k}(x;\xi'_1,\xi'_2)=+\sum_{a,\alpha,\tilde\alpha,\beta}(\gamma_5)_{\alpha'_2\beta}\,(\gamma_k\gamma_5)_{\alpha\tilde\alpha}\,S_c(x;a\alpha|a'_2\beta)^{*}\,S_l(x;a\tilde\alpha|\xi'_1)$$

Here $S_l$ is the propagator of the quark flavor $f_1$, and $S_c$ is the propagator of the quark flavor $\hat f_2$.

The hadron_force manual writes the blocks made by `PlusEq_Mqbarq_snk` and `PlusEq_MqbarGmuMq_snk` with two propagators $S_1$ and $S_2$, the arguments `SuX` and `SdX` of these functions, and with a factor `FactorP`, which is 1 for every meson (the hadron_force manual, Sec. 7.4). Its two formulas are the two formulas above with $S_l$ replaced by $S_1$ and $S_c$ replaced by $S_2$ (comparison by reading). The flavor of $S_1$ is therefore the quark slot $f_1$ of this document, and the flavor of $S_2$ is the quark flavor $\hat f_2$. The table of the kinds of block in the hadron_force manual gives the order of the propagator arguments for each PID, for example (u, c) for `PID_Dbar`, (u, d) for `PID_Pion` and (c, c) for `PID_Jpsi` (the hadron_force manual, Sec. 7.4).

The evaluation in the note uses the flavors `u`, `d` and `c` only as the names of the two propagators (comparison by reading). The meson relation with $n_H=1$ therefore holds for every block made by these two functions, with the operator $H=\bar{\hat f}_2\gamma_5f_1$ or $H=\bar{\hat f}_2\gamma_kf_1$. This covers `pi`, `rho` and `Jpsi` (`include/General/HadronCatalog.hxx:30-32`). It also covers the six bottom mesons (`include/General/HadronCatalog.hxx:34-39`). In `Jpsi`, `EtaB` and `Upsilon`, the flavors $f_1$ and $\hat f_2$ are equal. For these mesons, $\langle\cdots\rangle_F$ in the relation leaves out the contraction of the two fields of $H(x)$ with each other, as in Section 2.4.

The extended hadron_force makes the bottom mesons with the same two functions. The constant `perm_norm` is $-1$ in `PlusEq_Mqbarq_snk` and $+1$ in `PlusEq_MqbarGmuMq_snk` (the extended hadron_force, `src/util/halqcd/NBS/Had_snk.Mps.C:196` and `src/util/halqcd/NBS/Had_snk.Mvec.C:198`). These are the signs of the two formulas above. The blocks are:

| PID | Function | Flavors of $(S_1,S_2)$ | `FactorP` | Lines of the extended hadron_force | Constants of the catalog |
|---|---|---|---|---|---|
| `PID_B` | `PlusEq_Mqbarq_snk` | (u, b) | 1.0 | `src/util/halqcd/NBS/Had_snk.Mps.C:134-137` | `BP`, `BZ` |
| `PID_EtaB` | `PlusEq_Mqbarq_snk` | (b, b) | 1.0 | `src/util/halqcd/NBS/Had_snk.Mps.C:164-167` | `EtaB` |
| `PID_Bstar` | `PlusEq_MqbarGmuMq_snk` | (u, b) | 1.0 | `src/util/halqcd/NBS/Had_snk.Mvec.C:134-137` | `BstarP`, `BstarZ` |
| `PID_Upsilon` | `PlusEq_MqbarGmuMq_snk` | (b, b) | 1.0 | `src/util/halqcd/NBS/Had_snk.Mvec.C:164-167` | `Upsilon` |

`Prop_u()` and `Prop_d()` return the same propagator (the extended hadron_force, `include/util/halqcd/Had_snk.h:70-71`). The block of `PID_B` is therefore the block of $B^{+}$ and of $B^{0}$, and the block of `PID_Bstar` is the block of $B^{*+}$ and of $B^{*0}$. For example, the channel with the sink $pB^{0}$ uses `PID_B` for its second hadron (the extended hadron_force, `src/util/halqcd/NBS/NBS_BMops.C:183-186`).

For two hadrons, the note defines the slot flavors and $n=n_{H_1}n_{H_2}$ by the same relation for the product of the two blocks (the note, App. A, step 1). The value of $n_H$ is an input of the catalog (Section 4.3).

The slot flavors of the pair are those of $H_1$ followed by those of $H_2$ (`include/General/TwoHadron.hxx:24-29`).

### 3.4 Source in slot order: $\tilde\ell$ and $W_{\lambda'}$

A source operator is a sum of terms. One term has a coefficient $c$ and the flavors $(q_1,\dots,q_{n_q})$ of its source fields, in the order of the arguments of $\chi_{\lambda'}$. For a baryon, a term $\{c,(q_1,q_2,q_3)\}$ stands for $c\,[q_1q_2q_3]$ (code comment: `include/General/HadronCatalog.hxx:15`), with $[q_1q_2q_3]$ the bracket of the note, Sec. 3. The terms of the pair are the products of one term of $H'_1$ and one term of $H'_2$: the coefficients multiply, and the flavors of $H'_1$ come first (`include/General/TwoHadron.hxx:46-57`).

`matching_orderings(f, q)` returns every ordering $P$ of $0,\dots,n_q-1$ with `f[P[j]] == q[j]` for all `j`, in lexicographic order (`include/General/Ordering.hxx:21-40`). It returns an empty list when the two lengths differ (`:26`). In 1-based form, each returned ordering is a $\tilde\ell$ with $f_{\tilde\ell_j}=q_j$.

`make_W` takes, for each source term, the first ordering returned by `matching_orderings(sink.slots(), term.flavors_)` (`include/General/WTensor.hxx:25-37`). It stores one row $(\tilde\ell,\ c\,{\rm sgn}(\tilde\ell))$ (`:34`). A term without an ordering gives no row (`:33`). The rows define

$$W_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_{\rm rows}c\;{\rm sgn}(\tilde\ell)\;\chi_{\lambda'}(\xi'_{\tilde\ell_1},\dots,\xi'_{\tilde\ell_{n_q}})$$

This is the note's $W_{\lambda'}$ (the note, App. A, step 2). The note writes ${\rm sgn}(\ell)$. A permutation and its inverse have the same sign (general knowledge). In the note, $\ell$ is an ordering of the four quark slots. The slot of the charm antiquark stays in place. In the code, $\tilde\ell$ is an ordering of all $n_q$ slots, and its sign is the sign of that ordering.

`to_string(const WTensor&)` prints each row as `%+.4f*{digits}` with `digits[j] = ltilde[j] + 1` (`include/General/WTensor.hxx:39-53`). The printed digits are $\tilde\ell_1\cdots\tilde\ell_{n_q}$, and the printed coefficient is $c\,{\rm sgn}(\tilde\ell)$. In the note's notation $\{s_1\cdots s_{n_q}\}$ of Section 1.4, a printed row stands for $c\,{\rm sgn}(\tilde\ell)\,\{\tilde\ell_1\cdots\tilde\ell_{n_q}\}$. The digit form assumes $n_q<10$ (code comment: `include/General/WTensor.hxx:40`).

### 3.5 Antisymmetrization: $G$, $\kappa$ and the permutation table

The coefficient is

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,W_{\lambda'}(\xi'_{\pi(1)},\dots,\xi'_{\pi(n_q)}),\qquad \kappa=\frac{1}{n_{H_1}\lvert G_{H_1}\rvert\,n_{H_2}\lvert G_{H_2}\rvert}$$

$G$ is `enumerate_G(sink.slots())`, which is `matching_orderings(slots, slots)` (`include/General/Ordering.hxx:42-44`). It contains every permutation of the $n_q$ slots that preserves the slot flavors, the antiquark slots included. $\lvert G_H\rvert$ is the size of the same group for the slots of $H$ alone (`include/General/Hadron.hxx:53-54`). $\kappa$ is computed by `TwoHadronSink::kappa()` (`include/General/TwoHadron.hxx:30-33`).

The note states the rule with $\kappa=1/(n\,\lvert G_B\rvert)$, where $G_B$ is the group of the baryon slots and $G$ permutes the four quark slots (the note, App. A, step 3). For the five hidden-charm channels with a pseudoscalar meson, the note gives $\kappa=1$ (the note, Sec. 7.2). The test `kappa_and_slots` requires $\kappa=1$ for the same channels (`progs/test_general.cxx:183-200`). The test passes (output of `make check`).

Inserting $W_{\lambda'}$ gives one term per row of $W$ and per $\pi\in G$:

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_{\rm rows}\sum_{\pi\in G}v\;\chi_{\lambda'}(\xi'_{p_1},\dots,\xi'_{p_{n_q}}),\qquad p_j=\pi(\tilde\ell_j),\quad v=\kappa\,c\,{\rm sgn}(\tilde\ell)\,{\rm sgn}(\pi)$$

`make_perms(W, sink)` builds this table: for each row of $W$ and each $\pi$ of $G$, it appends one `Permutation` with `idx[j] = pi[ltilde[j]]` and `value = kappa * coef * sign_of(pi)` (`include/General/Perms.hxx:22-34`). The table has $\lvert G\rvert$ rows per row of $W$. Rows with equal `idx` are not merged (code comment: `include/General/Perms.hxx:19`).

### 3.6 List elements: `build_looplist`

`build_looplist(perms, source, i_spin1, i_spin2)` evaluates the last formula of Section 3.5 for one $\lambda'$ (`include/General/BuildLoopList.hxx:39-86`):

1. For each pair $(e_1,e_2)$ of non-zero elements of $\chi^{H'_1}_{\lambda'_1}$ and $\chi^{H'_2}_{\lambda'_2}$, form the tuple $\eta$ of packed indices: the indices of $e_1$ followed by those of $e_2$ (`:61-64`).
2. For each row of the permutation table, form the element $\xi'$ with $\xi'_{p_j}=\eta_j$, that is `work_xi[perm.idx[j]] = work_eta[j]` (`:67`).
3. Add $v\cdot e_1.{\rm value}\cdot e_2.{\rm value}$ to the coefficient of $\xi'$ (`:68`).

Contributions are summed per $\xi'$ in a `std::map` before any comparison (`:58`, `:68`). An element with $\lvert\mathcal C_{\lambda'}(\xi')\rvert<$ `eps_coef` is dropped (`:76`). The others are appended to the list (`:81`). The list has $n_q$, $n_c$, $n_d$ as metadata (`:73`). `build_looplist` does not sort the list. `generate_looplist` sorts it with `sort_by_idx_reverse_lex` before writing (`include/General/Generate.hxx:157`). That sort compares the last index first (`include/Core/LoopList.hxx:195-219`).

Before step 1, `build_looplist` checks that every element of each factor has as many packed indices as its hadron has slots (`include/General/BuildLoopList.hxx:45-56`). Section 6.5 gives the message.

The struct `BuildStats` records the dropped elements (`include/General/BuildLoopList.hxx:23-27`):

| Member | Content |
|---|---|
| `n_dropped` | number of elements $\xi'$ that received a contribution and have $\lvert\mathcal C_{\lambda'}\rvert<$ `eps_coef` |
| `max_abs_dropped` | largest $\lvert\mathcal C_{\lambda'}\rvert$ among the dropped elements; no value if `n_dropped` is 0 |
| `min_abs_kept` | smallest $\lvert\mathcal C_{\lambda'}\rvert$ among the written elements; no value if the list is empty |

The three values appear in the log and in `info.txt` (Section 6.4, Section 7.4). In the run of all 26 channels, `max_abs_dropped` is `0` in every file with `n_dropped` greater than 0 (output of `./gen_lst_general out`).

The functions `chi_dense` and `eval_dense` evaluate the same sum from dense tables of $\chi$ at a given $\xi'$ (`include/General/BuildLoopList.hxx:88-124`). `eval_dense` is used only by the test `sparse_against_dense` (`progs/test_general.cxx:395`). `chi_dense` is used by `sparse_against_dense` and by `build_cd_length` (`progs/test_general.cxx:368-369`, `:379-380`). Section 8.3 describes both tests.

### 3.7 Example: `LambC_DbarZ_LambC_DbarZ`

The channel LambdaC Dbar0 at the sink and at the source has the slot flavors (`c`, `d`, `u`, `u`, `cbar`). The source LambdaC has three terms (Section 4.1). The log of the channel is (output of `./gen_lst_general out`):

```
[LambC_DbarZ_LambC_DbarZ] sink LambdaC Dbar0: f = (c, d, u, u, cbar), n_H1 = 1,
    n_H2 = 1, size_G_H1 = 1, size_G_H2 = 1, kappa = 1
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 0: c = 0.40824829046386307,
    q = (c, d, u, u, cbar)
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 1: c = 0.40824829046386307,
    q = (u, c, d, u, cbar)
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 2: c = -0.81649658092772615,
    q = (d, u, c, u, cbar)
[LambC_DbarZ_LambC_DbarZ] W = +0.4082*{12345} +0.4082*{31245} -0.8165*{23145}
[LambC_DbarZ_LambC_DbarZ] perm rows per source term: 2 2 2 (total 6)
[LambC_DbarZ_LambC_DbarZ] wrote
    out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/spinor_rela/perm_full/loop_lst.0:
    n_entries = 1056, n_dropped = 186, max_abs_dropped = 0, min_abs_kept = 0.40824829046386307
[LambC_DbarZ_LambC_DbarZ] wrote
    out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/spinor_rela/perm_full/loop_lst.1:
    n_entries = 1056, n_dropped = 186, max_abs_dropped = 0, min_abs_kept = 0.40824829046386307
[LambC_DbarZ_LambC_DbarZ] wrote
    out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/spinor_rela/perm_full/loop_lst.2:
    n_entries = 1056, n_dropped = 186, max_abs_dropped = 0, min_abs_kept = 0.40824829046386307
[LambC_DbarZ_LambC_DbarZ] wrote
    out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/spinor_rela/perm_full/loop_lst.3:
    n_entries = 1056, n_dropped = 186, max_abs_dropped = 0, min_abs_kept = 0.40824829046386307
```

$G$ has two elements: the identity and the exchange of the slots 3 and 4, which both hold `u`. The three rows of $W$ are $\frac{1}{\sqrt6}(\{12345\}+\{31245\}-2\{23145\})$, the $W$ of this channel in the note, Sec. 7.2. The six rows of the permutation table are listed in the `info.txt` of the channel (Section 7.4).

## Chapter 4: Hadron catalog

### 4.1 The hadrons

The catalog is `include/General/HadronCatalog.hxx`. Each hadron is a constant of type `const Hadron`, defined on one line, except `LambdaC` on two lines (`include/General/HadronCatalog.hxx:17-39`). The values of $\lvert G_H\rvert$ are those printed in the log (output of `./gen_lst_general out`). `BZ` and `BstarZ` are in no row of the channel table and do not appear in the log. For them, the test `bottom_catalog` requires the value 1 (`progs/test_general.cxx:305-317`).

| Constant | `abbr` | `ChiKind` | Slots | $n_H$ | Operator terms | $\lvert G_H\rvert$ |
|---|---|---|---|---|---|---|
| `Proton` | `Prot_` | `baryon_Cg5` | (u, d, u) | $+1/2$ | $+1$ `[udu]` | 2 |
| `Neutron` | `Neut_` | `baryon_Cg5` | (d, u, d) | $-1/2$ | $-1$ `[dud]` | 2 |
| `LambdaC` | `LambC` | `baryon_Cg5` | (c, d, u) | $1$ | $+\frac{1}{\sqrt6}$ `[cdu]`, $+\frac{1}{\sqrt6}$ `[ucd]`, $-\frac{2}{\sqrt6}$ `[duc]` | 1 |
| `SigmaCPP` | `SgCPP` | `baryon_Cg5` | (u, c, u) | $+1/2$ | $+1$ `[ucu]` | 2 |
| `DM` | `DM___` | `meson_g5` | (d, cbar) | $1$ | one term, coefficient 1 | 1 |
| `Dbar0` | `DbarZ` | `meson_g5` | (u, cbar) | $1$ | one term, coefficient 1 | 1 |
| `DstarM` | `DstM_` | `meson_gk` | (d, cbar) | $1$ | one term, coefficient 1 | 1 |
| `Dstarbar0` | `DstbZ` | `meson_gk` | (u, cbar) | $1$ | one term, coefficient 1 | 1 |
| `rho` | `Rho__` | `meson_gk` | (u, dbar) | $1$ | one term, coefficient 1 | 1 |
| `pi` | `PiP__` | `meson_g5` | (u, dbar) | $1$ | one term, coefficient 1 | 1 |
| `Jpsi` | `Jpsi_` | `meson_gk` | (c, cbar) | $1$ | one term, coefficient 1 | 1 |
| `BP` | `BP___` | `meson_g5` | (u, bbar) | $1$ | one term, coefficient 1 | 1 |
| `BZ` | `BZ___` | `meson_g5` | (d, bbar) | $1$ | one term, coefficient 1 | 1 |
| `BstarP` | `BstP_` | `meson_gk` | (u, bbar) | $1$ | one term, coefficient 1 | 1 |
| `BstarZ` | `BstZ_` | `meson_gk` | (d, bbar) | $1$ | one term, coefficient 1 | 1 |
| `EtaB` | `EtaB_` | `meson_g5` | (b, bbar) | $1$ | one term, coefficient 1 | 1 |
| `Upsilon` | `Upsil` | `meson_gk` | (b, bbar) | $1$ | one term, coefficient 1 | 1 |

The LambdaC terms are written with the constant `sqrt6` $=\sqrt6$ (`include/General/HadronCatalog.hxx:10`). For the hidden-charm hadrons, the operators are those of the note, Sec. 3.

`BP` is $B^{+}$ and `BZ` is $B^{0}$. The catalog does not use the name `B0`, because `B0` is a macro of `termios.h` (code comment: `include/General/HadronCatalog.hxx:33`).

### 4.2 Fields of `Hadron`

A `Hadron` is created only by one of three static functions (`include/General/Hadron.hxx:29-43`). The constructor is private (`:76-79`).

| Field | Accessor | Meaning |
|---|---|---|
| `name_` | `name()` | name used in the log, in `info.txt` and in messages |
| `abbr_` | `abbr()` | five-character name used in $K_{\rm uca}$ (Section 5.2) |
| `kind_` | `kind()` | `HadronKind::baryon` or `HadronKind::meson` (`include/General/Hadron.hxx:17`) |
| `slots_` | `slots()` | slot flavors: three quarks for a baryon; quark then antiquark for a meson |
| `n_` | `n()` | the prefactor $n_H$ of Section 3.3 |
| `terms_` | `terms()` | operator terms `OperatorTerm{coef_, flavors_}` |
| `chi_` | `chi()` | the `ChiKind` of the source coefficient |

For a meson, the factory functions store one term with coefficient 1 and the slot flavors (`include/General/Hadron.hxx:35`, `:40`). For a baryon, the terms are an argument. `G()` returns the elements of $G_H$ and `size_G()` returns their number (`include/General/Hadron.hxx:53-54`).

The factory functions only store their arguments and do not throw. The reason given in the comment is that catalog constants are initialized before `main`, where an exception would call `std::terminate` (code comment: `include/General/Hadron.hxx:25-26`). All checks are in `validate()` (Section 4.5).

### 4.3 Where $n_H$ comes from

$n_H$ is the prefactor of the sink block of hadron_force in the relation of Section 3.3. The catalog comment requires $n_H$ and the operator terms to refer to the same operator $H$ (code comment: `include/General/HadronCatalog.hxx:16`).

- The note defines the blocks of $\Sigma_c^{++}$, $\Lambda_c^{+}$, $\bar D$ and $\bar D^{*}$ with the prefactors $1/2$, $1$, $1$ and $1$ (the note, Sec. 6), and gives $n=1/2$ for $\Sigma_c^{++}$ and $n=1$ for $\Lambda_c^{+}$ (the note, App. A, step 1). The catalog values of `SigmaCPP`, `LambdaC`, `DM`, `Dbar0`, `DstarM` and `Dstarbar0` are these values.
- In hadron_force, `PID_Proton` and `PID_SigmaC` are made by the same function `PlusEq_Proton_snk`, which has `perm_norm = 0.5`. `PID_LambdaC` is made by `PlusEq_Lamb_uds_snk` (the hadron_force manual, Sec. 7.4).
- In hadron_force, `PID_Pion` is made by `PlusEq_Mqbarq_snk` like `PID_D`, and `PID_Rho` and `PID_Jpsi` are made by `PlusEq_MqbarGmuMq_snk` like `PID_Dstar` (the hadron_force manual, Sec. 7.4).
- In the extended hadron_force, `PID_B` and `PID_EtaB` are made by `PlusEq_Mqbarq_snk`, and `PID_Bstar` and `PID_Upsilon` are made by `PlusEq_MqbarGmuMq_snk`. Section 3.3 gives the lines and derives $n_H=1$ for all blocks of these two functions.

The catalog gives `Proton` the value of `SigmaCPP`, and gives `pi`, `rho`, `Jpsi` and the six bottom mesons the value of the D mesons.

### 4.4 The convention for `Neutron`

`Neutron` has the slots (d, u, d), the operator term $-1\cdot[dud]$ and $n_{\rm Neutron}=-1/2$ (`include/General/HadronCatalog.hxx:18`). The neutron operator of the catalog is therefore $H=-[dud]$. The product of $n_H$ and the term coefficient is $+1/2$, the same as for `Proton`.

The hadron_force manual states two points about the neutron (the hadron_force manual, Sec. 7.4):

- the block of `PID_Neutron` is made by the same function and with the same sign as the block of `PID_Proton`;
- the file `docs/BaryonOperators.pdf` of hadron_force writes the neutron with the sign $-f_B$.

With $n_{\rm Neutron}=-1/2$, a sink with one neutron has $\kappa=-1$. The log shows `kappa = -1` for the five rows with a neutron at the sink: `NeutDbarZ____ProtDM`, `NeutDstarbarZ____ProtDstarM`, `Neut__DbarZ_Prot__DstM_`, `Neut__DstbZ_Prot__DM___` and `Prot__Neut__Prot__Neut_` (output of `./gen_lst_general out`). At the source, the sign enters through the term coefficient $-1$.

### 4.5 `Hadron::validate()`

`validate()` checks five conditions in this order and throws `std::invalid_argument` at the first one that fails (`include/General/Hadron.hxx:56-73`):

| Condition | Message (`<...>` is replaced by the values) | Line |
|---|---|---|
| `abbr` has exactly 5 characters | `Hadron <name>: abbreviation "<abbr>" has <k> characters, expected 5` | `include/General/Hadron.hxx:57-59` |
| the slots match the kind: a baryon has 3 slots and no antiquark; a meson has 2 slots, a quark first and an antiquark second | `Hadron <name>: slots (<f>) do not match its kind (baryon: 3 quarks; meson: quark, antiquark)` | `include/General/Hadron.hxx:60-62`, `:81-85` |
| a baryon has at least one operator term | `Hadron <name>: a baryon needs at least one operator term, found none` | `include/General/Hadron.hxx:63-64` |
| every operator term has flavors that are a rearrangement of the slots | `Hadron <name>: term <i> has flavors (<q>), which are not a rearrangement of the slots (<f>)` | `include/General/Hadron.hxx:65-70` |
| $n_H\ne0$ | `Hadron <name>: n = <n> must not be zero` | `include/General/Hadron.hxx:71-72` |

`Channel::validate()` calls `validate()` for the four hadrons of a row (`include/General/TwoHadron.hxx:79-84`). It is called for every row at the start of `gen_lst_general`, and for the selected row at the start of `generate_looplist` (Section 6.5).

### 4.6 Adding a hadron

1. Add one constant to `include/General/HadronCatalog.hxx`. For a baryon, use `Hadron::baryon(name, abbr, slots, n, terms)` as on the lines of the existing baryons (`include/General/HadronCatalog.hxx:17-21`). For a meson, use `Hadron::meson_ps(name, abbr, slots, n)` or `Hadron::meson_vec(name, abbr, slots, n)` as on the lines of the existing mesons (`include/General/HadronCatalog.hxx:26-32`, `:34-39`). A new quark flavor needs an enumerator, a constant and an entry of `flavor_names` in `include/General/Flavor.hxx` first (`include/General/Flavor.hxx:9-13`, `:20-24`). A new antiquark flavor also needs an entry in `is_antiquark` (`include/General/Flavor.hxx:15-18`).
2. Take $n_H$ from the definition of the block of hadron_force that will be used with the list. Write that definition in the form of the relation of Section 3.3, for a baryon or for a meson, and read off $n_H$ (Section 4.3). Write the operator terms for the same operator $H$.
3. Use the hadron in a row of the channel table (Section 5.4).
4. Run `make general`. It compiles `gen_lst_general` again, and it compiles `test_general` again because a header has changed (output of `make -n -W include/General/HadronCatalog.hxx general`).
5. Run `make check`. It runs the tests with the new `test_general` (output of `make -n -W include/General/HadronCatalog.hxx check`).

A new hadron that is not used in the channel table is not checked by any test. Once the hadron is used in a row, two tests run on that row:

- `catalog` calls `validate()` for every row (`progs/test_general.cxx:173`). This checks only the five conditions of Section 4.5.
- `sparse_against_dense` compares, for every pair of source spins of the row, the list from `build_looplist` with the dense evaluation `eval_dense` at every $\xi'$ (`progs/test_general.cxx:409-429`). For $n_q=6$ it takes only two pairs of source spins (Section 8.3).

Both sides of `sparse_against_dense` use the same permutation table, made once by `make_perms` (`progs/test_general.cxx:375`, `:385`, `:395`). The test therefore checks only how `build_looplist` assembles the list from that table. No test checks the values of $n_H$, the operator terms, $\kappa$ or $W$ of a new row. The tests with fixed expected values (`kappa_and_slots`, `uca_names`, `W_rows`, `perms_hidden_charm`, `bottom_catalog`, `bottom_channels`, `element_counts`, `build_stats`) list existing hadrons, existing rows or fixed pairs of hadrons, and do not include a new row. The user of a new row has to compare $n_H$ and the operator terms with the definition of the block of hadron_force, as in step 2 and Section 4.3.

In addition, `gen_lst_general` validates every row before it does anything else (Section 6.5).

## Chapter 5: Channel table

### 5.1 The rows

The table is the vector `channels` in `include/General/Channels.hxx`. A row is `{ sink pair, source pair }` or `{ sink pair, source pair, directory name }` (code comment: `include/General/Channels.hxx:10-11`). The column “Files” is the number of source spins, `n_spin1 * n_spin2` (Section 7.2). The names and hadrons are those printed by `./gen_lst_general --list` (output of `./gen_lst_general --list`).

| $K_{\rm uca}$ | Sink | Source | Files | Line |
|---|---|---|---|---|
| `ProtDM____ProtDM___` | Proton DM | Proton DM | 4 | `include/General/Channels.hxx:14` |
| `NeutDbarZ____ProtDM` | Neutron Dbar0 | Proton DM | 4 | `include/General/Channels.hxx:15` |
| `ProtDstarM____ProtDstarM___` | Proton DstarM | Proton DstarM | 12 | `include/General/Channels.hxx:16` |
| `NeutDstarbarZ____ProtDstarM` | Neutron Dstarbar0 | Proton DstarM | 12 | `include/General/Channels.hxx:17` |
| `Prot__DM____Prot__DstM_` | Proton DM | Proton DstarM | 12 | `include/General/Channels.hxx:18` |
| `Neut__DbarZ_Prot__DstM_` | Neutron Dbar0 | Proton DstarM | 12 | `include/General/Channels.hxx:19` |
| `Prot__DstM__Prot__DM___` | Proton DstarM | Proton DM | 4 | `include/General/Channels.hxx:20` |
| `Neut__DstbZ_Prot__DM___` | Neutron Dstarbar0 | Proton DM | 4 | `include/General/Channels.hxx:21` |
| `JpsiJpsi_JpsiJpsi` | rho rho | rho rho | 9 | `include/General/Channels.hxx:22` |
| `Jpsipi____Jpsipi_` | Jpsi pi | Jpsi pi | 3 | `include/General/Channels.hxx:23` |
| `Prot__Prot__Prot__Prot_` | Proton Proton | Proton Proton | 16 | `include/General/Channels.hxx:24` |
| `Prot__Neut__Prot__Neut_` | Proton Neutron | Proton Neutron | 16 | `include/General/Channels.hxx:25` |
| `LambC_DbarZ_LambC_DbarZ` | LambdaC Dbar0 | LambdaC Dbar0 | 4 | `include/General/Channels.hxx:26` |
| `LambC_DbarZ_SgCPP_DM___` | LambdaC Dbar0 | SigmaCPP DM | 4 | `include/General/Channels.hxx:27` |
| `SgCPP_DM____LambC_DbarZ` | SigmaCPP DM | LambdaC Dbar0 | 4 | `include/General/Channels.hxx:28` |
| `SgCPP_DM____SgCPP_DM___` | SigmaCPP DM | SigmaCPP DM | 4 | `include/General/Channels.hxx:29` |
| `SgCPP_DbarZ_SgCPP_DbarZ` | SigmaCPP Dbar0 | SigmaCPP Dbar0 | 4 | `include/General/Channels.hxx:30` |
| `LambC_DstbZ_LambC_DstbZ` | LambdaC Dstarbar0 | LambdaC Dstarbar0 | 12 | `include/General/Channels.hxx:31` |
| `LambC_DstbZ_SgCPP_DstM_` | LambdaC Dstarbar0 | SigmaCPP DstarM | 12 | `include/General/Channels.hxx:32` |
| `SgCPP_DstM__LambC_DstbZ` | SigmaCPP DstarM | LambdaC Dstarbar0 | 12 | `include/General/Channels.hxx:33` |
| `SgCPP_DstM__SgCPP_DstM_` | SigmaCPP DstarM | SigmaCPP DstarM | 12 | `include/General/Channels.hxx:34` |
| `SgCPP_DstbZ_SgCPP_DstbZ` | SigmaCPP Dstarbar0 | SigmaCPP Dstarbar0 | 12 | `include/General/Channels.hxx:35` |
| `ProtEtaC_ProtEtaC` | Proton EtaB | Proton EtaB | 4 | `include/General/Channels.hxx:38` |
| `ProtJpsi_ProtJpsi` | Proton Upsilon | Proton Upsilon | 12 | `include/General/Channels.hxx:39` |
| `EtaC_____EtaC____` | EtaB EtaB | EtaB EtaB | 1 | `include/General/Channels.hxx:40` |
| `Dsstar____Ds___` | BstarP BP | BstarP BP | 3 | `include/General/Channels.hxx:41` |

The 26 rows give 208 list files (output of `./gen_lst_general out`).

The comment of the table calls the third entry the directory name read by hadron_force (code comment: `include/General/Channels.hxx:13`). The names of the third entries are those that the extended hadron_force sets in the member `rfile_uca` of its channels (comparison by reading). hadron_force uses the list of one name for several channels. For this reason, the hadrons in a name can differ from the hadrons of the row. The row with rho rho at the sink and the source has the name `JpsiJpsi_JpsiJpsi` (`include/General/Channels.hxx:22`). The four bottom rows have names with charm hadrons (`include/General/Channels.hxx:38-41`). Section 5.5 gives the channels that use these lists.

The lists depend on the sink only through its slot flavors and $\kappa$ (Section 3.5). A sink with a pseudoscalar meson and a sink with the vector meson of the same slots therefore have the same list for the same source. Four rows of the table have the same lists as another row (output of `diff -rq` of the directories `spinor_rela`):

| Row | Row with the same lists |
|---|---|
| `Prot__DM____Prot__DstM_` | `ProtDstarM____ProtDstarM___` |
| `Neut__DbarZ_Prot__DstM_` | `NeutDstarbarZ____ProtDstarM` |
| `Prot__DstM__Prot__DM___` | `ProtDM____ProtDM___` |
| `Neut__DstbZ_Prot__DM___` | `NeutDbarZ____ProtDM` |

For the channels of these four rows, the extended hadron_force reads the lists of the right column (the extended hadron_force, `src/util/halqcd/NBS/NBS_BMopsxBMovw.C:91, :102` and `src/util/halqcd/NBS/NBS_BMovwxBMops.C:92, :103`).

### 5.2 The name $K_{\rm uca}$: `uca_name()`

`Channel::uca_name()` returns the third entry of the row if it is not empty (`include/General/TwoHadron.hxx:75-76`). Otherwise it joins the four five-character names of sink $H_1$, sink $H_2$, source $H'_1$ and source $H'_2$ with `_` (`:77`). Example: LambdaC Dbar0 at the sink and SigmaCPP DM at the source give `LambC_DbarZ_SgCPP_DM___`.

The name selects the output directory `loop.<K_uca>.lst` (Section 7.1). It is also the argument by which the command line selects a row (Section 6.2).

### 5.3 Checks of the table

- Every row is validated (Section 4.5).
- `duplicate_uca_names(table)` returns each name that occurs in more than one row, once, in lexicographic order (`include/General/TwoHadron.hxx:92-100`). `gen_lst_general` stops if the result is not empty (Section 6.5).
- The flavors of the sink and the source must be rearrangements of each other. If no source term has an ordering, the permutation table is empty and `generate_looplist` stops for that row (Section 6.5). This check is made when the row is generated, not at the start of the program.

Two rows may have the same hadrons. Only their names must differ.

### 5.4 Adding a channel

1. Add a row to `channels` in `include/General/Channels.hxx`. Write `{ { H1, H2 }, { H1p, H2p } }` with constants of the catalog. Add a third entry only if hadron_force expects a directory name that differs from the joined five-character names. If hadron_force reads the list of an existing row for the new channel, no new row is needed (Section 5.5).
2. Make sure that the hadron_force class that reads the list passes the first $m_1$ indices of an element to the block of $H_1$ and the others to the block of $H_2$. The order of the source arguments of each block must agree with the slot order of the catalog (Section 3.3). The note states that a list is valid only for the argument order of the block with which it is used (the note, Sec. 12).
3. Run `make general`. It compiles `gen_lst_general` and `test_general` again because a header has changed (output of `make -n -W include/General/Channels.hxx general`). The executable `gen_lst_general` of an earlier build has no row with the new name, and it stops with `gen_lst_general: not in the channel table: <names>` (Section 6.5).
4. Run `make check`. The tests `catalog` and `sparse_against_dense` run on the new row. Section 4.6 states what they check, and that no test checks $n_H$, the operator terms, $\kappa$ or $W$ of a new row.
5. Run `./gen_lst_general <opath> <K_uca>` for the new row (Section 6.2).

The test `uca_names` checks that 20 names of Section 5.1 exist and that the table has no duplicate name (`progs/test_general.cxx:201-214`). The other six names are `ProtDstarM____ProtDstarM___`, `NeutDstarbarZ____ProtDstarM` and those of the left column of the second table of Section 5.1. The test `bottom_channels` reads the first two of these six rows (Section 8.3). The test `uca_names` does not fail for an additional row with a new name.

### 5.5 Bottom channels of hadron_force

A list depends on the quark flavors only through the comparisons in `matching_orderings`, which test two flavors for equality (`include/General/Ordering.hxx:21-40`). Two channels have the same list if they have the same $\kappa$ and the same `ChiKind` for each source hadron, and if a one-to-one renaming of the flavors turns the slots and the source terms of one channel into those of the other. The extended hadron_force uses this: it reads one list for channels with charm and for channels with bottom (comparison by reading).

The table gives the bottom channels of the extended hadron_force that a row of the channel table can express. The channels are written with the constants of the catalog, sink on the left and source on the right. The lines are those where the extended hadron_force sets the name of the list for these channels, in the directory `src/util/halqcd/NBS/`.

| List read ($K_{\rm uca}$) | Bottom channels | Lines of the extended hadron_force |
|---|---|---|
| `ProtEtaC_ProtEtaC` | Proton EtaB <- Proton EtaB | `NBS_BMops.C:143` |
| `ProtJpsi_ProtJpsi` | Proton Upsilon <- Proton Upsilon | `NBS_BMovw.C:130` |
| `ProtDM____ProtDM___` | Proton BZ <- Proton BZ; Proton BstarZ <- Proton BZ | `NBS_BMops.C:184`; `NBS_BMovwxBMops.C:114` |
| `NeutDbarZ____ProtDM` | Neutron BP <- Proton BZ; Neutron BstarP <- Proton BZ | `NBS_BMops.C:194`; `NBS_BMovwxBMops.C:125` |
| `ProtDstarM____ProtDstarM___` | Proton BstarZ <- Proton BstarZ; Proton BZ <- Proton BstarZ | `NBS_BMovw.C:160`; `NBS_BMopsxBMovw.C:113` |
| `NeutDstarbarZ____ProtDstarM` | Neutron BstarP <- Proton BstarZ; Neutron BP <- Proton BstarZ | `NBS_BMovw.C:170`; `NBS_BMopsxBMovw.C:123` |
| `EtaC_____EtaC____` | EtaB EtaB <- EtaB EtaB; BP BP <- BP BP; Upsilon Upsilon <- EtaB EtaB; BstarP BstarP <- BP BP | `NBS_2Mpsw.C:177, :138`; `NBS_vvxpsps.C:104, :124` |
| `JpsiJpsi_JpsiJpsi` | Upsilon Upsilon <- Upsilon Upsilon; BstarP BstarP <- BstarP BstarP; EtaB EtaB <- Upsilon Upsilon; BP BP <- BstarP BstarP | `NBS_2Mvec.C:153, :133`; `NBS_pspsxvv.C:104, :124` |
| `Jpsipi____Jpsipi_` | Upsilon pi <- Upsilon pi | `NBS_2Mvps.C:110` |
| `Dsstar____Ds___` | BstarP BP <- BstarP BP | `NBS_2Mvps.C:179` |

The two-meson channels of two B mesons in this table have isospin 1. The extended hadron_force marks them with `I1` in the name of the channel.

These are 20 channels. The test `bottom_channels` compares each of them with the row of the list (Section 8.3). `gen_lst_general` does not write a list under a name of its own for a channel that has no row. In hadron_force, such a channel uses the list named in the first column.

Four bottom channels of the extended hadron_force have isospin 0, marked with `I0` in the name of the channel. They read two lists that `gen_lst_general` does not produce:

| List read | Bottom channels (sink <- source) | Lines of the extended hadron_force |
|---|---|---|
| `Dstar____D___I0` | $B^{*}B$ <- $B^{*}B$; $B^{*}B^{*}$ <- $B^{*}B$ | `NBS_2Mvps.C:169`; `NBS_vvxvps.C:103` |
| `Dstar____Dstar_I0` | $B^{*}B^{*}$ <- $B^{*}B^{*}$; $B^{*}B$ <- $B^{*}B^{*}$ | `NBS_2Mvec.C:123`; `NBS_vpsxvv.C:103` |

For the isospin-0 channel $B^{*}B$, the permutation table of the extended hadron_force has the signs $(+,-,+,-)$ for the index orders 1234, 3214, 1432, 3412 (the extended hadron_force, `src/util/halqcd/NBS/NBS_2Mvps.C:173-176`). For the isospin-1 channel, the signs for the same orders are $(+,-,-,+)$ (the extended hadron_force, `src/util/halqcd/NBS/NBS_2Mvps.C:183-186`). The rule of Section 3.5 gives the second set of signs for the row `Dsstar____Ds___`. It has no term for a source that is a linear combination of two products of hadrons (Section 2.4).

## Chapter 6: Usage

### 6.1 Building

The Makefile has these targets (`Makefile:3-29`):

| Target | Action |
|---|---|
| `all` | the target `general`; `make` without a target builds it |
| `clean` | the target `clean_general` |
| `gen_lst_general` | compiles `progs/gen_lst_general.cxx` with `CXXFLAGS_GENERAL` and the macro `GENERAL_GIT_REVISION` |
| `test_general` | compiles `progs/test_general.cxx` with `CXXFLAGS_GENERAL` |
| `general` | both executables |
| `check` | builds `test_general` and runs `./test_general` without options |
| `clean_general` | removes both executables |

`CXXFLAGS_GENERAL` is `-std=c++17 -O2 -Wall -Wextra -I ./include` (`Makefile:10`). The compiler is `$(CXX)`, which the Makefile sets to `g++` (`Makefile:1`). The code needs a compiler for C++17 with `std::filesystem`. No other library is used (`Makefile:10`, `Makefile:17`, `Makefile:20`).

The target `gen_lst_general` depends on `FORCE` and is rebuilt at every `make gen_lst_general` (`Makefile:16`, `:28`). The macro `GENERAL_GIT_REVISION` takes one of three values (`Makefile:12`):

- `<hash>`, the output of `git rev-parse HEAD`, when `git diff --quiet HEAD` reports no change of a tracked file;
- `<hash>-dirty` when `git diff --quiet HEAD` reports a change;
- `unknown` when `git rev-parse HEAD` prints nothing, as outside a git checkout.

Untracked files do not add `-dirty` (general knowledge). In a copy of `Makefile`, `include/` and `progs/` outside any git checkout, `make -n gen_lst_general` printed the command with `-DGENERAL_GIT_REVISION='"unknown"'` (output of `make -n gen_lst_general`). In the repository, `make -n -B` printed the commands of both executables (output of `make -n -B`). `make -n clean` printed `rm -f gen_lst_general test_general` (output of `make -n clean`). The program writes the macro into the key `revision` of `info.txt`. Without the macro, the value is `unknown` (`progs/gen_lst_general.cxx:14-18`, `:69`).

The build of this document's runs printed (output of `make -B gen_lst_general test_general`):

```
g++ -std=c++17 -O2 -Wall -Wextra -I ./include
    -DGENERAL_GIT_REVISION='"f6d0045c8deee7f7b2d8b7dcfb6b1cd8f9effe7f"'
    progs/gen_lst_general.cxx -o gen_lst_general
g++ -std=c++17 -O2 -Wall -Wextra -I ./include progs/test_general.cxx -o test_general
```

### 6.2 Command line

`gen_lst_general` has two forms (`progs/gen_lst_general.cxx:20-23`):

```
./gen_lst_general --list
./gen_lst_general <opath> [--overwrite] [K_uca ...]
```

- `--list` prints one line per row of the table: $K_{\rm uca}$, the two sink hadrons, `<-`, and the two source hadrons (`progs/gen_lst_general.cxx:52-61`). No argument may follow `--list`.
- `<opath>` is the output directory. The lists are written below `<opath>/loop.2b_______.lst/` (Section 7.1). The directory is created if it does not exist (`include/General/Generate.hxx:151`). The first argument must not begin with `--` unless it is `--list` (`progs/gen_lst_general.cxx:62-65`).
- `--overwrite` allows existing output files to be replaced (Section 7.5). It may stand anywhere after `<opath>` (`progs/gen_lst_general.cxx:71-80`).
- `K_uca ...` selects rows by name. Without names, all rows are generated in the order of the table (`progs/gen_lst_general.cxx:82-84`). With names, the rows are generated in the order of the names (`:86-94`). A name given twice is generated twice. Without `--overwrite`, the second generation stops because the files of the first exist (Section 6.5). The following run printed `gen_lst_general: 1 channels succeeded, 1 failed` and ended with code 1 (output of the command below):

```
./gen_lst_general out4 Jpsipi____Jpsipi_ Jpsipi____Jpsipi_
```

Example: `./gen_lst_general out LambC_DbarZ_LambC_DbarZ` writes the four lists and the `info.txt` of one channel into `out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/`.

### 6.3 Exit codes

| Code | Condition |
|---|---|
| 0 | `--list` succeeded, or every selected channel was generated |
| 1 | a usage error, an invalid row, a duplicate name, an unknown name, or at least one channel that failed (Section 6.5) |
| none | an exception of a type that `gen_lst_general` does not catch: the program ends through `std::terminate` and returns no code of this table (Section 6.5) |

The exit codes are returned on these lines (`progs/gen_lst_general.cxx:32-35`, `:37-49`, `:53-56`, `:62-65`, `:75-77`, `:95-101`, `:121`).

### 6.4 The log

`generate_looplist` writes the log of each channel to standard output. Every line begins with `[<K_uca>] ` (`include/General/Generate.hxx:90`). The lines are, in this order:

1. `sink`: the names of $H_1$ and $H_2$, the slot flavors $f$, $n_{H_1}$, $n_{H_2}$, $\lvert G_{H_1}\rvert$, $\lvert G_{H_2}\rvert$ and $\kappa$ (`include/General/Generate.hxx:93-95`).
2. `source ... term <i>`: one line per source term with $c$ and $q$ (`:96-99`).
3. `W = `: the rows of $W$ in the form of Section 3.4 (`:100-101`).
4. `perm rows per source term:`: for each source term, $\lvert G\rvert$ if the term has an ordering and 0 otherwise, then the total number of rows of the permutation table (`:104-107`).
5. `removed <path>`: only with `--overwrite` and an existing `info.txt` (`:146-149`).
6. `wrote <path>`: one line per list file with `n_entries`, `n_dropped`, `max_abs_dropped` and `min_abs_kept`, where a missing value is printed as `none` (`:161-163`, `:80`).

Floating-point values are printed with `%.17g` (`include/General/Generate.hxx:75-79`). The coefficients of the `W` line are the exception: they are printed with `%+.4f` (`include/General/WTensor.hxx:48`). After all channels, `gen_lst_general` prints a summary line and one line per failed channel (`progs/gen_lst_general.cxx:119-120`).

The log of the channel `Jpsipi____Jpsipi_` in the run of all channels is (output of `./gen_lst_general out`):

```
[Jpsipi____Jpsipi_] sink Jpsi pi: f = (c, cbar, u, dbar), n_H1 = 1, n_H2 = 1,
    size_G_H1 = 1, size_G_H2 = 1, kappa = 1
[Jpsipi____Jpsipi_] source Jpsi pi term 0: c = 1, q = (c, cbar, u, dbar)
[Jpsipi____Jpsipi_] W = +1.0000*{1234}
[Jpsipi____Jpsipi_] perm rows per source term: 1 (total 1)
[Jpsipi____Jpsipi_] wrote
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.0:
    n_entries = 144, n_dropped = 0, max_abs_dropped = none, min_abs_kept = 1
[Jpsipi____Jpsipi_] wrote
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.1:
    n_entries = 144, n_dropped = 0, max_abs_dropped = none, min_abs_kept = 1
[Jpsipi____Jpsipi_] wrote
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.2:
    n_entries = 144, n_dropped = 0, max_abs_dropped = none, min_abs_kept = 1
```

The last line of the run is `gen_lst_general: 26 channels succeeded, 0 failed`, and the exit code is 0 (output of `./gen_lst_general out`).

### 6.5 Conditions under which the program stops

The program `gen_lst_general` checks, in this order (`progs/gen_lst_general.cxx:29-102`):

| Condition | Output (standard error) | Exit |
|---|---|---|
| no argument | the usage text of Section 6.2, with the program name as called | 1 |
| a row of the table fails `validate()` | `gen_lst_general: invalid row in the channel table: <message of Section 4.5>` | 1 |
| two rows have the same $K_{\rm uca}$ | `gen_lst_general: names used by more than one row of the channel table: <names>` | 1 |
| `--list` followed by another argument | usage text | 1 |
| the first argument begins with `--` and is not `--list` | usage text | 1 |
| a later argument begins with `--` and is not `--overwrite` | usage text | 1 |
| a name is not in the table | `gen_lst_general: not in the channel table: <names>`, then `names in the channel table:` and all names | 1 |

The table is checked before the arguments, also for `--list` (`progs/gen_lst_general.cxx:37-49`). An unknown name stops the program before any channel is generated. In that case the output directory is not created (output of `./gen_lst_general out2 Nope ProtDM____ProtDM___`).

Then each selected channel is generated by `generate_looplist`. An exception of type `std::invalid_argument`, `std::out_of_range` or `std::runtime_error` stops only that channel (`progs/gen_lst_general.cxx:106-117`). The program continues with the next channel. At the end it prints, on standard output, `gen_lst_general: <k> channels succeeded, <m> failed`, and for each failed channel a line `  FAILED <K_uca>: <exception type>: <message>` (`:119-120`). The exit code is 1 if one channel failed (`:121`). Exceptions of other types are not caught. An uncaught exception calls `std::terminate` (general knowledge).

`generate_looplist` checks, in this order (`include/General/Generate.hxx:71-209`):

| Condition | Exception and message | Lines |
|---|---|---|
| a hadron of the row fails `validate()` | `std::invalid_argument`, message of Section 4.5 | `include/General/Generate.hxx:74` |
| the permutation table is empty: no source term is a rearrangement of the sink slots | `std::invalid_argument`: `generate_looplist: <K_uca>: the permutation table is empty; sink flavors f = (<f>), source term flavors q = (<q>) ...` | `include/General/Generate.hxx:109-114` |
| two pairs of source spins give the same file path | `std::invalid_argument`: `generate_looplist: <K_uca>: several source spin pairs map to one list file: <path> <- (<spin>, <spin>) ...;` | `include/General/Generate.hxx:118-135` |
| without `--overwrite`: a list file or `info.txt` of the channel exists | `std::runtime_error`: `generate_looplist: <K_uca>: output files exist and overwrite is not set: <paths>` | `include/General/Generate.hxx:136-144` |
| without `--overwrite`: the existence of a target path cannot be determined | exception of `std::filesystem::exists` | `include/General/Generate.hxx:140` |
| with `--overwrite`: the existence of `info.txt` cannot be determined, or `info.txt` cannot be removed | exception of `std::filesystem::exists` or `std::filesystem::remove` | `include/General/Generate.hxx:146-147` |
| a directory cannot be created | exception of `std::filesystem::create_directories` | `include/General/Generate.hxx:151` |
| an element of a source coefficient has a wrong number of packed indices | `std::invalid_argument`: `build_looplist: hadron <name> has <m> slots, but an element of its coefficient for i_spin=<i> has <k> entries` | `include/General/BuildLoopList.hxx:46-56` |
| a list file cannot be opened, written or renamed | `std::runtime_error`: `save_hal: cannot open <path>.tmp`, `save_hal: writing <N> bytes to <path>.tmp failed`, or `save_hal: renaming <path>.tmp to <path> failed: <reason>` | `include/General/HalFormat.hxx:111-119` |
| `info.txt.tmp` cannot be opened or written | `std::runtime_error`: `generate_looplist: cannot open <path>` or `generate_looplist: writing <path> failed` | `include/General/Generate.hxx:203-207` |
| `info.txt.tmp` cannot be renamed | exception of `std::filesystem::rename` | `include/General/Generate.hxx:209` |

The exceptions of `std::filesystem` are of type `std::filesystem::filesystem_error`, which is derived from `std::runtime_error` (general knowledge). `gen_lst_general` reports them as `std::runtime_error`.

The checks of the first five rows come before any file or directory is removed or created (`include/General/Generate.hxx:146-151`). A channel that stops at one of them leaves the output directory unchanged. The tests `generate_flavor_mismatch`, `generate_invalid_hadron` and `generate_no_overwrite` check this (Section 8.3).

Two of the checks cannot fail for a row that passed `validate()`:

- The number of packed indices of an element is 3 for `baryon_Cg5` and 2 for the meson kinds (`include/General/Chi.hxx:65`, `:87`). `validate()` requires 3 slots for a baryon and 2 for a meson, and the factory function ties the `ChiKind` to the kind (Section 2.2, Section 4.5). The test `build_cd_length` reaches the check by calling `build_looplist` directly with a baryon of two slots (`progs/test_general.cxx:363-370`).
- For one channel, `spin_str` takes a fixed number of digits from each source hadron (Section 7.2). Different pairs of source spins therefore give different file names.

With the existing output of the channel `Jpsipi____Jpsipi_` and without `--overwrite`, the program printed the four log lines up to `perm rows per source term` and then (output of `./gen_lst_general out Jpsipi____Jpsipi_`):

```
gen_lst_general: 0 channels succeeded, 1 failed
  FAILED Jpsipi____Jpsipi_: std::runtime_error: generate_looplist:
    Jpsipi____Jpsipi_: output files exist and overwrite is not set:
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.0,
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.1,
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/spinor_rela/perm_full/loop_lst.2,
    out/loop.2b_______.lst/loop.Jpsipi____Jpsipi_.lst/info.txt
```

The exit code was 1.

A failure after the first file was written leaves the list files written up to that point. `info.txt` is written after all list files (`include/General/Generate.hxx:153-209`). A channel directory without `info.txt` therefore belongs to an incomplete run. With `--overwrite`, an existing `info.txt` is removed before the first list file is written (`:146-149`). A `.tmp` file of a failed write is not removed (`include/General/HalFormat.hxx:106-121`).

## Chapter 7: Output

### 7.1 Directory layout

For one channel, `generate_looplist` writes (`include/General/Generate.hxx:40-51`, `:116-117`):

```
<opath>/
└─ loop.2b_______.lst/
   └─ loop.<K_uca>.lst/
      ├─ info.txt
      └─ spinor_rela/
         └─ perm_full/
            ├─ loop_lst.<spin_str>      one file per pair of source spins
            └─ ...
```

hadron_force opens the file `./<rfile_uca>/<src_op_str>/<perm_dir>/loop_lst.<src_spin_str>` (the hadron_force manual, Sec. 7.7). In that path, `src_op_str` is `spinor_rela` for the relativistic source and `perm_dir` is `perm_full` (the hadron_force manual, Sec. 7.7). The directory `loop.<K_uca>.lst` is the last component of `rfile_uca`. The hadron_force manual gives `loop.lst/loop.2b_______.lst/loop.Prot__Neut__Prot__Neut_.lst` as an example of `rfile_uca` (the hadron_force manual, Sec. 4.7). The constant `two_hadron_dir_name` is `loop.2b_______.lst` (`include/General/Generate.hxx:41`). Its comment states that `<opath>` corresponds to the directory that hadron_force reads as `./loop.lst` (code comment: `include/General/Generate.hxx:40`).

To use the output with hadron_force, give as `<opath>` the directory that hadron_force reads as `./loop.lst`. Then a list file has the path that hadron_force opens for a value of `rfile_uca` of the form `loop.lst/loop.2b_______.lst/loop.<K_uca>.lst` (comparison by reading).

### 7.2 File names: `spin_str`

`spin_str(source, i_spin1, i_spin2)` is the spinor digits of $H'_1$ and $H'_2$, followed by the vector digits of $H'_1$ and $H'_2$ (`include/General/Generate.hxx:32-38`). If the result is empty, it is `0` (`:37`). The digits of one hadron come from `chi_spin_digits` (`include/General/Chi.hxx:92-101`):

| `ChiKind` | Spinor digit | Vector digit |
|---|---|---|
| `baryon_Cg5` | $\alpha'=$ `i_spin` ($0,\dots,3$) | none |
| `meson_g5` | none | none |
| `meson_gk` | none | $k'-1=$ `i_spin` ($0,1,2$) |

Examples checked by the test `spin_str_and_paths` (`progs/test_general.cxx:638-647`):

| Source | `i_spin1`, `i_spin2` | `spin_str` |
|---|---|---|
| Proton DM | 2, 0 | `2` |
| Proton Neutron | 1, 3 | `13` |
| rho rho | 0, 2 | `02` |
| Jpsi pi | 1, 0 | `1` |
| pi pi | 0, 0 | `0` |
| LambdaC Dstarbar0 | 3, 1 | `31` |

The hadron_force manual describes `src_spin_str` as one digit per source spin index, with the spinor digits before the vector digits (the hadron_force manual, Sec. 7.7). For the vector index of a vector meson, hadron_force adds no offset to the digit (the hadron_force manual, Sec. 7.7).

The loop over source spins runs over `i_spin1` outside and `i_spin2` inside (`include/General/Generate.hxx:153-154`). Each channel has `n_spin1 * n_spin2` files, with `n_spin` from Section 2.2 (`include/General/TwoHadron.hxx:58-59`).

### 7.3 Byte layout of a list file

`hal_bytes` builds the image of one file (`include/General/HalFormat.hxx:71-102`). All numbers are big-endian. The image does not depend on the byte order of the machine (code comment: `include/General/HalFormat.hxx:46-47`). Integers are split by shifts, and doubles are written through their 64-bit pattern (`include/General/HalFormat.hxx:48-69`).

| Offset (bytes) | Size (bytes) | Content |
|---|---|---|
| 0 | 4 | $n_q$, unsigned 32-bit |
| 4 | 8 | number of elements $N$, unsigned 64-bit |
| 12 | 4 | checksum of the index bytes |
| 16 | 4 | checksum of the coefficient bytes |
| 20 | $n_q N$ | packed indices ${\rm cd}(\xi'_1),\dots,{\rm cd}(\xi'_{n_q})$ of each element, one byte each, element by element |
| $20+n_qN$ | $16N$ | real part and imaginary part of each coefficient, IEEE-754 doubles |

The file size is $20+(n_q+16)N$ bytes. An empty list gives a file of 20 bytes. `hal_bytes` calls `LoopList::validate()`, which bounds every packed index by $n_c n_d$ (`include/General/HalFormat.hxx:73-75`, `include/Core/LoopList.hxx:88-115`).

The checksum `crc1` uses the polynomial `0x04C11DB7`, the initial value `0xFFFFFFFF`, the most significant bit first, and inverts all bits at the end (`include/General/HalFormat.hxx:25-44`). Its value for the nine bytes `123456789` is `0xFC891918` (`progs/test_general.cxx:534-538`). These parameters are those of the CRC called CRC-32/BZIP2 (general knowledge). The hadron_force manual describes the same header, the same element layout and a comparison of both checksums by `crc1` when hadron_force reads a list (the hadron_force manual, Sec. 7.7).

`load_hal` reads a file back (`include/General/HalFormat.hxx:123-176`). It is used by the tests. It throws `std::runtime_error` when the file cannot be opened or read, when it is shorter than 20 bytes, when its size differs from $20+(n_q+16)N$, or when a checksum differs from the header (`:129-163`). At the end it calls `LoopList::validate()` (`:174`). That function throws `std::invalid_argument` when $n_q$ is not positive, and `std::out_of_range` when a packed index is outside $0\le{\rm cd}<12$ (`include/Core/LoopList.hxx:88-115`).

### 7.4 `info.txt`

`info.txt` has one `key = value` line per item (`include/General/Generate.hxx:166-198`):

| Key | Value |
|---|---|
| `list_form` | `full` |
| `uca_name` | $K_{\rm uca}$ |
| `sink`, `source` | names of the two hadrons |
| `slots` | slot flavors $f$ |
| `n_H1`, `n_H2` | $n_{H_1}$, $n_{H_2}$ |
| `size_G_H1`, `size_G_H2` | $\lvert G_{H_1}\rvert$, $\lvert G_{H_2}\rvert$ |
| `kappa` | $\kappa$ |
| `source_term` | one line per source term: `c=` and `q=` |
| `W` | the rows of $W$ (Section 3.4) |
| `perm` | one line per row of the permutation table: `idx=` (0-based $p_j-1$) and `value=` ($v$) |
| `file` | one line per list file: file name, the two source spins as text, `n_entries`, `n_dropped`, `max_abs_dropped`, `min_abs_kept`, `crc_idx`, `crc_coeff` |
| `revision` | `GENERAL_GIT_REVISION` (Section 6.1) |
| `compiler` | the macro `__VERSION__` of the compiler |
| `created` | local time of the run, `%Y-%m-%dT%H:%M:%S%z` |

The source spins are written by `chi_spin_text`: `alp=<alpha'>`, `gamma_5`, or `gamma_<k'>` (`include/General/Chi.hxx:103-112`). The checksums are the header values of the file, as eight hexadecimal digits (`include/General/Generate.hxx:81-85`, `:191-192`). Floating-point values are written with `%.17g`, except the coefficients of the key `W`, which are written with `%+.4f` (`include/General/WTensor.hxx:48`).

The `info.txt` of `LambC_DbarZ_LambC_DbarZ` is (output of `./gen_lst_general out`):

```
list_form = full
uca_name = LambC_DbarZ_LambC_DbarZ
sink = LambdaC Dbar0
source = LambdaC Dbar0
slots = (c, d, u, u, cbar)
n_H1 = 1
n_H2 = 1
size_G_H1 = 1
size_G_H2 = 1
kappa = 1
source_term = c=0.40824829046386307 q=(c, d, u, u, cbar)
source_term = c=0.40824829046386307 q=(u, c, d, u, cbar)
source_term = c=-0.81649658092772615 q=(d, u, c, u, cbar)
W = +0.4082*{12345} +0.4082*{31245} -0.8165*{23145}
perm = idx=(0, 1, 2, 3, 4) value=0.40824829046386307
perm = idx=(0, 1, 3, 2, 4) value=-0.40824829046386307
perm = idx=(2, 0, 1, 3, 4) value=0.40824829046386307
perm = idx=(3, 0, 1, 2, 4) value=-0.40824829046386307
perm = idx=(1, 2, 0, 3, 4) value=-0.81649658092772615
perm = idx=(1, 3, 0, 2, 4) value=0.81649658092772615
file = loop_lst.0 alp=0 gamma_5 n_entries=1056 n_dropped=186 max_abs_dropped=0
    min_abs_kept=0.40824829046386307 crc_idx=13C11413 crc_coeff=6C0624C9
file = loop_lst.1 alp=1 gamma_5 n_entries=1056 n_dropped=186 max_abs_dropped=0
    min_abs_kept=0.40824829046386307 crc_idx=C0967AC8 crc_coeff=171FAA9D
file = loop_lst.2 alp=2 gamma_5 n_entries=1056 n_dropped=186 max_abs_dropped=0
    min_abs_kept=0.40824829046386307 crc_idx=EC339F87 crc_coeff=644000E0
file = loop_lst.3 alp=3 gamma_5 n_entries=1056 n_dropped=186 max_abs_dropped=0
    min_abs_kept=0.40824829046386307 crc_idx=54612DB2 crc_coeff=975E7BDB
revision = f6d0045c8deee7f7b2d8b7dcfb6b1cd8f9effe7f
compiler = Apple LLVM 21.0.0 (clang-2100.5.3.3)
created = 2026-12-25T12:59:20+0900
```

### 7.5 How files are written, and `--overwrite`

Each list file is written to `<path>.tmp` and then renamed to `<path>` (`include/General/HalFormat.hxx:104-121`). `info.txt` is written in the same way, after all list files of the channel (`include/General/Generate.hxx:200-209`). A file with the final name is therefore complete.

Without `--overwrite`, all target paths of the channel are checked before anything is created (`include/General/Generate.hxx:136-144`). If one exists, the channel stops and no file of the channel changes (Section 6.5).

With `--overwrite`:

1. an existing `info.txt` of the channel is removed, and the log shows `removed <path>` (`include/General/Generate.hxx:145-149`);
2. each list file is written and renamed over the existing file;
3. `info.txt` is written last.

Files in the channel directory that the run does not write are not removed. The code has no other call that removes a file (`include/General/Generate.hxx:71-211`).

### 7.6 Number of elements per file

The run of all channels wrote these numbers of elements $N$ (`n_entries`) and dropped elements (`n_dropped`) (output of `./gen_lst_general out`):

| $K_{\rm uca}$ | $n_q$ | `n_entries` | `n_dropped` |
|---|---|---|---|
| `ProtDM____ProtDM___`, `NeutDbarZ____ProtDM` | 5 | 924 | 42 |
| `ProtDstarM____ProtDstarM___`, `NeutDstarbarZ____ProtDstarM` | 5 | 924 | 42 |
| `Prot__DM____Prot__DstM_`, `Neut__DbarZ_Prot__DstM_` | 5 | 924 | 42 |
| `Prot__DstM__Prot__DM___`, `Neut__DstbZ_Prot__DM___` | 5 | 924 | 42 |
| `JpsiJpsi_JpsiJpsi` | 4 | 264 (`00`, `11`, `22`); 120 (`01`, `10`); 480 (other 4) | 12; 156; 48 |
| `Jpsipi____Jpsipi_` | 4 | 144 | 0 |
| `Prot__Prot__Prot__Prot_` | 6 | 0 (`00`, `11`, `22`, `33`); 11088 (other 12) | 7758; 2664 |
| `Prot__Neut__Prot__Neut_` | 6 | 9432 (`01`, `10`, `23`, `32`); 8316 (other 12) | 1512; 1998 |
| `LambC_DbarZ_LambC_DbarZ`, `SgCPP_DM____LambC_DbarZ` | 5 | 1056 | 186 |
| `LambC_DbarZ_SgCPP_DM___`, `SgCPP_DM____SgCPP_DM___` | 5 | 504 | 0 |
| `SgCPP_DbarZ_SgCPP_DbarZ` | 5 | 1260 | 126 |
| `LambC_DstbZ_LambC_DstbZ`, `SgCPP_DstM__LambC_DstbZ` | 5 | 1056 | 186 |
| `LambC_DstbZ_SgCPP_DstM_`, `SgCPP_DstM__SgCPP_DstM_` | 5 | 504 | 0 |
| `SgCPP_DstbZ_SgCPP_DstbZ` | 5 | 1260 | 126 |
| `ProtEtaC_ProtEtaC`, `ProtJpsi_ProtJpsi` | 5 | 504 | 0 |
| `EtaC_____EtaC____` | 4 | 264 | 12 |
| `Dsstar____Ds___` | 4 | 480 (`0`, `1`); 120 (`2`) | 48; 156 |

Where one value is given, it holds for every file of the channel. The four files of `Prot__Prot__Prot__Prot_` with equal source spins have 0 elements and a size of 20 bytes. The test `element_counts` checks `n_entries` for these files only: every file of `ProtDM____ProtDM___`, `NeutDbarZ____ProtDM`, `JpsiJpsi_JpsiJpsi`, `Jpsipi____Jpsipi_`, `Prot__Prot__Prot__Prot_` and `Prot__Neut__Prot__Neut_`, `loop_lst.0` of the five rows with LambdaC or SigmaCPP and a pseudoscalar meson, and `loop_lst.00`, `loop_lst.01` and `loop_lst.02` of the five rows with LambdaC or SigmaCPP and a vector meson (`progs/test_general.cxx:319-347`). The test `build_stats` checks `n_dropped` for `loop_lst.0` of `ProtDM____ProtDM___`, `loop_lst.00` of `Prot__Prot__Prot__Prot_` and `loop_lst.0` of `Jpsipi____Jpsipi_` (`progs/test_general.cxx:349-360`). The tests of Section 8.4 and Section 8.5 compare whole lists with reference files. Among the files that `element_counts` does not cover, this fixes `n_entries` for 18 files of the four bottom rows (Section 8.5). The other values of the table come from the run only, and no test requires them.

## Chapter 8: Tests and reference data

### 8.1 `make check`

`make check` builds `test_general` and runs it without options (`Makefile:22-23`). Each test prints `PASS <name>`, `FAIL <name> (<k> checks failed)` or `SKIP <name> (no <option>)` (`progs/test_general.cxx:74-80`, `:770-777`). A failed `CHECK` prints its file, line and condition (`progs/test_general.cxx:36-43`). The last line gives the counts (`progs/test_general.cxx:948-949`).

Without options, the three tests that need reference data are skipped. The run printed (output of `make check`):

```
SKIP against_legacy_files (no --legacy-dir)
SKIP against_hadron_force_files (no --hf-dir)
SKIP bottom_against_hadron_force_files (no --hf-dir)
test_general: 0 failed, 30 passed, 3 skipped
```

With both directories, no test is skipped (output of `./test_general --legacy-dir <legacy> --hf-dir <dir>`). Here `<legacy>` is the directory of Section 0.4, and `<dir>` is the directory `loop.lst.BM` of hadron_force (Section 8.5):

```
PASS against_legacy_files
PASS against_hadron_force_files
PASS bottom_against_hadron_force_files
test_general: 0 failed, 33 passed, 0 skipped
```

### 8.2 Options of `test_general`

| Form | Action |
|---|---|
| `./test_general` | runs all tests; the three reference tests are skipped |
| `./test_general --legacy-dir <dir>` | also runs `against_legacy_files` with the 52 files in `<dir>` (Section 8.4) |
| `./test_general --hf-dir <dir>` | also runs `against_hadron_force_files` and `bottom_against_hadron_force_files` with the hadron_force lists below `<dir>/loop.2b_______.lst` (Section 8.5) |
| `./test_general --write-small-list <dir>` | writes `small.bin` and `small.hal` into `<dir>` and runs no test (Section 8.6); `<dir>` must exist |

`--legacy-dir` and `--hf-dir` may be combined (`progs/test_general.cxx:901-913`). Any other argument, a missing value or a repeated option prints a usage text and exits with code 2 (`:909-911`). The exit code is 1 if a test failed and 0 otherwise (`:950`).

With a missing `<dir>`, `--write-small-list` printed `libc++abi: terminating due to uncaught exception of type std::runtime_error: save_binary: cannot open file`, and ended with code 134 (output of `./test_general --write-small-list <dir>`). The exception comes from `LoopList::save_binary`, which `write_small_list` calls outside any `try` block (`progs/test_general.cxx:760-764`, `:897-900`).

A test fails if a `CHECK` fails or if it throws `std::invalid_argument`, `std::out_of_range` or `std::runtime_error` (`progs/test_general.cxx:59-81`). Exceptions of other types terminate the program (code comment: `progs/test_general.cxx:58`). Tests that write files use a new directory with a random name under the temporary directory of the system and remove it at the end (`progs/test_general.cxx:506-515`, `:604-611`).

### 8.3 The tests

The tests run in the order of `main` (`progs/test_general.cxx:914-946`).

| Group | Tests | What they check |
|---|---|---|
| orderings | `sign_of`, `enumerate_G`, `matching_orderings` | signs of fixed permutations; $\lvert G\rvert$ for six slot lists (2, 2, 6, 4, 48, 36); orderings of one source term; empty result for different flavors or lengths |
| source coefficients | `chi_counts`, `chi_elements`, `chi_spin_labels` | 24 and 12 non-zero elements; values of fixed elements; digits and texts of the spins; `std::out_of_range` for `i_spin` out of range |
| tables | `catalog`, `kappa_and_slots`, `uca_names`, `hadron_validate`, `hadron_validate_no_terms`, `bottom_catalog` | fields of some hadrons; `validate()` of every row; $\kappa$ of 16 rows; 20 names of Section 5.1 and no duplicate; four invalid hadrons rejected; a baryon without operator terms rejected; the fields of the six bottom mesons |
| formula | `W_rows`, `perms_hidden_charm`, `bottom_channels` | rows of $W$ and permutation tables of the five hidden-charm channels with a pseudoscalar meson; permutation tables and lists of the 20 bottom channels of Section 5.5 |
| lists | `element_counts`, `build_stats`, `build_cd_length`, `sparse_against_dense` | `n_entries` of some files of Section 7.6, which Section 7.6 names; the statistics of Section 3.6; the check of the element length; agreement with the dense evaluation |
| format | `crc1`, `hal_bytes`, `hal_roundtrip`, `hal_corrupted` | checksum values; the 80 bytes of a fixed list and the 20 bytes of an empty list; write and read back; a changed byte and a missing byte are rejected by `load_hal` |
| generation | `duplicate_paths`, `spin_str_and_paths`, `generate_channel`, `generate_no_overwrite`, `generate_overwrite_failure`, `generate_flavor_mismatch`, `generate_invalid_hadron` | paths and `spin_str`; files and `info.txt` of one channel; the behaviour of Section 6.5 and Section 7.5 without and with `--overwrite`; nothing written for a flavor mismatch or an invalid hadron |
| references | `against_legacy_files`, `against_hadron_force_files`, `bottom_against_hadron_force_files` | Section 8.4 and Section 8.5 |

The expected rows of `W_rows` are the $W$ of the five channels in the note, Sec. 7.2 (`progs/test_general.cxx:264-274`).

`bottom_catalog` checks `validate()`, `abbr`, the `ChiKind`, the slots, $n_H=1$ and $\lvert G_H\rvert=1$ of the six bottom mesons (`progs/test_general.cxx:305-317`).

`bottom_channels` builds each of the 20 bottom channels of Section 5.5 as a `Channel` that need not be a row of the table (`progs/test_general.cxx:459-504`). It makes three comparisons:

1. The permutation table must agree within $10^{-12}$ with a table written in the test (`progs/test_general.cxx:462-466`, `:493`). The values in the test are the `perm_tab` of the extended hadron_force for the channel (code comment: `progs/test_general.cxx:457-458`).
2. The numbers of source spins and the digits `spin_str` must be those of the row whose list the channel reads (`progs/test_general.cxx:494`, `:498`).
3. For every pair of source spins, the list must be non-empty and must have the same index tuples and exactly the same coefficients as the list of that row (`progs/test_general.cxx:495-500`).

`sparse_against_dense` compares `build_looplist` with `eval_dense` at every $\xi'$ of the $12^{n_q}$ index tuples (`progs/test_general.cxx:372-407`). Where the dense value has $\lvert\cdot\rvert\ge$ `eps_coef`, the two values must differ by less than $10^{-12}$. Elsewhere the list must have no element. The test covers every row of the table and every pair of source spins. For $n_q=6$ it covers only the pairs (0, 0) and (0, 1) (`progs/test_general.cxx:409-429`).

`generate_overwrite_failure` replaces one list file by a non-empty directory and runs `generate_looplist` with `--overwrite` (`progs/test_general.cxx:710-727`). The run must throw `std::runtime_error` and leave no `info.txt`.

### 8.4 Reference files of the legacy program

The 52 files of the legacy program are not in the repository. `progs/make_legacy_reference.sh <outdir>` rebuilds them (`progs/make_legacy_reference.sh:1-55`):

1. It adds a detached `git worktree` of commit `e698fc9` in a new temporary directory (`:27-39`).
2. In the worktree, it compiles `progs/gen_lst.cxx` with `${CXX:-g++} -std=c++17 -O3 -fopenmp` and, if `BOOST_INC` is set, `-I"$BOOST_INC"`, and runs it (`progs/make_legacy_reference.sh:41-46`).
3. It copies the files `uca_lst/lst_*` to `<outdir>` and checks that there are 52 (`progs/make_legacy_reference.sh:48-55`).
4. On exit it removes the worktree and the temporary directory, also after a failure (`progs/make_legacy_reference.sh:31-37`).

The script stops with code 2 for a wrong number of arguments (`progs/make_legacy_reference.sh:17-20`). It stops with code 1 if `<outdir>` is a non-empty directory (`progs/make_legacy_reference.sh:22-25`) or if the number of copied files is not 52 (`progs/make_legacy_reference.sh:52-55`). The script runs under `set -euo pipefail` (`progs/make_legacy_reference.sh:15`). Any other command that fails, such as `git worktree add`, the compilation or the run of the legacy program, stops the script with the exit code of that command (general knowledge). `CXX` must support OpenMP (code comment: `progs/make_legacy_reference.sh:9`). `BOOST_INC` is needed when the compiler does not find the boost headers on its default include path (code comment: `progs/make_legacy_reference.sh:10-11`). The legacy code includes `boost/format.hpp` (Section 2.5).

On the machine of Section 0.4, three runs were made (output of `bash progs/make_legacy_reference.sh <outdir>`):

| Environment variables | Result | Exit |
|---|---|---|
| none; `g++` is Apple clang | stopped at `clang++: error: unsupported option '-fopenmp'` | 1 |
| `CXX=g++-16` (GCC 16.2.0) | stopped at `fatal error: boost/format.hpp: No such file or directory` | 1 |
| `CXX=g++-16`, and `BOOST_INC` with the directory that contains `boost/` (boost 1.86.0) | printed `copied 52 files to <outdir>` | 0 |

Procedure:

1. Run `CXX=<compiler> BOOST_INC=<dir> bash progs/make_legacy_reference.sh <outdir>`, with `<outdir>` absent or empty.
2. Run `./test_general --legacy-dir <outdir>`.

`against_legacy_files` reads each legacy file with `LoopList::load_binary` and compares it with `build_looplist` for the same row and spins (`progs/test_general.cxx:799-826`). The comparison requires the same set of index tuples, and coefficients that differ by at most $10^{-12}$ in absolute value (`:789-797`, `:445-456`). It requires 52 compared files (`:825`). The legacy file names are `lst_<stem>.<d1><d2>`, with one digit per source hadron: $\alpha'$ for a baryon, $k'$ for a vector meson and `5` for a pseudoscalar meson (`progs/test_general.cxx:779-787`, `:801-814`).

### 8.5 Lists shipped with hadron_force

The directory `loop.lst.BM` of hadron_force contains the directory `loop.2b_______.lst`. That directory holds lists in the format of Section 7.3. In this section, `<dir>` is the path of the directory `loop.lst.BM`. Two tests read lists below `<dir>/loop.2b_______.lst` with `load_hal` and compare them with `build_looplist`, with the tolerance $10^{-12}$ on each coefficient (`progs/test_general.cxx:829-847`, `:873-894`, `:789-797`). The files are in the directory `spinor_rela/perm_full` of each channel directory:

| Test | hadron_force directory | Files | Compared with |
|---|---|---|---|
| `against_hadron_force_files` | `loop.ProtDM____ProtDM.lst` | `loop_lst.0`, `loop_lst.1` | row `ProtDM____ProtDM___` |
| `against_hadron_force_files` | `loop.JpsiJpsi_JpsiJpsi.lst` | `loop_lst.00` to `loop_lst.22` (9 files) | row `JpsiJpsi_JpsiJpsi` (rho rho) |
| `bottom_against_hadron_force_files` | `loop.ProtEtaC_ProtEtaC.lst` | `loop_lst.0`, `loop_lst.1` | row `ProtEtaC_ProtEtaC` (Proton EtaB) |
| `bottom_against_hadron_force_files` | `loop.ProtJpsi_ProtJpsi.lst` | `loop_lst.00` to `loop_lst.32` (12 files) | row `ProtJpsi_ProtJpsi` (Proton Upsilon) |
| `bottom_against_hadron_force_files` | `loop.EtaC_____EtaC____.lst` | `loop_lst.0` | row `EtaC_____EtaC____` (EtaB EtaB) |
| `bottom_against_hadron_force_files` | `loop.Dsstar____Ds___.lst` | `loop_lst.0` to `loop_lst.2` (3 files) | row `Dsstar____Ds___` (BstarP BP) |

The directories `loop.ProtDM____ProtDM.lst` and `loop.ProtEtaC_ProtEtaC.lst` have only the two files of the table (output of `ls`). The files `loop_lst.2` and `loop_lst.3` of these two rows are not compared.

The directory with the lists of Proton DM has the name `loop.ProtDM____ProtDM.lst` in `loop.lst.BM`, whereas the extended hadron_force reads the name `ProtDM____ProtDM___` (the extended hadron_force, `src/util/halqcd/NBS/NBS_BMops.C:161`). The row of the table has the second name. `against_hadron_force_files` therefore builds the paths from a directory name of its own (`progs/test_general.cxx:831-846`). `bottom_against_hadron_force_files` builds them with `list_path` from the name of the row (`progs/test_general.cxx:885`).

The files of `ProtEtaC_ProtEtaC` and `ProtJpsi_ProtJpsi` in `loop.lst.BM` are in the compressed form of Section 9.3. Before the comparison, `bottom_against_hadron_force_files` replaces each list $\mathcal L$ of hadron_force by its antisymmetrized form (`progs/test_general.cxx:852-871`, `:892`):

$$\mathcal A[\mathcal L](\xi'_1,\dots,\xi'_{n_q})=\frac{1}{\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert}\sum_{g\in G_{H_1}\times G_{H_2}}{\rm sgn}(g)\,\mathcal L(\xi'_{g(1)},\dots,\xi'_{g(n_q)})$$

Here $\mathcal L(\xi')$ is the coefficient of $\xi'$ in the list, and 0 if $\xi'$ is not in the list. The two lists $\mathcal L$ and $\mathcal A[\mathcal L]$ give the same correlation function if the product of the sink blocks changes by the factor ${\rm sgn}(g)$ under every $g$. Section 9.3 states where this is known. For `EtaC_____EtaC____` and `Dsstar____Ds___`, the groups $G_{H_1}$ and $G_{H_2}$ have one element, and $\mathcal A[\mathcal L]=\mathcal L$.

Run the tests with `./test_general --hf-dir <dir>`. With the path of `loop.lst.BM/loop.2b_______.lst` in place of `<dir>`, the program printed `FAIL against_hadron_force_files (11 checks failed)` and `FAIL bottom_against_hadron_force_files (18 checks failed)` (output of `./test_general --hf-dir loop.lst.BM/loop.2b_______.lst`). Each of the 29 lines `missing: <path>` had `loop.2b_______.lst` twice in the path (output of `./test_general --hf-dir loop.lst.BM/loop.2b_______.lst`).

The tests do not compare the directory `loop.NeutDbarZ____ProtDM.lst` of hadron_force. Its two files and the generated files have 924 elements each, and 342 index tuples are common to both. The generated list with $\xi'_1$ and $\xi'_2$ exchanged agrees with the file of hadron_force in the index tuples and in the coefficients of all 924 elements (script outside the repository: it read both files of each pair in the format of Section 7.3 and compared the elements). The hadron_force manual states that `loop.NeutDbarZ____ProtDM.lst` is not a correct loop list. It gives as the source a communication from the researcher who requested that manual (the hadron_force manual, Sec. 4.7 and Sec. 7.7). The hadron_force manual names $C^{nD}_{\alpha'}$ the coefficient of formula (49) of a note attached to the wiki of hadron_force. It reports for $C^{nD}_{\alpha'}$ the same three facts: 924 non-zero elements, 342 common index tuples, and agreement of all elements after the exchange of $\xi'_1$ and $\xi'_2$ (the hadron_force manual, Sec. 7.7). The channels of the extended hadron_force that read this name are in Section 5.5. The test `bottom_channels` compares the permutation table of the generated list with the `perm_tab` of that version (Section 8.3).

### 8.6 The constant bytes of the format test

The test `hal_bytes` compares the image of a fixed list of three elements with 80 constant bytes (`progs/test_general.cxx:431-437`, `:527-533`, `:539-547`). The constant bytes agree with the output of the conversion code `progs/LoopWrapper.py`. That file is not in the repository at the described commit. It is in commit `e698fc9` of this repository. The following command copies it from that commit with `git show`, rebuilds the bytes with it and compares them. It needs `numpy`. Two lines of the command end with `&&`. The shell joins each of them with the next line. The command is run from the root of the repository after `make test_general`, because it calls `./test_general` and `git show`.

```bash
d=$(mktemp -d) && git show e698fc9:progs/LoopWrapper.py > "$d/LoopWrapper.py" &&
./test_general --write-small-list "$d" && python3 -c "
import sys; sys.path.insert(0, sys.argv[1]); import LoopWrapper as lw
w = lw.LoopListTransformer.load_original(sys.argv[1] + '/small.bin', endian='=', validate=True)
w.write_wrapped(sys.argv[1] + '/small.ref', coeff_dtype='>c16', validate=True)" "$d" &&
cmp "$d/small.hal" "$d/small.ref" && echo identical
```

`--write-small-list` writes the fixed list as `small.bin` with `LoopList::save_binary` and as `small.hal` with `save_hal` (`progs/test_general.cxx:760-764`). The command printed `identical` (output of the command above). The file `small.hal` had 80 bytes, and its bytes were those of `small_list_hal` in the test (output of `xxd`).

## Chapter 9: Extending the code

### 9.1 Where the code depends on the kind of hadron

The meaning of `i_spin`, the number of its values, the source coefficient and the file-name digits are decided by four functions of `include/General/Chi.hxx`: `chi_n_spin`, `chi_nonzeros`, `chi_spin_digits` and `chi_spin_text`. Each has a `switch` over `ChiKind` with a `default` branch that throws `std::logic_error` (`include/General/Chi.hxx:33-112`). Outside these four functions, `i_spin` is only a loop counter from 0 to `chi_n_spin - 1` (`include/General/TwoHadron.hxx:58-59`, `include/General/Generate.hxx:119-121`, `:153-154`).

`build_looplist` uses only the list of non-zero elements of each factor of $\chi$ (`include/General/BuildLoopList.hxx:41-42`). It does not use the number of elements or the matrix of the factor.

One more `switch` over `ChiKind` is in the test: `legacy_digit` has no `default` branch and throws `std::invalid_argument` after the `switch` (`progs/test_general.cxx:780-787`). With `-Wall`, GCC and Clang warn about a `switch` over an enumeration that has no `default` and misses an enumerator (general knowledge).

### 9.2 Spin-3/2 baryons

The code has no spin-3/2 baryon. Adding one needs these changes:

| File | Change |
|---|---|
| `include/General/Chi.hxx` | a new `ChiKind` value, and a branch for it in the four functions of Section 9.1 |
| `include/Core/Invariants.hxx` | the source matrix, if it is not in the table; the table has `unity`, $\gamma_1,\dots,\gamma_4$, $\gamma_5$, $C\gamma_5$ and $\gamma_5C$ (`include/Core/Invariants.hxx:11-21`) |
| `include/General/Hadron.hxx` | a factory function that sets the new `ChiKind`; `Hadron::baryon` always sets `baryon_Cg5` (`include/General/Hadron.hxx:29-33`) |
| `include/General/HadronCatalog.hxx` | the hadron constants |
| `include/General/Channels.hxx` | the channel rows |
| `progs/test_general.cxx` | tests for the new kind, and a branch in `legacy_digit` |

The following existing checks apply to the new kind:

- the `default` branches of Section 9.1 stop with `std::logic_error` for a kind without a branch;
- `require_i_spin` stops with `std::out_of_range` for an `i_spin` outside `0 .. chi_n_spin - 1` (`include/General/Chi.hxx:43-49`);
- `build_looplist` stops if an element of the new coefficient has a number of packed indices different from the number of slots (Section 6.5);
- `generate_looplist` stops if two pairs of source spins give the same file name (Section 6.5);
- `Hadron::validate()` checks five conditions: `abbr` has five characters, the slots match the kind, a baryon has at least one operator term, the flavors of every operator term are a rearrangement of the slots, and $n_H\ne0$ (Section 4.5). It makes no other check of $n_H$ and no check of the coefficient of a term;
- `catalog` and `sparse_against_dense` run on every row of the table (Section 4.6). Nothing compares the values of $n_H$, the operator terms, $\kappa$ or $W$ of a new row with an independent result (Section 4.6).

Facts in the external documents:

- The note gives the operator and the block of $\Sigma_c^{*++}$ (the note, App. C).
- The operator of $\Sigma_c^{*++}$ has a vector index $k$ and a spinor index, and contains a spin-1/2 component (the note, App. C).
- The note does not treat channels with $\Sigma_c^{*}$ (the note, App. C).
- In hadron_force, the decuplet blocks are made by `PlusEq_SigmaSZ_snk` and carry a vector index and a spinor index (the hadron_force manual, Sec. 7.4).
- When hadron_force reads a list for a source of the types `BB_DecDec` and `BB_DecOct`, it adds 1 to the digit of the vector index of a decuplet in `src_spin_str` (the hadron_force manual, Sec. 7.7).
- For `BB_DecOct`, the reading function of hadron_force fills no index table (the hadron_force manual, Sec. 7.7).
- For `BB_DecDec`, the reading function has no branch (the hadron_force manual, Sec. 7.7).

Open items:

- the source operator of each spin-3/2 baryon: its matrix, its sign and its terms;
- whether a spin-3/2 projection enters the list, and the meaning of `i_spin` in each case;
- the value of $n_H$ for each new hadron;
- the digits of `spin_str` for a spin-3/2 baryon combined with a meson;
- reference lists for tests: the repository has no list with a spin-3/2 baryon.

### 9.3 The compressed form of a list

The compressed form is defined here as follows. Let $g$ run over $G_{H_1}\times G_{H_2}$, acting on the slots. The compressed list keeps one element $\xi'^{\,\rm rep}$ from each set of elements that are mapped onto each other by these $g$. The coefficient of $\xi'^{\,\rm rep}$ is $\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert\,\mathcal C_{\lambda'}(\xi'^{\,\rm rep})$. The code does not produce this form.

The hadron_force directory `loop.lst.BM/loop.2b_______.lst` has lists in a form with fewer elements. Its four files of `loop.Prot__Neut__Prot__Neut_.lst/spinor_rela/perm_full` (`loop_lst.00`, `01`, `10`, `11`) have 2079 or 2358 elements, against 8316 or 9432 in the generated files (script outside the repository: it read the hadron_force files and the generated files in the format of Section 7.3 and compared the elements). Every element of the hadron_force files is an element of the generated file, and every coefficient is 4 times the generated coefficient (script outside the repository, same comparison). For this channel, $\lvert G_{\rm Proton}\rvert\lvert G_{\rm Neutron}\rvert=4$ (Section 4.1). These files are in `perm_full`, the same directory name as the full lists.

The files of `loop.ProtEtaC_ProtEtaC.lst` (2 files) and `loop.ProtJpsi_ProtJpsi.lst` (12 files) have 252 elements each, against 504 in the generated files. Every element is an element of the generated file, and every coefficient is 2 times the generated coefficient (script outside the repository, same comparison). For these channels, $\lvert G_{\rm Proton}\rvert\lvert G_{\rm EtaB}\rvert=\lvert G_{\rm Proton}\rvert\lvert G_{\rm Upsilon}\rvert=2$ (Section 4.1).

The code has these parts that a compressed form can use:

- `build_looplist` returns the full list as a `LoopList`, and `generate_looplist` sorts it and passes it to `save_hal` (`include/General/Generate.hxx:155-159`);
- `Hadron::G()` returns the elements of $G_H$, not only their number (`include/General/Hadron.hxx:53`);
- `info.txt` has the key `list_form`, whose only value is `full` (`include/General/Generate.hxx:167`);
- the tests check the full list returned by `build_looplist` (Section 8.3);
- the function `antisymmetrized` of the tests gives the full form of a compressed list (Section 8.5).

A compressed list gives the same correlation function as the full list only if the blocks change sign under $g$ like $\mathcal C_{\lambda'}$. In the catalog, the hadrons with $\lvert G_H\rvert>1$ are `Proton`, `Neutron` and `SigmaCPP` (Section 4.1). hadron_force makes the blocks of `PID_Proton`, `PID_Neutron` and `PID_SigmaC` with `PlusEq_Proton_snk` (the hadron_force manual, Sec. 7.4). The formula of this block in the hadron_force manual contains $S_1(\xi_1|\xi'_1)S_1(\xi_3|\xi'_3)-S_1(\xi_1|\xi'_3)S_1(\xi_3|\xi'_1)$, which changes sign when $\xi'_1$ and $\xi'_3$ are exchanged (the hadron_force manual, Sec. 7.4). This exchange is the only element of $G_H$ other than the identity for these three hadrons.

Open items:

- the choice of $\xi'^{\,\rm rep}$ in each set;
- a check, before compression, that $\mathcal C_{\lambda'}(\xi'_{g(1)},\dots,\xi'_{g(n_q)})={\rm sgn}(g)\,\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})$ holds for every element and every $g$;
- whether the blocks of hadrons that are not in the catalog change sign in the same way under $g$, which cannot be checked in this repository;
- the command-line option that selects the form, and the value of `list_form`;
- reference data for tests. The files of `Prot__Neut__Prot__Neut_`, `ProtEtaC_ProtEtaC` and `ProtJpsi_ProtJpsi` above exist. No test reads those of `Prot__Neut__Prot__Neut_`.
