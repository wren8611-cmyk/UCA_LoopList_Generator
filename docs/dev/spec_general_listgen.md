# 一般 loop list 生成コードの設計

- 作成日: 2026-12-19(同日に第 4 版へ改訂)
- 対象: repo `UCA_LoopList_Generator` の branch `general-listgen`(起点は commit `e698fc9`)
- 状態: 承認待ち
- 置き場所: `docs/dev/spec_general_listgen.md`。完成時に消す(12 節)

改訂の履歴は次のとおりである。

- 第 2 版: 記号と呼び方を、ノート、既存のコード、hadron_force 説明書に合わせた。$n_H$ を catalog の入力にした。
- 第 3 版: spin 3/2 の baryon を、今回作る範囲から外した。出力のディレクトリとファイル名を hadron_force に合わせた。説明書を最終の成果物にした。既存の `gen_lst` の 52 ファイルと照合した。
- 第 4 版: ファイルの形式を HAL QCD 形式に決めた(8.5 節)。`Neutron` の operator と $n_H$、3 個の略号を確定した(6.3 節)。この文書と、式の確認用のスクリプトの置き場所を決めた(12.2 節)。loop list の圧縮版を後で足せる形を加えた(10.5 節)。

## 0. この文書について

### 0.1 記述の種別

| 印 | 意味 |
|---|---|
| [決定] | ユーザーが 2026-12-19 の会話で決めた事項 |
| [提案] | Claude の案。ユーザーは未承認。14.2 節に一覧を置く |
| [未定] | ユーザーの回答が要る事項。14.1 節に一覧を置く |
| [確認] | 2026-12-19 にスクリプトかコマンドを実行して確かめた内容。条件は 9.2 節から 9.4 節に書く |
| (資料の名前と節) | その資料に書かれている内容 |

印の無い文は、定義、節の案内、または同じ段落に書いた出所から読み取った内容である。

### 0.2 引く資料

| この文書での呼び名 | 実体 |
|---|---|
| ノート | 解析ノート `hidden_charm_operator_nbs.tex` |
| 既存のコード | この repo の commit `e698fc9` の `include/`、`progs/` |
| hadron_force のコード | `hadron_force/` の git の commit `9a5e622` |
| hadron_force 説明書 | `hadron_force_manual.md` |
| looplist 説明書 | `looplist_manual.md` |
| hadron_force に同梱の loop list | `loop.lst.BM/loop.2b_______.lst/` の 12 個のディレクトリ |

既存のコードを除く 5 つは、この repo に無い。`refs/` は手元だけにあるディレクトリで、commit しない [決定]。

記号と呼び方は、ノート、既存のコード、hadron_force 説明書に合わせる [決定]。`refs/uca_looplist_manual.pdf` は、記号と呼び方の出所にしない [決定]。この文書は、数値の基準にもこの PDF を使わない。

「vertex」という語は、既存のコード(`include/`、`progs/`、`Makefile`、`*.sh`)、ノート、hadron_force 説明書、looplist 説明書のどれにも現れない [確認]。この文書はこの語を使わない。

### 0.3 記号

番号は、ノートに合わせて 1 から始める。コードの添字は 0 から始まる。対応は表の「コードでの名前」の列に書く。`include/General/` の名前は、この設計で新しく作る名前である。

| 記号 | 定義 | 出所 | コードでの名前 |
|---|---|---|---|
| $\xi\equiv(a,\alpha)$ | 色 $a=0,1,2$ と Dirac の添字 $\alpha=0,\dots,3$ の組。プライムの付いた添字は source、付かない添字は sink | ノート Sec. Conventions | `cd = color + nc*dirac`(`QuarkIndices::pack`) |
| $n_q$ | block の積が持つ source の添字 $\xi'_i$ の数。baryon と meson で 5、meson 2 個で 4、baryon 2 個で 6 | 既存のコード | `nq` |
| $H_1$, $H_2$ | sink の 2 個のハドロン。sink の operator は $O=H_1H_2$。source の operator は $\bar O'=\bar H'_2\bar H'_1$ | ノート Sec. Two-body states の $O=BM$、$\bar O=\bar M\bar B$ | `Channel` の sink と source |
| $\mathcal B^{H}$ | ハドロン $H$ の block | ノート Eq. (blkmeaning)、hadron_force 説明書 7.4 節 | |
| slot $i$ | block の積の $i$ 番目の source の添字 $\xi'_i$ の位置。$1\le i\le n_q$。$H_1$ の slot が先に並ぶ | ノート Appendix の step 1 | `LoopList::idx(k)[i-1]` |
| $f_i$ | slot $i$ の flavor。sink の構成子の名前で書く。構成子が antiquark の slot は $\bar c$ のように書き、quark の slot と区別する | ノート Eq. (slotdef) の $(f_1,f_2,f_3;f_4)$ | `Hadron::slots_` |
| $n_H$ | ハドロン $H$ の block の定義に付く因子。式は 5.3 節 | ノート Eq. (slotdef) の $n$ | `Hadron::n_` |
| $n$ | $n=n_{H_1}n_{H_2}$ | ノート Eq. (slotdef) | |
| $c$, $q_i$ | source の operator の 1 つの項の係数と、その項で添字 $\xi'_i$ を持つ場の flavor。書き方は $f_i$ と同じ | ノート Eq. (srcgen)、Appendix の step 2 | `OperatorTerm::coef_`、`OperatorTerm::flavors_` |
| $\ell$, $\tilde\ell$ | $\ell$ は $1,\dots,n_q$ の ordering で、$q_{\ell_i}=f_i$ を満たす。$\tilde\ell$ は $\ell$ の逆 | ノート Eq. (contrgen)、Eq. (relabel) | |
| ${\rm sgn}$ | ordering を permutation と見たときの偶奇。偶なら $+1$、奇なら $-1$ | ノート Eq. (contrgen) | `sign_of` |
| $\lambda'$ | source の spin の添字。$\lambda'=(\lambda'_1,\lambda'_2)$ で、$\lambda'_h$ は $H'_h$ の添字。baryon では $\alpha'$、vector meson では $k'$ | ノート Eq. (chi) | `i_spin1`、`i_spin2`(次の行) |
| `i_spin` | 1 個のハドロンの $\lambda'_h$ に振る番号。0 から始まる。baryon では `i_spin` $=\alpha'$($0,\dots,3$)、vector meson では `i_spin` $=k'-1$($0,1,2$)、pseudo-scalar meson では `i_spin` $=0$ だけ。対応は 6.2 節の表が決める | この文書 | `i_spin`。既存のコードは baryon に `alp`、`bet`、meson に `mu`、`nu`(`Invariants::igm` の行の番号。$\gamma_k$ は $k$、$\gamma_5$ は 5)を使う |
| $\chi_{\lambda'}$ | source の operator が持つ色と spin の係数。式は 5.2 節 | ノート Eq. (chi) | `chi_nonzeros` |
| $\{p_1p_2\cdots p_{n_q}\}$ | $\chi_{\lambda'}(\xi'_{p_1},\xi'_{p_2},\dots,\xi'_{p_{n_q}})$ | ノート Eq. (relabel) の前の定義 | `WTensor` の印字 |
| $W_{\lambda'}$ | slot の順に並べた source の operator の係数。式は 5.4 節 | ノート Eq. (Wexpl) | `WTensor` |
| $G$ | slot の permutation $\pi$ のうち、すべての $i$ で $f_{\pi(i)}=f_i$ を満たす元の群 | ノート Appendix の step 3 | `enumerate_G` |
| $G_H$ | $G$ の部分群。ハドロン $H$ の slot だけを動かす元の集合。baryon ではノートの $G_B$ | ノート Appendix の step 3 | `Hadron::size_G()` が $\lvert G_H\rvert$ を返す |
| $\kappa$ | $\kappa=1/(n\,\lvert G_{H_1}\rvert\,\lvert G_{H_2}\rvert)$ | ノート Eq. (Crule) | `TwoHadronSink::kappa()` |
| $\mathcal C_{\lambda'}$ | block の積に掛かる係数。その非零の要素が loop list である。式は 5.4 節 | ノート Eq. (blockform)、Eq. (Crule) | `LoopList::value(k)` |
| $p$ | $1,\dots,n_q$ の ordering で、$p_j=\pi(\tilde\ell_j)$。この文書で与える記号 | この文書の 5.4 節 | `Permutation::idx[j-1]` $=p_j-1$ |
| `rfile_uca` | hadron_force の PID の表が持つ文字列。loop list のディレクトリを指す | hadron_force のコード `src/util/halqcd/NBS/NBS_*.C` | |
| $K_{\rm uca}$ | `rfile_uca` の末尾 `loop.<K_uca>.lst` の `<K_uca>` に入る文字列。hadron_force 説明書 8.4 節の $K$(`wfile[0]` の値)とは別の文字列である | この文書の 8.1 節 | `Channel::uca_name()` |
| `src_spin_str` | hadron_force が loop list のファイル名の末尾に付ける数字の列 | hadron_force のコード `src/util/halqcd/NBS/UCA_t.load_loop_lst_wrap.C:66-112` | `spin_str` |
| `abbr` | ハドロンの名前を 5 文字に縮めた文字列。足りない文字は `_` で埋める | hadron_force 説明書 8.4 節の「略号」 | `Hadron::abbr_` |
| 圧縮版 | $G_{H_1}\times G_{H_2}$ の元で移り合う loop list の要素の組ごとに、1 個の要素 $\xi^{\rm rep}$ だけを持ち、その係数を $\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert\,\mathcal C_{\lambda'}(\xi^{\rm rep})$ とした loop list。ユーザーの呼び方である | この文書の 10.5 節 | 今回は作らない |

ノートは loop list を contraction list と呼ぶ(ノート Sec. Contraction lists)。この文書は、既存のコードの呼び方 loop list を使う。

## 1. 目的

一般の 2 ハドロン系の loop list を、ハドロンの定義から自動で作る。新しい系を足すときに編集するファイルを 1 つにする [決定]。

背景は次の 2 点である。

- ノートの Sec. What exists and what is missing の 2 には、hidden-charm のチャネルを hadron_force に足すために contraction list が要る、と書かれている。
- 既存のコードは、チャネルごとに、手で書いた permutation の表(`include/PermutationTables.hxx`)、spin のループ、`Eval_*_sub` の条件と因子、ファイル名を持つ。

## 2. 範囲

### 2.1 作る内容

1. 入力は、ハドロンの catalog とチャネルの表である。出力は、$\lambda'$ ごとに 1 個の loop list のファイルである。ディレクトリとファイル名は hadron_force が読む名前に合わせる [決定](8.1 節、8.2 節)。ファイルの形式は HAL QCD 形式である [決定](8.5 節)。
2. baryon は、ノートの $[q_1q_2q_3]$ の形の operator(5.1 節)を扱う。meson は $\bar q\,\Gamma q$ の形の operator を扱う。
3. 既存の 6 種類の loop list と同じ内容を作れる(9 節の T1、T4、T6)。
4. ノートの Table (tab:Ccoeff) の 5 つの相関関数の loop list を、pseudo-scalar の source と vector の source について作る [提案]。
5. チャネルを足すときに編集するファイルは `include/General/Channels.hxx` だけにする。ハドロンを足すときに編集するファイルは `include/General/HadronCatalog.hxx` だけにする。

meson 2 個と baryon 2 個の系は、式の上では同じ処理で扱える。この文書が検査の基準を持つのは、既存の 4 種類(rhorho、Jpsipi、ProtonProton、ProtonNeutron)だけである。

### 2.2 作らない内容

- quark の対消滅を含む contraction [決定]。
- source の operator の係数と、ハドロン対の和で書く source [決定]。
- spin 3/2 の baryon [決定]。後で足せる形にする(10 節)。
- 非相対論的な source。hadron_force のパスの `spinor_nonrela` に当たる [提案]。
- hadron_force のパスの `perm_outer_baryon` に当たる loop list [提案]。
- loop list の圧縮版(0.3 節)[決定]。後で足せる形にする(10.5 節)。hadron_force に同梱の loop list には、この形のファイルがある(9.4 節)。
- hadron_force の変更。
- 既存のコードの不具合の修正(16 節)。

### 2.3 避ける形

- 開発の間は、既存のファイルの既存の行を変えない。完成時の削除は 11 節に従う。
- チャネルごとの処理を書ける場所を作らない(4 節)。
- 符号と規格化を、チャネルごとの入力にしない。入力は、ハドロンごとの $n_H$ と operator の項に限る。
- 要素を黙って落とさない。保存に失敗したときに成功と表示しない。
- コード、コメント、検査、log に、この文書と実装計画の名前や節の番号を書かない(12.3 節)。

## 3. 制約

- 新しいコードは C++17 で書く。boost と OpenMP を使わない [提案]。5.5 節の列挙で調べる組の数は、ProtonNeutron で、1 つの $\lambda'$ あたり 20736 である。
- 新しいコードは `include/LoadCore.hxx` を include しない。このヘッダは `boost/format.hpp` を読む。`include/Core/` のヘッダを直接 include する。
- `include/Core/LoopList.hxx` は `<algorithm>` を include せずに `std::sort` を使う。`include/Core/Invariants.hxx` は `<stdexcept>` を include せずに `std::logic_error` を使う。新しいコードは、この 2 つのヘッダより先に `<algorithm>` と `<stdexcept>` を include する。
- permutation の向きは `out[i] = in[idx[i]]` である(`include/Core/Permutation.hxx` のコメント)。5.4 節の $p$ との対応は `idx[j-1]` $=p_j-1$ である。
- origin は他人の public な repo である。push するのは branch `general-listgen` だけである。`refs/` は commit しない [決定]。
- commit message は英語で書き、案をユーザーに見せてから commit する [決定]。コード内のコメントは英語で書く [決定]。

## 4. 検討した案

チャネルの書き方について、3 案を比べた。共通の部品(6 節)は 3 案で同じである。

| | 案 A: 継承 | 案 B: 関数 | 案 C: 表 |
|---|---|---|---|
| チャネルの書き方 | 基底クラスを継承したクラスを、チャネルごとのヘッダに書く | sink と source を組んで共通の関数を呼ぶ関数を、課題ごとのヘッダに書く | (sink の対, source の対) の行を、1 つの表に書く |
| チャネル 1 個を足すときに編集するファイルの数 | 2 | 1(新しい課題なら 2) | 1 |
| チャネルごとの例外処理 | 派生クラスで上書きできる | 関数の中に書ける | 書けない。共通の処理を拡張する |
| 全チャネルを回す検査 | クラスの一覧が別に要る | 関数の一覧が別に要る | 表を回すだけ |

案 C を採る [決定]。理由は 2 つである。

- 案 A の派生クラスの中身は、sink と source を返す 2 つの関数だけになる。
- 既存のコードの 5 個の `Eval_*` は同じ骨格を持ち、表、spin のループ、`_sub`、ファイル名だけが違う。チャネルごとに処理を書ける場所を作ると、同じ分岐がまた起きる。

案 C の短所は、表で表せない処理が必要になったときに、共通の処理を拡張する必要がある点である。

あわせて、次の 3 点を決めた [決定]。

- sink のハドロンの情報と source のハドロンの情報を、1 つの `Hadron` にまとめる。$n_H$ と source の項は、同じ operator の定義を指す。その定義を 1 か所に置くためである。
- チャネルの source に係数を持たせない。ハドロンの内部の複数の項は `Hadron` の項に入る。isospin を組んだ相関関数は、ノートの Eq. (isorel) のように、単一のハドロン対の相関関数の線形結合で作る。
- $n_H$ は catalog の入力にする。$n_H$ は hadron_force の block の定義に付く因子で、hadron_force のコードで決まっている。計算で求めると、$n_H$ の値を block の定義と見比べる作業が難しくなる。

## 5. 式

### 5.1 operator の約束

- baryon の operator は $[q_1q_2q_3]_\alpha=\epsilon_{a_1a_2a_3}(q_{1,a_1}^{T}C\gamma_5\,q_{2,a_2})\,q_{3,a_3\alpha}$ の和で書く(ノート Eq. (bracket))。source では $\bar B_{\alpha'}=\epsilon_{a'_1a'_2a'_3}(C\gamma_5)_{\alpha'_1\alpha'_2}\,\bar q_3(\xi'_3)\bar q_2(\xi'_2)\bar q_1(\xi'_1)\big|_{\alpha'_3=\alpha'}$ を使う(ノート Eq. (barbracket))。
- meson の operator は $M=\bar c\,\Gamma q$ で、source では $\bar M\equiv\bar q\,\Gamma c$ を使う(ノート Sec. Hadron operators)。この文書は、同じ形を $M=\bar q_b\,\Gamma q_a$、$\bar M\equiv\bar q_a\,\Gamma q_b$ として、$\rho$、$\pi$、$J/\psi$ にも使う。meson の 1 番目の slot が quark $q_a$、2 番目の slot が antiquark $\bar q_b$ である。
- 2 個のハドロンの operator は、sink で $O=H_1H_2$、source で $\bar O'=\bar H'_2\bar H'_1$ の順に並べる。
- $u$ と $d$ の propagator は等しいとする(ノート Assumptions の 1)。

### 5.2 $\chi_{\lambda'}$

baryon と meson の系では、$\chi_{\lambda'}$ はノート Eq. (chi) である。

$$\chi_{\lambda'}(\xi'_1,\dots,\xi'_5)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_5)_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'}\;\delta_{a'_4a'_5}\,(\Gamma')_{\alpha'_4\alpha'_5}$$

この文書は、$\chi_{\lambda'}$ をハドロンごとの因子の積に分けて書く。

$$\chi_{\lambda'}=\chi^{H'_1}_{\lambda'_1}\,\chi^{H'_2}_{\lambda'_2},\qquad \chi^{B}_{\alpha'}(\xi'_1,\xi'_2,\xi'_3)=\epsilon_{a'_1a'_2a'_3}\,(C\gamma_5)_{\alpha'_1\alpha'_2}\,\delta_{\alpha'_3\alpha'},\qquad \chi^{M}_{\Gamma'}(\xi'_4,\xi'_5)=\delta_{a'_4a'_5}\,(\Gamma')_{\alpha'_4\alpha'_5}$$

- $\chi^{H'_h}$ の引数は、$H'_h$ の slot の添字である。
- $\Gamma'$ は `include/Core/Invariants.hxx` の表の行列で、$\gamma_5$ が 5 番、$\gamma_k$ が $k$ 番、$C\gamma_5$ が 6 番(`Invariants::Gamma::C_gamma5`)である。
- $\chi^{B}_{\alpha'}$ の非零の成分は 24 個、$\chi^{M}_{\Gamma'}$ の非零の成分は 12 個である。$\epsilon$ の非零の成分が 6 個、表の各行列の非零の成分が 4 個だからである。
- 既存のコードの `Eval_NDbar_ProtonDM_sub` は、この積を `Factor_eps * zcgm[alp0] * zgm_nu[alp3]` として計算している。

### 5.3 $n_H$

$n_H$ は次の式で定義する。ノート Eq. (slotdef) を、1 個のハドロンについて書いた式である。

$$\mathcal B^{B}_{\alpha}(x;\xi'_1,\xi'_2,\xi'_3)=n_B\,\langle B_\alpha(x)\,\bar f_3(\xi'_3)\bar f_2(\xi'_2)\bar f_1(\xi'_1)\rangle_F,\qquad \mathcal B^{M}(x;\xi'_4,\xi'_5)=n_M\,\langle M(x)\,\bar f_4(\xi'_4)\,f_5(\xi'_5)\rangle_F$$

- $\langle\cdots\rangle_F$ は、ある gauge 配位の上での quark の場の Wick 縮約である(ノート Eq. (prop) の後の文)。
- meson の式の $f_5(\xi'_5)$ は、sink の antiquark と縮約する source の quark の場である。ノートの $\bar D$ では $c(\xi'_5)$ である。
- ノートの値は、$\Lambda_c^{+}$ で $n_B=1$、$\Sigma_c^{++}$ で $n_B=1/2$、$\bar D$ と $\bar D^{*}$ で $n_M=1$ である(ノート Eq. (blkmeaning)、Eq. (slotdef) の後の文)。
- $n_H$ は、ハドロンごとに catalog に書く入力である [決定]。新しいコードは $n_H$ を計算しない。
- $n_H$ と operator の項は、同じ operator を指す必要がある。例えば、operator の全体の符号を変えるときは、$n_H$ の符号と項の係数の符号を両方変える。新しいコードは、この 2 つの食い違いを検出しない。

### 5.4 General rule

ノートの Appendix の規則を、$n_q$ 個の slot について書く。baryon と meson の系では、ノートの式に一致する。

1. slot。sink は slot の flavor $f_1,\dots,f_{n_q}$ と $n=n_{H_1}n_{H_2}$ を持つ(5.3 節)。
2. source を slot の順に並べる。source の operator の各項について、$q_{\ell_i}=f_i$ を満たす ordering $\ell$ を 1 つ選ぶ。
$$W_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_{\rm terms}c\;{\rm sgn}(\ell)\,\{\tilde\ell_1\tilde\ell_2\cdots\tilde\ell_{n_q}\}$$
3. 反対称化。
$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,W_{\lambda'}(\xi'_{\pi(1)},\dots,\xi'_{\pi(n_q)}),\qquad \kappa=\frac{1}{n\,\lvert G_{H_1}\rvert\,\lvert G_{H_2}\rvert}$$

- 条件を満たす $\ell$ が無い項は、和に入らない(ノート Eq. (Wexpl) の後の文)。
- ノートでは、meson の antiquark の slot 5 は動かない。この文書では、antiquark の slot も $G$ の元で動く。例えば $\rho\rho$ では $f=(u,\bar d;u,\bar d)$ で、$G$ は 4 個の元を持つ。
- meson は quark の slot と antiquark の slot を 1 個ずつ持つので、$\lvert G_M\rvert=1$ である。

2 と 3 をまとめると、次の式になる。$p_j=\pi(\tilde\ell_j)$ と置くと、$p$ は $f_{p_j}=q_j$ を満たす ordering の全体を動く。

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\kappa\sum_{\rm terms}c\sum_{p:\ f_{p_j}=q_j}{\rm sgn}(p)\,\{p_1p_2\cdots p_{n_q}\}$$

この式の各項 $(p,\ \kappa\,c\,{\rm sgn}(p))$ は、既存のコードの `Permutation` の 1 行に当たる。対応は `Permutation::idx[j-1]` $=p_j-1$、`Permutation::value` $=\kappa\,c\,{\rm sgn}(p)$ である。既存のコードの `Eval_*_sub` は、この和を `perms` の行について計算している。

この式で作った表は、`include/PermutationTables.hxx` の 6 個の表と一致した [確認]。この式で作った loop list は、既存の `gen_lst` の 52 ファイルと、要素の組も係数も一致した [確認](9.2 節)。$n_q=4$ と $n_q=6$ の系についての根拠は、この 2 つの一致である。ノートの導出は、baryon と meson の系に限られている。

### 5.5 loop list の要素の列挙

$\lambda'$ ごとに、次の手順で要素を作る。既存のコードは、$12^{n_q}$ 個の $(\xi'_1,\dots,\xi'_{n_q})$ をすべて調べている。新しいコードは、$\chi_{\lambda'}$ の非零の成分から列挙する。

1. $\chi^{H'_1}_{\lambda'_1}$ の非零の成分と $\chi^{H'_2}_{\lambda'_2}$ の非零の成分の組を列挙する。組は、$\chi_{\lambda'}$ の $j$ 番目の引数の値 $\eta_j$($j=1,\dots,n_q$)を決める。
2. 表の各行 $(p,\ \kappa\,c\,{\rm sgn}(p))$ について、$\xi'_{p_j}=\eta_j$ で決まる要素に $\kappa\,c\,{\rm sgn}(p)\,\chi_{\lambda'}(\eta_1,\dots,\eta_{n_q})$ を足す。
3. 和の絶対値が `eps = 1.0e-12` 未満の要素は入れない。既存のコードと同じ閾値である。
4. 落とした要素の数、落とした要素の絶対値の最大、残した要素の絶対値の最小を log に出す。

調べる組の数は、(非零の成分の組の数) × (表の行の数) である。ProtonDM ← ProtonDM で $24\times12\times4=1152$、ProtonNeutron ← ProtonNeutron で $24\times24\times36=20736$ である。

手順 1 と 2 は、$\chi^{H}$ の非零の成分の列だけを使う。$\chi^{H}$ の式の形(行列が $C\gamma_5$ である、など)は使わない。

## 6. 構成

### 6.1 ファイル

| ファイル | 中身 | 編集する場面 |
|---|---|---|
| `include/General/Flavor.hxx` | flavor の列挙型、quark の slot か antiquark の slot かの判定 | flavor を足すとき |
| `include/General/Chi.hxx` | $\chi^{H}$ の種類 `ChiKind` と、種類ごとの 4 つの関数(6.2 節) | $\chi^{H}$ の種類を足すとき |
| `include/General/Hadron.hxx` | `Hadron` と、その作り方の関数 | $\chi^{H}$ の種類を足すとき |
| `include/General/HadronCatalog.hxx` | ハドロンの定数 | ハドロンを足すとき |
| `include/General/Channels.hxx` | チャネルの表 | チャネルを足すとき |
| `include/General/TwoHadron.hxx` | `TwoHadronSink`、`TwoHadronSource`、`Channel` | |
| `include/General/WTensor.hxx` | `WTensor`、`make_W`、印字 | |
| `include/General/Perms.hxx` | `sign_of`、`enumerate_G`、`make_perms` | |
| `include/General/BuildLoopList.hxx` | `build_looplist`、`eval_dense` | |
| `include/General/Generate.hxx` | `generate_looplist`。$\lambda'$ のループ、パスの組み立て、保存、log | |
| `include/General/HalFormat.hxx` | HAL QCD 形式の読み書き。`save_hal`、`load_hal`(8.5 節) | |
| `progs/gen_lst_general.cxx` | main | |
| `progs/test_general.cxx` | 9 節の検査 | |
| `Makefile` | 上の 2 つの実行ファイルを作る行を足す | |

### 6.2 $\chi^{H}$ の種類

$\lambda'_h$ の番号 `i_spin` の意味と、ファイル名の数字は、$\chi^{H}$ の種類が決める。`Hadron` は種類だけを持ち、$\lambda'_h$ が動く値の列を持たない。$\chi^{H}$ の種類を足すときに、`Chi.hxx` の外に手を入れる場所を減らすためである(10 節)。

| `ChiKind` | $\chi^{H}$ | `i_spin` の値と意味 | ファイル名の spinor の数字 | ファイル名の vector の数字 |
|---|---|---|---|---|
| `baryon_Cg5` | $\chi^{B}_{\alpha'}$(5.2 節) | $0,\dots,3$。$\alpha'=$ `i_spin` | `i_spin` | 無し |
| `meson_g5` | $\chi^{M}_{\gamma_5}$ | $0$ だけ | 無し | 無し |
| `meson_gk` | $\chi^{M}_{\gamma_k}$、$k=$ `i_spin` $+1$ | $0,1,2$ | 無し | `i_spin` |

| 関数 | 返す量 |
|---|---|
| `chi_n_spin(kind)` | `i_spin` が動く値の数 |
| `chi_nonzeros(kind, i_spin)` | $\chi^{H}_{\lambda'_h}$ の非零の成分の列。成分は (slot の添字の値の組, 係数) |
| `chi_spin_digits(kind, i_spin)` | ファイル名に入れる、spinor の数字の列と vector の数字の列(8.2 節) |
| `chi_spin_text(kind, i_spin)` | log と `info.txt` に出す文字列。例: `alp=0`、`gamma_1` |

- `baryon_Cg5` の `i_spin` を $0,\dots,3$ にするのは、既存のコードが `alp` $=0,\dots,3$ のファイルを作るためである [提案]。hadron_force は octet の baryon の source の spin を 2 個だけ持つ(`include/util/halqcd/NBS_base_const.h:30` の `ND_Boct = 2`)。hadron_force に同梱の `loop.ProtJpsi_ProtJpsi.lst` には、baryon の数字が $0,\dots,3$ のファイルがある(9.4 節)。
- 4 つの関数は、`ChiKind` についての `switch` を 1 つずつ持つ。`default` の枝は `std::logic_error` を投げる。

### 6.3 `Hadron`

| member | 内容 |
|---|---|
| `name_` | 名前。log と `info.txt` に使う |
| `abbr_` | 5 文字の略号。$K_{\rm uca}$ の既定の規則に使う(8.1 節) |
| `kind_` | baryon か meson か |
| `slots_` | このハドロンの slot の flavor。順序は hadron_force の block の source の引数の順 |
| `n_` | $n_H$(5.3 節)。入力 |
| `terms_` | operator の項 $(c;\ q)$ の列。$q$ の順序は、baryon では $[q_1q_2q_3]$ の順、meson では (quark, antiquark) の順 |
| `chi_` | $\chi^{H}$ の種類(6.2 節) |

catalog の定数と `Channels.hxx` の表は、`main` が始まる前に初期化される。C++ の規格では、この初期化の途中で例外が出ると `std::terminate` が呼ばれる。そこで、`Hadron` の作り方の関数と、`TwoHadronSink`、`TwoHadronSource`、`Channel` の constructor は、値を格納するだけにする。

```cpp
// include/General/HadronCatalog.hxx
//
// Each baryon entry is (name, 5-character abbreviation, slot flavors (f_1, f_2, f_3), n, operator terms).
// n is the prefactor of the sink block:
//   Blk(x; xi'_1, xi'_2, xi'_3) = n * < H(x) fbar_3(xi'_3) fbar_2(xi'_2) fbar_1(xi'_1) >_F
// An operator term { c, {q_1, q_2, q_3} } stands for c * [q_1 q_2 q_3].
// n and the operator terms must refer to the same operator H.
inline const Hadron Proton   = Hadron::baryon("Proton",   "Prot_", {u, d, u}, +0.5, { { +1.0, {u, d, u} } });
inline const Hadron Neutron  = Hadron::baryon("Neutron",  "Neut_", {d, u, d}, -0.5, { { -1.0, {d, u, d} } });
inline const Hadron LambdaC  = Hadron::baryon("LambdaC",  "LambC", {c, d, u}, +1.0,
                                              { { +1.0/sqrt6, {c, d, u} }, { +1.0/sqrt6, {u, c, d} }, { -2.0/sqrt6, {d, u, c} } });
inline const Hadron SigmaCPP = Hadron::baryon("SigmaCPP", "SgCPP", {u, c, u}, +0.5, { { +1.0, {u, c, u} } });

// Each meson entry is (name, 5-character abbreviation, slot flavors (quark, antiquark), n).
inline const Hadron DM        = Hadron::meson_ps ("DM",        "DM___", {d, cbar}, +1.0);
inline const Hadron Dbar0     = Hadron::meson_ps ("Dbar0",     "DbarZ", {u, cbar}, +1.0);
inline const Hadron DstarM    = Hadron::meson_vec("DstarM",    "DstM_", {d, cbar}, +1.0);
inline const Hadron Dstarbar0 = Hadron::meson_vec("Dstarbar0", "DstbZ", {u, cbar}, +1.0);
inline const Hadron rho       = Hadron::meson_vec("rho",       "Rho__", {u, dbar}, +1.0);
inline const Hadron pi        = Hadron::meson_ps ("pi",        "PiP__", {u, dbar}, +1.0);
inline const Hadron Jpsi      = Hadron::meson_vec("Jpsi",      "Jpsi_", {c, cbar}, +1.0);
```

- `Hadron::baryon` は `ChiKind::baryon_Cg5` を、`Hadron::meson_ps` は `ChiKind::meson_g5` を、`Hadron::meson_vec` は `ChiKind::meson_gk` を使う。meson の項は 1 つで、係数は 1 である。
- 名前は、既存のコードのファイル名の語(`Proton`、`Neutron`、`DM`、`Dbar0`、`rho`、`Jpsi`、`pi`)と、hadron_force の識別子の語(`PID_LambdaC`、`PID_SigmaCPP`)に合わせる。
- 上の 11 個が、最初に入れるハドロンである [提案]。
- `LambdaC` と `SigmaCPP` の項は、ノート Eq. (baryonop) の $\Lambda_c^{+}$ と $\Sigma_c^{++}$ である。`slots_` は、ノートの Table (tab:blocks) の source indices の列である。$n_H$ はノートの値である(5.3 節)。
- `Proton` の $n_H=1/2$ と meson の $n_H=1$ は、`include/PermutationTables.hxx` の表と、既存の `gen_lst` の 52 ファイルを再現する値である [確認]。

略号の出所は次のとおりである。

| 略号 | 出所 |
|---|---|
| `Prot_`、`Neut_` | hadron_force の `rfile_uca` の `loop.Prot__Neut__Prot__Neut_.lst` |
| `LambC`、`SgCPP` | hadron_force の `wfile[0]` の `Prot__Ds____LambC_KP___`(`NBS_BMops.C:242`)と、hadron_force 説明書 8.4 節の例 `Neut__SgCPP_Neut__SgCPP` |
| `Rho__`、`Jpsi_`、`PiP__` | hadron_force の `wfile[0]` の `Prot__Rho___Prot__Rho__`、`Prot__Jpsi__Prot__Jpsi_`(`NBS_BMovw.C:144, 154`)、`SigP__PiP___SigP__PiP__`(`NBS_BMops.C:292`) |
| `DbarZ` | hadron_force の `rfile_uca` の `loop.NeutDbarZ____ProtDM.lst` に現れる綴り |
| `DM___`、`DstM_`、`DstbZ` | hadron_force に 5 文字の略号が無い。この設計で決めた綴り [決定] |

#### `Neutron` の operator と $n_H$

`Neutron` は、operator を $-[dud]$、$n_H=-1/2$ とする [決定]。hadron_force のコードと文書は、この組と整合する。確かめた内容は次のとおりである。

| 出所 | 書かれている内容、または結果 |
|---|---|
| hadron_force のコード `src/util/halqcd/NBS/Had_snk.Boct.C:63-65` | `PID_Nucleon`、`PID_Proton`、`PID_Neutron` は、同じ関数 `diag_snk_Proton_sub(snk)` を呼ぶ |
| 同じファイルの :166-167 のコメント | `Proton_alpha [ubar(c3P,alpha3P), dbar(c2P,alpha2P), ubar(c1P,alpha1P)] = Neutron_alpha[dbar(c3P,alpha3P), dbar(c1P,alpha1P), ubar(c2P,alpha2P)] (if isospin symmetry assumed)` |
| `hadron_force/docs/BaryonOperators.pdf` | $p_\alpha\equiv\epsilon(C\gamma_5)\delta\,u(\xi_1)d(\xi_2)u(\xi_3)$、$n_\alpha\equiv-\epsilon(C\gamma_5)\delta\,d(\xi_1)u(\xi_2)d(\xi_3)$。「Relative sign between proton and neutron is important to make an isospin relation!」。neutron の block は $-f_B$(Eq. 4)|
| hadron_force 説明書 7.7 節が引くノートの Eq. (49) | $n\bar D^0\leftarrow pD^-$ の係数は $-\{21435\}+\{23415\}+\{41235\}-\{43215\}$ |
| 既存のコード `include/PermutationTables.hxx` の `perms_neuDbz_protDm` | 4 行は `{1,0,3,2,4}` $-1$、`{1,2,3,0,4}` $+1$、`{3,0,1,2,4}` $+1$、`{3,2,1,0,4}` $-1$。上の Eq. (49) と同じ 4 項である |
| 5.4 節の式 | operator $-[dud]$、$n_H=-1/2$ で、`perms_neuDbz_protDm` と一致し、既存の `lst_NeutronDbar0_ProtonDM` の 4 ファイルとも全要素で一致する [確認] |

- 1 行目から、`Neutron` の block は、proton の block の関数に $u\leftrightarrow d$ を入れた量である。$u$ と $d$ の propagator が等しいので、値は $\tfrac12\langle[dud]\,\bar d\,\bar u\,\bar d\rangle_F$ に等しい。operator を $-[dud]$ と置くと、5.3 節の式から $n_H=-1/2$ になる(Claude の読み)。
- 2 行目のコメントは、source の場を $\bar d(\xi'_3)\,\bar d(\xi'_1)\,\bar u(\xi'_2)$ の順に書いている。5.3 節の順 $\bar d(\xi'_3)\,\bar u(\xi'_2)\,\bar d(\xi'_1)$ とは、場の入れ替え 1 回の違いがある。この符号を入れると、コメントの `Neutron_alpha` は $-[dud]$ になる(Claude の読み)。
- operator を $+[dud]$、$n_H=+1/2$ と置いても、block は同じである。違いが出るのは、neutron の数が sink と source で違う loop list である。`perms_neuDbz_protDm` では、全行の符号が逆になる。ProtonNeutron ← ProtonNeutron の loop list は、どちらの組でも同じである。
- hadron_force に同梱の `loop.NeutDbarZ____ProtDM.lst` は、新しい式の loop list と一致しない [確認](9.4 節)。hadron_force 説明書 7.7 節には、このファイルが誤った list である、と書かれている。したがって、$n\bar D^0\leftarrow pD^-$ の符号を、同梱の loop list から独立に確かめる材料は無い。

### 6.4 `TwoHadronSink`、`TwoHadronSource`、`Channel`

| 型 | 持つ情報 | 返す量 |
|---|---|---|
| `TwoHadronSink` | `Hadron` 2 個 | `slots()`: $f_1,\dots,f_{n_q}$。`kappa()`: $\kappa$ |
| `TwoHadronSource` | `Hadron` 2 個 | `terms()`: 2 個のハドロンの項を組にした $(c;\ q_1,\dots,q_{n_q})$。`n_spin1()`、`n_spin2()`: `i_spin1`、`i_spin2` が動く値の数 |
| `Channel` | `TwoHadronSink`、`TwoHadronSource`、$K_{\rm uca}$ の指定(省略できる) | `uca_name()`: $K_{\rm uca}$(8.1 節) |

`TwoHadronSource::terms()` の $c$ は、2 個のハドロンの項の係数の積である。$q$ は、$H'_1$ の項の flavor の後に $H'_2$ の項の flavor をつないだ列である。

```cpp
// include/General/Channels.hxx
//
// A row is { sink pair, source pair } or { sink pair, source pair, directory name }.
// Without the third entry, the directory name is built from the 5-character abbreviations.
inline const std::vector<Channel> channels = {
    // sink                       source                      directory name read by hadron_force
    { { Proton,   DM        }, { Proton,   DM        }, "ProtDM____ProtDM"    },
    { { Neutron,  Dbar0     }, { Proton,   DM        }, "NeutDbarZ____ProtDM" },
    { { rho,      rho       }, { rho,      rho       }, "JpsiJpsi_JpsiJpsi"   },
    { { Jpsi,     pi        }, { Jpsi,     pi        } },
    { { Proton,   Proton    }, { Proton,   Proton    } },
    { { Proton,   Neutron   }, { Proton,   Neutron   } },
    { { LambdaC,  Dbar0     }, { LambdaC,  Dbar0     } },
    { { LambdaC,  Dbar0     }, { SigmaCPP, DM        } },
    { { SigmaCPP, DM        }, { LambdaC,  Dbar0     } },
    { { SigmaCPP, DM        }, { SigmaCPP, DM        } },
    { { SigmaCPP, Dbar0     }, { SigmaCPP, Dbar0     } },
    { { LambdaC,  Dstarbar0 }, { LambdaC,  Dstarbar0 } },
    { { LambdaC,  Dstarbar0 }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, DstarM    }, { LambdaC,  Dstarbar0 } },
    { { SigmaCPP, DstarM    }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, Dstarbar0 }, { SigmaCPP, Dstarbar0 } },
};
```

- 上の 16 行が、最初に入れるチャネルである [提案]。初めの 6 行は既存の 6 種類、残りの 10 行はノートの 5 つの相関関数の、pseudo-scalar の組と vector の組である。
- loop list は、sink の meson の行列に依存しない。sink の行列は block の中にある。ノートの Table (tab:Ccoeff) の説明には、係数が pseudo-scalar と vector のどの組み合わせでも成り立つ、と書かれている。sink と source の meson の種類を揃えた 10 行にしたのは、ノートの Table (tab:classes) にある hadron_force のクラスが、種類の揃った組だけだからである。
- 3 番目の欄の出所は 8.1 節に書く。

### 6.5 関数

| 関数 | 入力 | 出力 |
|---|---|---|
| `sign_of(idx)` | ordering | ${\rm sgn}$ |
| `enumerate_G(slots)` | $f_1,\dots,f_{n_q}$ | $G$ の元の列 |
| `make_W(sink, source)` | sink と source | `WTensor`。行は $(\tilde\ell,\ c\,{\rm sgn}(\ell))$ |
| `make_perms(W, sink)` | `WTensor` と sink | `std::vector<Permutation>`。行は $(p,\ \kappa\,c\,{\rm sgn}(p))$ |
| `build_looplist(perms, source, i_spin1, i_spin2)` | 表、source、$\lambda'$ の番号 | `LoopList` と、5.5 節の 4 の 3 つの数 |
| `eval_dense(perms, source, i_spin1, i_spin2, xi)` | 表、source、$\lambda'$ の番号、$(\xi'_1,\dots,\xi'_{n_q})$ | $\mathcal C_{\lambda'}$ の値。5.4 節の最後の式を直接計算する。9 節の T5 で使う |
| `spin_str(source, i_spin1, i_spin2)` | source と $\lambda'$ の番号 | ファイル名の末尾の数字の列(8.2 節) |
| `save_hal(looplist, path)` | `LoopList` とパス | HAL QCD 形式のファイル。戻り値は 2 つの CRC |
| `load_hal(path)` | パス | `LoopList`。ファイルの大きさか CRC が header と合わなければ、パスと値を例外文に出して止める |
| `generate_looplist(channel, opath)` | チャネルと出力ディレクトリ | ファイルと log |

- `make_W` は、項ごとに、条件を満たす $\ell$ のうち $\tilde\ell$ が辞書式で最小の元を選ぶ。この選び方は、ノートの Table (tab:slots) の $W_{\lambda'}$ を再現する [確認]。
- `WTensor` は、ノートの書き方 $\{p_1p_2\cdots\}$ で印字できるようにする。ノートの Table (tab:slots) と目で照合するためである。
- `build_looplist` は、圧縮版でない loop list を `LoopList` として返す。ファイルに書くのは `generate_looplist` である。loop list を別の形に変える処理を足す場所は、この 2 つの間の 1 か所である(10.5 節)。

## 7. 処理の流れ

`gen_lst_general <opath> [K_uca ...]` は、$K_{\rm uca}$ を与えなければ表の全チャネルを、与えればそのチャネルだけを処理する。`gen_lst_general --list` は、表の各行の $K_{\rm uca}$ と 4 個のハドロンの名前を出す。

main は、最初に、表の 2 つの行が同じ $K_{\rm uca}$ を持たないかを調べる。同じ $K_{\rm uca}$ を持つ行があれば、その行を例外文に出して止める。2 つの行が同じディレクトリに書くのを防ぐためである。

1 つのチャネルについて、次の順に処理する。

1. sink から $f_i$、$n_{H_1}$、$n_{H_2}$、$\lvert G_{H_1}\rvert$、$\lvert G_{H_2}\rvert$、$\kappa$ を作り、log に出す。
2. source から項 $(c;\ q)$ を作り、log に出す。
3. `make_W` で $W_{\lambda'}$ を作り、ノートの書き方で log に出す。
4. `make_perms` で表を作り、項ごとの行の数を log に出す。
5. 表が空なら、$f$ と $q$ を例外文に出して止める。sink と source で flavor の内容が違う入力である。
6. `i_spin1` と `i_spin2` の組ごとに `build_looplist` を呼び、`validate`、`sort_by_idx_reverse_lex`、`save_hal` の順に処理する。パス、要素の数、5.5 節の 4 の 3 つの数を log に出す。
7. `info.txt` を書く(8.4 節)。

main は、1 つのチャネルが例外で止まっても、残りのチャネルを処理する。捕まえる型は `std::invalid_argument`、`std::out_of_range`、`std::runtime_error` に限る。最後に、失敗したチャネルの $K_{\rm uca}$ と例外文の一覧を出す。失敗が 1 つでもあれば、終了コードを 1 にする。

## 8. 出力

### 8.1 ディレクトリ

hadron_force は、loop list を次のパスから読む(hadron_force のコード `src/util/halqcd/NBS/UCA_t.load_loop_lst_wrap.C:126`)。

`./<rfile_uca>/<src_op_str>/<perm_dir>/loop_lst.<src_spin_str>`

- `rfile_uca` は、PID ごとにコードに書かれた文字列である。形は `loop.lst/loop.2b_______.lst/loop.<K_uca>.lst` である(例: `NBS_BMops.C:151`)。
- `src_op_str` は `spinor_rela` か `spinor_nonrela` である(同 :123-124)。
- `perm_dir` は、マクロ `PERM_FULL` が定義されていれば `perm_full`、そうでなければ `perm_outer_baryon` である(同 :117-121)。同じファイルの :42 に `#define PERM_FULL` がある。

新しいコードは、次のパスに書く [決定]。

`<opath>/loop.<K_uca>.lst/spinor_rela/perm_full/loop_lst.<spin_str>`

- `spinor_rela` と `perm_full` は固定である(2.2 節)。新しい式の ProtonDM ← ProtonDM の loop list は、hadron_force に同梱の `loop.ProtDM____ProtDM.lst/spinor_rela/perm_full/` の 2 ファイルと、全要素で一致する [確認](9.4 節)。
- ユーザーは、`<opath>/loop.<K_uca>.lst` を hadron_force の `loop.lst/loop.2b_______.lst/` の下に置けば、hadron_force から読める。

$K_{\rm uca}$ は、次の規則で決める [提案]。

- 既定の規則: $K_{\rm uca}=$ `abbr`$(H_1)$ `_` `abbr`$(H_2)$ `_` `abbr`$(H'_1)$ `_` `abbr`$(H'_2)$。5 文字の略号 4 つを `_` でつないだ 23 文字になる。hadron_force 説明書 8.4 節には、baryon だけの 9 クラスの `rfile_uca` がこの形である、と書かれている。
- 指定: hadron_force のコードが、そのチャネルの PID に、既定の規則と違う `rfile_uca` を書いている場合は、`Channels.hxx` の行の 3 番目の欄に、その文字列を書く。meson を含むクラスの `rfile_uca` は、既定の規則に従わない行を含む(hadron_force 説明書 8.4 節)。

16 行の $K_{\rm uca}$ は次のとおりである。

| 行 | $K_{\rm uca}$ | 出所 |
|---|---|---|
| Proton DM ← Proton DM | `ProtDM____ProtDM` | 指定。`NBS_BMops.C:151, 176` の `rfile_uca` |
| Neutron Dbar0 ← Proton DM | `NeutDbarZ____ProtDM` | 指定。`NBS_BMops.C:162, 187` の `rfile_uca` |
| rho rho ← rho rho | `JpsiJpsi_JpsiJpsi` | 指定。`NBS_2Mvec.C:93, 103` の `rfile_uca`。このクラスの 2 つの PID(`wfile[0]` が `Rho_Rho____Rho_Rho` と `Jpsi_Jpsi____Jpsi_Jpsi`)は、同じ `rfile_uca` を持つ |
| Jpsi pi ← Jpsi pi | `Jpsi__PiP___Jpsi__PiP__` | 既定。hadron_force に、このチャネルの PID は無い |
| Proton Proton ← Proton Proton | `Prot__Prot__Prot__Prot_` | 既定。`NBS_2Boct_const.h` に、この組の PID は無い |
| Proton Neutron ← Proton Neutron | `Prot__Neut__Prot__Neut_` | 既定。hadron_force の `rfile_uca` と同じ文字列になる |
| LambdaC Dbar0 ← LambdaC Dbar0 | `LambC_DbarZ_LambC_DbarZ` | 既定 |
| LambdaC Dbar0 ← SigmaCPP DM | `LambC_DbarZ_SgCPP_DM___` | 既定 |
| SigmaCPP DM ← LambdaC Dbar0 | `SgCPP_DM____LambC_DbarZ` | 既定 |
| SigmaCPP DM ← SigmaCPP DM | `SgCPP_DM____SgCPP_DM___` | 既定 |
| SigmaCPP Dbar0 ← SigmaCPP Dbar0 | `SgCPP_DbarZ_SgCPP_DbarZ` | 既定 |
| LambdaC Dstarbar0 ← LambdaC Dstarbar0 | `LambC_DstbZ_LambC_DstbZ` | 既定 |
| LambdaC Dstarbar0 ← SigmaCPP DstarM | `LambC_DstbZ_SgCPP_DstM_` | 既定 |
| SigmaCPP DstarM ← LambdaC Dstarbar0 | `SgCPP_DstM__LambC_DstbZ` | 既定 |
| SigmaCPP DstarM ← SigmaCPP DstarM | `SgCPP_DstM__SgCPP_DstM_` | 既定 |
| SigmaCPP Dstarbar0 ← SigmaCPP Dstarbar0 | `SgCPP_DstbZ_SgCPP_DstbZ` | 既定 |

hidden-charm の 10 行の PID は、hadron_force にまだ無い。hadron_force に PID を足すときに `rfile_uca` に書く文字列を、上の $K_{\rm uca}$ に合わせる必要がある。

`loop.NeutDbarZ____ProtDM.lst` は、hadron_force に同梱のディレクトリと同じ名前である。中身は、同梱のファイルと一致しない(9.4 節)。

### 8.2 ファイル名の数字

hadron_force は、`src_spin_str` を source の型ごとの分岐で作る(hadron_force のコード `UCA_t.load_loop_lst_wrap.C:66-112`)。

| source の型 `idf_src_BB` | 桁の数 | 各桁 |
|---|---|---|
| `BB_OctOct` | 2 | `src_spin[0]`、`src_spin[1]` |
| `BB_OctMps`、`BB_MvMps` | 1 | `src_spin[0]` |
| `BB_OctMv`、`BB_MvMv` | 2 | `src_spin[0]`、`src_spin[1]` |
| `BB_MpsMps` | 1 | `src_spin[0]` |
| `BB_DecOct` | 3 | `src_spin[0]`、`src_spin[1]`、`src_spin[2]` $+1$。エラー文は 3 つの添字を (spinor, spinor, vector) と呼ぶ |
| `BB_DecDec` | 4 | `src_spin[0]`、`src_spin[1]`、`src_spin[2]` $+1$、`src_spin[3]` $+1$。エラー文は 4 つの添字を (spinor, spinor, vector, vector) と呼ぶ |

新しいコードは、`spin_str` を次の規則で作る [提案]。

1. $H'_1$ の spinor の数字、$H'_2$ の spinor の数字を、この順に並べる。
2. 続けて、$H'_1$ の vector の数字、$H'_2$ の vector の数字を、この順に並べる。
3. 1 と 2 で数字が 1 つも無ければ、`spin_str` を `0` にする。

各ハドロンの数字は、`chi_spin_digits` が返す(6.2 節)。この規則は、上の表のうち、この設計が扱う 5 つの型の桁の数を再現する。`BB_DecOct` と `BB_DecDec` の並びも、この規則の形である(10 節)。

各桁の意味を、hadron_force に同梱の loop list との照合で確かめた [確認](9.4 節)。

| 型 | 照合したディレクトリ | 確かめた対応 |
|---|---|---|
| `BB_OctMps` | `loop.ProtDM____ProtDM.lst` | `loop_lst.<alp>` |
| `BB_OctOct` | `loop.Prot__Neut__Prot__Neut_.lst` | `loop_lst.<alp><bet>`。$H'_1$ の数字が先である |
| `BB_OctMv` | `loop.ProtJpsi_ProtJpsi.lst` | `loop_lst.<alp><k'-1>` |
| `BB_MvMv` | `loop.JpsiJpsi_JpsiJpsi.lst` | `loop_lst.<k'_1-1><k'_2-1>` |

`BB_MvMps` と `BB_MpsMps` の桁の意味は、同梱の loop list と照合していない。同梱のディレクトリには、`BB_MvMps` の型で `0`、`1`、`2` の 3 ファイル、`BB_MpsMps` の型で `0` の 1 ファイルがある。

### 8.3 既存のコードの名前との対応

T6 は、次の対応で既存の `gen_lst` のファイルを読む。この対応は検査のコードだけが持つ。

| 既存のコードの名前 | 新しいコードのパス(`<opath>/` と `spinor_rela/perm_full/` を省く) |
|---|---|
| `lst_ProtonDM_ProtonDM.<alp>5` | `loop.ProtDM____ProtDM.lst/loop_lst.<alp>` |
| `lst_NeutronDbar0_ProtonDM.<alp>5` | `loop.NeutDbarZ____ProtDM.lst/loop_lst.<alp>` |
| `lst_rhorho_rhorho.<mu><nu>` | `loop.JpsiJpsi_JpsiJpsi.lst/loop_lst.<mu-1><nu-1>` |
| `lst_Jpsipi_Jpsipi.<mu>5` | `loop.Jpsi__PiP___Jpsi__PiP__.lst/loop_lst.<mu-1>` |
| `lst_ProtonProton__ProtonProton_.<alp><bet>` | `loop.Prot__Prot__Prot__Prot_.lst/loop_lst.<alp><bet>` |
| `lst_ProtonNeutron_ProtonNeutron.<alp><bet>` | `loop.Prot__Neut__Prot__Neut_.lst/loop_lst.<alp><bet>` |

`alp`、`bet`、`mu`、`nu` は既存のコードの変数で、`alp`、`bet` は $0,\dots,3$、`mu`、`nu` は $1,2,3$ を動く。

### 8.4 上書きと設定の記録

出力先に同じ名前のファイルがあれば、上書きせずに例外で止める [提案]。`--overwrite` を付けたときだけ上書きする。既存の `gen_lst` の出力ディレクトリ `uca_lst/` とは別のディレクトリを使う。

チャネルごとに、テキストのファイル `<opath>/loop.<K_uca>.lst/info.txt` を書く [提案]。loop list のファイルの形式には、設定を書く場所が無いためである。hadron_force は `loop_lst.<src_spin_str>` だけを開くので、このファイルは hadron_force の動作を変えない。中身は次のとおりである。

- loop list の形。今回の値は `full`(圧縮版でない形)だけである(10.5 節)。
- $K_{\rm uca}$、4 個のハドロンの名前、$f_i$、項 $(c;\ q)$、$n_{H_1}$、$n_{H_2}$、$\lvert G_{H_1}\rvert$、$\lvert G_{H_2}\rvert$、$\kappa$。
- $W_{\lambda'}$ と、`make_perms` の表の全行。
- $\lambda'$ ごとのファイル名、`chi_spin_text` の文字列、要素の数、5.5 節の 4 の 3 つの数。
- コードの git の commit の番号と、作成した日時。

大きさは、表の行が最大 48 行なので、1 チャネルあたり数 KB である。

### 8.5 ファイルの形式

新しいコードは、HAL QCD 形式を直接書く [決定]。

| 呼び名 | 定義 | 書くコード | 1 ファイルの大きさ($N$ は要素の数) |
|---|---|---|---|
| binary 形式 | `LoopList::save_binary` の形式。先頭 8 バイトが `LOOPLST\x02`。添字は `int32`、係数は `double` 2 個。バイト順は実行した計算機の順 | 既存の `gen_lst` | $28+(4n_q+16)N$ バイト |
| HAL QCD 形式 | `progs/LoopWrapper.py` の `write_wrapped` の形式。big-endian。`u32 nq`、`u64 nentries`、`u32 crcsum_idx`、`u32 crcsum_coeff`、`u8 idx[nentries*nq]`、係数 `complex128` | 既存の `progs/ListTransformer.py`。新しいコードの `save_hal` | $20+(n_q+16)N$ バイト |

- `crcsum_idx` は `idx` のバイト列の CRC、`crcsum_coeff` は係数のバイト列の CRC である。CRC の計算は、`progs/LoopWrapper.py` の `makecrctable1` と `crc1` に書かれている。多項式は `0x04C11DB7`、初期値は `0xFFFFFFFF` で、最後に全ビットを反転する。
- hadron_force に同梱の 47 ファイルは、すべて、大きさが上の式に合い、header の 2 つの CRC が `crc1` の値に一致する [確認]。47 個の内訳は、`spinor_rela/perm_full/` の 43 個と、`loop.Prot__Neut__Prot__Neut_.lst/spinor_nonrela/perm_full/` の 4 個である。照合は、`progs/LoopWrapper.py` の `crc1` を 47 ファイルに掛けて行った。
- hadron_force は、`idx` の値を `% nc` と `/ nc` で色と Dirac の添字に分ける(hadron_force のコード `UCA_t.load_loop_lst_wrap.C:229-231`)。0.3 節の `cd = color + nc*dirac` と同じ対応である。
- 要素の順は、`sort_by_idx_reverse_lex` の順である。既存の流れ(`gen_lst` の後に `ListTransformer.py`)が作るファイルと同じ順になる。
- `gen_lst_general` は、binary 形式を書かない。検査は、既存の 52 ファイルを読むために `LoopList::load_binary` を使う(T6)。

採らなかった案は、新しいコードが binary 形式を書き、変換を Python で別に行う形である。今の `progs/ListTransformer.py` は、出力を 1 つのディレクトリ `uca_lst.hal/` に置き、名前を入力のファイル名の末尾から作る(`os.path.basename`)。8.1 節のパスでは、ファイル名の末尾がどのチャネルでも `loop_lst.<spin_str>` なので、別のチャネルの出力が同じ名前になる。この案では、ディレクトリの構成を保つ変換の script を新しく書く必要があった。

## 9. 検査

### 9.1 `progs/test_general.cxx` の検査

| 番号 | 内容 | 基準 |
|---|---|---|
| T1 | `make_perms` の出力と、手で書かれた表が、行の集合と `value` で一致する | `include/PermutationTables.hxx` の 6 個の表 |
| T2 | `make_W` の出力 | ノートの Table (tab:slots) の 5 行 |
| T3 | `make_perms` の出力 | ノートの Table (tab:Ccoeff) の 5 行 |
| T4 | ファイルごとの要素の数 | 既存の 6 種類は 9.3 節の 52 ファイル。hidden-charm の 5 つはノートの Sec. Numerical checks の数。ノートにあるのは $\alpha'=0$ の数だけである |
| T5 | `build_looplist` の結果と、`eval_dense` をすべての $(\xi'_1,\dots,\xi'_{n_q})$ で呼んだ結果が一致する | $n_q\le5$ の全チャネルの全 $\lambda'$。$n_q=6$ は $\lambda'$ を 2 組に限る |
| T6 | 既存の `gen_lst` が作ったファイルと、要素の組も係数も一致する。ディレクトリを引数で与えたときだけ行う。名前の対応は 8.3 節 | 9.3 節の 52 ファイル |
| T7 | `save_hal` で書いたファイルを `load_hal` で読み戻した結果が、書く前の `LoopList` と一致する。添字と係数をコードに定数で書いた小さい `LoopList` を `save_hal` で書き、そのバイト列が、検査のコードに定数で書いたバイト列と一致する | 定数のバイト列は、同じ小さい `LoopList` を `LoopList::save_binary` で書き、`progs/LoopWrapper.py` の `write_wrapped` で変換して作る |
| T8 | hadron_force に同梱の loop list と、要素の組も係数も一致する。`load_hal` は、読むときに大きさと 2 つの CRC を header と比べる。ディレクトリを引数で与えたときだけ行う [提案] | `loop.ProtDM____ProtDM.lst` の 2 ファイル、`loop.JpsiJpsi_JpsiJpsi.lst` の 9 ファイル |

T5 は、5.5 節の列挙の検査である。`eval_dense` は 5.4 節の式を直接計算するので、列挙の方法に依存しない。

T7 の定数のバイト列は、実装のときに 1 回だけ作る [提案]。検査の実行には、Python と `progs/LoopWrapper.py` が要らない。定数の作り方は、説明書に書く(12.4 節)。

検査のコードは、T1 から T8 の番号を使わない。検査の関数には、調べる内容を表す名前を付ける(12.3 節)。

### 9.2 設計の段階で確かめた内容

5.4 節と 5.5 節の式を Python で書き、次の基準と照合した。スクリプトは `docs/dev/check_scripts/proto_general_rule.py` である。実行のコマンドは `python3 docs/dev/check_scripts/proto_general_rule.py include/PermutationTables.hxx` である。このスクリプトは式の確認のための使い捨てで、実装には使わない。

| 照合の内容 | 基準 | 結果 |
|---|---|---|
| `make_perms` に当たる表 | `include/PermutationTables.hxx` の 6 個の表 | 6 個とも、行の集合と `value` が一致 |
| $W_{\lambda'}$ | ノートの Table (tab:slots) の 5 行 | 一致 |
| $\mathcal C_{\lambda'}$ | ノートの Table (tab:Ccoeff) の 5 行 | 一致 |
| hidden-charm の 5 つの相関関数の、$\alpha'=0$ の要素の数 | ノートの Sec. Numerical checks の 1056、504、1056、504、1260 | pseudo-scalar の source と vector の source($k'=1,2,3$)で一致 |
| ProtonDM ← ProtonDM の要素の数 | ノートの Sec. What exists の 924 | 一致 |
| 既存の 6 種類の loop list | 9.3 節の 52 ファイル | 52 ファイルとも、添字の組の集合が一致し、係数の差の絶対値が $10^{-12}$ 未満 |

最後の行の照合は、`python3 docs/dev/check_scripts/check_legacy_files.py docs/dev/check_scripts/proto_general_rule.py uca_lst` で行った。このスクリプトは、binary 形式の 52 ファイルを読み、`proto_general_rule.py` の関数が作った loop list と、要素ごとに比べる。

スクリプトは、$n_H$ を hadron_force 説明書 7.4 節の block の式から計算する。その値は 6.3 節の入力の値と一致した [確認]。

52 ファイルの要素の数は次のとおりである [確認]。

| チャネル | $\lambda'$ | 要素の数 |
|---|---|---|
| ProtonDM ← ProtonDM | `alp` $=0,\dots,3$ | 924 |
| NeutronDbar0 ← ProtonDM | `alp` $=0,\dots,3$ | 924 |
| rhorho ← rhorho | `mu` $=$ `nu` | 264 |
| rhorho ← rhorho | $(1,2)$ と $(2,1)$ | 120 |
| rhorho ← rhorho | 残りの 4 組 | 480 |
| Jpsipi ← Jpsipi | `mu` $=1,2,3$ | 144 |
| ProtonProton ← ProtonProton | `alp` $=$ `bet` | 0 |
| ProtonProton ← ProtonProton | `alp` $\ne$ `bet` | 11088 |
| ProtonNeutron ← ProtonNeutron | $(0,1)$、$(1,0)$、$(2,3)$、$(3,2)$ | 9432 |
| ProtonNeutron ← ProtonNeutron | 残りの 12 組 | 8316 |

「vertex」の検索は、`grep -rniE "vert(ex|ices)"` を既存のコードと 3 つの資料に掛けた。該当は 0 件だった。

### 9.3 既存の `gen_lst` の出力

既存の `progs/gen_lst.cxx` をビルドして実行し、52 ファイルを作った [決定][確認]。この 52 ファイルが T4 と T6 の基準である。

- ビルドのコマンドは `g++-16 -std=c++17 -O3 -fopenmp -I/opt/homebrew/include progs/gen_lst.cxx -o <repo の外のパス>` である。`g++-16` は Homebrew の GCC 16.2.0、boost は Homebrew の 1.92.0 である。
- Apple clang と Homebrew の libomp の組では、リンクが `Undefined symbols: ___kmpc_dispatch_deinit` で失敗した。
- 実行は repo の直下で行った。`progs/gen_lst.cxx` は出力先 `uca_lst` をコードに持つ。実行の前に `mkdir -p uca_lst` を行った。
- 結果は、52 ファイル、合計 11 MB、保存の成功の行が 52、エラーの行が 0 である。実行は 8 コアの計算機で約 1 分だった。
- `uca_lst/` の中身は、repo の `.gitignore` が除外している。実行の後の `git status` に差分は無い。
- `make` は使わなかった。`Makefile` は `-I ./include` しか持たず、boost と `omp.h` を見つけられない。`-fopenmp` も持たない。`make` の出力先は repo の直下の `gen_lst` と `loadlst` で、`.gitignore` が除外している。
- git が管理する実行ファイル `run` と `run_debug` は、`make` の出力先ではない。この 2 つの名前は、`progs/gen_lst.cxx` のコメントのコマンド(`-o run`、`-o run_debug`)に現れる。

52 ファイルの内訳は、ProtonDM 4、NeutronDbar0 4、rhorho 9、Jpsipi 3、ProtonProton 16、ProtonNeutron 16 である。

### 9.4 hadron_force に同梱の loop list との照合

`proto_general_rule.py` の関数が作った loop list を、hadron_force に同梱の HAL QCD 形式のファイルと比べた [確認]。コマンドは次の 2 つである。`<dir>` は、hadron_force に同梱の loop list のディレクトリ `loop.lst.BM/loop.2b_______.lst`(0.2 節)である。

- `python3 docs/dev/check_scripts/check_hf_files.py docs/dev/check_scripts/proto_general_rule.py <dir>`
- `python3 docs/dev/check_scripts/check_hf_ratio.py docs/dev/check_scripts/proto_general_rule.py <dir>`

| 同梱のディレクトリ | ファイルの数字 | 比べた loop list | 結果 |
|---|---|---|---|
| `loop.ProtDM____ProtDM.lst` | `0`、`1` | Proton DM ← Proton DM | 2 ファイルとも、添字の組の集合と係数が一致。要素の数は 924 |
| `loop.JpsiJpsi_JpsiJpsi.lst` | `00` から `22` の 9 個 | Jpsi Jpsi ← Jpsi Jpsi。slot の flavor は $(c,\bar c;c,\bar c)$ | 9 ファイルとも一致。要素の数は 264、120、480 |
| `loop.Prot__Neut__Prot__Neut_.lst` | `00`、`01`、`10`、`11` | Proton Neutron ← Proton Neutron | 同梱のファイルの要素の数は 2079 と 2358 で、新しい式の 8316 と 9432 の 1/4。同梱の 8874 個の要素は、すべて新しい式の loop list にある。同じ添字の係数の比 (同梱)/(新しい式) は、全要素で 4 |
| `loop.ProtJpsi_ProtJpsi.lst` | `00` から `32` の 12 個 | Proton Jpsi ← Proton Jpsi | 同梱のファイルの要素の数は 252 で、新しい式の 504 の 1/2。同梱の 3024 個の要素は、すべて新しい式の loop list にある。係数の比は、全要素で 2 |
| `loop.NeutDbarZ____ProtDM.lst` | `0`、`1` | Neutron Dbar0 ← Proton DM | 一致しない。要素の数はどちらも 924 で、共通の添字の組は 342 |

- $\rho\rho$ の loop list は、$J/\psi J/\psi$ の loop list と同じである。slot の flavor の名前を付け替えただけの違いだからである(Claude の読み)。要素の数 264、120、480 は、既存の `lst_rhorho_rhorho` の 9 ファイルと同じである。
- 3 行目と 4 行目の比 4 と 2 は、$\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert$ に等しい。同梱のファイルは、proton の 2 つの $u$ の slot を入れ替えて移り合う要素のうち、1 つだけを持つ。圧縮版(0.3 節)に当たる。block がこの入れ替えで反対称なら、2 つの形の loop list は同じ相関関数を与える(Claude の読み)。
- 同梱の 2 つのディレクトリの全要素(8874 個と 3024 個)で、$\xi'_1$ の `cd` の値は $\xi'_3$ の `cd` の値より大きい。ProtonNeutron の 2 個目のハドロンの slot については調べていない。
- 残りの 7 個の同梱のディレクトリは、比べていない。対応するチャネルが、6.4 節の表に無いためである。

## 10. 後で足すための形

spin 3/2 の baryon は、今回は作らない [決定]。後で足せる形にする [決定]。loop list の圧縮版も同じ扱いである [決定]。10.1 節から 10.4 節は spin 3/2 の baryon について、10.5 節は圧縮版について書く。

### 10.1 今回の設計が守る点

- 5.5 節の列挙は、$\chi^{H}$ の非零の成分の列だけを使う。行列が $C\gamma_5$ である、非零の成分が 24 個である、という性質を使わない。
- $\lambda'_h$ の番号 `i_spin` の意味、`i_spin` が動く値の数、ファイル名の数字は、`ChiKind` ごとの 4 つの関数だけが知る(6.2 節)。`Hadron`、`TwoHadronSource`、`generate_looplist` は、`i_spin` を番号としてだけ扱う。
- `i_spin` が 1 桁である、$\lambda'_h$ が 1 個の添字である、という前提を置かない。spin 3/2 の baryon の $\lambda'_h$ は、$(k',\alpha')$ の組になりうる。
- operator の項は $(c;\ q)$ の列で持つ。項の数と、項ごとの flavor の並びに制限を置かない。
- $n_H$ は入力である(5.3 節)。
- 8.2 節の `spin_str` の規則は、spinor の数字を先に、vector の数字を後に並べる。hadron_force の `BB_DecOct` と `BB_DecDec` の分岐は、この並びである。

### 10.2 足すときに編集する場所

| ファイル | 足す内容 |
|---|---|
| `include/General/Chi.hxx` | `ChiKind` の値 1 つと、4 つの関数の `switch` の枝 |
| `include/Core/Invariants.hxx` | source の行列が表に無い場合は、その行列。今の表に $C\gamma_k$ は無い |
| `include/General/Hadron.hxx` | 作り方の関数 1 つ |
| `include/General/HadronCatalog.hxx` | ハドロンの定数 |
| `include/General/Channels.hxx` | チャネルの行 |
| `progs/test_general.cxx` | 新しい種類の検査 |

5.4 節の規則のうち、spin 3/2 の baryon で変わるのは $\chi^{B}$ だけである(Claude の推測)。

- slot、$n_H$、$G$、$\kappa$ の扱いは変わらない。$\Sigma_c^{*++}$ では、ノート Eq. (blkSstar) から、slot の flavor が $(u,u,c)$、$n_H=1/2$ である。
- operator の項は、$(u^{T}C\gamma_k u)c$ を $q=(u,u,c)$、$(u^{T}C\gamma_k c)u$ を $q=(u,c,u)$ と読めば、同じ形 $(c;\ q)$ で書ける。$\Sigma_c^{*++}$ の項は $(1/\sqrt3;\ u,u,c)$ と $(2/\sqrt3;\ u,c,u)$ になる。
- $\chi^{B}$ は、$C\gamma_5$ を別の行列 $X_{k'}$ に替えた形 $\epsilon_{a'_1a'_2a'_3}(X_{k'})_{\alpha'_1\alpha'_2}\delta_{\alpha'_3\alpha'}$ になる。$X_{k'}$ は 10.3 節の 2 で決まる。
- spin 3/2 へ射影した source は、$k'$ についての線形結合である。`chi_nonzeros` が返す列が長くなるだけで、5.5 節の処理は変わらない。

### 10.3 足すときに要る情報

1. 入れるハドロンとチャネル。$\Sigma_c^{*}\bar D$ と $\Sigma_c^{*}\bar D^{*}$ だけか。$\Delta$、$\Sigma^{*}$、$\Xi^{*}$、$\Omega$ も入れるか。baryon 2 個の系も入れるか。
2. source の operator の定義。ノートは sink の operator と block だけを書いている。source の $\bar B_{k',\alpha'}$ の行列 $X_{k'}$ と符号が要る。spin 1/2 の baryon では、ノートの Eq. (barbracket) の脚注が、$C\gamma_5$ が実で $\gamma_4$ と可換である点を使っている。ノートの $C\gamma_k=\mathrm{diag}(\sigma_2\sigma_k,-\sigma_2\sigma_k)$ は、$k=1,3$ で実でない。
3. spin 3/2 への射影を loop list に入れるか。入れない場合、$\lambda'_h$ は $(k',\alpha')$ の組になる。入れる場合、$\lambda'_h$ と射影の係数の定義が要る。
4. ハドロンごとの slot の flavor、$n_H$、operator の項。$\Sigma_c^{*++}$ の値はノートにある。ほかのハドロンの operator は、資料に無い。
5. ファイル名の数字。baryon 2 個の系の規則は 8.2 節の表にある。baryon と meson の系で spin 3/2 の baryon を持つ場合の分岐は、hadron_force に無い。
6. 検査の基準。spin 3/2 の baryon を含む loop list は、この repo に無い。

### 10.4 資料に書かれている内容

| 内容 | 出所 |
|---|---|
| operator $\Sigma_c^{*++}{}_{k,\alpha}=\frac{1}{\sqrt3}\epsilon_{a_1a_2a_3}\big[(u_{a_1}^{T}C\gamma_k u_{a_2})c_{a_3\alpha}+2(u_{a_1}^{T}C\gamma_k c_{a_2})u_{a_3\alpha}\big]$、$k=1,2,3$ | ノート Sec. Operator for the $\Sigma_c^{*}$ |
| block $\mathcal B^{\Sigma_c^{*}}_{k,\alpha}(x;\xi'_1,\xi'_2,\xi'_3)\equiv\frac12\langle\Sigma_c^{*++}{}_{k,\alpha}(x)\,\bar c(\xi'_3)\bar u(\xi'_2)\bar u(\xi'_1)\rangle_F$ | ノート Eq. (blkSstar) |
| `PlusEq_SigmaSZ_snk` を `(Prop_u, Prop_u, Prop_c, sqrt(2.0)/2.0)` で呼ぶと、上の block になる。hadron_force にこの呼び出しは無い。`PID_SigmaCS` は `diag_snk_Bdec` に分岐を持たない | ノート Sec. Operator for the $\Sigma_c^{*}$ |
| spin 3/2 の baryon と meson を組むクラスは、hadron_force に無い | ノート Sec. Operator for the $\Sigma_c^{*}$ |
| ノートは $\Sigma_c^{*}$ を含むチャネルを扱わない。operator は spin 1/2 の成分を含み、spin 3/2 への射影が要る | ノート Sec. Operator for the $\Sigma_c^{*}$ |
| `PlusEq_SigmaSZ_snk` の式は、6 個の置換の和に `perm_norm = 1.0/sqrt(6.0)` と `FactorP` を掛けた形である。block はベクトルの添字 $\mu$ と spinor の添字 $\alpha$ を持つ | hadron_force 説明書 7.4 節 |
| `FactorP` は、`PID_Delta` (u,u,u) と `PID_Omega` (s,s,s) で `sqrt(6.0)/6.0`、`PID_SigmaS` (u,u,s) と `PID_XiS` (u,s,s) で `sqrt(2.0)/2.0` である | hadron_force 説明書 7.4 節 |
| spin 3/2 の baryon の operator は、`docs/BaryonOperators.pdf` に無い | hadron_force 説明書 7.4 節 |
| `BB_DecOct` と `BB_DecDec` では、`load_loop_lst_sub` の中に `lst` へ代入する文が無い。decuplet を含む source を持つ 6 クラスは、`hal_run.C` でコメントアウトされたブロックにだけ現れる | hadron_force 説明書 8.8 節 |
| 古い生成コードは、source の行列に $\gamma_n C$ を使う。spin 3/2 への射影と規格化の因子は持たない | looplist 説明書 |

looplist 説明書の行は、サブエージェントの報告による。Claude は、その行の原文を開いていない。

### 10.5 loop list の圧縮版

圧縮版(0.3 節)は、今回は作らない [決定]。後で足せる形にする [決定]。

圧縮版が同じ相関関数を与える条件は、次の 2 つである(Claude の読み)。

- $G_{H_1}\times G_{H_2}$ の元 $g$ について、$\mathcal C_{\lambda'}(\xi'_{g(1)},\dots,\xi'_{g(n_q)})={\rm sgn}(g)\,\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})$ が成り立つ。5.4 節の $\pi\in G$ の和から出る性質である。
- block の積が、同じ入れ替えで ${\rm sgn}(g)$ 倍になる。hadron_force の block の性質で、この repo からは確かめられない。

この 2 つが成り立てば、$\mathcal C_{\lambda'}$ と block の積の和は、$g$ で移り合う要素の組ごとに 1 個の要素 $\xi^{\rm rep}$ の和に $\lvert G_{H_1}\rvert\lvert G_{H_2}\rvert$ を掛けた量になる。9.4 節の比 4 と 2 は、この因子に等しい。

今回の設計が守る点は次の 4 つである。

- `build_looplist` は、圧縮版でない loop list を `LoopList` として返す。ファイルに書く処理は `generate_looplist` にある(6.5 節)。圧縮版は、`LoopList` と sink から `LoopList` を作る関数 1 つとして、この 2 つの間に足せる。
- `Hadron` は、$\lvert G_H\rvert$ だけでなく、$G_H$ の元の列を返す関数 `G()` を持つ。`size_G()` は、その列の長さを返す。圧縮版の関数が要る入力である。
- `info.txt` は、loop list の形を 1 行で持つ(8.4 節)。今回作るファイルと、後で作る圧縮版のファイルを、`info.txt` で見分けるためである。hadron_force のパスは、2 つの形を区別しない。同梱の圧縮版のファイルも `perm_full/` にある。
- 検査(9.1 節)は、`build_looplist` が返す `LoopList` を調べる。圧縮版を足しても、T1 から T6 の基準は変わらない。

足すときに要る内容は次のとおりである。

1. $\xi^{\rm rep}$ の選び方。同梱の 2 つのディレクトリについて分かっている内容は、9.4 節に書いた。
2. 1 つ目の条件を、圧縮の前に全要素で調べる検査。
3. 圧縮版を選ぶ引数と、`info.txt` の値。
4. 検査の基準。同梱の `loop.Prot__Neut__Prot__Neut_.lst` の 4 ファイルと `loop.ProtJpsi_ProtJpsi.lst` の 12 ファイルが使える。

## 11. 完成時の既存コードの削除

完成時に、要らなくなった既存のコードを消す [決定]。消すファイルは、完成時にユーザーが決める [未定]。

### 11.1 消す候補と残すファイル

| 区分 | ファイル |
|---|---|
| 消す候補 | `include/NN_NN.hxx`、`include/NDbar_ProtonDM.hxx`、`include/Jpsipi_Jpsipi.hxx`、`include/rhorho_rhorho.hxx`、`include/PermutationTables.hxx`、`progs/gen_lst.cxx`、`include/LoadCore.hxx`、実行ファイル `run`、`run_debug` |
| 新しいコードが使うので残す | `include/Core/LoopList.hxx`、`include/Core/Permutation.hxx`、`include/Core/Invariants.hxx` |
| 新しいコードは使わない。消すかは完成時に決める | `progs/LoopWrapper.py`、`progs/ListTransformer.py`、`progs/loadlst.cxx`、`transform_lst.sh` |

`include/Core/QIndexUtil.hxx` と `include/Core/Debug.hxx` を新しいコードが使うかは、実装で決まる。

### 11.2 消した後の比較の方法 [提案]

- 比較の相手は、branch 名 `main` ではなく、commit の番号 `e698fc9` で指す。`main` は後で変わりうる。`e698fc9` は branch `general-listgen` の祖先なので、消した後も手元の履歴に残る。
- 既存のコードが要るときは、`git worktree add --detach <ディレクトリ> e698fc9` で、その commit の中身を別のディレクトリに取り出す。取り出しに通信は要らない。
- 取り出した既存のコードをビルドして 52 ファイルを作る手順は、9.3 節と同じである。この手順を script にして repo に置く。
- T6 は、52 ファイルのディレクトリを引数に取るので、消した後も変わらない。
- T4 の既存の 6 種類の基準は、52 ファイルから取った要素の数の表として、検査のコードに書く。
- T7 の定数のバイト列は、検査のコードの中にある。`progs/LoopWrapper.py` を消した後も、T7 は変わらない。
- T1 は `include/PermutationTables.hxx` を読むので、消した後は動かない。T1 を消すか、6 個の表を検査用のデータとして残すかは、完成時に決める。T6 は、要素ごとに比べるので、T1 が調べる内容を含む。

## 12. 文書の扱い

### 12.1 最終の成果物

最終の成果物は、コードと、説明書の md と tex である [決定]。この文書、実装計画、式の確認用のスクリプトは、完成時に repo から消す [決定]。消した後も git の履歴に残す [決定]。

### 12.2 この文書と実装計画の置き場所

この文書を `docs/dev/spec_general_listgen.md`、実装計画を `docs/dev/plan_general_listgen.md` に置き、branch `general-listgen` に commit する [決定]。git の履歴に残すには、消す前に commit する必要があるためである。

- origin は他人の public な repo である。ホームディレクトリ以下の絶対パスは書かない [決定]。資料は 0.2 節の名前で指す。
- この文書は、公開されていない資料(ノート、hadron_force 説明書、hadron_force のコード)の式、行番号、ファイル名を引いている。ユーザーは、この内容を branch に置くことを了承した [決定]。
- 式の確認用のスクリプトは、`proto_general_rule.py`、`check_legacy_files.py`、`check_hf_files.py`、`check_hf_ratio.py` の 4 個である。`docs/dev/check_scripts/` に置き、この文書と同じ branch に commit する [決定]。この文書と同じく、完成時に消す [決定]。

### 12.3 消せるようにするために守る点

- コード、コメント、検査、log、`info.txt` は、この文書と実装計画を、名前でも節の番号でも引かない。T1 から T8 の番号も使わない。
- 実装と検査は、`docs/dev/check_scripts/` のスクリプトを呼ばない。
- コードのコメントは、式を自立して書く(13.2 節)。
- 完成したコードを使うために要る内容は、すべて説明書に書く。説明書は、この文書と実装計画を引かない。
- 説明書は、コードが完成した後に、コードと出力から書く。この文書の文を写さない。値(要素の数、$K_{\rm uca}$ の一覧)は、完成したコードの出力から取り直す。
- 説明書の md と tex は、節と式を 1 対 1 に保つ [提案]。md を先に書き、tex は md から作る。

### 12.4 この文書の節と説明書の節の対応 [提案]

| この文書の節 | 説明書の節 | 扱い |
|---|---|---|
| 0.3 記号 | Notation | 移す。`include/General/` の名前は完成したコードに合わせる |
| 1 目的、2 範囲 | Overview and scope | 移す。範囲は、完成したコードが扱う内容として書く |
| 5 式 | Formulas | 移す |
| 6.2 $\chi^{H}$ の種類、6.3 `Hadron` | Hadron catalog。ハドロンの足し方 | 移す。`Neutron` の規約の説明を含む |
| 6.4 チャネルの表 | Channel table。チャネルの足し方 | 移す |
| 7 処理の流れ、8 出力 | Usage。Output layout | 移す |
| 9.1 検査、9.3 既存の出力、11.2 比較の方法 | Tests and reference data | 移す。基準の作り方を手順として書く |
| 10 spin 3/2 | Extending the code | 移す。10.3 節と 10.4 節は、未解決の項目として書く |
| 3 制約、4 検討した案、9.2、9.4 の経緯、13、14、15、16 | 無し | 移さない。git の履歴に残る |

9.4 節の照合のうち、8.2 節の桁の意味の根拠になる部分は、説明書の Output layout に結果だけを書く。

### 12.5 完成時の手順

1. 説明書の md と tex を書く。
2. ユーザーが説明書を確認する。
3. この文書、実装計画、`docs/dev/check_scripts/` を消す commit を作る。
4. 11 節に従って、既存のコードを消す。

説明書の言語と置き場所は未定である [未定]。Claude の案は、英語で書き、`docs/general_looplist_manual.md` と `docs/general_looplist_manual.tex` に置く形である。英語にする理由は、コメントと commit message が英語で、origin を他の人も読むためである。

## 13. 書き方

### 13.1 変数の書き分け [提案]

| 変数の種類 | 書き方 | 例 |
|---|---|---|
| 新しい型の data member | 末尾に `_`(既存の `LoopList`、`QuarkIndices` と同じ) | `slots_`、`terms_` |
| 関数の引数 | 入力は `const&`、出力は戻り値。作業領域を引数で渡さない | `make_W(sink, source)` |
| 関数内の一時変数 | 使う直前に `const` で宣言する | `const int alp0 = ...` |
| ループをまたいで使い回す作業領域 | 接頭辞 `work_` | `work_cd` |
| ループ変数 | 何の番号かを名前に入れる | `i_slot`、`i_term`、`k_perm`、`i_spin1` |
| spin の添字 | $\chi^{H}$ の種類の中では、既存のコードの名前を使う | `alp`、`mu` |
| チャネルとハドロンの設定 | `HadronCatalog.hxx` と `Channels.hxx` の定数だけに置く | `Proton`、`channels` |

既存の `Eval_*_sub` は、作業領域 `qiperm` を引数で受け取る。新しいコードはこの形を採らない。

### 13.2 コメント

- コメントは英語で書く [決定]。
- コメントに書くのは、破ると黙って壊れる不変条件と、実装が置いている前提に限る。数値、検証の結果、設計の経緯は書かない。
- コメントは式を自立して書き、非公開の資料(ノート、hadron_force 説明書)の名前を引かない [提案]。origin が public だからである。

## 14. 承認のときに確認する事項

### 14.1 ユーザーの回答が要る事項 [未定]

1. 説明書の言語と置き場所(12.5 節)。説明書を書く時点で決めればよい。
2. 完成時に消すファイル(11.1 節)。完成時に決める。

### 14.2 Claude の案 [提案]

結果への影響が大きい順に並べる。

1. $K_{\rm uca}$ の規則と 16 行の値(8.1 節)。3 つの行は hadron_force の `rfile_uca` の文字列を指定し、残りは略号から作る。
2. `spin_str` の規則(8.2 節)。
3. 非相対論的な source と `perm_outer_baryon` の loop list を、今回は作らない(2.2 節)。
4. 最初に入れるハドロン 11 個とチャネル 16 行(6.3 節、6.4 節)。
5. `baryon_Cg5` の `i_spin` を $0,\dots,3$ にする(6.2 節)。
6. spin 3/2 の baryon と圧縮版を後で足すために守る点(10.1 節、10.5 節)。
7. チャネルごとに `info.txt` を書く。同じ名前のファイルがあれば止まる(8.4 節)。
8. hadron_force に同梱の loop list との照合を検査に入れる(9.1 節の T8)。
9. HAL QCD 形式の書き込みの検査の方法(9.1 節の T7)。検査の実行に Python を使わない。
10. 完成時に消した後の比較の方法(11.2 節)。
11. この文書の節と説明書の節の対応(12.4 節)。
12. 新しいコードは C++17、boost なし、OpenMP なし(3 節)。
13. 変数の書き分け(13.1 節)と、コメントに非公開の資料の名前を引かない方針(13.2 節)。

## 15. 実装者に任せる事項

- 6.1 節のファイルの分け方の細部。`HadronCatalog.hxx` と `Channels.hxx` の 2 つは、この名前と役割で置く。
- ordering を列挙する方法。$n_q\le6$ なので、$n_q!$ 個を調べる方法でよい。
- 要素を足し合わせる容器の種類。
- コマンドラインの引数を読む方法。
- 検査の書き方。外部の検査用のライブラリは使わない。
- `Makefile` に足す行の書き方。
- git の commit の番号を `info.txt` に入れる方法。
- ディレクトリを作る方法。C++17 の `std::filesystem` を使ってよい。

## 16. 気づいた点(修正しない)

既存のコードについて。

- `include/Core/LoopList.hxx` は、`std::sort` を使うが、`<algorithm>` を include していない。
- `include/Core/Invariants.hxx` は、`std::logic_error` を使うが、`<stdexcept>` を include していない。
- `LoopList` の 5 引数の constructor は、move した後の引数の大きさを比べている。
- `Makefile` は、boost と OpenMP の include のパスと、`-fopenmp` を持たない。
- 既存の `Eval_*` は、保存の例外を捕まえて表示だけを行う。`progs/gen_lst.cxx` は、その後に `UCA list generation: success` と表示する。
- `run` と `run_debug` は、x86-64 の Linux 用の実行ファイルで、git が管理している。
- `refs/uca_looplist_manual.pdf` が引く `refs/check_formula.py` は、`refs/` に無い。
- `progs/gen_lst.cxx` は、Apple clang と Homebrew の libomp の組でリンクできなかった(9.3 節)。
- `progs/gen_lst.cxx` は、`omp_set_num_threads(32)` をコードに持つ。
- `transform_lst.sh` は、Python のパス `$HOME/anaconda3/bin/python3.12` をコードに持つ。
- `progs/ListTransformer.py` は、出力の名前を入力のファイル名の末尾から作る。別のディレクトリにある同じ名前のファイルを与えると、出力が同じ名前になる(8.5 節)。

hadron_force に同梱の loop list について。

- `loop.Prot__Neut__Prot__Neut_.lst` と `loop.ProtJpsi_ProtJpsi.lst` は、新しい式の loop list の 1/4 と 1/2 の要素を持つ(9.4 節)。`loop.ProtDM____ProtDM.lst` は、圧縮版でない形である。新しいコードが作る ProtonNeutron の loop list は、同梱のファイルの 4 倍の要素を持つ。
- `loop.NeutDbarZ____ProtDM.lst` は、新しい式の loop list と一致しない(9.4 節)。hadron_force 説明書 7.7 節が誤りと書いているファイルである。
- `NBS_2Mvec.C` の 2 つの PID は、同じ `rfile_uca`(`loop.JpsiJpsi_JpsiJpsi.lst`)を持つ(8.1 節)。
