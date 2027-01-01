# $P_W$・$P_{\mathcal C}$ の導入と、ファイルの役割の整理

- 作成日: 2027-01-01
- 起点: branch `general-listgen` の commit `cbfd3cd`。この時点で、コードと説明書に未コミットの変更は無い
- 状態: コミット A、コミット B、説明書の変更のすべてが済み
- 「説明書」は `docs/general_looplist_manual/general_looplist_manual.md` を指す

## 1. 目的

説明書の $W_{\lambda'}$ は、色とスピンの因子 $\chi_{\lambda'}$ を含む。コードの `make_W` が作る `WTensor` は、$\chi_{\lambda'}$ を含まない。同じ W という名前が、2 つの違う量を指している。

この変更では、次の 3 点を行う。

1. `make_W` が作る量を関数 $P_W$ と定義し、`make_W` と `WTensor` の名前をやめる。
2. $\mathcal C_{\lambda'}$ の側で $P_W$ に対応する量を、関数 $P_{\mathcal C}$ と定義する。今の `make_perms` が作る permutation table がこれに当たる。
3. 説明書では、$W_{\lambda'}$ を $P_W$ と $\chi_{\lambda'}$ で、$\mathcal C_{\lambda'}$ を $P_{\mathcal C}$ と $\chi_{\lambda'}$ で表す。

コードは $P_W \to P_{\mathcal C} \to \mathcal C_{\lambda'}$ の順に計算する。$W_{\lambda'}$ は計算しない。今のコードもこの順に計算しているので、コードの変更は名前と型の変更になる。

あわせて、`include/` のファイルの役割を 3 点整理する。

1. 行の型 `Permutation` を `PRow` に改名し、`P_W.hxx` に置く(4.1 節、4.3 節)。
2. テストだけが使う `chi_dense` と `eval_dense` を、`test_general.cxx` に移す(4.3 節)。
3. 出力のパスを決める関数を `Generate.hxx` から分け、`ListPath.hxx` に置く(4.5 節)。

変更は 2 つのコミットに分ける。コミット A は、$P_W$ と $P_{\mathcal C}$ の導入と、上の 1 と 2 である。コミット B は、上の 3 である。

## 2. 記号

$P_W$ と $P_{\mathcal C}$ のほかは、説明書で使っている記号である。

| 記号 | 定義 | コードでの名前 |
|---|---|---|
| $n_q$ | sink の 2 個のハドロンの slot の数の和 | `sink.slots().size()` |
| $f_i$ | slot $i$ のフレーバー。$i=1,\dots,n_q$ | `sink.slots()[i-1]` |
| $\xi'_i$ | slot $i$ の、source の色と Dirac の添字の組 | `LoopList::idx(k)[i-1]` |
| $\lambda'$ | source の 2 個のハドロンのスピンの添字の組 | `i_spin1`、`i_spin2` |
| $\chi_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})$ | source の 2 個のハドロンの、色とスピンの因子の積 | `chi_nonzeros` の 2 つの結果の積 |
| terms | source の演算子の項 | `source.terms()` |
| $c$、$q_j$ | 1 つの項の係数と、その項の $j$ 番目の場のフレーバー | `OperatorTerm::coef_`、`OperatorTerm::flavors_[j-1]` |
| $\tilde\ell$ | $1,\dots,n_q$ の置換で、すべての $j$ で $q_j=f_{\tilde\ell_j}$ を満たすもの。項ごとに 1 つ選ぶ | `matching_orderings(sink.slots(), term.flavors_)` の最初の要素 |
| $G$ | $1,\dots,n_q$ の置換 $\pi$ のうち、すべての $i$ で $f_{\pi(i)}=f_i$ を満たすものの群 | `enumerate_G(sink.slots())` |
| $\kappa$ | sink の block の規格化から決まる数。$\kappa=1/(n_{H_1}\lvert G_{H_1}\rvert\,n_{H_2}\lvert G_{H_2}\rvert)$ | `sink.kappa()` |
| ${\rm sgn}$ | 置換の符号。偶置換で $+1$、奇置換で $-1$ | `sgn`(今の `sign_of`) |
| $p=(p_1,\dots,p_{n_q})$ | $1,\dots,n_q$ の置換。$P_W$ と $P_{\mathcal C}$ の引数 | `PRow::p[j-1]` $=p_j-1$(今の `Permutation::idx[j-1]`) |
| $\delta(p;p')$ | 2 つの置換 $p$、$p'$ の Kronecker delta。$\delta(p;p')=\prod_{j=1}^{n_q}\delta_{p_j,p'_j}$。$p'=(3,1,2,4,5)$ のとき $\delta(p;31245)$ と書く | |
| $\pi\circ\tilde\ell$ | $(\pi\circ\tilde\ell)_j=\pi(\tilde\ell_j)$ で決まる置換 | `pi[row.p[j-1]]`。`row` は `P_W` の行 |
| $P_W(p)$ | 式 (3.3.1) | `P_W`(新しい名前) |
| $P_{\mathcal C}(p)$ | 式 (3.4.3) | `P_C`(新しい名前) |

$\kappa$ の式の $n_{H_h}$ は、sink のハドロン $H_h$ の block の前に付く因子(`Hadron::n()`)である。$\lvert G_{H_h}\rvert$ は、$H_h$ の slot だけで作った同じ群の要素の数(`Hadron::size_G()`)である。

$\sum_p$ は、$1,\dots,n_q$ の置換 $n_q!$ 個すべてについての和である。$\sum_{\rm terms}$ は、$\tilde\ell$ が存在する項についての和である。

## 3. 式

式の番号は、変更後の説明書での番号である。

### 3.1 $P_W$ と $W_{\lambda'}$(説明書 3.3 節)

$$P_W(p)=\sum_{\rm terms}c\;{\rm sgn}(\tilde\ell)\;\delta(p;\tilde\ell) \tag{3.3.1}$$

$$W_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_p P_W(p)\;\chi_{\lambda'}(\xi'_{p_1},\dots,\xi'_{p_{n_q}}) \tag{3.3.2}$$

式 (3.3.1) を式 (3.3.2) に代入すると、今の説明書の式 (3.3.1) になる。$W_{\lambda'}$ の定義は変わらない。

### 3.2 $P_{\mathcal C}$ と $\mathcal C_{\lambda'}$(説明書 3.4 節)

式 (3.4.2) は、今の説明書の式のまま残す。

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,W_{\lambda'}(\xi'_{\pi(1)},\dots,\xi'_{\pi(n_q)}) \tag{3.4.2}$$

$P_W$ から $P_{\mathcal C}$ への変換は次の式である。

$$\begin{aligned}P_{\mathcal C}(p)&=\kappa\sum_{\pi\in G}{\rm sgn}(\pi)\,P_W\bigl(\pi^{-1}(p_1),\dots,\pi^{-1}(p_{n_q})\bigr)\\&=\kappa\sum_{\rm terms}\sum_{\pi\in G}c\;{\rm sgn}(\tilde\ell)\,{\rm sgn}(\pi)\;\delta(p;\pi\circ\tilde\ell)\end{aligned} \tag{3.4.3}$$

$$\mathcal C_{\lambda'}(\xi'_1,\dots,\xi'_{n_q})=\sum_p P_{\mathcal C}(p)\;\chi_{\lambda'}(\xi'_{p_1},\dots,\xi'_{p_{n_q}}) \tag{3.4.4}$$

式 (3.4.4) は、式 (3.3.2) を式 (3.4.2) に代入すると得られる。代入した $\chi_{\lambda'}$ の $j$ 番目の引数は $\xi'_{\pi(\tilde\ell_j)}$ なので、$p=\pi\circ\tilde\ell$ と置く。

$P_W$ と $P_{\mathcal C}$ は $\lambda'$ に依らない。$P_W$ は、同じフレーバーの slot が複数あるとき、$\tilde\ell$ の選び方に依る。$P_{\mathcal C}$ は、$G$ についての和を取るので、$\tilde\ell$ の選び方に依らない。

`LambC_DbarZ_Prot__EtaC_` では、slot 3 と 4 がどちらも u なので、$\tilde\ell$ の選び方が 2 通りある。

| $\tilde\ell$ | $P_W(p)$ | $P_{\mathcal C}(p)$ |
|---|---|---|
| (3, 2, 4, 1, 5)。コードが選ぶ $\tilde\ell$ | $\delta(p;32415)$ | $\delta(p;32415)-\delta(p;42315)$ |
| (4, 2, 3, 1, 5) | $-\delta(p;42315)$ | $\delta(p;32415)-\delta(p;42315)$ |

手で導いた結果とコードの出力を比べるときは、$P_{\mathcal C}$ を使う。

### 3.3 例: `LambC_DbarZ_LambC_DbarZ`

sink の slot は $(f_1,\dots,f_5)=$ (c, d, u, u, cbar) で、$\kappa=1$ である。$G$ の要素は、恒等置換と、slot 3 と 4 の入れ替えの 2 個である。source の 3 個の項の $\tilde\ell$ は (1, 2, 3, 4, 5)、(3, 1, 2, 4, 5)、(2, 3, 1, 4, 5) で、どれも ${\rm sgn}(\tilde\ell)=+1$ である。

$$P_W(p)=\frac{1}{\sqrt6}\bigl(\delta(p;12345)+\delta(p;31245)-2\,\delta(p;23145)\bigr)$$

$$P_{\mathcal C}(p)=\frac{1}{\sqrt6}\bigl(\delta(p;12345)-\delta(p;12435)+\delta(p;31245)-\delta(p;41235)-2\,\delta(p;23145)+2\,\delta(p;24135)\bigr)$$

式 (3.4.3) の 2 つの形を別々に数値で計算し、どちらもこの $P_{\mathcal C}(p)$ と一致することを確かめた。`SgCPP_DM____LambC_DbarZ` と `SgCPP_DbarZ_SgCPP_DbarZ` についても、2 つの形は一致し、`test_perms_hidden_charm` の期待値を再現した。

## 4. コードの変更

### 4.1 名前

関数、型、ファイルの名前は、数式の記号 $P_W$、$P_{\mathcal C}$ に合わせる。変数は、型の名前 `P_W`、`P_C` を隠さないように、小文字の `pw`、`pc` にする。

| 今の名前 | 変更後の名前 |
|---|---|
| `make_W(sink, source)` | `make_P_W(sink, source)` |
| `make_perms(W, sink)` | `make_P_C(pw, sink)` |
| 型 `WTensor` | 型 `P_W` |
| permutation table の型 `std::vector<Permutation>` | 型 `P_C` |
| 行の型 `WRow{ltilde, coef}` と `Permutation{idx, value}` | 行の型 `PRow{p, value}` |
| `sign_of` | `sgn` |
| `WTensor.hxx` | `P_W.hxx` |
| `Perms.hxx` | `P_C.hxx` |
| `Core/Permutation.hxx` | 消す。`PRow` は `P_W.hxx` に置く |
| 変数 `W`、`perms` | `pw`、`pc` |

`Permutation{idx, value}` は、置換 $p$ と値の組である。置換だけを表す型ではなく、変更後は `P_W` と `P_C` の行としてだけ使う。そのため、名前を `PRow` に変え、`P_W` と同じファイルに置く。

変更後の名前は、`include/`、`progs/`、説明書の中の既存の名前と衝突しない。

### 4.2 型と関数

```cpp
// include/General/P_W.hxx

// One row (p, value) of P_W or P_C. p is stored from 0: p[j] = p_{j+1} - 1.
struct PRow { std::vector<int> p; double value; };

// The function P_W(p) of the permutations p of 1..nq.
// P_W(p) is the sum of value over the rows with this p, and 0 if there is no such row.
struct P_W { std::vector<PRow> rows; };

// One row per source term that has an ordering ltilde: p = ltilde, value = c * sgn(ltilde).
P_W make_P_W(const TwoHadronSink& sink, const TwoHadronSource& source);

// "%+.4f*{digits}" of one row, digits[j] = p[j] + 1. Example: +0.4082*{31245}
std::string to_string(const PRow& row);
// The rows of P_W joined by one space.
std::string to_string(const P_W& pw);

// include/General/P_C.hxx

// The function P_C(p), stored in the same way as P_W(p).
struct P_C { std::vector<PRow> rows; };

// One row per row of pw and per pi in G: p[j] = pi[row.p[j]], value = kappa * row.value * sgn(pi).
P_C make_P_C(const P_W& pw, const TwoHadronSink& sink);

// include/General/BuildLoopList.hxx
BuildResult build_looplist(const P_C& pc, const TwoHadronSource& source, int i_spin1, int i_spin2);
```

- `P_W` と `P_C` は、中身が同じでも別の型にする。同じ型にすると、`pw` を `build_looplist` に渡してもコンパイルが通り、間違った list ができる。
- 同じ $p$ を持つ行が 2 つできるのは、同じフレーバーの並びを持つ項が演算子に 2 つあるときだけである。そのときも `build_looplist` は全行を足すので、結果は式 (3.4.4) に一致する。

### 4.3 コミット A のファイルごとの作業

| ファイル | 作業 |
|---|---|
| `include/General/WTensor.hxx` | `P_W.hxx` に改名する。型 `PRow` と `P_W`、`make_P_W`、`PRow` と `P_W` の `to_string` を置く |
| `include/General/Perms.hxx` | `P_C.hxx` に改名する。型 `P_C` と `make_P_C` を置く |
| `include/Core/Permutation.hxx` | 消す |
| `include/General/Ordering.hxx` | `sign_of` を `sgn` に改名する |
| `include/General/BuildLoopList.hxx` | `build_looplist` の引数を `P_C` にする。`chi_dense` と `eval_dense` を `test_general.cxx` に移す。コメントの `perms` を直す |
| `include/General/Generate.hxx` | 関数名、変数名、include を直す。4.4 節の出力を直す |
| `progs/test_general.cxx` | 関数名と型を直す。`check_W_rows`、`test_W_rows`、`perms_map` を `check_P_W`、`test_P_W`、`P_C_map` に変える。`test_perms_hidden_charm` を `test_P_C_hidden_charm` に変える。`test_sign_of` を `test_sgn` に変える。`chi_dense` と `eval_dense` を、このファイルの関数として置く。`test_P_C_hidden_charm` に、`LambC_DbarZ_LambC_DbarZ` の `P_C` の 6 行の `to_string` の確認を足す。今ある期待値は変えない |

`Makefile` は `include/General/*.hxx` と `include/Core/*.hxx` をまとめて読むので、コミット A でも B でも変更は要らない。

### 4.4 コミット A による出力の変更

| 出力 | 今 | 変更後 |
|---|---|---|
| log と `info.txt` | `W = +0.4082*{12345} ...` | `P_W = +0.4082*{12345} ...` |
| log | `perm rows per source term: ...` | `P_C rows per source term: ...` |
| `info.txt` | `perm = idx=(0, 1, 3, 2, 4) value=-0.40824829046386307` | `P_C = -0.4082*{12435}` |
| 例外文 | `the permutation table is empty` | `P_C is empty` |

生成済みの `info.txt` は、今の項目名のまま残る。`include/` と `progs/` には、`info.txt` の `W` と `perm` を読むコードは無い。

`+0.4082*{31245}` は、$P_W(p)$ の項 $+0.4082\,\delta(p;31245)$ を表す。`P_C` の行も同じ書式にする。`{…}` の中の数は $p_j$ で、今の `idx=` の後の数 $p_j-1$ より 1 大きい。

`P_W` は、全項を 1 行に書く。`P_C` は、1 項を 1 行に書き、各行の先頭に `P_C = ` を付ける。`info.txt` の 1 行は 1 つの `key = value` であり、`source_term` と `file` も同じ key を行ごとに繰り返している。`LambC_DbarZ_LambC_DbarZ` の `info.txt` では、次のようになる。

```
P_W = +0.4082*{12345} +0.4082*{31245} -0.8165*{23145}
P_C = +0.4082*{12345}
P_C = -0.4082*{12435}
P_C = +0.4082*{31245}
P_C = -0.4082*{41235}
P_C = -0.8165*{23145}
P_C = +0.8165*{24135}
```

`P_C` の係数は、17 桁から小数 4 桁になる。係数は $\pm\kappa c$ で、$\kappa$ と $c$ は同じ `info.txt` の `kappa` と `source_term` に 17 桁で残る。

loop list のファイルの名前と中身は変えない。

### 4.5 コミット B: `ListPath.hxx`

`Generate.hxx` の次の 5 個を、新しいファイル `include/General/ListPath.hxx` に移す。名前と中身は変えない。

| 名前 | 内容 |
|---|---|
| `spin_str` | ファイル名 `loop_lst.<spin_str>` の数字の列 |
| `two_hadron_dir_name` | ディレクトリ名 `loop.2b_______.lst` |
| `channel_dir` | channel のディレクトリのパス |
| `list_path` | list のファイルのパス |
| `duplicate_paths` | 2 回以上現れるパスの列 |

この 5 個は、hadron_force が読むディレクトリ名とファイル名を決める。`Generate.hxx` に残る `generate_looplist` は、計算、確認、保存の流れを決める。

`Generate.hxx` と `test_general.cxx` に `ListPath.hxx` の include を足す。コミット B では、出力は変わらない。

## 5. コードの確認

次の作業を、コミット A と B のそれぞれの変更の後に行う。作業は repo の外の作業ディレクトリで行う。repo の中では `make` を実行しない。

1. commit `cbfd3cd` の `include/` と `progs/` を、変更前のコードとして作業ディレクトリに取り出す。
2. 変更前と変更後の `gen_lst_general` と `test_general` を、`Makefile` と同じオプションでコンパイルする。
3. 変更後の `test_general` を実行する。
4. 変更前と変更後の `gen_lst_general` で、`channels` の全行の list を作る。
5. `loop_lst.*` の全ファイルが、バイト単位で一致することを確かめる。
6. `info.txt` を比べる。変更前の `W` の行は項目名を `P_W` に変え、`perm` の行は `P_C` の書式に直してから比べる。違いが `revision` と `created` の行だけであることを確かめる。

`test_general` の `sparse_against_dense` は、比べる両方の計算に同じ `P_C` を使う。そのため、`P_C` の誤りはこのテストでは見つからない。手順 5 の比較は、この誤りも見つけられる。

## 6. 説明書の変更

今後追加していくもの(catalog のハドロン、フレーバー、channel)の一覧と個数は、説明書に載せない。説明に要る例だけを載せる。`HadronCatalog.hxx` の行番号も引用しない。

| 節 | 作業 |
|---|---|
| 1.1 | プログラムが計算する式の番号を、(3.4.2) から (3.4.4) に直す |
| 1.2 | 表の手順 2 と 3 を、$P_W$ と `make_P_W`、$P_{\mathcal C}$ と `make_P_C` に直す。手順 4 の「permutation table」を $P_{\mathcal C}$ に直す |
| 2.1 | フレーバーの一覧を、例に変える |
| 2.2 | `WTensor.hxx` と `Perms.hxx` の引用を、`P_W.hxx` と `P_C.hxx` に直す |
| 2.5 | catalog の表を外す。hadron_force の block から `slots`、`n`、`terms` が決まる様子を、`Proton`、`Neutron`、`LambdaC`、`Dbar0` を例に説明する節にする |
| 3.3 | 見出しに $P_W$ を入れる。式 (3.3.1) と式 (3.3.2) を置く。`make_P_W` と `P_W` の説明に直す。$\tilde\ell$ の選び方で $P_W$ が変わることを、3.2 節の例で示す |
| 3.4 | 見出しの「permutation table」を $P_{\mathcal C}$ に直す。式 (3.4.3) と式 (3.4.4) を置く。記号 $v$ を消す。`make_P_C` と `P_C` の説明に直す |
| 3.5 | `build_looplist` が計算する式を (3.4.4) に直す。手順の $(p,v)$ を、`P_C` の行に直す |
| 3.6 | 表の「$p$ and $v$」の 2 列を消し、$P_W(p)$ と $P_{\mathcal C}(p)$ を $\delta(p;31245)$ の形の式で書く(この文書の 3.3 節) |
| 4.3 | 同じ list を読む channel の 2 つの表を外し、例に変える |
| 5.3、5.4、6.4 | log、例外文、`info.txt` の例と説明を、4.4 節の出力に合わせる。6.4 節の、小数 4 桁に丸める係数の説明に `P_C` を足す |
| 6.1、6.2 | `channel_dir`、`list_path`、`spin_str` の引用を `Generate.hxx` から `ListPath.hxx` に直す |
| 7.2 | テストの名前 `W_rows` を `P_W` に、`perms_hidden_charm` を `P_C_hidden_charm` に、`sign_of` を `sgn` に直す。`sparse_against_dense` の式の番号を (3.4.4) に直す |
| 8.4 | catalog のハドロンの名前を挙げる記述を外す |

`general_looplist_manual_tex/` の `MD_CONVENTIONS.md` と `sample/sample.md` も `Perms.hxx` を引用の例に使っている。この 2 つの引用も `P_C.hxx` に直す。

`body.tex` と PDF は、`build.sh` が md から作る。手では編集しない。

説明書は commit `f6536bf` のコードの行番号を引用している。説明書を直すときに、冒頭と 1.4 節の commit を新しい commit に変え、次のファイルを引用する行番号を合わせ直す。

- この変更で行が動くファイル: `Generate.hxx`、`BuildLoopList.hxx`、`P_C.hxx`(今の `Perms.hxx`)、`P_W.hxx`(今の `WTensor.hxx`)、`test_general.cxx`。引用は、上の表の節のほかに 4.1、4.3、5.2、6.3、6.5、7.1、7.3、8.3、8.4 節にもある。

`f6536bf` から `cbfd3cd` までに変わったコードは、`Channels.hxx` と `HadronCatalog.hxx` だけである。変更後の説明書は、この 2 つのファイルの行番号を引用しない。

## 7. 進める順

1. コミット A の変更と、5 節の確認を行う。変更は未コミットのまま残す。
2. ユーザーが差分を確認し、コミットを依頼する。
3. コミット B の変更と、5 節の確認を行う。変更は未コミットのまま残す。
4. ユーザーが差分を確認し、コミットを依頼する。
5. 説明書の md を変更する。
6. `build.sh` を実行し、`body.tex` と PDF を作り直す。実行の前に承認を得る。
7. ユーザーが差分を確認し、コミットを依頼する。

コードを先にコミットするのは、説明書が引用する commit と行番号を確定させるためである。

## 8. 範囲に含めない事項

- 生成済みの list と `info.txt` の作り直し。
- `nc`、`nd`、`dim` の置き場所。今は `Chi.hxx` にあり、`HalFormat.hxx` は `nc` と `nd` を使うために `Chi.hxx` を読んでいる。
- `LoopList` の使われていないメンバー関数 `label`、`set_label`、`entry`、`clear`、`empty`、`idx_data`、`values_data`。
- `include/Core/` と `include/General/` の統合。
