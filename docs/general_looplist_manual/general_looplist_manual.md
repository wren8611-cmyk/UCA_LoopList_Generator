# Manual of the general loop-list generator `gen_lst_general`

- Code: commit `4380fcb` of the branch `general-listgen` of this repository (2027-01-01)
- Date of this document: 2027-01-01

## Contents

- Chapter 1: What the program does
- Chapter 2: Hadrons
- Chapter 3: The coefficient
- Chapter 4: Channel table
- Chapter 5: Usage
- Chapter 6: Output
- Chapter 7: Tests
- Chapter 8: Extending the code

## Chapter 1: What the program does

### 1.1 Purpose

hadron_force computes the correlation function of two hadrons as a sum of products of two blocks. The block of a sink hadron is its operator contracted with quark propagators; the color and Dirac indices of the propagators at the source stay open. A loop list is the table of the coefficients of this sum, with one coefficient for each combination of the open indices of the two blocks. The coefficients are fixed by the operators of the hadrons at the sink and at the source. They do not depend on the gauge configuration.

`gen_lst_general` computes the loop lists of a channel and writes them in the format that hadron_force reads. A channel is a pair of sink hadrons together with a pair of source hadrons. The coefficients satisfy Equation (3.1.2), and the program evaluates Equation (3.4.4).

The input of the program is two tables in the code:

- the hadron catalog `include/General/HadronCatalog.hxx`, with one entry per hadron (Chapter 2);
- the channel table `include/General/Channels.hxx`, with one row per channel (Chapter 4).

The command line selects the output directory and the rows (Section 5.2).

### 1.2 From the tables to the files

`main` validates the rows of the channel table and calls `generate_looplist` for each selected row (`progs/gen_lst_general.cxx:38`, `:43`, `:108`). For one channel, `generate_looplist` goes through these steps (`include/General/Generate.hxx:39-174`):

| Step | Result | Function | Described in |
|---|---|---|---|
| 1 | the terms of the source operator of the pair, each with a coefficient and the flavors of its quark fields | `TwoHadronSource::terms` | Section 3.2 |
| 2 | the function $P_W$ of Equation (3.3.1): for each term, the assignment of its quark fields to the open indices of the two blocks, with a coefficient and a sign | `make_P_W` | Section 3.3 |
| 3 | the function $P_{\mathcal C}$ of Equation (3.4.3): for each term and each exchange of open indices of equal flavor, an assignment and a coefficient that contains the normalization of the blocks | `make_P_C` | Section 3.4 |
| 4 | for each combination of the spin components of the two source operators, the non-zero coefficients, made from the color-spin factors of the two source operators and $P_{\mathcal C}$, and written as one list file | `chi_nonzeros`, `build_looplist`, `save_hal` | Section 2.3, Section 3.5, Section 6.3 |
| 5 | the file `info.txt` of the channel | `generate_looplist` | Section 6.4 |

### 1.3 Scope

- A hadron is a spin-1/2 baryon with the matrix $C\gamma_5$, a decuplet-type baryon with the matrices $C\gamma_k$, a pseudoscalar meson or a vector meson (Section 2.2). Section 8.3 lists what another kind of operator needs.
- The operator of a decuplet-type baryon is not projected onto spin 3/2 (Section 2.3).
- The source operator is one product of two hadron operators. A linear combination of such products cannot be a row of the channel table (Section 4.3).
- Contractions of two quark fields of the sink, or of two quark fields of the source, are left out.
- A list contains every non-zero coefficient. Section 8.4 describes the compressed form of some lists of hadron_force.
- The lists are written for the relativistic source of hadron_force, into the directory `spinor_rela` (Section 6.1).

### 1.4 Conventions of this document

The document describes the code at commit `4380fcb`. A citation such as `include/General/Chi.hxx:53-113` names lines of a file of this repository at that commit, with the path relative to the root of the repository. Statements about hadron_force refer to the code of the BM_nondiag_extension repo at commit `7e63201`.

## Chapter 2: Hadrons

Each hadron is one constant of the catalog `include/General/HadronCatalog.hxx`. This chapter states which operator and which block an entry of the catalog stands for.

### 2.1 Quark fields and indices

At the sink, $q(a,\alpha;x)$ is the quark field of the flavor $q$ with the color $a=0,1,2$ and the Dirac index $\alpha=0,\dots,3$ at the position $x$, and $\bar q(a,\alpha;x)$ is its conjugate field. At the source, the fields are $q(\xi')$ and $\bar q(\xi')$ with the color-spin index $\xi'=(a',\alpha')$; their position is not written. Indices with a prime belong to the source. The code stores $\xi'$ as the packed index $a'+3\alpha'$, a number from 0 to 11 (`include/General/Chi.hxx:17-18`).

The flavors are the enumerators of `Flavor`: quark flavors such as `u` and `c`, and antiquark flavors such as `ubar` and `cbar` (`include/General/Flavor.hxx:9`). For an antiquark flavor $f$, $\hat f$ is the quark flavor of which $f$ is the antiquark: $\hat f$ is `c` for $f=$ `cbar`.

$\langle\cdots\rangle_F$ is the Wick contraction of the quark fields on one gauge configuration, restricted to the contractions of a field at the sink with a field at the source.

The operators contain the tensor $\epsilon_{a_1a_2a_3}$ with $\epsilon_{012}=+1$ and the matrices $C\gamma_5$, $C\gamma_k$, $\gamma_5$ and $\gamma_k$ with $k=1,2,3$ (`include/Core/Invariants.hxx:28-66`). The non-zero elements of the matrices are:

| Matrix | Non-zero elements, written as (row, column): value |
|---|---|
| $C\gamma_5$ | $(0,1)$: $+1$, $(1,0)$: $-1$, $(2,3)$: $+1$, $(3,2)$: $-1$ |
| $C\gamma_1$ | $(0,0)$: $-i$, $(1,1)$: $+i$, $(2,2)$: $+i$, $(3,3)$: $-i$ |
| $C\gamma_2$ | $(0,0)$: $+1$, $(1,1)$: $+1$, $(2,2)$: $-1$, $(3,3)$: $-1$ |
| $C\gamma_3$ | $(0,1)$: $+i$, $(1,0)$: $+i$, $(2,3)$: $-i$, $(3,2)$: $-i$ |
| $\gamma_5$ | $(0,2)$: $-1$, $(1,3)$: $-1$, $(2,0)$: $-1$, $(3,1)$: $-1$ |
| $\gamma_1$ | $(0,3)$: $-i$, $(1,2)$: $-i$, $(2,1)$: $+i$, $(3,0)$: $+i$ |
| $\gamma_2$ | $(0,3)$: $-1$, $(1,2)$: $+1$, $(2,1)$: $+1$, $(3,0)$: $-1$ |
| $\gamma_3$ | $(0,2)$: $-i$, $(1,3)$: $+i$, $(2,0)$: $+i$, $(3,1)$: $-i$ |

Every row of these matrices has one non-zero element. The code stores a matrix in two arrays, with the enumerator `g` of the matrix in `Invariants::Gamma` as the first index: `igm[g][alpha]` is the column of the non-zero element of the row `alpha`, and `zgm[g][alpha]` is its value (`include/Core/Invariants.hxx:11-24`, `:28-54`).

$C\gamma_5$ and $C\gamma_k$ are the products $\gamma_4\gamma_2\gamma_5$ and $\gamma_4\gamma_2\gamma_k$, where $\gamma_4$ is diagonal with the elements $+1,+1,-1,-1$.

### 2.2 An entry of the catalog

Two entries of the catalog are:

```
inline const Hadron Proton   = Hadron::baryon("Proton",   "Prot_", {u, d, u}, +0.5, { { +1.0, {u, d, u} } });
inline const Hadron Dbar0     = Hadron::meson_ps ("Dbar0",     "DbarZ", {u, cbar}, +1.0);
```

A spin-1/2 baryon is made by `Hadron::baryon(name, abbr, slots, n, terms)`, a decuplet-type baryon by `Hadron::baryon_dec` with the same arguments, and a meson by `Hadron::meson_ps(name, abbr, slots, n)` or `Hadron::meson_vec(name, abbr, slots, n)` (`include/General/Hadron.hxx:29-48`). The arguments are:

| Argument | Symbol | Content |
|---|---|---|
| `name` | | name in the log and in `info.txt` |
| `abbr` | | five characters for the name of a channel (Section 4.1) |
| `slots` | $(f_1,f_2,f_3)$ or $(f_1,f_2)$ | flavors of the open source indices of the block, in the order in which the block has them (Section 2.4); for a meson, a quark flavor followed by an antiquark flavor |
| `n` | $n_H$ | normalization of the block (Section 2.4) |
| `terms` | $c$ and $(q_1,q_2,q_3)$ | terms `{ c, {q_1, q_2, q_3} }` of the operator, each with a coefficient and the flavors of three quark fields (Section 2.3); a meson has the single term `{ 1.0, slots }` |

The function fixes the matrix of the operator and its spin indices at the source, the source spin. The code stores the choice as a `ChiKind` and counts the source spin with the integer `i_spin` (`include/General/Chi.hxx:20-21`, `:34-43`).

| Function | `ChiKind` | Matrix | Source spin | `i_spin` |
|---|---|---|---|---|
| `Hadron::baryon` | `baryon_Cg5` | $C\gamma_5$ | Dirac index $\alpha'=0,\dots,3$ | $\alpha'$ |
| `Hadron::baryon_dec` | `baryon_Cgk` | $C\gamma_{k'}$ | Dirac index $\alpha'=0,\dots,3$ and $k'=1,2,3$ | $\alpha'+4(k'-1)$ |
| `Hadron::meson_ps` | `meson_g5` | $\gamma_5$ | none | 0 |
| `Hadron::meson_vec` | `meson_gk` | $\gamma_{k'}$ | $k'=1,2,3$ | $k'-1$ |

A hadron stands at the sink or at the source of a channel. The two places use different arguments of its entry:

| Argument | Hadron at the sink | Hadron at the source |
|---|---|---|
| `slots` | the flavors $f_i$ in the order of the source indices of the block (Section 2.4); the source fields are matched to them (Section 3.3), and they fix the exchanges of indices of equal flavor (Section 3.4) (`include/General/TwoHadron.hxx:24-33`, `include/General/P_W.hxx:33`, `include/General/P_C.hxx:23`) | only their number (`include/General/BuildLoopList.hxx:42-43`); for a meson, the function also copies them into the single term (`include/General/Hadron.hxx:40`, `:45`) |
| `n` | the normalization $n_H$ of the block, which the coefficient divides out (Section 3.4) (`include/General/TwoHadron.hxx:30-33`) | not used |
| `terms` | not used | the coefficient $c$ and the flavors of each term of the source operator (Section 2.3) (`include/General/TwoHadron.hxx:46-57`, `include/General/P_W.hxx:35-38`) |
| the function | not used | the `ChiKind`: the color-spin factor of the source operator (Section 2.3) and the number of source spins (`include/General/BuildLoopList.hxx:40-41`, `include/General/TwoHadron.hxx:58-59`) |

`Hadron::validate()` checks all arguments of a hadron at both places (Section 2.6).

### 2.3 The operator: `terms`

A spin-1/2 baryon with the terms `{ c, {q_1, q_2, q_3} }` has the sink operator

$$H_\alpha(x)=\sum_{\rm terms}c\sum_{a_1,a_2,a_3}\;\sum_{\alpha_1,\alpha_2}\epsilon_{a_1a_2a_3}\,(C\gamma_5)_{\alpha_1\alpha_2}\;q_1(a_1,\alpha_1;x)\,q_2(a_2,\alpha_2;x)\,q_3(a_3,\alpha;x) \tag{2.3.1}$$

Its source operator is the Dirac conjugate $H^{\dagger}\gamma_4$ with the fields at the source[^conj-baryon]:

[^conj-baryon]: Because $c$ and $C\gamma_5$ are real and $C\gamma_5$ commutes with $\gamma_4$, the conjugation only reverses the order of the three fields and replaces each field $q$ by $\bar q$.

$$\bar H'_{\alpha'}=\sum_{\rm terms}c\sum_{\xi'_1,\xi'_2,\xi'_3}\chi_{\alpha'}(\xi'_1,\xi'_2,\xi'_3)\;\bar q_3(\xi'_3)\,\bar q_2(\xi'_2)\,\bar q_1(\xi'_1) \tag{2.3.2}$$

$$\chi_{\alpha'}(\xi'_1,\xi'_2,\xi'_3)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_5)_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'} \tag{2.3.3}$$

Here $\xi'_i=(a'_i,\alpha'_i)$, and the field of the flavor $q_j$ carries the index $\xi'_j$. The first two flavors of a term belong to the two fields that $C\gamma_5$ couples, and the third flavor to the field with the spin index of the baryon. Exchanging the first two flavors of a term changes the sign of the term.

The sink operator $H_{k,\alpha}$ of a decuplet-type baryon is Equation (2.3.1) with $C\gamma_k$ in the place of $C\gamma_5$. It carries the vector index $k$ in addition to the Dirac index $\alpha$, and no projection onto spin 3/2 is applied. $C\gamma_k$ commutes with $\gamma_4$ and is imaginary for $k=1,3$. The source operator $\bar H'_{k',\alpha'}$ is therefore Equation (2.3.2) with a color-spin factor that contains the complex conjugate of the matrix:

$$\chi_{k',\alpha'}(\xi'_1,\xi'_2,\xi'_3)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_{k'})^{*}_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'} \tag{2.3.4}$$

$C\gamma_k$ is symmetric, so exchanging the first two flavors of a term does not change the term.

A meson with the slots $(f_1,f_2)$ has the sink operator

$$H(x)=\sum_{a}\;\sum_{\alpha,\beta}\bar{\hat f}_2(a,\alpha;x)\,\Gamma_{\alpha\beta}\,f_1(a,\beta;x) \tag{2.3.5}$$

with $\Gamma=\gamma_5$ for a pseudoscalar meson and $\Gamma=\gamma_k$ for a vector meson. Its source operator is $-H^{\dagger}$ with $\Gamma'$ in the place of $\Gamma$ and with the fields at the source[^conj-meson]:

[^conj-meson]: The conjugate $H^{\dagger}$ is $-\bar f_1\,\Gamma\,\hat f_2$ because $\gamma_5$ and $\gamma_k$ are Hermitian and anticommute with $\gamma_4$, and the source operator of the code has no such sign.

$$\bar H'=\sum_{\xi'_1,\xi'_2}\chi(\xi'_1,\xi'_2)\;\bar f_1(\xi'_1)\,\hat f_2(\xi'_2),\qquad\chi(\xi'_1,\xi'_2)=\delta_{a'_1a'_2}\,(\Gamma')_{\alpha'_1\alpha'_2} \tag{2.3.6}$$

Here $\Gamma'=\gamma_5$ for a pseudoscalar meson. For a vector meson, $\Gamma'=\gamma_{k'}$, and $\bar H'$ and $\chi$ carry the source spin $k'$.

$\chi$ is the color-spin factor of the source operator. `chi_nonzeros(kind, i_spin)` returns its non-zero elements, each as the packed indices of its arguments and a value (`include/General/Chi.hxx:53-113`). A baryon of either kind has 24 non-zero elements and a meson has 12.

### 2.4 The block: `slots` and `n`

The block of a baryon $H$ with the slots $(f_1,f_2,f_3)$ is

$$\mathcal B^{H}_{\alpha}(x;\xi'_1,\xi'_2,\xi'_3)=n_H\,\bigl\langle H_\alpha(x)\,\bar f_3(\xi'_3)\,\bar f_2(\xi'_2)\,\bar f_1(\xi'_1)\bigr\rangle_F \tag{2.4.1}$$

For a decuplet-type baryon, $H_{k,\alpha}$ and $\mathcal B^{H}_{k,\alpha}$ stand in the place of $H_\alpha$ and $\mathcal B^{H}_\alpha$.

The block of a meson $H$ with the slots $(f_1,f_2)$ is

$$\mathcal B^{H}(x;\xi'_1,\xi'_2)=n_H\,\bigl\langle H(x)\,\bar f_1(\xi'_1)\,\hat f_2(\xi'_2)\bigr\rangle_F \tag{2.4.2}$$

The source fields stand in the same order as in the source operators of Equation (2.3.2) and Equation (2.3.6). The slot $i$ is the $i$-th source index of the block: $\xi'_i$ is the source index of a propagator of the flavor $f_i$, or of the flavor $\hat f_i$ for an antiquark slot. The contraction contains every pairing of the source fields with the fields of $H$, also when several slots have the same flavor.

An entry of the catalog describes the block that hadron_force makes for the hadron. `slots` gives the order of the source indices of that block, and `n` gives its normalization for the operator $H$ of `terms`.

$G_H$ is the group of the permutations $\sigma$ of the slots of $H$ with $f_{\sigma(i)}=f_i$ for every slot $i$, and $\lvert G_H\rvert$ is the number of its elements (`include/General/Hadron.hxx:58-59`). For the slots (u, d, u), $G_H$ contains the identity and the exchange of the slots 1 and 3.

### 2.5 From the block of hadron_force to an entry

All hadrons are in the file `include/General/HadronCatalog.hxx`. The arguments `slots`, `n` and `terms` of an entry follow from the function of hadron_force that makes the block. This section shows it for a few entries.

hadron_force makes the block of the proton with `PlusEq_Proton_snk`. With the slots (u, d, u), that block is Equation (2.4.1) with the prefactor $+1/2$ and the operator of the term `{ +1.0, {u, d, u} }`. This is the entry `Proton` of Section 2.2, with $n_H=+1/2$ and $\lvert G_H\rvert=2$.

The entries `Neutron` and `LambdaC` are:

```
inline const Hadron Neutron = Hadron::baryon("Neutron", "Neut_", {d, u, d}, -0.5,
    { { -1.0, {d, u, d} } });
inline const Hadron LambdaC = Hadron::baryon("LambdaC", "LambC", {c, d, u}, +1.0,
    { { +1.0/sqrt6, {c, d, u} }, { +1.0/sqrt6, {u, c, d} }, { -2.0/sqrt6, {d, u, c} } });
```

hadron_force makes the block of the neutron with the call that makes the block of the proton, with one propagator for `u` and `d`. With the slots (d, u, d), that block is Equation (2.4.1) with the prefactor $+1/2$ and the operator of the term `{ +1.0, {d, u, d} }`. The neutron operator of the catalog has the opposite sign, so $n_H=-1/2$. This operator is equal to the operator of the term `{ +1.0, {u, d, d} }`.

hadron_force makes the block of `LambdaC` with `PlusEq_Lamb_uds_snk`. The slots (c, d, u) have three different flavors, so $\lvert G_H\rvert=1$. The operator has three terms, and Equation (2.3.2) is

$$\begin{aligned}\bar H'_{\alpha'}=\frac{1}{\sqrt6}\sum_{\xi'_1,\xi'_2,\xi'_3}\chi_{\alpha'}(\xi'_1,\xi'_2,\xi'_3)\,\Bigl[&\bar u(\xi'_3)\,\bar d(\xi'_2)\,\bar c(\xi'_1)+\bar d(\xi'_3)\,\bar c(\xi'_2)\,\bar u(\xi'_1)\\&-2\,\bar c(\xi'_3)\,\bar u(\xi'_2)\,\bar d(\xi'_1)\Bigr]\end{aligned} \tag{2.5.1}$$

The three products belong to the three terms in the order of the entry.

The decuplet-type baryon `SigmaCSPP` is the $\Sigma_c^{*++}$:

```
inline const Hadron SigmaCSPP = Hadron::baryon_dec("SigmaCSPP", "ScSPP", {u, u, c}, +0.5,
    { { +1.0/sqrt3, {u, u, c} }, { +2.0/sqrt3, {u, c, u} } });
```

hadron_force makes the blocks of the decuplet baryons with `PlusEq_SigmaSZ_snk`. The entry describes the block that this function makes with the propagators of `u`, `u` and `c` and with $\sqrt2/2$ as its last argument, the value in `diag_snk_SigmaS_sub`. With the slots (u, u, c), that block is Equation (2.4.1) with the prefactor $+1/2$ and the operator of the two terms, so $n_H=+1/2$ and $\lvert G_H\rvert=2$. At commit `7e63201`, hadron_force has no call of the function for this baryon.

hadron_force makes the block of a pseudoscalar meson with `PlusEq_Mqbarq_snk` and the block of a vector meson with `PlusEq_MqbarGmuMq_snk`. With the operator of Equation (2.3.5), both have $n_H=1$. The entry `Dbar0` of Section 2.2 has the slots (u, cbar), so Equation (2.3.5) has the fields $\bar c$ and $u$, and Equation (2.3.6) has the fields $\bar u$ and $c$.

### 2.6 `Hadron::validate()`

`validate()` throws `std::invalid_argument` at the first of these conditions that fails (`include/General/Hadron.hxx:61-78`):

1. `abbr` has five characters.
2. A baryon has three quark slots. A meson has a quark slot followed by an antiquark slot.
3. A baryon has at least one term.
4. The flavors of every term are a rearrangement of the slots.
5. `n` is not zero.

The program calls it for the four hadrons of every row of the channel table before it generates a list (Section 5.4).

## Chapter 3: The coefficient

### 3.1 The coefficient $\mathcal C_{\lambda'}$ and the loop list

A channel has the sink hadrons $(H_1,H_2)$ and the source hadrons $(H'_1,H'_2)$. $m_h$ is the number of slots of $H_h$, and $n_q=m_1+m_2$. In every row of the channel table, $H'_h$ and $H_h$ are both baryons or both mesons, so the operator of $H'_h$ has $m_h$ fields as well. The slots of the pair are numbered from 1 to $n_q$: the slots $(f_1,\dots,f_{m_1})$ of $H_1$ are followed by the slots $(f_{m_1+1},\dots,f_{n_q})$ of $H_2$ (`include/General/TwoHadron.hxx:24-29`).

The source operator of the pair is

$$\bar O'_{\lambda'}=\bar H'_{2,\lambda'_2}\;\bar H'_{1,\lambda'_1},\qquad\lambda'=(\lambda'_1,\lambda'_2) \tag{3.1.1}$$

where $\bar H'_{h,\lambda'_h}$ is the source operator of $H'_h$ (Section 2.3). $\lambda'_h$ is its source spin: $\alpha'$ for a spin-1/2 baryon, $(\alpha',k')$ for a decuplet-type baryon, $k'$ for a vector meson, and absent for a pseudoscalar meson. The coefficient $\mathcal C_{\lambda'}$ satisfies

$$\bigl\langle H_1(x)\,H_2(y)\;\bar O'_{\lambda'}\bigr\rangle_F=\sum_{\xi'_1,\dots,\xi'_{n_q}}\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})\;\mathcal B^{H_1}(x;\xi'_1,\dots,\xi'_{m_1})\;\mathcal B^{H_2}(y;\xi'_{m_1+1},\dots,\xi'_{n_q}) \tag{3.1.2}$$

The spin indices of the sink are not written. A loop list is the list of the non-zero elements of $\mathcal C_{\lambda'}$ for one $\lambda'$. An element is a set of indices $(\xi'_1,\dots,\xi'_{n_q})$ with the value of $\mathcal C_{\lambda'}$. Equation (3.1.2) does not fix $\mathcal C_{\lambda'}$ uniquely (Section 8.4). In this document, $\mathcal C_{\lambda'}$ is the solution of Equation (3.4.2).

### 3.2 The source terms of the pair

A term of the pair is the product of one term of $H'_1$ and one term of $H'_2$. Its coefficient $c$ is the product of the two coefficients. Its flavors $(q_1,\dots,q_{n_q})$ are the flavors of the term of $H'_1$ followed by those of the term of $H'_2$ (`include/General/TwoHadron.hxx:46-57`). Its color-spin factor is the product of the factors of Section 2.3:

$$\chi_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\chi^{H'_1}_{\lambda'_1}(\xi'_1,\dots,\xi'_{m_1})\;\chi^{H'_2}_{\lambda'_2}(\xi'_{m_1+1},\dots,\xi'_{n_q}) \tag{3.2.1}$$

In every term, the field of the flavor $q_j$ carries the index $\xi'_j$. For a baryon and a meson, Equation (3.1.1) is

$$\bar O'_{\lambda'}=\sum_{\rm terms}c\sum_{\xi'_1,\dots,\xi'_5}\chi_{\lambda'}(\xi'_1,\dots,\xi'_5)\;\bar q_4(\xi'_4)\,\hat q_5(\xi'_5)\;\bar q_3(\xi'_3)\,\bar q_2(\xi'_2)\,\bar q_1(\xi'_1) \tag{3.2.2}$$

For two baryons, the fields are $\bar q_6(\xi'_6)\,\bar q_5(\xi'_5)\,\bar q_4(\xi'_4)\,\bar q_3(\xi'_3)\,\bar q_2(\xi'_2)\,\bar q_1(\xi'_1)$. For two mesons, they are $\bar q_3(\xi'_3)\,\hat q_4(\xi'_4)\,\bar q_1(\xi'_1)\,\hat q_2(\xi'_2)$.

### 3.3 The source in the order of the slots: $\tilde\ell$, $P_W$ and $W_{\lambda'}$

The blocks have their source indices in the order of the slots. For a term of the pair, an ordering $\tilde\ell$ is a permutation of $1,\dots,n_q$ with $q_j=f_{\tilde\ell_j}$ for every $j$: the field with the index $\xi'_j$ is a source field of the slot $\tilde\ell_j$. Renaming the summed indices so that the field of the slot $i$ carries $\xi'_i$, and bringing the anticommuting fields into the order of the slots, gives the factor ${\rm sgn}(\tilde\ell)$ and the arguments $\xi'_{\tilde\ell_1},\dots,\xi'_{\tilde\ell_{n_q}}$ of $\chi_{\lambda'}$.

The function $P_W(p)$ of the permutations $p=(p_1,\dots,p_{n_q})$ of $1,\dots,n_q$ collects the orderings and the factors of all terms. With $\delta(p;p')=\prod_{j=1}^{n_q}\delta_{p_j,p'_j}$, it is

$$P_W(p)=\sum_{\rm terms}c\;{\rm sgn}(\tilde\ell)\;\delta(p;\tilde\ell) \tag{3.3.1}$$

The sum runs over the terms that have an ordering, with one ordering $\tilde\ell$ per term. For $p'=(3,1,2,4,5)$, $\delta(p;p')$ is written $\delta(p;31245)$. The sum of these terms with their color-spin factor is

$$W_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_p P_W(p)\;\chi_{\lambda'}(\xi'_{p_1},\dots,\xi'_{p_{n_q}}) \tag{3.3.2}$$

where $p$ runs over all permutations of $1,\dots,n_q$. With it, these terms together have the form of Equation (3.2.2) with a single term: $c=1$, $W_{\lambda'}$ in the place of $\chi_{\lambda'}$, and $f_j$ in the place of $q_j$.

`make_P_W(sink, source)` returns a `P_W`, which lists the permutations $p$ with $P_W(p)\neq0$ and the values $P_W(p)$, as rows `PRow{p, value}` (`include/General/P_W.hxx:16-41`). A permutation without a row has $P_W(p)=0$. There is one row per term that has an ordering: `p[j-1]` is $\tilde\ell_j-1$, because the code counts the slots from 0, and `value` is $c\,{\rm sgn}(\tilde\ell)$. $\tilde\ell$ is the first element of `matching_orderings(sink.slots(), term.flavors_)`, which returns all orderings in lexicographic order (`include/General/Ordering.hxx:21-40`). Two terms with the same flavors $(q_1,\dots,q_{n_q})$ would give two rows with the same $p$; $P_W(p)$ is then the sum of their `value`.

When several slots have the same flavor, a term has several orderings, and $P_W$ depends on which one is taken. In the channel `LambC_DbarZ_Prot__EtaC_`, the slots are (c, d, u, u, cbar), and the source has one term, with $c=1$ and the flavors (u, d, u, c, cbar). The ordering (3, 2, 4, 1, 5), which the code takes, gives $P_W(p)=\delta(p;32415)$. The ordering (4, 2, 3, 1, 5) gives $P_W(p)=-\delta(p;42315)$. Each ordering gives the same $\mathcal C_{\lambda'}$ after the sum over $G$ of Section 3.4.

A term whose flavors are not a rearrangement of the slot flavors has no ordering and gives no row. Such a term does not contribute to Equation (3.1.2), because one of its fields has no sink field of its flavor.

The log and `info.txt` print a row as `%+.4f*{digits}`, with the coefficient `value` and the digits $p_1\cdots p_{n_q}$ (`include/General/P_W.hxx:43-57`). For example, `+0.4082*{31245}` stands for $+0.4082\,\delta(p;31245)$.

### 3.4 Exchanges of slots of equal flavor: $G$, $\kappa$ and $P_{\mathcal C}$

$G$ is the group of the permutations $\pi$ of the $n_q$ slots of the pair with $f_{\pi(i)}=f_i$ for every slot $i$ (`include/General/Ordering.hxx:42-44`). It contains the exchanges of slots of equal flavor inside one hadron and between the two hadrons.

In the product of the two blocks, every source field is contracted with the hadron of its slot. The contraction of $H_1(x)\,H_2(y)$ with the source fields in the order of the slots, where the field of the slot $i$ carries $\xi'_i$, also contains the pairings in which source fields of equal flavor go to other slots. With $\kappa=1/(n_{H_1}\lvert G_{H_1}\rvert\,n_{H_2}\lvert G_{H_2}\rvert)$, this contraction is

$$\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\;\mathcal B^{H_1}(x;\xi'_{\pi(1)},\dots,\xi'_{\pi(m_1)})\;\mathcal B^{H_2}(y;\xi'_{\pi(m_1+1)},\dots,\xi'_{\pi(n_q)}) \tag{3.4.1}$$

Here ${\rm sgn}(\pi)$ is the sign of the reordered fields. Each pairing occurs for $\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert$ elements of $G$, and $\kappa$ removes this number and the prefactors $n_H$ of the two blocks.

The left-hand side of Equation (3.1.2) is the sum over the $\xi'$ of $W_{\lambda'}$ times this expression (Section 3.3). Renaming the summed indices moves the permutation to the arguments of $W_{\lambda'}$, as $\pi^{-1}$, which has the sign of $\pi$ and runs over $G$ as well. The coefficient is therefore

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,W_{\lambda'}(\xi'_{\pi(1)},\dots,\xi'_{\pi(n_q)}) \tag{3.4.2}$$

The function $P_{\mathcal C}(p)$ of the permutations $p$ contains this sum over $G$:

$$\begin{aligned}P_{\mathcal C}(p)&=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,P_W\bigl(\pi^{-1}(p_1),\dots,\pi^{-1}(p_{n_q})\bigr)\\&=\kappa\sum_{\rm terms}\sum_{\pi\in G}c\;{\rm sgn}(\tilde\ell)\,{\rm sgn}(\pi)\;\delta(p;\pi\circ\tilde\ell)\end{aligned} \tag{3.4.3}$$

Here $\pi\circ\tilde\ell$ is the permutation with $(\pi\circ\tilde\ell)_j=\pi(\tilde\ell_j)$. Inserting Equation (3.3.2) into Equation (3.4.2) gives the coefficient in terms of $P_{\mathcal C}$:

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_p P_{\mathcal C}(p)\;\chi_{\lambda'}(\xi'_{p_1},\dots,\xi'_{p_{n_q}}) \tag{3.4.4}$$

$P_W$ and $P_{\mathcal C}$ do not depend on the source spins $\lambda'$. $P_{\mathcal C}$ does not depend on which ordering $\tilde\ell$ is taken: in the example of Section 3.3, both orderings give $P_{\mathcal C}(p)=\delta(p;32415)-\delta(p;42315)$.

`make_P_C(pw, sink)` returns a `P_C`, which lists the permutations $p$ with $P_{\mathcal C}(p)\neq0$ and the values $P_{\mathcal C}(p)$ in the same way (`include/General/P_C.hxx:13-34`). There is one row per row of `pw` and per $\pi$: `p[j-1]` is $\pi(\tilde\ell_j)-1$, and `value` is $\kappa\,c\,{\rm sgn}(\tilde\ell)\,{\rm sgn}(\pi)$. `TwoHadronSink::kappa()` returns $\kappa$ (`include/General/TwoHadron.hxx:30-33`).

### 3.5 The elements of a list: `build_looplist`

`build_looplist(pc, source, i_spin1, i_spin2)` evaluates Equation (3.4.4) for one $\lambda'$ (`include/General/BuildLoopList.hxx:39-85`). The sum over $p$ runs over the rows of `pc`, because $P_{\mathcal C}(p)=0$ for every other $p$. The steps are:

1. For each pair $(e_1,e_2)$ of non-zero elements of $\chi^{H'_1}_{\lambda'_1}$ and $\chi^{H'_2}_{\lambda'_2}$, the packed indices of $e_1$ followed by those of $e_2$ form $\eta=(\eta_1,\dots,\eta_{n_q})$.
2. For each row `PRow{p, value}` of `pc`, the element with $\xi'_{p_j}=\eta_j$ receives `value` times the values of $e_1$ and $e_2$.
3. The contributions to one element are added.

An element whose contributions add up to $\lvert\mathcal C_{\lambda'}\rvert<10^{-12}$ is dropped (`include/General/BuildLoopList.hxx:21`, `:75`). The log and `info.txt` give three numbers for each list (`:23-27`):

| Name | Content |
|---|---|
| `n_dropped` | number of dropped elements; a set of indices without any contribution is not counted |
| `max_abs_dropped` | largest $\lvert\mathcal C_{\lambda'}\rvert$ of the dropped elements |
| `min_abs_kept` | smallest $\lvert\mathcal C_{\lambda'}\rvert$ of the elements of the list |

`generate_looplist` calls `build_looplist` for every pair (`i_spin1`, `i_spin2`), sorts the list and writes it (`include/General/Generate.hxx:121-127`, Section 6.3).

### 3.6 Example: `LambC_DbarZ_LambC_DbarZ`

The row has `LambdaC` and `Dbar0` at the sink and at the source. The slots of the pair are $(f_1,\dots,f_5)=$ (c, d, u, u, cbar), with $n_{H_1}=n_{H_2}=1$ and $\lvert G_{H_1}\rvert=\lvert G_{H_2}\rvert=1$, so $\kappa=1$. $G$ has two elements: the identity and the exchange of the slots 3 and 4, which both have the flavor `u`. The source has three terms, each with ${\rm sgn}(\tilde\ell)=+1$:

| Term | $c$ | $(q_1,\dots,q_5)$ | $\tilde\ell$ |
|---|---|---|---|
| 0 | $+1/\sqrt6$ | (c, d, u, u, cbar) | (1, 2, 3, 4, 5) |
| 1 | $+1/\sqrt6$ | (u, c, d, u, cbar) | (3, 1, 2, 4, 5) |
| 2 | $-2/\sqrt6$ | (d, u, c, u, cbar) | (2, 3, 1, 4, 5) |

The source operator is Equation (3.2.2) with these terms:

$$\begin{aligned}\bar O'_{\alpha'}=\frac{1}{\sqrt6}\sum_{\xi'_1,\dots,\xi'_5}\chi_{\alpha'}(\xi'_1,\dots,\xi'_5)\;\bar u(\xi'_4)\,c(\xi'_5)\,\Bigl[&\bar u(\xi'_3)\,\bar d(\xi'_2)\,\bar c(\xi'_1)+\bar d(\xi'_3)\,\bar c(\xi'_2)\,\bar u(\xi'_1)\\&-2\,\bar c(\xi'_3)\,\bar u(\xi'_2)\,\bar d(\xi'_1)\Bigr]\end{aligned} \tag{3.6.1}$$

$$\chi_{\alpha'}(\xi'_1,\dots,\xi'_5)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_5)_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'}\;\delta_{a'_4a'_5}\,(\gamma_5)_{\alpha'_4\alpha'_5} \tag{3.6.2}$$

Equation (3.3.1) and Equation (3.4.3) give

$$P_W(p)=\frac{1}{\sqrt6}\bigl[\delta(p;12345)+\delta(p;31245)-2\,\delta(p;23145)\bigr] \tag{3.6.3}$$

$$\begin{aligned}P_{\mathcal C}(p)=\frac{1}{\sqrt6}\bigl[&\delta(p;12345)-\delta(p;12435)+\delta(p;31245)-\delta(p;41235)\\&-2\,\delta(p;23145)+2\,\delta(p;24135)\bigr]\end{aligned} \tag{3.6.4}$$

The terms $\delta(p;12435)$, $\delta(p;41235)$ and $\delta(p;24135)$ of $P_{\mathcal C}$ come from the exchange. In them, the `u` field of the source `LambdaC` goes to the slot 4, which is the `u` slot of the sink `Dbar0`.

The source spin is the index $\alpha'$ of `LambdaC`, so the channel has four list files. Section 5.3 shows the log of this channel, and Section 6.4 its `info.txt`.

## Chapter 4: Channel table

### 4.1 The form of a row

A channel is one row of the vector `channels` in `include/General/Channels.hxx`. A row is `{ sink pair, source pair }` or `{ sink pair, source pair, directory name }`. The pairs are made of the hadron constants of the catalog (Chapter 2). Two examples are:

```
{ { Proton,   DM        }, { Proton,   DM        }, "ProtDM____ProtDM___"    },
{ { LambdaC,  Dbar0     }, { SigmaCPP, DM        } },
```

The name $K_{\rm uca}$ of a row is returned by `Channel::uca_name()`. It is the third entry if there is one, and otherwise the four names `abbr` of $H_1$, $H_2$, $H'_1$ and $H'_2$ joined with `_` (`include/General/TwoHadron.hxx:75-78`). The second example has the name `LambC_DbarZ_SgCPP_DM___`. The name selects the row on the command line (Section 5.2), and the lists are written into the directory `loop.<K_uca>.lst`.

The third entry is the directory name that hadron_force reads. hadron_force uses the list of one name for several channels, so the hadrons in a name can differ from the hadrons of the row (Section 4.3). For example, the row with rho rho at the sink and at the source has the name `JpsiJpsi_JpsiJpsi`.

A row must satisfy these conditions:

- Its name differs from the names of all other rows (`include/General/TwoHadron.hxx:92-100`). Two rows may have the same hadrons.
- The flavors of the source are a rearrangement of the slot flavors of the sink (`include/General/Generate.hxx:77-82`).
- Its four hadrons pass `Hadron::validate()` (`include/General/TwoHadron.hxx:79-84`, Section 2.6).

### 4.2 The rows

`./gen_lst_general --list` prints the rows of the table in their order, each with $K_{\rm uca}$, the sink pair and the source pair (Section 5.2).

One list file is written for each pair of source spins. A row therefore has `n_spin1 * n_spin2` list files (`include/General/TwoHadron.hxx:58-59`), where each source hadron contributes the following factor.

| Source hadron | Number of spins |
|---|---|
| spin-1/2 baryon | 4 |
| decuplet-type baryon | 12 |
| pseudoscalar meson | 1 |
| vector meson | 3 |

For example, a row with the source `SigmaCPP` `DstarM` has 12 list files, and a row with the source `SigmaCSPP` `DstarM` has 36.

### 4.3 Channels that share a list

The sink enters a list only through its slot flavors and $\kappa$ (Section 3.4), and flavors enter only through tests of equality (`include/General/Ordering.hxx:21-40`). Two channels therefore have the same list if they have the same $\kappa$, the same `ChiKind` for each source hadron, and slots and source terms that a one-to-one renaming of the flavors turns into each other. hadron_force uses this to read one list for several channels.

For the same source, a sink with a pseudoscalar meson and a sink with the vector meson of the same slots have the same list. For example, hadron_force reads the list `ProtDstarM____ProtDstarM___` for the channel of the row `Prot__DM____Prot__DstM_`. The source is `Proton` `DstarM` in the channel and in the list, and the sinks `Proton` `DM` and `Proton` `DstarM` have the same slots and the same $\kappa$.

Channels with different heavy quarks are related by a renaming of the flavors. For example, hadron_force reads the list `ProtDM____ProtDM___` for the channel with `Proton` `BZ` at the sink and at the source, because `BZ` has the slots (d, bbar) and `DM` has the slots (d, cbar).

hadron_force also reads lists whose source is a linear combination of products of two hadrons. Examples are `Dstar____D___I0` and `Dstar____Dstar_I0`, for the channels $B^{*}B$ and $B^{*}B^{*}$ with isospin 0. `gen_lst_general` does not produce such lists (Section 1.3).

## Chapter 5: Usage

### 5.1 Building

Run `make general` in the root of the repository. The Makefile has these targets (`Makefile:3-29`):

| Target | Action |
|---|---|
| `gen_lst_general` | compiles the generator |
| `test_general` | compiles the tests |
| `general`, `all` | both executables; `make` without a target does the same |
| `check` | builds `test_general` and runs it without options (Section 7.1) |
| `clean_general`, `clean` | removes both executables |

The compiler is `$(CXX)`, set to `g++` (`Makefile:1`). It must support C++17 with `std::filesystem`. No other library is needed (`Makefile:10`).

The target `gen_lst_general` is rebuilt at every call (`Makefile:16`, `:28`) and stores the revision of the code in the macro `GENERAL_GIT_REVISION` (`Makefile:12`, `:17`). The value is the commit hash, the hash with the suffix `-dirty` if a tracked file has changed, or `unknown` outside a git checkout. The program writes it into `info.txt` (Section 6.4).

### 5.2 Command line

```
./gen_lst_general --list
./gen_lst_general <opath> [--overwrite] [K_uca ...]
```

(`progs/gen_lst_general.cxx:20-23`)

- `--list` prints one line per row of the channel table: $K_{\rm uca}$, the two sink hadrons, `<-`, and the two source hadrons (`progs/gen_lst_general.cxx:52-61`).
- `<opath>` is the output directory. It is created if it does not exist (`include/General/Generate.hxx:119`).
- `--overwrite` allows the existing files of a channel to be replaced (Section 6.5). It may stand anywhere after `<opath>` (`progs/gen_lst_general.cxx:71-80`).
- `K_uca ...` selects rows by name and generates them in the order of the names. Without names, all rows are generated in the order of the table (`progs/gen_lst_general.cxx:82-94`).

For example, `./gen_lst_general out LambC_DbarZ_LambC_DbarZ` writes the four list files and the `info.txt` of one channel into `out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/`.

### 5.3 The log

`generate_looplist` generates one channel and writes its log to standard output. Every line begins with `[<K_uca>]` (`include/General/Generate.hxx:58`). The log of `LambC_DbarZ_LambC_DbarZ`, the channel of Section 3.6, begins as follows. Long lines are broken here; a continuation line starts with four spaces. Three more `wrote` lines follow, for `loop_lst.1` to `loop_lst.3`.

```
[LambC_DbarZ_LambC_DbarZ] sink LambdaC Dbar0: f = (c, d, u, u, cbar), n_H1 = 1,
    n_H2 = 1, size_G_H1 = 1, size_G_H2 = 1, kappa = 1
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 0: c = 0.40824829046386307,
    q = (c, d, u, u, cbar)
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 1: c = 0.40824829046386307,
    q = (u, c, d, u, cbar)
[LambC_DbarZ_LambC_DbarZ] source LambdaC Dbar0 term 2: c = -0.81649658092772615,
    q = (d, u, c, u, cbar)
[LambC_DbarZ_LambC_DbarZ] P_W = +0.4082*{12345} +0.4082*{31245} -0.8165*{23145}
[LambC_DbarZ_LambC_DbarZ] P_C rows per source term: 2 2 2 (total 6)
[LambC_DbarZ_LambC_DbarZ] wrote
    out/loop.2b_______.lst/loop.LambC_DbarZ_LambC_DbarZ.lst/spinor_rela/perm_full/loop_lst.0:
    n_entries = 1056, n_dropped = 186, max_abs_dropped = 0, min_abs_kept = 0.40824829046386307
```

The lines are, in this order:

1. `sink`: the slot flavors $f$, $n_{H_1}$, $n_{H_2}$, $\lvert G_{H_1}\rvert$, $\lvert G_{H_2}\rvert$ and $\kappa$ (`include/General/Generate.hxx:61-63`).
2. `source ... term <i>`: $c$ and $q$ of one source term, one line per term (`:64-67`).
3. `P_W`: the rows of $P_W$ in the form of Section 3.3 (`:68-69`).
4. `P_C rows per source term`: the number of rows of $P_{\mathcal C}$ that come from each source term, and their total (`:72-75`).
5. `removed <path>`: only when `--overwrite` removes an existing `info.txt` (`:114-117`).
6. `wrote <path>`: one line per list file, with the number of elements `n_entries` and the statistics `n_dropped`, `max_abs_dropped` and `min_abs_kept` of Section 3.5; `none` stands for a missing value (`:129-131`).

After all channels, the program prints `gen_lst_general: <k> channels succeeded, <m> failed` and one line `FAILED <K_uca>: <exception type>: <message>` per failed channel (`progs/gen_lst_general.cxx:119-120`).

### 5.4 Stop conditions and exit codes

The exit code is 0 if `--list` succeeded or every selected channel was generated, and 1 in all cases of the two tables below (`progs/gen_lst_general.cxx:60`, `:121`).

The following conditions stop the program before any channel is generated. They are checked in this order, and the output goes to standard error. The channel table is checked also for `--list`.

| Condition | Output | Lines |
|---|---|---|
| no argument | the usage text, which has the two forms of Section 5.2 | `progs/gen_lst_general.cxx:32-35` |
| a hadron of a row fails `validate()` | `gen_lst_general: invalid row in the channel table: <message>`, with the message of `validate()` (Section 2.6) | `:37-42` |
| two rows have the same $K_{\rm uca}$ | `gen_lst_general: names used by more than one row of the channel table: <names>` | `:43-49` |
| an argument after `--list`; a first argument that begins with `--` and is not `--list`; a later argument that begins with `--` and is not `--overwrite` | the usage text | `:53-56`, `:62-65`, `:75-77` |
| a name is not in the table | `gen_lst_general: not in the channel table: <names>`, followed by all names of the table | `:95-101` |

The following conditions stop only the channel in which they occur, and the program continues with the next selected channel. The program catches `std::invalid_argument`, `std::out_of_range` and `std::runtime_error`; an exception of another type ends the whole program (`progs/gen_lst_general.cxx:106-117`).

| Condition | Exception and message | Lines |
|---|---|---|
| $P_{\mathcal C}$ has no row: no source term is a rearrangement of the sink slots | `std::invalid_argument`: `generate_looplist: <K_uca>: P_C is empty; sink flavors f = (<f>), source term flavors q = (<q>) ...` | `include/General/Generate.hxx:77-82` |
| two pairs of source spins give the same file name | `std::invalid_argument`: `generate_looplist: <K_uca>: several source spin pairs map to one list file: <path> <- (<spin>, <spin>) ...;` | `:86-103` |
| a list file or `info.txt` of the channel exists, and `--overwrite` is not given | `std::runtime_error`: `generate_looplist: <K_uca>: output files exist and overwrite is not set: <paths>` | `:104-112` |
| a non-zero element of a color-spin factor $\chi$ has a wrong number of packed indices | `std::invalid_argument`: `build_looplist: hadron <name> has <m> slots, but an element of its coefficient for i_spin=<i> has <k> entries` | `include/General/BuildLoopList.hxx:45-55` |
| a list file cannot be opened, written or renamed | `std::runtime_error`: `save_hal: cannot open ...`, `save_hal: writing ... failed` or `save_hal: renaming ... failed: <reason>` | `include/General/HalFormat.hxx:111-119` |
| `info.txt.tmp` cannot be opened or written | `std::runtime_error`: `generate_looplist: cannot open <path>` or `generate_looplist: writing <path> failed` | `include/General/Generate.hxx:166-170` |
| the existence of a path cannot be determined, `info.txt` cannot be removed, a directory cannot be created, or `info.txt.tmp` cannot be renamed | an exception of `std::filesystem`, reported as `std::runtime_error` | `include/General/Generate.hxx:108`, `:114-115`, `:119`, `:172` |

The first three conditions are checked before any file or directory is removed or created, so a channel that stops at one of them leaves the output directory unchanged. A later failure leaves an incomplete channel directory (Section 6.5). The second and the fourth condition cannot occur with the four values of `ChiKind`; they matter for a new kind (Section 8.3).

## Chapter 6: Output

### 6.1 Directory layout

For one channel, `generate_looplist` writes these files (`include/General/ListPath.hxx:20-31`, `include/General/Generate.hxx:84-85`):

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

hadron_force opens the file `./<rfile_uca>/<src_op_str>/<perm_dir>/loop_lst.<src_spin_str>`. Here `src_op_str` is `spinor_rela` for the relativistic source, and `perm_dir` is `perm_full`. Give as `<opath>` the directory that hadron_force reads as `./loop.lst` (`include/General/ListPath.hxx:20`). The value of `rfile_uca` for a channel is then `loop.lst/loop.2b_______.lst/loop.<K_uca>.lst`.

### 6.2 File names

`spin_str(source, i_spin1, i_spin2)` gives the digits after `loop_lst.` (`include/General/ListPath.hxx:12-18`). A spin-1/2 baryon has the spinor digit $\alpha'$, a decuplet-type baryon has the spinor digit $\alpha'$ and the vector digit $k'$, a vector meson has the vector digit $k'-1$, and a pseudoscalar meson has no digit (`include/General/Chi.hxx:115-125`). The spinor digits of $H'_1$ and $H'_2$ come first, followed by their vector digits. A source without any digit has `spin_str` `0`.

| Source | `i_spin1`, `i_spin2` | `spin_str` |
|---|---|---|
| Proton Neutron | 1, 3 | `13` |
| rho rho | 0, 2 | `02` |
| LambdaC Dstarbar0 | 3, 1 | `31` |
| SigmaCSPP DstarM | 4, 2 | `022` |
| pi pi | 0, 0 | `0` |

The digits `src_spin_str` of hadron_force have the same order, and the digit of a vector meson has the same value $k'-1$. For the source types `BB_DecDec` and `BB_DecOct`, the digit of a decuplet baryon is its vector index 0, 1, 2 plus 1, which is $k'$. For a source with a decuplet baryon and a meson, hadron_force has no digits at commit `7e63201` (Section 8.3).

### 6.3 Byte layout of a list file

`hal_bytes` builds the content of one list file (`include/General/HalFormat.hxx:71-102`). All numbers are big-endian on every machine (`:46-47`).

| Offset (bytes) | Size (bytes) | Content |
|---|---|---|
| 0 | 4 | $n_q$, unsigned 32-bit |
| 4 | 8 | number of elements $N$, unsigned 64-bit |
| 12 | 4 | checksum of the index bytes |
| 16 | 4 | checksum of the coefficient bytes |
| 20 | $n_q N$ | packed indices of $\xi'_1,\dots,\xi'_{n_q}$ of each element (Section 2.1), one byte each, element by element |
| $20+n_qN$ | $16N$ | real part and imaginary part of each coefficient, IEEE-754 doubles |

The elements are in ascending order of their packed indices, with the last index as the most significant one (`include/General/Generate.hxx:125`, `include/Core/LoopList.hxx:195-219`). The file size is $20+(n_q+16)N$ bytes. A list without elements is written as a file of 20 bytes. This happens for the four files of `Prot__Prot__Prot__Prot_` with equal source spins (`progs/test_general.cxx:413`).

The checksum `crc1` has the parameters of CRC-32/BZIP2: polynomial `0x04C11DB7`, initial value `0xFFFFFFFF`, most significant bit first, all bits inverted at the end (`include/General/HalFormat.hxx:25-44`). hadron_force compares both checksums when it reads a list.

`load_hal` reads a list file into a `LoopList`. It throws `std::runtime_error` if the file cannot be read, or if its size or a checksum disagrees with the header (`include/General/HalFormat.hxx:123-176`).

### 6.4 `info.txt`

`info.txt` records the inputs and the results of one channel, one `key = value` per line (`include/General/Generate.hxx:134-161`):

| Key | Value |
|---|---|
| `list_form` | `full`: the list has every non-zero element of $\mathcal C_{\lambda'}$ |
| `uca_name` | $K_{\rm uca}$ |
| `sink`, `source` | names of the two hadrons |
| `slots` | slot flavors $f$ |
| `n_H1`, `n_H2`, `size_G_H1`, `size_G_H2`, `kappa` | $n_{H_1}$, $n_{H_2}$, $\lvert G_{H_1}\rvert$, $\lvert G_{H_2}\rvert$, $\kappa$ |
| `source_term` | one line per source term: $c$ and $q$ |
| `P_W` | the rows of $P_W$ on one line, in the form of Section 3.3 |
| `P_C` | one line per row of $P_{\mathcal C}$, in the same form |
| `file` | one line per list file: file name, the two source spins, `n_entries`, `n_dropped`, `max_abs_dropped`, `min_abs_kept`, and the two checksums of the header in hexadecimal digits |
| `revision` | the revision of the code (Section 5.1) |
| `compiler` | the macro `__VERSION__` of the compiler |
| `created` | local time of the run |

The source spins are written as `alp=<alpha'>`, `alp=<alpha'>,k=<k'>`, `gamma_5` or `gamma_<k'>` (`include/General/Chi.hxx:127-137`). Floating-point values have 17 significant digits (`include/General/Generate.hxx:43-47`), except the coefficients of `P_W` and `P_C`, which are rounded to four decimals (`include/General/P_W.hxx:48`).

The `info.txt` of `LambC_DbarZ_LambC_DbarZ` is as follows. Here the first `file` line is broken into two lines, and `...` stands for the three other `file` lines.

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
P_W = +0.4082*{12345} +0.4082*{31245} -0.8165*{23145}
P_C = +0.4082*{12345}
P_C = -0.4082*{12435}
P_C = +0.4082*{31245}
P_C = -0.4082*{41235}
P_C = -0.8165*{23145}
P_C = +0.8165*{24135}
file = loop_lst.0 alp=0 gamma_5 n_entries=1056 n_dropped=186 max_abs_dropped=0
    min_abs_kept=0.40824829046386307 crc_idx=13C11413 crc_coeff=6C0624C9
...
revision = 4380fcb718487aaa518a1feb83cb987c65445831
compiler = Apple LLVM 21.0.0 (clang-2100.5.3.3)
created = 2027-01-01T22:46:50+0900
```

### 6.5 Order of writing and `--overwrite`

`generate_looplist` writes the files of a channel in this order:

1. With `--overwrite`, it removes an existing `info.txt` (`include/General/Generate.hxx:113-117`).
2. It writes each list file to `<path>.tmp` and renames it to `<path>` (`include/General/HalFormat.hxx:104-121`). An existing file is replaced.
3. It writes `info.txt` in the same way (`include/General/Generate.hxx:163-172`).

A file with its final name is therefore complete, and a channel directory without `info.txt` belongs to an incomplete run. Such a directory can contain a `.tmp` file of a failed write. Files in the channel directory that the run does not write are kept.

## Chapter 7: Tests

### 7.1 Running the tests

| Command | Action |
|---|---|
| `make check` | builds `test_general` and runs all tests that need no reference lists (`Makefile:22-23`) |
| `./test_general --legacy-dir <dir>` | also compares with lists of the earlier generator `gen_lst` (Section 7.3) |
| `./test_general --hf-dir <dir>` | also compares with lists of hadron_force (Section 7.3) |
| `./test_general --write-small-list <dir>` | runs no test; writes one small list into the existing directory `<dir>`, as `small.bin` in the format of `gen_lst` and as `small.hal` in the format of Section 6.3 (`progs/test_general.cxx:888-892`) |

The options `--legacy-dir` and `--hf-dir` may be combined (`progs/test_general.cxx:1030-1042`). Each test prints `PASS <name>`, `FAIL <name> (<k> checks failed)` or `SKIP <name> (no <option>)`, and a failed check prints its line and condition (`:35-42`, `:73-79`, `:898-905`). The exit code is 0 if no test failed, 1 if a test failed, and 2 for a wrong command line (`:1038-1040`, `:1082`).

### 7.2 What the tests check

| Tests | Content |
|---|---|
| `sgn`, `enumerate_G`, `matching_orderings` | signs, the sizes of $G$ and orderings for fixed inputs |
| `chi_counts`, `chi_elements`, `chi_elements_baryon_Cgk`, `chi_spin_labels` | the non-zero elements of $\chi$, and the digits and texts of the source spins |
| `C_gamma_k_tables` | $C\gamma_5$ and $C\gamma_k$ against the products of Section 2.1 |
| `catalog`, `hadron_validate`, `hadron_validate_no_terms`, `bottom_catalog` | fields of catalog entries; `validate()` for every row, and for invalid hadrons |
| `kappa_and_slots`, `uca_names` | $\kappa$ and the names of selected rows; that no name occurs twice in the table |
| `P_W`, `P_C_hidden_charm`, `P_C_SigmaCS`, `bottom_channels` | $P_W$ and $P_{\mathcal C}$ of selected hidden-charm channels; $P_{\mathcal C}$ of bottom channels of hadron_force, and their lists against those of the rows whose lists hadron_force reads for them (`progs/test_general.cxx:594-614`) |
| `element_counts`, `build_stats`, `build_cd_length` | numbers of written and dropped elements of selected lists; the check of the number of packed indices |
| `sparse_against_dense` | the list of every row against the direct evaluation of Equation (3.4.4) at all $12^{n_q}$ values of $\xi'$; for $n_q=6$ only for two pairs of source spins |
| `crc1`, `hal_bytes`, `hal_roundtrip`, `hal_corrupted` | checksum and byte layout; writing and reading back; rejection of damaged files |
| `duplicate_paths`, `spin_str_and_paths`, and the five tests `generate_...` | file names, `info.txt`, and the behaviour of Section 5.4 and Section 6.5 |
| `against_legacy_files`, `against_hadron_force_files`, `bottom_against_hadron_force_files` | whole lists against the reference lists of Section 7.3 |

Three tests cover a new row of the channel table without a change of the tests (`progs/test_general.cxx:219`, `:261`, `:535-555`). `catalog` calls `validate()`, and `uca_names` checks that no name occurs twice. `sparse_against_dense` uses the same $P_{\mathcal C}$ for both sides of the comparison (`:501`, `:511`, `:521`), so it tests how `build_looplist` assembles the list from $P_{\mathcal C}$. The values of $n_H$, the operator terms, $\kappa$, $P_W$ and $P_{\mathcal C}$ of a new row are not tested.

### 7.3 Reference lists

The three reference tests compare lists element by element, with a tolerance of $10^{-12}$ on each coefficient (`progs/test_general.cxx:571-582`, `:918-926`). None of the reference lists has a decuplet-type baryon at the source.

`against_legacy_files` reads the 52 files that `gen_lst` writes for six channels (`progs/test_general.cxx:928-955`). `gen_lst` is the earlier generator of this repository and exists in commit `e698fc9`. The script `progs/make_legacy_reference.sh` builds it from that commit and runs it:

```
CXX=<compiler> BOOST_INC=<boost> bash progs/make_legacy_reference.sh <dir>
./test_general --legacy-dir <dir>
```

- `CXX` is a compiler that supports OpenMP; the default is `g++` (`progs/make_legacy_reference.sh:9`, `:43`).
- `BOOST_INC` is the directory that contains `boost/`. It is needed if the compiler does not find the boost headers on its default path (`:10-11`).
- `<dir>` must be absent or empty (`:22-25`).

The script works in a temporary `git worktree`, which it removes on exit (`:27-39`).

`against_hadron_force_files` and `bottom_against_hadron_force_files` read lists that are shipped with hadron_force (`progs/test_general.cxx:958-976`, `:1002-1023`). Give `--hf-dir` the path of the directory `loop.lst.BM` of hadron_force. The tests read these channel directories below its subdirectory `loop.2b_______.lst`:

- `loop.ProtDM____ProtDM.lst` and `loop.JpsiJpsi_JpsiJpsi.lst`. The first one is compared with the row `ProtDM____ProtDM___`, in the files `loop_lst.0` and `loop_lst.1`.
- `loop.ProtEtaC_ProtEtaC.lst` and `loop.ProtJpsi_ProtJpsi.lst`. These lists keep one element of each pair of elements that are related by the exchange of the two `u` slots of `Proton`, with twice the coefficient. The test restores the full list before the comparison (`:978-1000`, `:1021`). Of `loop.ProtEtaC_ProtEtaC.lst`, it reads the files `loop_lst.0` and `loop_lst.1`.
- `loop.EtaC_____EtaC____.lst` and `loop.Dsstar____Ds___.lst`.

The directory `loop.NeutDbarZ____ProtDM.lst` of `loop.lst.BM` is not compared. Its lists differ from the generated lists by the exchange of $\xi'_1$ and $\xi'_2$.

## Chapter 8: Extending the code

### 8.1 Adding a hadron

1. Find the function of hadron_force that makes the block of the hadron, and write the block in the form of Equation (2.4.1) or Equation (2.4.2). The order of its source indices gives `slots`, its normalization gives `n`, and its operator gives `terms`. The entries of Section 2.5 are the pattern for a block made by one of the functions named there. The propagator arguments have, in their order, the flavors $f_1$, $f_2$ for `PlusEq_Proton_snk`, the flavors $f_3$, $f_2$, $f_1$ for `PlusEq_Lamb_uds_snk`, the flavors $f_1$, $f_2$, $f_3$ for `PlusEq_SigmaSZ_snk`, and the flavors $f_1$, $\hat f_2$ for `PlusEq_Mqbarq_snk` and `PlusEq_MqbarGmuMq_snk`.
2. Add the constant to `include/General/HadronCatalog.hxx`. A new flavor needs an enumerator, a constant and an entry of `flavor_names` in `include/General/Flavor.hxx`, with the entries of `flavor_names` in the order of the enumerators. The `static_assert` there names the last enumerator. A new antiquark flavor also needs a line in `is_antiquark` (`include/General/Flavor.hxx:9-25`).
3. Use the hadron in a row of the channel table (Section 8.2).
4. Run `make general` and `make check`. The tests do not compare `slots`, `n` and `terms` with hadron_force (Section 7.2).

### 8.2 Adding a channel

If the hadrons are in the catalog, `include/General/Channels.hxx` is the only file of this repository to edit.

1. Check whether the channel shares the list of an existing row (Section 4.3). If hadron_force reads that list for the channel, no new row is needed.
2. Add a row `{ { H1, H2 }, { H1p, H2p } }` to `channels` in `include/General/Channels.hxx`, with constants of the catalog. Add the third entry only if hadron_force reads a directory name that differs from the joined names `abbr` (Section 4.1).
3. Make sure that the hadron_force class that reads the list passes the first $m_1$ indices of an element to the block of $H_1$ and the others to the block of $H_2$. The order of the source arguments of each block must agree with the slot order of the catalog (Section 2.4).
4. Run `make general` and `make check`. Section 7.2 states what the tests cover for a new row.
5. Run `./gen_lst_general <opath> <K_uca>`.

### 8.3 Adding a kind of hadron operator

A hadron whose source operator is not described by one of the four values of `ChiKind` needs these changes:

| File | Change |
|---|---|
| `include/General/Chi.hxx` | a new value of `ChiKind`, and a branch for it in `chi_n_spin`, `chi_nonzeros`, `chi_spin_digits` and `chi_spin_text` (`include/General/Chi.hxx:34-137`) |
| `include/Core/Invariants.hxx` | the matrix of the source operator, if it is not in the enumeration `Invariants::Gamma` (`include/Core/Invariants.hxx:11-24`) |
| `include/General/Hadron.hxx` | a factory function that sets the new `ChiKind`; `Hadron::baryon` always sets `baryon_Cg5`, and `Hadron::baryon_dec` always sets `baryon_Cgk` (`include/General/Hadron.hxx:29-38`) |
| `include/General/HadronCatalog.hxx`, `include/General/Channels.hxx` | the hadrons and the rows |
| `progs/test_general.cxx` | tests for the new kind, and a branch in `legacy_digit` (`progs/test_general.cxx:908-916`) |

The four functions decide the number of values of `i_spin` and their meaning, the color-spin factor $\chi$, and the digits of the file name. In the rest of the code, `i_spin` is a loop counter (`include/General/Generate.hxx:87-89`, `:121-122`), and `build_looplist` uses only the list of non-zero elements of each factor of $\chi$ (`include/General/BuildLoopList.hxx:40-41`).

A missing branch in one of the four functions gives `std::logic_error` (`include/General/Chi.hxx:34-137`), and an `i_spin` out of range gives `std::out_of_range` (`:45-51`). Section 5.4 lists the checks of the number of packed indices and of the file names.

For decuplet-type baryons, the following points are open:

- a projection onto spin 3/2 in the list. The code writes one list for each pair $(\alpha',k')$ of the unprojected source operator;
- the reading of the lists in hadron_force at commit `7e63201`. Its reading function stops with an error for the source types `BB_DecMv` and `BB_DecMps`. For `BB_DecOct` and `BB_DecDec`, it continues without filling the index table;
- reference lists for the tests (Section 7.3).

### 8.4 The compressed form of a list

The code writes the full form of a list (Section 6.4). The lists of `Prot__Neut__Prot__Neut_`, `ProtEtaC_ProtEtaC` and `ProtJpsi_ProtJpsi` in the directory `loop.lst.BM` of hadron_force have a compressed form, under the same directory name `perm_full`.

Let $g$ run over $G_{H_1}\times G_{H_2}$, acting on the slots. The compressed list keeps one element $\xi'^{\,\rm rep}$ from each set of elements that are mapped onto each other by these $g$. Its coefficient is $\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert\,\mathcal C_{\lambda'}(\xi'^{\,\rm rep})$. The full list is recovered from a compressed list $\mathcal L$ by antisymmetrization, with $\mathcal L(\xi')=0$ if $\xi'$ is not in the list:

$$\mathcal A[\mathcal L](\xi'_1,\dots,\xi'_{n_q})=\frac{1}{\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert}\sum_{g\in G_{H_1}\times G_{H_2}}{\rm sgn}(g)\,\mathcal L(\xi'_{g(1)},\dots,\xi'_{g(n_q)}) \tag{8.4.1}$$

The function `antisymmetrized` of the tests evaluates Equation (8.4.1) (`progs/test_general.cxx:981-1000`).

The compressed list gives the same correlation function as the full list if the product of the sink blocks changes by the factor ${\rm sgn}(g)$ under every $g$. If $\lvert G_H\rvert=1$ for both sink hadrons, the only $g$ is the identity. A block made by `PlusEq_Proton_snk` changes sign when the source indices of the slots 1 and 3 are exchanged.

To write this form, the list returned by `build_looplist` can be compressed before it is sorted and saved in `generate_looplist` (`include/General/Generate.hxx:123-127`). `Hadron::G()` returns the elements of $G_H$ (`include/General/Hadron.hxx:58`). The following points are open:

- the choice of $\xi'^{\,\rm rep}$ in each set;
- a check, before the compression, that $\mathcal C_{\lambda'}$ changes by ${\rm sgn}(g)$ under every $g$;
- the sign change under $g$ of blocks that another function of hadron_force makes;
- the command-line option that selects the form, and the value of `list_form` in `info.txt` (`include/General/Generate.hxx:135`).
