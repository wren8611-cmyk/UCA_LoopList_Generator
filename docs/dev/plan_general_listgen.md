# General Loop-List Generator Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ハドロンの catalog とチャネルの表から、2 ハドロン系の loop list を作り、hadron_force が読むディレクトリ構成と HAL QCD 形式で書くプログラム `gen_lst_general` を作る。

**Architecture:** header だけのライブラリを `include/General/` に置く。処理は、sink と source から $W_{\lambda'}$ を作る、permutation の表を作る、$\chi$ の非零の成分から loop list の要素を列挙する、HAL QCD 形式で書く、の順に進む。チャネルごとの処理は書かず、`HadronCatalog.hxx` と `Channels.hxx` の表だけがチャネルを決める。検査は 1 個の実行ファイル `test_general` にまとめる。

**Tech Stack:** C++17(標準ライブラリだけ。boost と OpenMP は使わない)、`make`、既存の `include/Core/` の `LoopList`、`Permutation`、`Invariants`。

**Spec:** `docs/dev/spec_general_listgen.md`。この計画は、記号と節の番号を spec から引く。実装者は両方を読む。

## Global Constraints

- 作業する branch は `general-listgen`。`main` に commit、push、merge しない。push は、ユーザーの指示があるまで行わない。
- commit message は、各 task の最後の step に書いた文をそのまま使う。ユーザーは、この計画を読むことで message の案を確認する。
- 新しいコードは C++17 で書く。boost と OpenMP を使わない。`include/LoadCore.hxx` を include しない。
- `Core/LoopList.hxx` と `Core/Invariants.hxx` を include する前に、`<algorithm>` と `<stdexcept>` を include する。
- 既存のファイルの既存の行を変えない。`Makefile` と `.gitignore` には行を足すだけにする。
- `LoopList` の 5 引数の constructor を使わない。3 引数の constructor と `push_back` を使う。
- 新しい名前はすべて `namespace General` に置く。
- permutation の向きは `out[i] = in[idx[i]]`。spec 5.4 節の $p$ との対応は `Permutation::idx[j-1]` $=p_j-1$。
- 添字の packing は `cd = color + nc*dirac`、`nc = 3`、`nd = 4`。
- 係数の絶対値が `1.0e-12` 未満の要素は loop list に入れない。落とした数を必ず返す。
- コメントと docstring は英語で書く。書くのは、破ると黙って壊れる不変条件と、実装が置いている前提だけにする。数値、検証の結果、設計の経緯を書かない。
- コード、コメント、検査、log、`info.txt` に、spec、この計画、`docs/dev/check_scripts/`、検査の番号(T1 など)、非公開の資料の名前を書かない。
- 変数の書き方は spec 13.1 節に従う。data member は末尾に `_`、ループ変数は `i_slot`、`i_term`、`k_perm`、`i_spin1` のように番号の意味を名前に入れる。
- 例外を握り潰さない。`catch` する型は、`gen_lst_general` の main では `std::invalid_argument`、`std::out_of_range`、`std::runtime_error` に限る。
- commit しないファイル: `refs/`、`uca_lst/` と `uca_lst.hal/` の中身、実行ファイル。

## Review Focus

spec が含意するが、spec の検査(T1 から T8)が調べない入力は次の 5 つである。それぞれの検査を、括弧の中の task に入れた。

1. catalog のハドロンで、operator の項の flavor が slot の flavor の並べ替えになっていない(ハドロンを足すときの書き間違い)。期待する動作は、loop list を作る前に、ハドロンの名前と項を示して止まること(Task 3)。
2. 出力先に、同じチャネルのファイルが一部だけ残っている。期待する動作は、そのチャネルのファイルを 1 つも書かずに、残っているパスを示して止まること(Task 7)。
3. 要素が 0 個の $\lambda'$(ProtonProton の `alp` $=$ `bet`)。期待する動作は、要素 0 個の正しいファイルを書き、統計の「残した要素の最小」を値なしで返すこと(Task 5、Task 6)。
4. sink と source で flavor の内容が違うチャネル。期待する動作は、$f$ と $q$ を示して止まり、ファイルを書かないこと(Task 7)。
5. コマンドラインの $K_{\rm uca}$ が表に無い、または表の 2 行が同じ $K_{\rm uca}$ を持つ。期待する動作は、何も書かずに、該当する名前を示して終了コード 1 で終わること(Task 3、Task 7)。

1 と 5 の前半は、spec に無い停止条件である。ハドロンとチャネルを足す作業が、このコードの主な使い方だからである。

---

## File Structure

| ファイル | 責務 |
|---|---|
| `include/General/Flavor.hxx` | `Flavor`、`is_antiquark`、`to_string` |
| `include/General/Ordering.hxx` | `sign_of`、`matching_orderings`、`enumerate_G` |
| `include/General/Chi.hxx` | `nc`、`nd`、`ChiKind` と 4 つの関数 |
| `include/General/Hadron.hxx` | `Hadron`、`OperatorTerm` |
| `include/General/HadronCatalog.hxx` | ハドロンの定数 11 個 |
| `include/General/TwoHadron.hxx` | `TwoHadronSink`、`TwoHadronSource`、`Channel`、`duplicate_uca_names` |
| `include/General/Channels.hxx` | チャネルの表 16 行 |
| `include/General/WTensor.hxx` | `WTensor`、`make_W`、印字 |
| `include/General/Perms.hxx` | `make_perms` |
| `include/General/BuildLoopList.hxx` | `build_looplist`、`chi_dense`、`eval_dense` |
| `include/General/HalFormat.hxx` | `crc1`、`hal_bytes`、`save_hal`、`load_hal` |
| `include/General/Generate.hxx` | `spin_str`、パス、`generate_looplist`、`info.txt` |
| `progs/gen_lst_general.cxx` | main |
| `progs/test_general.cxx` | 検査 |
| `progs/make_legacy_reference.sh` | 既存のコードの 52 ファイルを作り直す script |

spec 6.1 節との違いは 1 点である。`sign_of`、`enumerate_G` を `Ordering.hxx` に置き、`Perms.hxx` には `make_perms` だけを置く。`make_W` と `make_perms` が互いの header を要る形を避けるためである。

---

### Task 1: build の足場、`Flavor`、ordering の関数

**Files:**
- Modify: `Makefile`(末尾に足す)、`.gitignore`(末尾に足す)
- Create: `include/General/Flavor.hxx`、`include/General/Ordering.hxx`、`progs/test_general.cxx`

**Interfaces:**
- Produces:

```cpp
namespace General {
enum class Flavor { u, d, s, c, ubar, dbar, sbar, cbar };
inline constexpr Flavor u = Flavor::u, d = Flavor::d, s = Flavor::s, c = Flavor::c,
                        ubar = Flavor::ubar, dbar = Flavor::dbar, sbar = Flavor::sbar, cbar = Flavor::cbar;
bool        is_antiquark(Flavor f);
std::string to_string(Flavor f);                      // "u", "dbar", ...
std::string to_string(const std::vector<Flavor>& f);  // "(u, d, u)"

int sign_of(const std::vector<int>& idx);             // +1 or -1; idx is a permutation of 0..n-1
// All permutations P of 0..n-1 with f[P[j]] == q[j] for every j, in lexicographic order of P.
std::vector<std::vector<int>> matching_orderings(const std::vector<Flavor>& f, const std::vector<Flavor>& q);
std::vector<std::vector<int>> enumerate_G(const std::vector<Flavor>& slots);   // matching_orderings(slots, slots)
}
```

- `progs/test_general.cxx` の骨組み(後の task が使う):

```cpp
#define CHECK(cond)                       // counts a failed check and prints file:line and the condition text
template <class E, class F> bool throws(F f);          // true if f() throws an exception of type E
bool near(double a, double b, double tol);
void run(const char* name, void (*fn)());  // prints "PASS <name>" or "FAIL <name> (<k> checks failed)"; an exception escaping fn counts as a failure and its what() is printed
// main: runs every test, prints "test_general: <n_fail> failed, <n_pass> passed, <n_skip> skipped", returns 1 if n_fail > 0
```

- [ ] **Step 1: `Makefile` と `.gitignore` に行を足す**

`Makefile` の末尾:

```make
# ---- general loop-list generator (C++17, no boost, no OpenMP) ----
CXXFLAGS_GENERAL = -std=c++17 -O2 -Wall -Wextra -I ./include
GENERAL_HEADERS  = $(wildcard include/General/*.hxx) $(wildcard include/Core/*.hxx)
GENERAL_REVISION = $(shell git rev-parse HEAD 2>/dev/null)$(shell git diff --quiet HEAD 2>/dev/null || echo -dirty)

general: gen_lst_general test_general

gen_lst_general: progs/gen_lst_general.cxx $(GENERAL_HEADERS) FORCE
	$(CXX) $(CXXFLAGS_GENERAL) -DGENERAL_GIT_REVISION='"$(GENERAL_REVISION)"' $< -o $@

test_general: progs/test_general.cxx $(GENERAL_HEADERS) include/PermutationTables.hxx
	$(CXX) $(CXXFLAGS_GENERAL) $< -o $@

check: test_general
	./test_general

clean_general:
	rm -f gen_lst_general test_general

FORCE:
.PHONY: general check clean_general FORCE
```

`gen_lst_general` は `FORCE` に依存させ、毎回作り直す。`info.txt` に入る revision が、実行ファイルを作った時点の値のまま残るのを防ぐためである。

`.gitignore` の末尾に `gen_lst_general` と `test_general` の 2 行。

- [ ] **Step 2: 失敗する検査を書く**

`progs/test_general.cxx` に骨組みと、次の 3 つを書く。

```cpp
static void test_sign_of() {
    CHECK(General::sign_of({0, 1, 2, 3, 4}) == +1);
    CHECK(General::sign_of({1, 0, 2}) == -1);
    CHECK(General::sign_of({1, 2, 0}) == +1);
    CHECK(General::sign_of({3, 2, 1, 0, 4}) == +1);
    CHECK(General::sign_of({1, 0, 3, 2, 4}) == +1);
    CHECK(General::sign_of({1, 2, 3, 0, 4}) == -1);
}
static void test_enumerate_G() {
    using namespace General;
    CHECK(enumerate_G({u, d, u}).size() == 2);
    CHECK(enumerate_G({c, d, u, u, cbar}).size() == 2);
    CHECK(enumerate_G({u, c, u, u, cbar}).size() == 6);
    CHECK(enumerate_G({u, dbar, u, dbar}).size() == 4);
    CHECK(enumerate_G({u, d, u, u, d, u}).size() == 48);
    CHECK(enumerate_G({u, d, u, d, u, d}).size() == 36);
    CHECK(enumerate_G({u, d, u}).front() == std::vector<int>({0, 1, 2}));
    CHECK(enumerate_G({u, d, u}).back()  == std::vector<int>({2, 1, 0}));
}
static void test_matching_orderings() {
    using namespace General;
    const auto Ps = matching_orderings({c, d, u, u, cbar}, {u, c, u, d, cbar});
    CHECK(Ps.size() == 2);
    CHECK(Ps[0] == std::vector<int>({2, 0, 3, 1, 4}));
    CHECK(Ps[1] == std::vector<int>({3, 0, 2, 1, 4}));
    CHECK(matching_orderings({u, d, u}, {c, d, u}).empty());
    CHECK(is_antiquark(cbar) && !is_antiquark(c));
    CHECK(to_string(std::vector<Flavor>{u, dbar}) == "(u, dbar)");
}
```

- [ ] **Step 3: 失敗を確かめる**

Run: `make test_general`
Expected: `General/Flavor.hxx` が無い、というコンパイルエラー。

- [ ] **Step 4: `Flavor.hxx` と `Ordering.hxx` を実装する**

`matching_orderings` は、`std::next_permutation` で $n!$ 個を調べる形でよい($n\le6$)。

- [ ] **Step 5: 通ることを確かめる**

Run: `make check`
Expected: 最後の行が `test_general: 0 failed, 3 passed, 0 skipped`。コンパイルの警告が 0 件。

- [ ] **Step 6: Commit**

```bash
git add Makefile .gitignore include/General/Flavor.hxx include/General/Ordering.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Add build targets, flavor type and ordering helpers for the general generator

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 2: `Chi.hxx`

**Files:**
- Create: `include/General/Chi.hxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: `Core/Invariants.hxx` の `Invariants::igm`、`Invariants::zgm`、`Invariants::eps`、`Invariants::Gamma`。
- Produces:

```cpp
namespace General {
using dcomplex = std::complex<double>;
inline constexpr int nc = 3, nd = 4, dim = nc * nd;          // cd = color + nc*dirac
enum class ChiKind { baryon_Cg5, meson_g5, meson_gk };
struct ChiElement { std::vector<int> cd; dcomplex value; };   // cd[i]: packed index of the i-th slot of the hadron
struct SpinDigits { std::string spinor; std::string vector; };
int                     chi_n_spin(ChiKind kind);                       // 4, 1, 3
std::vector<ChiElement> chi_nonzeros(ChiKind kind, int i_spin);
SpinDigits              chi_spin_digits(ChiKind kind, int i_spin);
std::string             chi_spin_text(ChiKind kind, int i_spin);        // "alp=2", "gamma_5", "gamma_1"
}
```

- 4 つの関数は `kind` についての `switch` を 1 つずつ持つ。`default` の枝は `std::logic_error` を投げる。
- `i_spin` が `0 <= i_spin < chi_n_spin(kind)` を満たさなければ、`chi_nonzeros`、`chi_spin_digits`、`chi_spin_text` は、`kind` と `i_spin` の値を入れた `std::out_of_range` を投げる。

非零の成分の式は次のとおりである(spec 5.2 節、6.2 節)。`g6 = Invariants::Gamma::C_gamma5` の番号、`g` は meson の行列の番号である。

| `ChiKind` | 成分 | `cd` | `value` |
|---|---|---|---|
| `baryon_Cg5` | `eps(a1,a2,a3) != 0` の色の組 6 個 × `alp1` $=0,\dots,3$ | `{a1 + nc*alp1, a2 + nc*igm[g6][alp1], a3 + nc*i_spin}` | `eps(a1,a2,a3) * zgm[g6][alp1]` |
| `meson_g5` | 色 `a` 3 個 × `alp4` $=0,\dots,3$。`g` は `gamma5` の番号 | `{a + nc*alp4, a + nc*igm[g][alp4]}` | `zgm[g][alp4]` |
| `meson_gk` | 同上。`g` は `gamma1` の番号 $+$ `i_spin` | 同上 | 同上 |

`chi_spin_digits` は、`baryon_Cg5` で `{std::to_string(i_spin), ""}`、`meson_g5` で `{"", ""}`、`meson_gk` で `{"", std::to_string(i_spin)}` を返す。

- [ ] **Step 1: 失敗する検査を書く**

```cpp
static const General::ChiElement* find_cd(const std::vector<General::ChiElement>& v, const std::vector<int>& cd);  // nullptr if absent

static void test_chi_counts() {
    using namespace General;
    CHECK(chi_n_spin(ChiKind::baryon_Cg5) == 4 && chi_n_spin(ChiKind::meson_g5) == 1 && chi_n_spin(ChiKind::meson_gk) == 3);
    for (int i_spin = 0; i_spin < 4; ++i_spin) CHECK(chi_nonzeros(ChiKind::baryon_Cg5, i_spin).size() == 24);
    CHECK(chi_nonzeros(ChiKind::meson_g5, 0).size() == 12);
    for (int i_spin = 0; i_spin < 3; ++i_spin) CHECK(chi_nonzeros(ChiKind::meson_gk, i_spin).size() == 12);
}
static void test_chi_elements() {
    using namespace General;
    const auto b = chi_nonzeros(ChiKind::baryon_Cg5, 2);
    CHECK(find_cd(b, {0, 4, 8})  && find_cd(b, {0, 4, 8})->value  == dcomplex(+1, 0));
    CHECK(find_cd(b, {4, 0, 8})  && find_cd(b, {4, 0, 8})->value  == dcomplex(+1, 0));
    CHECK(find_cd(b, {3, 1, 8})  && find_cd(b, {3, 1, 8})->value  == dcomplex(-1, 0));
    CHECK(find_cd(b, {8, 10, 6}) && find_cd(b, {8, 10, 6})->value == dcomplex(-1, 0));
    CHECK(find_cd(b, {0, 4, 5}) == nullptr);
    const auto ps = chi_nonzeros(ChiKind::meson_g5, 0);
    CHECK(find_cd(ps, {1, 7})  && find_cd(ps, {1, 7})->value  == dcomplex(-1, 0));
    CHECK(find_cd(ps, {11, 5}) && find_cd(ps, {11, 5})->value == dcomplex(-1, 0));
    const auto g1 = chi_nonzeros(ChiKind::meson_gk, 0);
    CHECK(find_cd(g1, {0, 9}) && find_cd(g1, {0, 9})->value == dcomplex(0, -1));
    CHECK(find_cd(g1, {6, 3}) && find_cd(g1, {6, 3})->value == dcomplex(0, +1));
    const auto g2 = chi_nonzeros(ChiKind::meson_gk, 1);
    CHECK(find_cd(g2, {5, 8}) && find_cd(g2, {5, 8})->value == dcomplex(+1, 0));
    const auto g3 = chi_nonzeros(ChiKind::meson_gk, 2);
    CHECK(find_cd(g3, {10, 4}) && find_cd(g3, {10, 4})->value == dcomplex(0, -1));
}
static void test_chi_spin_labels() {
    using namespace General;
    CHECK(chi_spin_digits(ChiKind::baryon_Cg5, 3).spinor == "3" && chi_spin_digits(ChiKind::baryon_Cg5, 3).vector == "");
    CHECK(chi_spin_digits(ChiKind::meson_g5, 0).spinor == "" && chi_spin_digits(ChiKind::meson_g5, 0).vector == "");
    CHECK(chi_spin_digits(ChiKind::meson_gk, 2).spinor == "" && chi_spin_digits(ChiKind::meson_gk, 2).vector == "2");
    CHECK(chi_spin_text(ChiKind::baryon_Cg5, 2) == "alp=2");
    CHECK(chi_spin_text(ChiKind::meson_g5, 0) == "gamma_5");
    CHECK(chi_spin_text(ChiKind::meson_gk, 0) == "gamma_1");
    CHECK(throws<std::out_of_range>([] { chi_nonzeros(ChiKind::meson_g5, 1); }));
    CHECK(throws<std::out_of_range>([] { chi_spin_digits(ChiKind::baryon_Cg5, 4); }));
    CHECK(throws<std::out_of_range>([] { chi_spin_text(ChiKind::meson_gk, -1); }));
}
```

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/Chi.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: `Chi.hxx` を実装する**

- [ ] **Step 4: 通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 6 passed, 0 skipped`。

- [ ] **Step 5: Commit**

```bash
git add include/General/Chi.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Add the color-spin coefficient tables of the source operators

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 3: `Hadron`、catalog、`TwoHadron`、チャネルの表

**Files:**
- Create: `include/General/Hadron.hxx`、`include/General/HadronCatalog.hxx`、`include/General/TwoHadron.hxx`、`include/General/Channels.hxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: Task 1 の `Flavor`、`enumerate_G`。Task 2 の `ChiKind`、`chi_n_spin`。
- Produces:

```cpp
namespace General {
enum class HadronKind { baryon, meson };
struct OperatorTerm { double coef_; std::vector<Flavor> flavors_; };

class Hadron {
public:
    static Hadron baryon   (std::string name, std::string abbr, std::vector<Flavor> slots, double n, std::vector<OperatorTerm> terms);
    static Hadron meson_ps (std::string name, std::string abbr, std::vector<Flavor> slots, double n);   // one term { 1.0, slots }
    static Hadron meson_vec(std::string name, std::string abbr, std::vector<Flavor> slots, double n);   // one term { 1.0, slots }
    const std::string& name() const;  const std::string& abbr() const;  HadronKind kind() const;
    const std::vector<Flavor>& slots() const;  double n() const;
    const std::vector<OperatorTerm>& terms() const;  ChiKind chi() const;
    std::vector<std::vector<int>> G() const;      // elements of G_H: enumerate_G(slots_)
    std::size_t size_G() const;                   // G().size()
    void validate() const;                        // throws std::invalid_argument that names the hadron and the offending value
};

class TwoHadronSink {
public:
    TwoHadronSink(Hadron h1, Hadron h2);
    const Hadron& h1() const;  const Hadron& h2() const;
    std::vector<Flavor> slots() const;            // slots of h1 followed by slots of h2
    double kappa() const;                         // 1 / (n_H1 * |G_H1| * n_H2 * |G_H2|)
};
class TwoHadronSource {
public:
    TwoHadronSource(Hadron h1, Hadron h2);
    const Hadron& h1() const;  const Hadron& h2() const;
    std::vector<OperatorTerm> terms() const;      // outer loop over terms of h1, inner loop over terms of h2; coef = product, flavors = concatenation
    int n_spin1() const;  int n_spin2() const;    // chi_n_spin of h1, h2
};
class Channel {
public:
    Channel(TwoHadronSink sink, TwoHadronSource source, std::string uca_name = "");
    const TwoHadronSink& sink() const;  const TwoHadronSource& source() const;
    std::string uca_name() const;                 // the third constructor argument if not empty, else abbr(H1)+"_"+abbr(H2)+"_"+abbr(H1')+"_"+abbr(H2')
    void validate() const;                        // validate() of the four hadrons
};
std::vector<std::string> duplicate_uca_names(const std::vector<Channel>& table);   // names that occur in more than one row

inline const std::vector<Channel> channels = { /* 16 rows */ };   // Channels.hxx
}
```

- constructor と作り方の関数は、値を格納するだけにする。例外を投げない(spec 6.3 節)。
- `Hadron::validate()` が止まる条件は 4 つである。`abbr_.size() != 5`。slot の数と種類が合わない(baryon は quark 3 個、meson は quark 1 個と antiquark 1 個の順)。項の `flavors_` が `slots_` の並べ替えでない。`n_ == 0.0`。
- `HadronCatalog.hxx` の中身は spec 6.3 節のコードの 11 行、`Channels.hxx` の中身は spec 6.4 節のコードの 16 行を、そのまま使う。`sqrt6` は `inline const double sqrt6 = std::sqrt(6.0);` とする。

- [ ] **Step 1: 失敗する検査を書く**

```cpp
static void test_catalog() {
    using namespace General;
    CHECK(Proton.n() == 0.5 && Proton.size_G() == 2 && Proton.abbr() == "Prot_");
    CHECK(Neutron.n() == -0.5 && Neutron.terms().size() == 1 && Neutron.terms()[0].coef_ == -1.0);
    CHECK(Neutron.slots() == std::vector<Flavor>({d, u, d}));
    CHECK(LambdaC.n() == 1.0 && LambdaC.size_G() == 1 && LambdaC.terms().size() == 3);
    CHECK(SigmaCPP.n() == 0.5 && SigmaCPP.size_G() == 2);
    CHECK(DM.chi() == ChiKind::meson_g5 && DstarM.chi() == ChiKind::meson_gk && DM.size_G() == 1);
    CHECK(DM.terms().size() == 1 && DM.terms()[0].coef_ == 1.0 && DM.terms()[0].flavors_ == std::vector<Flavor>({d, cbar}));
    for (const Channel& ch : channels) ch.validate();     // must not throw
}
static void test_kappa_and_slots() {
    using namespace General;
    const double expected_kappa[16] = { +1, -1, +1, +1, +1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1 };
    CHECK(channels.size() == 16);
    for (std::size_t i_row = 0; i_row < channels.size(); ++i_row) CHECK(near(channels[i_row].sink().kappa(), expected_kappa[i_row], 1e-15));
    CHECK(TwoHadronSink(LambdaC, Dbar0).slots() == std::vector<Flavor>({c, d, u, u, cbar}));
    const auto terms = TwoHadronSource(LambdaC, Dbar0).terms();
    CHECK(terms.size() == 3);
    CHECK(near(terms[2].coef_, -2.0 / std::sqrt(6.0), 1e-15) && terms[2].flavors_ == std::vector<Flavor>({d, u, c, u, cbar}));
    CHECK(TwoHadronSource(LambdaC, Dbar0).n_spin1() == 4 && TwoHadronSource(LambdaC, Dbar0).n_spin2() == 1);
    CHECK(TwoHadronSource(Proton, DstarM).n_spin2() == 3);
}
static void test_uca_names() {
    using namespace General;
    const char* expected[16] = {
        "ProtDM____ProtDM", "NeutDbarZ____ProtDM", "JpsiJpsi_JpsiJpsi", "Jpsi__PiP___Jpsi__PiP__",
        "Prot__Prot__Prot__Prot_", "Prot__Neut__Prot__Neut_",
        "LambC_DbarZ_LambC_DbarZ", "LambC_DbarZ_SgCPP_DM___", "SgCPP_DM____LambC_DbarZ", "SgCPP_DM____SgCPP_DM___", "SgCPP_DbarZ_SgCPP_DbarZ",
        "LambC_DstbZ_LambC_DstbZ", "LambC_DstbZ_SgCPP_DstM_", "SgCPP_DstM__LambC_DstbZ", "SgCPP_DstM__SgCPP_DstM_", "SgCPP_DstbZ_SgCPP_DstbZ" };
    for (std::size_t i_row = 0; i_row < 16; ++i_row) CHECK(channels[i_row].uca_name() == expected[i_row]);
    CHECK(duplicate_uca_names(channels).empty());
    const std::vector<Channel> twice = { { { Proton, DM }, { Proton, DM } }, { { Proton, DM }, { Proton, DM } } };
    CHECK(duplicate_uca_names(twice) == std::vector<std::string>({ "Prot__DM____Prot__DM___" }));
}
static void test_hadron_validate() {
    using namespace General;
    CHECK(throws<std::invalid_argument>([] { Hadron::baryon("X", "Prot", {u, d, u}, 0.5, { { 1.0, {u, d, u} } }).validate(); }));   // 4-character abbreviation
    CHECK(throws<std::invalid_argument>([] { Hadron::baryon("X", "Xxxx_", {u, d, u}, 0.5, { { 1.0, {u, d, d} } }).validate(); }));  // term is not a rearrangement of the slots
    CHECK(throws<std::invalid_argument>([] { Hadron::meson_ps("X", "Xxxx_", {cbar, d}, 1.0).validate(); }));                        // antiquark in the first slot
    CHECK(throws<std::invalid_argument>([] { Hadron::meson_ps("X", "Xxxx_", {d, cbar}, 0.0).validate(); }));                        // n = 0
}
```

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/Channels.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: 4 つの header を実装する**

- [ ] **Step 4: 通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 10 passed, 0 skipped`。

- [ ] **Step 5: Commit**

```bash
git add include/General/Hadron.hxx include/General/HadronCatalog.hxx include/General/TwoHadron.hxx include/General/Channels.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Add hadron catalog and channel table for the general generator

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 4: `WTensor`、`make_W`、`make_perms`

**Files:**
- Create: `include/General/WTensor.hxx`、`include/General/Perms.hxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: `sign_of`、`matching_orderings`、`enumerate_G`、`TwoHadronSink`、`TwoHadronSource`、`Core/Permutation.hxx` の `Permutation`、`include/PermutationTables.hxx` の 6 個の表(検査だけ)。
- Produces:

```cpp
namespace General {
struct WRow    { std::vector<int> ltilde; double coef; };   // ltilde[j] = (ell-tilde_{j+1}) - 1, coef = c * sgn(ell)
struct WTensor { std::vector<WRow> rows; };
// One row per source term that has an ordering. The ordering is the first element of
// matching_orderings(sink.slots(), term.flavors_). A term without an ordering gives no row.
WTensor     make_W(const TwoHadronSink& sink, const TwoHadronSource& source);
// Rows joined by one space; a row is printf("%+.4f*{%s}", coef, digits) with digits[j] = ltilde[j] + 1.
std::string to_string(const WTensor& W);
// For each row of W and each pi in enumerate_G(sink.slots()):
//   idx[j] = pi[ltilde[j]],  value = sink.kappa() * coef * sign_of(pi)
std::vector<Permutation> make_perms(const WTensor& W, const TwoHadronSink& sink);
}
```

- [ ] **Step 1: 失敗する検査を書く**

検査の補助は次の 3 つである。

```cpp
static std::vector<int> P(const char* digits);                                        // "31425" -> {2, 0, 3, 1, 4}
static std::map<std::vector<int>, double> as_map(const std::vector<Permutation>& perms);   // adds the values of rows with equal idx
static bool same_map(const std::map<std::vector<int>, double>& a, const std::map<std::vector<int>, double>& b, double tol);   // same keys, |difference| < tol
```

`a = 1.0 / std::sqrt(6.0)` として、次の値を調べる。

`test_W_rows`: `make_W` の `rows` が、次の順と値に一致する(`coef` は `1e-12` の範囲)。

| sink ← source | `rows`(`ltilde` を 1 から数えた数字、`coef`) |
|---|---|
| `{LambdaC, Dbar0}` ← `{LambdaC, Dbar0}` | `12345` $+a$、`31245` $+a$、`23145` $-2a$ |
| `{LambdaC, Dbar0}` ← `{SigmaCPP, DM}` | `31425` $-1$ |
| `{SigmaCPP, DM}` ← `{LambdaC, Dbar0}` | `24135` $-a$、`12435` $-a$、`41235` $+2a$ |
| `{SigmaCPP, DM}` ← `{SigmaCPP, DM}` | `12345` $+1$ |
| `{SigmaCPP, Dbar0}` ← `{SigmaCPP, Dbar0}` | `12345` $+1$ |

1 行目については、`to_string` が `"+0.4082*{12345} +0.4082*{31245} -0.8165*{23145}"` を返すことも調べる。

`test_perms_hidden_charm`: `as_map(make_perms(...))` が、次の表に `same_map(..., 1e-12)` で一致する。

| sink ← source | 行(`idx` を 1 から数えた数字、`value`) |
|---|---|
| `{LambdaC, Dbar0}` ← `{LambdaC, Dbar0}` | `12345` $+a$、`12435` $-a$、`31245` $+a$、`41235` $-a$、`23145` $-2a$、`24135` $+2a$ |
| `{LambdaC, Dbar0}` ← `{SigmaCPP, DM}` | `31425` $-1$、`41325` $+1$ |
| `{SigmaCPP, DM}` ← `{LambdaC, Dbar0}` | `24135` $-a$、`24315` $+a$、`12435` $-a$、`32415` $+a$、`41235` $+2a$、`43215` $-2a$ |
| `{SigmaCPP, DM}` ← `{SigmaCPP, DM}` | `12345` $+1$、`32145` $-1$ |
| `{SigmaCPP, Dbar0}` ← `{SigmaCPP, Dbar0}` | `12345` $+1$、`32145` $-1$、`12435` $-1$、`32415` $+1$、`42135` $+1$、`42315` $-1$ |

`test_perms_existing_tables`: `channels` の 0 番から 5 番の行について、`as_map(make_perms(...))` が、次の表の `as_map` に `same_map(..., 1e-12)` で一致する。行の数も調べる。

| `channels` の行 | 表(`namespace PermutationTables`) | 行の数 |
|---|---|---|
| 0 | `perms_protDm_protDm` | 4 |
| 1 | `perms_neuDbz_protDm` | 4 |
| 2 | `perms_rhorho_rhorho` | 4 |
| 3 | `perms_Jpsipi_Jpsipi` | 1 |
| 4 | `perms_ProtonProton_ProtonProton` | 48 |
| 5 | `perms_ProtonNeutron_ProtonNeutron` | 36 |

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/WTensor.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: `WTensor.hxx` と `Perms.hxx` を実装する**

- [ ] **Step 4: 通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 13 passed, 0 skipped`。

- [ ] **Step 5: Commit**

```bash
git add include/General/WTensor.hxx include/General/Perms.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Build the W tensor and the permutation table from the general rule

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 5: `build_looplist` と、すべての添字での照合

**Files:**
- Create: `include/General/BuildLoopList.hxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: `chi_nonzeros`、`ChiElement`、`TwoHadronSource`、`Permutation`、`Core/LoopList.hxx` の `LoopList`。
- Produces:

```cpp
namespace General {
inline constexpr double eps_coef = 1.0e-12;
struct BuildStats {
    std::size_t n_dropped = 0;                 // elements whose summed coefficient has absolute value < eps_coef
    std::optional<double> max_abs_dropped;     // no value if n_dropped == 0
    std::optional<double> min_abs_kept;        // no value if the list is empty
};
struct BuildResult { LoopList list; BuildStats stats; };
// The list is not sorted. Its metadata are (nq, nc, nd).
BuildResult build_looplist(const std::vector<Permutation>& perms, const TwoHadronSource& source, int i_spin1, int i_spin2);

// Dense table of the coefficients of one hadron: size dim^n_slot, index = sum_i cd[i] * dim^i.
std::vector<dcomplex> chi_dense(const std::vector<ChiElement>& nonzeros, int n_slot);
// sum over rows P of  P.value * chi1(xi[P.idx[0..n_slot1-1]]) * chi2(xi[P.idx[n_slot1..]])
dcomplex eval_dense(const std::vector<Permutation>& perms,
                    const std::vector<dcomplex>& chi1, int n_slot1,
                    const std::vector<dcomplex>& chi2, int n_slot2,
                    const std::vector<int>& xi);
}
```

- `build_looplist` の手順は spec 5.5 節の 1 から 4 である。$\chi^{H'_1}$ の成分 `e1` と $\chi^{H'_2}$ の成分 `e2` の組ごとに、`eta = e1.cd` と `e2.cd` の連結を作る。表の各行 `P` について、`xi[P.idx[j]] = eta[j]` で決まる要素に `P.value * e1.value * e2.value` を足す。
- `eval_dense` の引数は spec 6.5 節と違う。spec は `(perms, source, i_spin1, i_spin2, xi)` と書く。$12^{n_q}$ 回の呼び出しごとに表を作り直さないように、作った表を受け取る形にした。

- [ ] **Step 1: 失敗する検査を書く**

検査の補助 `static General::BuildResult build_row(std::size_t i_row, int i_spin1, int i_spin2)` は、`channels[i_row]` について `make_W`、`make_perms`、`build_looplist` を順に呼ぶ。

`test_element_counts`: `build_row(i_row, i_spin1, i_spin2).list.size()` が次の値に一致する。全部の組を調べる。

| `channels` の行 | 組 | 要素の数 |
|---|---|---|
| 0、1 | `i_spin1` $=0,\dots,3$、`i_spin2` $=0$ | 924 |
| 2 | `i_spin1` $=$ `i_spin2` | 264 |
| 2 | $(0,1)$、$(1,0)$ | 120 |
| 2 | 残りの 4 組 | 480 |
| 3 | `i_spin1` $=0,1,2$、`i_spin2` $=0$ | 144 |
| 4 | `i_spin1` $=$ `i_spin2` | 0 |
| 4 | `i_spin1` $\ne$ `i_spin2` | 11088 |
| 5 | $(0,1)$、$(1,0)$、$(2,3)$、$(3,2)$ | 9432 |
| 5 | 残りの 12 組 | 8316 |
| 6、7、8、9、10 | `i_spin1` $=0$、`i_spin2` $=0$ | 1056、504、1056、504、1260 |
| 11、12、13、14、15 | `i_spin1` $=0$、`i_spin2` $=0,1,2$ | 1056、504、1056、504、1260 |

`test_build_stats`:

```cpp
static void test_build_stats() {
    const auto pd = build_row(0, 0, 0);
    CHECK(pd.list.size() == 924 && pd.stats.n_dropped == 42);
    CHECK(pd.stats.min_abs_kept.has_value() && *pd.stats.min_abs_kept == 1.0);
    CHECK(pd.stats.max_abs_dropped.has_value() && *pd.stats.max_abs_dropped < General::eps_coef);
    const auto pp = build_row(4, 0, 0);
    CHECK(pp.list.size() == 0 && pp.stats.n_dropped == 7758);
    CHECK(!pp.stats.min_abs_kept.has_value());
    CHECK(pp.list.nq() == 6 && pp.list.nc() == 3 && pp.list.nd() == 4);
    const auto jp = build_row(3, 0, 0);
    CHECK(jp.list.size() == 144 && jp.stats.n_dropped == 0 && !jp.stats.max_abs_dropped.has_value());
}
```

`test_sparse_against_dense`: 次の組について、$12^{n_q}$ 個のすべての `xi` で `eval_dense` を呼ぶ。`build_looplist` の結果を、大きさ $12^{n_q}$ の配列に展開して比べる。食い違いは、「`eval_dense` の絶対値が `eps_coef` 以上で、差の絶対値が `1e-12` 以上」または「`eval_dense` の絶対値が `eps_coef` 未満で、配列の値が 0 でない」と数える。組ごとに `CHECK(n_mismatch == 0)` を 1 回書く。

- $n_q\le5$ の行(0 から 3、6 から 15)の、すべての `(i_spin1, i_spin2)`。
- $n_q=6$ の行(4、5)の、`(0, 0)` と `(0, 1)`。

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/BuildLoopList.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: `BuildLoopList.hxx` を実装する**

- [ ] **Step 4: 通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 16 passed, 0 skipped`。

- [ ] **Step 5: Commit**

```bash
git add include/General/BuildLoopList.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Build loop lists from the nonzero source coefficients and cross-check densely

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 6: HAL QCD 形式の読み書き

**Files:**
- Create: `include/General/HalFormat.hxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: `LoopList`、`General::nc`、`General::nd`。
- Produces:

```cpp
namespace General {
struct HalCrc { std::uint32_t idx; std::uint32_t coeff; };
// Polynomial 0x04C11DB7, initial value 0xFFFFFFFF, most significant bit first, all bits inverted at the end.
std::uint32_t crc1(const unsigned char* data, std::size_t n);
// File image: u32 nq, u64 nentries, u32 crc of the index bytes, u32 crc of the coefficient bytes,
// u8 idx[nentries*nq] (entry by entry), then (re, im) as IEEE-754 doubles for each entry. All big-endian.
std::vector<unsigned char> hal_bytes(const LoopList& list, HalCrc* crc = nullptr);
// Writes path + ".tmp" and renames it to path. Throws std::runtime_error with the path if writing fails.
HalCrc   save_hal(const LoopList& list, const std::string& path);
// Returns LoopList(nq, General::nc, General::nd). Throws std::runtime_error with the path and the expected
// and found values if the file size or one of the two checksums disagrees with the header.
LoopList load_hal(const std::string& path);
}
```

- `hal_bytes` は、最初に `list.validate()` を呼ぶ。要素の順は `list` の順のままにする。

- [ ] **Step 1: 失敗する検査を書く**

検査の補助 `static LoopList small_list()` は、`LoopList(4, 3, 4)` に次の 3 要素をこの順に入れて返す。`{0, 1, 2, 3}` と `(1.0, 0.0)`、`{11, 0, 7, 5}` と `(-0.5, 0.25)`、`{4, 4, 10, 9}` と `(0.0, -2.0)`。
検査の補助 `static std::map<std::vector<int>, std::complex<double>> list_as_map(const LoopList&)` と `static bool same_list(const LoopList& a, const LoopList& b, double tol)`(添字の組の集合が同じで、係数の差の絶対値が `tol` 未満)も足す。

```cpp
static const unsigned char small_list_hal[80] = {
    0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x7B, 0x44, 0x3F, 0x19,
    0x3C, 0x1B, 0x0D, 0xCA, 0x00, 0x01, 0x02, 0x03, 0x0B, 0x00, 0x07, 0x05, 0x04, 0x04, 0x0A, 0x09,
    0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xBF, 0xE0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static void test_crc1() {
    const unsigned char digits[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    CHECK(General::crc1(digits, 9) == 0xFC891918u);
    CHECK(General::crc1(nullptr, 0) == 0x00000000u);
}
static void test_hal_bytes() {
    General::HalCrc crc{};
    const auto bytes = General::hal_bytes(small_list(), &crc);
    CHECK(bytes.size() == 80 && std::equal(bytes.begin(), bytes.end(), small_list_hal));
    CHECK(crc.idx == 0x7B443F19u && crc.coeff == 0x3C1B0DCAu);
    const auto empty = General::hal_bytes(LoopList(6, 3, 4));
    const unsigned char empty_expected[20] = { 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(empty.size() == 20 && std::equal(empty.begin(), empty.end(), empty_expected));
}
```

`test_hal_roundtrip`: `make_temp_dir()`(`std::filesystem::temp_directory_path()` の下に、他と重ならない名前のディレクトリを作って返す補助)の中で、次を調べる。

- `save_hal(small_list(), path)` の後に、`path` が 80 バイトで、`path + ".tmp"` が無い。
- `load_hal(path)` が `small_list()` と要素の順も値も同じである。
- `build_row(3, 0, 0).list` を `sort_by_idx_reverse_lex()` した後に書き、読み戻した結果が `same_list(..., 0.0)` で一致する。
- 要素 0 個の `LoopList(6, 3, 4)` を書いて読み戻すと、`size() == 0`、`nq() == 6` になる。

`test_hal_corrupted`: 書いたファイルの 25 バイト目(0 から数える)を別の値に替えた写しで、`load_hal` が `std::runtime_error` を投げる。最後の 1 バイトを削った写しでも投げる。

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/HalFormat.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: `HalFormat.hxx` を実装する**

- [ ] **Step 4: 通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 20 passed, 0 skipped`。

- [ ] **Step 5: 定数のバイト列を、既存の変換コードで作り直して照合する**

`test_general` に引数 `--write-small-list <dir>` を足す。この引数があるときは、検査を行わずに、`small_list()` を `<dir>/small.bin`(`LoopList::save_binary`)と `<dir>/small.hal`(`save_hal`)に書いて終わる。

Run:

```bash
d=$(mktemp -d) && ./test_general --write-small-list "$d" && python3 -c "
import sys; sys.path.insert(0, 'progs'); import LoopWrapper as lw
w = lw.LoopListTransformer.load_original(sys.argv[1] + '/small.bin', endian='=', validate=True)
w.write_wrapped(sys.argv[1] + '/small.ref', coeff_dtype='>c16', validate=True)" "$d" && cmp "$d/small.hal" "$d/small.ref" && echo identical
```

Expected: `identical`。`numpy` が無い Python では `import` が失敗する。その場合は、結果を「未確認」と報告する。

- [ ] **Step 6: Commit**

```bash
git add include/General/HalFormat.hxx progs/test_general.cxx
git commit -F - <<'EOF'
Add reader and writer for the HAL QCD loop-list format

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 7: `generate_looplist` と `gen_lst_general`

**Files:**
- Create: `include/General/Generate.hxx`、`progs/gen_lst_general.cxx`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: Task 1 から 6 の全部。
- Produces:

```cpp
namespace General {
// Spinor digits of H1', H2', then vector digits of H1', H2'. "0" if there is no digit.
std::string spin_str(const TwoHadronSource& source, int i_spin1, int i_spin2);
std::string channel_dir(const std::string& opath, const Channel& channel);   // opath + "/loop." + uca_name + ".lst"
// channel_dir + "/spinor_rela/perm_full/loop_lst." + spin_str
std::string list_path(const std::string& opath, const Channel& channel, int i_spin1, int i_spin2);

struct GenerateOptions { bool overwrite = false; std::string revision = "unknown"; };
struct SpinFileRecord  { int i_spin1; int i_spin2; std::string path; std::size_t n_entries; BuildStats stats; HalCrc crc; };
struct ChannelReport   { std::string uca_name; std::vector<SpinFileRecord> files; };
ChannelReport generate_looplist(const Channel& channel, const std::string& opath, const GenerateOptions& options, std::ostream& log);
}
```

`generate_looplist` の動作は spec 7 節の 1 から 7 である。この計画で決める点は次のとおりである。

- 表が空なら、`to_string` で書いた $f$ と、source の各項の $q$ を入れた `std::invalid_argument` を投げる。
- ファイルを書く前に、このチャネルが書く全部のパス(loop list と `info.txt`)を調べる。`options.overwrite` が `false` で、1 つでも存在すれば、存在するパスを入れた `std::runtime_error` を投げる。このとき、何も書かない。
- $\lambda'$ ごとの処理は、`build_looplist`、`validate`、`sort_by_idx_reverse_lex`、`save_hal` の順である。
- `info.txt` は `channel_dir` の直下に、1 行 1 項目の `key = value` で書く。項目は spec 8.4 節のとおりで、key は次の名前にする。`list_form`(値は `full`)、`uca_name`、`sink`、`source`、`slots`、`n_H1`、`n_H2`、`size_G_H1`、`size_G_H2`、`kappa`、`source_term`(項ごとに 1 行)、`W`、`perm`(行ごとに 1 行)、`file`(ファイルごとに 1 行。ファイル名、`chi_spin_text` の 2 つの文字列、`n_entries`、`n_dropped`、`max_abs_dropped`、`min_abs_kept`、2 つの CRC)、`revision`、`compiler`(`__VERSION__`)、`created`(時刻と UTC からの差)。値を持たない統計は `none` と書く。

`gen_lst_general` の動作は次のとおりである。

- `gen_lst_general --list`: 表の各行の $K_{\rm uca}$ と 4 個のハドロンの名前を 1 行ずつ出す。
- `gen_lst_general <opath> [--overwrite] [K_uca ...]`: $K_{\rm uca}$ を与えなければ全チャネルを処理する。
- 最初に、表の全チャネルの `validate()` と `duplicate_uca_names` を調べる。引数の $K_{\rm uca}$ が表に無ければ、表の名前の一覧を出す。どの場合も、何も書かずに終了コード 1 で終わる。
- revision は、マクロ `GENERAL_GIT_REVISION` が定義されていて空でなければその値、そうでなければ `unknown` にする。
- 1 つのチャネルが `std::invalid_argument`、`std::out_of_range`、`std::runtime_error` で止まっても、残りのチャネルを処理する。最後に、成功したチャネルの数と、失敗したチャネルの $K_{\rm uca}$ と例外文を出す。失敗が 1 つでもあれば、終了コードを 1 にする。

- [ ] **Step 1: 失敗する検査を書く**

```cpp
static void test_spin_str_and_paths() {
    using namespace General;
    CHECK(spin_str(TwoHadronSource(Proton, DM), 2, 0) == "2");
    CHECK(spin_str(TwoHadronSource(Proton, Neutron), 1, 3) == "13");
    CHECK(spin_str(TwoHadronSource(rho, rho), 0, 2) == "02");
    CHECK(spin_str(TwoHadronSource(Jpsi, pi), 1, 0) == "1");
    CHECK(spin_str(TwoHadronSource(pi, pi), 0, 0) == "0");
    CHECK(spin_str(TwoHadronSource(LambdaC, Dstarbar0), 3, 1) == "31");
    CHECK(list_path("out", channels[0], 2, 0) == "out/loop.ProtDM____ProtDM.lst/spinor_rela/perm_full/loop_lst.2");
}
```

`test_generate_channel`: `make_temp_dir()` の中で、`channels[3]`(Jpsi pi)を `generate_looplist` で書く。

- 戻り値の `files.size()` が 3 で、3 つのパスの末尾が `loop_lst.0`、`loop_lst.1`、`loop_lst.2` である。
- 各ファイルを `load_hal` で読んだ結果が、`build_row(3, i_spin1, 0).list` と `same_list(..., 0.0)` で一致し、要素の数が 144 である。
- `info.txt` があり、`list_form = full`、`uca_name = Jpsi__PiP___Jpsi__PiP__`、`kappa = ` で始まる行を含む。
- `channels[4]`(Proton Proton)を書くと、`loop_lst.00` が 20 バイトである。

`test_generate_no_overwrite`:

- 同じディレクトリに、もう一度 `overwrite = false` で書くと `std::runtime_error` を投げ、`loop_lst.0` のバイト列が変わらない。
- `overwrite = true` で書くと投げない。
- 新しいディレクトリに、`list_path(dir, channels[3], 1, 0)` の空のファイルだけを先に作る。`generate_looplist` は `std::runtime_error` を投げ、`loop_lst.0` と `info.txt` を作らない。

`test_generate_flavor_mismatch`: `Channel({ Proton, DM }, { LambdaC, Dbar0 })` で `generate_looplist` が `std::invalid_argument` を投げ、`channel_dir` の下にファイルが 1 つも無い。

- [ ] **Step 2: 失敗を確かめる**

Run: `make test_general`
Expected: `General/Generate.hxx` が無い、というコンパイルエラー。

- [ ] **Step 3: `Generate.hxx` と `progs/gen_lst_general.cxx` を実装する**

- [ ] **Step 4: 検査が通ることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 24 passed, 0 skipped`。

- [ ] **Step 5: プログラムを実行して確かめる**

`uca_lst.hal/` の中身は `.gitignore` が除外している。

```bash
make gen_lst_general
./gen_lst_general --list | wc -l                                   # 16
./gen_lst_general uca_lst.hal NoSuchName; echo "exit=$?"            # 表の名前の一覧と exit=1。ファイルは作られない
./gen_lst_general uca_lst.hal; echo "exit=$?"                       # exit=0
find uca_lst.hal -name 'loop_lst.*' | wc -l                         # 132
find uca_lst.hal -name info.txt | wc -l                             # 16
./gen_lst_general uca_lst.hal; echo "exit=$?"                       # 16 チャネルとも「存在する」で失敗し、exit=1
git status --short                                                  # 出力のファイルが現れない
```

132 は、既存の 6 種類の 52 個、pseudo-scalar の 5 行の 20 個、vector の 5 行の 60 個の和である。出力は `uca_lst.hal/` に残す。

- [ ] **Step 6: Commit**

```bash
git add include/General/Generate.hxx progs/gen_lst_general.cxx progs/test_general.cxx
git commit -F - <<'EOF'
Add the generator program that writes the hadron_force directory layout

gen_lst_general writes, for each channel of the table, one loop-list
file per source spin under
  <opath>/loop.<name>.lst/spinor_rela/perm_full/loop_lst.<digits>
in the HAL QCD format, together with an info.txt that records the
settings. Existing files are not overwritten unless --overwrite is given.

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 8: 基準のデータとの照合

**Files:**
- Create: `progs/make_legacy_reference.sh`
- Modify: `progs/test_general.cxx`

**Interfaces:**
- Consumes: `build_row`、`same_list`、`load_hal`、`LoopList::load_binary`。
- Produces: `test_general` の引数 `--legacy-dir <dir>` と `--hf-dir <dir>`。引数が無い検査は、`SKIP <name> (no --legacy-dir)` のように 1 行を出し、skip の数に入れる。

- [ ] **Step 1: 失敗する検査を書く**

`test_against_legacy_files`(`--legacy-dir` があるとき): `channels` の 0 番から 5 番の行の、すべての `(i_spin1, i_spin2)` について、`LoopList::load_binary(<dir>/<stem>.<d1><d2>)` と `build_row(...)` の結果を `same_list(..., 1e-12)` で比べる。比べたファイルの数が 52 であることも調べる。

| `channels` の行 | `<stem>` |
|---|---|
| 0 | `lst_ProtonDM_ProtonDM` |
| 1 | `lst_NeutronDbar0_ProtonDM` |
| 2 | `lst_rhorho_rhorho` |
| 3 | `lst_Jpsipi_Jpsipi` |
| 4 | `lst_ProtonProton__ProtonProton_` |
| 5 | `lst_ProtonNeutron_ProtonNeutron` |

1 個のハドロンの数字 `<d>` は、`ChiKind::baryon_Cg5` で `i_spin`、`ChiKind::meson_gk` で `i_spin + 1`、`ChiKind::meson_g5` で `5` である。

`test_against_hadron_force_files`(`--hf-dir` があるとき): 次の 11 ファイルを `load_hal` で読み、`build_row(...)` の結果と `same_list(..., 1e-12)` で比べる。ファイルが無ければ失敗にする。

| ファイル(`<dir>/` の下) | 比べる相手 |
|---|---|
| `loop.ProtDM____ProtDM.lst/spinor_rela/perm_full/loop_lst.<a>`、`<a>` $=0,1$ | `build_row(0, a, 0)` |
| `loop.JpsiJpsi_JpsiJpsi.lst/spinor_rela/perm_full/loop_lst.<a><b>`、`<a>`、`<b>` $=0,1,2$ | `build_row(2, a, b)` |

- [ ] **Step 2: 引数なしで、2 つが skip になることを確かめる**

Run: `make check`
Expected: `test_general: 0 failed, 24 passed, 2 skipped`。

- [ ] **Step 3: 基準のデータを与えて確かめる**

Run: `./test_general --legacy-dir uca_lst --hf-dir <hadron_force に同梱の loop.2b_______.lst のパス>`
Expected: `test_general: 0 failed, 26 passed, 0 skipped`。

`--hf-dir` のパスは、実行のときにユーザーの環境の値を与える。repo のファイルには書かない。`uca_lst/` に 52 ファイルが無い環境では、Step 5 の script で先に作る。

- [ ] **Step 4: `progs/make_legacy_reference.sh` を書く**

使い方は `progs/make_legacy_reference.sh <outdir>` である。動作は次のとおりである。

1. `<outdir>` が空でないディレクトリなら、何もせずに終了コード 1 で終わる。
2. `git worktree add --detach <一時ディレクトリ> e698fc9` で、既存のコードを取り出す。
3. 取り出した先で、`${CXX:-g++} -std=c++17 -O3 -fopenmp ${BOOST_INC:+-I"$BOOST_INC"} progs/gen_lst.cxx -o gen_lst_legacy` を行う。
4. 取り出した先で `mkdir -p uca_lst` の後に `./gen_lst_legacy` を実行する。
5. `uca_lst/lst_*` を `<outdir>` に写し、ファイルの数を出す。52 でなければ終了コード 1 で終わる。
6. `git worktree remove --force <一時ディレクトリ>` で片付ける。途中で失敗した場合も片付ける(`trap`)。

script の先頭に `set -euo pipefail` を置く。使うコマンドと環境変数 `CXX`、`BOOST_INC` を、script の先頭のコメントに英語で書く。

- [ ] **Step 5: script の出力を確かめる**

Run:

```bash
d=$(mktemp -d) && CXX=g++-16 BOOST_INC=/opt/homebrew/include progs/make_legacy_reference.sh "$d/ref" && ./test_general --legacy-dir "$d/ref" | tail -1 && git worktree list
```

Expected: `52` を含む行、`test_general: 0 failed, 25 passed, 1 skipped`、`git worktree list` に一時ディレクトリが残っていない。実行は 8 コアの計算機で約 1 分かかる。

- [ ] **Step 6: Commit**

```bash
git add progs/make_legacy_reference.sh progs/test_general.cxx
git commit -F - <<'EOF'
Compare with the legacy generator output and with hadron_force lists

test_general takes --legacy-dir and --hf-dir. With them it compares the
new loop lists element by element with the 52 files written by the
legacy gen_lst and with loop lists shipped with hadron_force.
progs/make_legacy_reference.sh rebuilds the 52 files from commit e698fc9.

Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
EOF
```

---

### Task 9: 説明書(md と tex)

Task 1 から 8 が終わり、ユーザーが結果を確認した後に始める。始める前に、説明書の言語と置き場所をユーザーに聞く(spec 14.1 節の 1)。

- [ ] **Step 1: ユーザーに、言語と置き場所を聞く**
- [ ] **Step 2: md を書く**。節の構成は spec 12.4 節の対応表に従う。要素の数、$K_{\rm uca}$ の一覧、`info.txt` の例は、完成した `gen_lst_general` の出力から取る。HAL QCD 形式の検査の定数の作り方(Task 6 の Step 5 のコマンド)を、Tests and reference data に書く。
- [ ] **Step 3: tex を、md と節と式が 1 対 1 になるように書く**。コンパイルして、エラーが無いことを確かめる。
- [ ] **Step 4: ユーザーが説明書を確認する**
- [ ] **Step 5: commit message の案をユーザーに見せ、了承の後に commit する**

### Task 9.5: ユーザーによる build と実行

Task 9 の後、Task 10 の前に行う。ユーザーが自分の環境で `gen_lst_general` と `test_general` を build して実行する。その報告に従って修正する。ユーザーの報告が届くまで、Task 10 を始めない。

- [ ] **Step 1: build と実行の手順をユーザーに渡す**。手順には、コマンド、期待する出力、報告してほしい項目を書く。コマンドと期待する出力は、説明書の Usage の章と Tests and reference data の章から取る。
- [ ] **Step 2: ユーザーが build と実行を行う**。報告が届くまで待つ。
- [ ] **Step 3: 報告に従って修正する**。報告に無い不具合を見つけた場合は、直さずに列挙して、ユーザーの判断を待つ。
- [ ] **Step 4: `make check` と、`--legacy-dir`、`--hf-dir` を与えた `test_general` が通ることを確かめる**
- [ ] **Step 5: commit message の案をユーザーに見せ、了承の後に commit する**
- [ ] **Step 6: ユーザーが、修正後の build と実行を確かめる**。ユーザーが問題なしと報告するまで、Step 2 から繰り返す。

### Task 10: 完成時の削除

Task 9.5 の後に始める。始める前に、消すファイルをユーザーに聞く(spec 11.1 節、14.1 節の 2)。

- [ ] **Step 1: ユーザーに、消すファイルと、`include/PermutationTables.hxx` を読む検査の扱いを聞く**
- [ ] **Step 2: `docs/dev/spec_general_listgen.md`、`docs/dev/plan_general_listgen.md`、`docs/dev/check_scripts/` を消す commit を作る**
- [ ] **Step 3: ユーザーが決めた既存のコードを消す commit を作る**
- [ ] **Step 4: `make check` と、`--legacy-dir`、`--hf-dir` を与えた `test_general` が通ることを確かめる**

2 つの commit の message は、その時点で案をユーザーに見せ、了承の後に使う。
