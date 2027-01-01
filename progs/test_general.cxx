#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "General/BuildLoopList.hxx"
#include "General/Channels.hxx"
#include "General/Chi.hxx"
#include "General/Flavor.hxx"
#include "General/Generate.hxx"
#include "General/HalFormat.hxx"
#include "General/ListPath.hxx"
#include "General/Ordering.hxx"
#include "General/P_C.hxx"
#include "General/P_W.hxx"

// Failed checks of the test that is currently running; reset by run().
static int n_check_fail_current = 0;
static int n_test_fail = 0;
static int n_test_pass = 0;
static int n_test_skip = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            ++n_check_fail_current;                                              \
            std::cout << "  " << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond \
                      << ") failed\n";                                           \
        }                                                                        \
    } while (0)

// Exceptions of a type other than E propagate to the caller.
template <class E, class F>
bool throws(F f) {
    try {
        f();
    } catch (const E&) {
        return true;
    }
    return false;
}

inline bool near(double a, double b, double tol) { return std::abs(a - b) <= tol; }

// Exception types other than the three caught here terminate the program.
void run(const char* name, void (*fn)()) {
    n_check_fail_current = 0;
    bool threw = false;
    try {
        fn();
    } catch (const std::invalid_argument& e) {
        threw = true;
        std::cout << "  " << name << ": std::invalid_argument: " << e.what() << "\n";
    } catch (const std::out_of_range& e) {
        threw = true;
        std::cout << "  " << name << ": std::out_of_range: " << e.what() << "\n";
    } catch (const std::runtime_error& e) {
        threw = true;
        std::cout << "  " << name << ": std::runtime_error: " << e.what() << "\n";
    }
    if (threw || n_check_fail_current > 0) {
        ++n_test_fail;
        std::cout << "FAIL " << name << " (" << n_check_fail_current << " checks failed)\n";
    } else {
        ++n_test_pass;
        std::cout << "PASS " << name << "\n";
    }
}

static void test_sgn() {
    CHECK(General::sgn({0, 1, 2, 3, 4}) == +1);
    CHECK(General::sgn({1, 0, 2}) == -1);
    CHECK(General::sgn({1, 2, 0}) == +1);
    CHECK(General::sgn({3, 2, 1, 0, 4}) == +1);
    CHECK(General::sgn({1, 0, 3, 2, 4}) == +1);
    CHECK(General::sgn({1, 2, 3, 0, 4}) == -1);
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
    if (Ps.size() == 2) {
        CHECK(Ps[0] == std::vector<int>({2, 0, 3, 1, 4}));
        CHECK(Ps[1] == std::vector<int>({3, 0, 2, 1, 4}));
    }
    CHECK(matching_orderings({u, d, u}, {c, d, u}).empty());
    CHECK(matching_orderings({u, d, u}, {u, d}).empty());
    CHECK(matching_orderings({u, d}, {u, d, u}).empty());
    CHECK(is_antiquark(cbar) && !is_antiquark(c));
    CHECK(is_antiquark(bbar) && !is_antiquark(b));
    CHECK(to_string(std::vector<Flavor>{b, ubar, bbar}) == "(b, ubar, bbar)");
    CHECK(to_string(std::vector<Flavor>{u, dbar}) == "(u, dbar)");
}

static const General::ChiElement* find_cd(const std::vector<General::ChiElement>& v, const std::vector<int>& cd) {
    for (const auto& elem : v)
        if (elem.cd == cd) return &elem;
    return nullptr;
}

static void test_chi_counts() {
    using namespace General;
    CHECK(chi_n_spin(ChiKind::baryon_Cg5) == 4 && chi_n_spin(ChiKind::meson_g5) == 1 && chi_n_spin(ChiKind::meson_gk) == 3);
    for (int i_spin = 0; i_spin < 4; ++i_spin) CHECK(chi_nonzeros(ChiKind::baryon_Cg5, i_spin).size() == 24);
    CHECK(chi_nonzeros(ChiKind::meson_g5, 0).size() == 12);
    for (int i_spin = 0; i_spin < 3; ++i_spin) CHECK(chi_nonzeros(ChiKind::meson_gk, i_spin).size() == 12);
    CHECK(chi_n_spin(ChiKind::baryon_Cgk) == 12);
    for (int i_spin = 0; i_spin < 12; ++i_spin) CHECK(chi_nonzeros(ChiKind::baryon_Cgk, i_spin).size() == 24);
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
// Dense 4x4 matrix of an entry of Invariants::Gamma.
static std::vector<std::vector<General::dcomplex>> dense_gamma(Invariants::Gamma gamma) {
    const std::size_t g = static_cast<std::size_t>(gamma);
    std::vector<std::vector<General::dcomplex>> out(General::nd, std::vector<General::dcomplex>(General::nd));
    for (int row = 0; row < General::nd; ++row) out[row][Invariants::igm[g][row]] = Invariants::zgm[g][row];
    return out;
}
// C_gamma<k> = gamma4 * gamma2 * gamma<k>
static void test_C_gamma_k_tables() {
    using Invariants::Gamma;
    const auto product = [](const auto& a, const auto& b) {
        auto out = a;
        for (int row = 0; row < General::nd; ++row)
            for (int col = 0; col < General::nd; ++col) {
                out[row][col] = 0.0;
                for (int mid = 0; mid < General::nd; ++mid) out[row][col] += a[row][mid] * b[mid][col];
            }
        return out;
    };
    const auto C = product(dense_gamma(Gamma::gamma4), dense_gamma(Gamma::gamma2));
    CHECK(product(C, dense_gamma(Gamma::gamma5)) == dense_gamma(Gamma::C_gamma5));
    CHECK(product(C, dense_gamma(Gamma::gamma1)) == dense_gamma(Gamma::C_gamma1));
    CHECK(product(C, dense_gamma(Gamma::gamma2)) == dense_gamma(Gamma::C_gamma2));
    CHECK(product(C, dense_gamma(Gamma::gamma3)) == dense_gamma(Gamma::C_gamma3));
}
// The elements of baryon_Cgk have the complex conjugate of C*gamma_k.
static void test_chi_elements_baryon_Cgk() {
    using namespace General;
    const auto k1 = chi_nonzeros(ChiKind::baryon_Cgk, 2);        // alp=2, k=1
    CHECK(find_cd(k1, {0, 1, 8})  && find_cd(k1, {0, 1, 8})->value  == dcomplex(0, +1));
    CHECK(find_cd(k1, {1, 0, 8})  && find_cd(k1, {1, 0, 8})->value  == dcomplex(0, -1));
    CHECK(find_cd(k1, {3, 4, 8})  && find_cd(k1, {3, 4, 8})->value  == dcomplex(0, -1));
    CHECK(find_cd(k1, {0, 4, 8}) == nullptr && find_cd(k1, {0, 1, 5}) == nullptr);
    const auto k2 = chi_nonzeros(ChiKind::baryon_Cgk, 5);        // alp=1, k=2
    CHECK(find_cd(k2, {0, 1, 5})  && find_cd(k2, {0, 1, 5})->value  == dcomplex(+1, 0));
    CHECK(find_cd(k2, {6, 7, 5})  && find_cd(k2, {6, 7, 5})->value  == dcomplex(-1, 0));
    const auto k3 = chi_nonzeros(ChiKind::baryon_Cgk, 8);        // alp=0, k=3
    CHECK(find_cd(k3, {0, 4, 2})  && find_cd(k3, {0, 4, 2})->value  == dcomplex(0, -1));
    CHECK(find_cd(k3, {6, 10, 2}) && find_cd(k3, {6, 10, 2})->value == dcomplex(0, +1));
}
static void test_chi_spin_labels() {
    using namespace General;
    CHECK(chi_spin_digits(ChiKind::baryon_Cg5, 3).spinor == "3" && chi_spin_digits(ChiKind::baryon_Cg5, 3).vector == "");
    CHECK(chi_spin_digits(ChiKind::meson_g5, 0).spinor == "" && chi_spin_digits(ChiKind::meson_g5, 0).vector == "");
    CHECK(chi_spin_digits(ChiKind::meson_gk, 2).spinor == "" && chi_spin_digits(ChiKind::meson_gk, 2).vector == "2");
    CHECK(chi_spin_text(ChiKind::baryon_Cg5, 2) == "alp=2");
    CHECK(chi_spin_text(ChiKind::meson_g5, 0) == "gamma_5");
    CHECK(chi_spin_text(ChiKind::meson_gk, 0) == "gamma_1");
    CHECK(chi_spin_digits(ChiKind::baryon_Cgk, 7).spinor == "3" && chi_spin_digits(ChiKind::baryon_Cgk, 7).vector == "2");
    CHECK(chi_spin_text(ChiKind::baryon_Cgk, 7) == "alp=3,k=2");
    CHECK(throws<std::out_of_range>([] { chi_nonzeros(ChiKind::baryon_Cgk, 12); }));
    CHECK(throws<std::out_of_range>([] { chi_nonzeros(ChiKind::meson_g5, 1); }));
    CHECK(throws<std::out_of_range>([] { chi_spin_digits(ChiKind::baryon_Cg5, 4); }));
    CHECK(throws<std::out_of_range>([] { chi_spin_text(ChiKind::meson_gk, -1); }));
}

static void test_catalog() {
    using namespace General;
    CHECK(Proton.n() == 0.5 && Proton.size_G() == 2 && Proton.abbr() == "Prot_");
    CHECK(Neutron.n() == -0.5 && Neutron.terms().size() == 1 && Neutron.terms()[0].coef_ == -1.0);
    CHECK(Neutron.slots() == std::vector<Flavor>({d, u, d}));
    CHECK(LambdaC.n() == 1.0 && LambdaC.size_G() == 1 && LambdaC.terms().size() == 3);
    CHECK(SigmaCPP.n() == -0.5 && SigmaCPP.size_G() == 2);
    CHECK(DM.chi() == ChiKind::meson_g5 && DstarM.chi() == ChiKind::meson_gk && DM.size_G() == 1);
    CHECK(DM.terms().size() == 1 && DM.terms()[0].coef_ == 1.0 && DM.terms()[0].flavors_ == std::vector<Flavor>({d, cbar}));
    CHECK(SigmaCSPP.n() == 0.5 && SigmaCSPP.size_G() == 2 && SigmaCSPP.abbr() == "ScSPP" && SigmaCSPP.chi() == ChiKind::baryon_Cgk);
    CHECK(SigmaCSPP.slots() == std::vector<Flavor>({u, u, c}) && SigmaCSPP.terms().size() == 2);
    for (const Channel& ch : channels) ch.validate();     // must not throw
}

// The row of channels whose uca_name() is name.
static const General::Channel& channel_named(const char* name) {
    for (const General::Channel& ch : General::channels)
        if (ch.uca_name() == name) return ch;
    throw std::runtime_error("channel_named: no row of channels has uca_name " + std::string(name));
}

static void test_kappa_and_slots() {
    using namespace General;
    struct NameKappa { const char* name; double kappa; };
    const NameKappa expected[18] = {
        { "ProtDM____ProtDM___", +1 }, { "NeutDbarZ____ProtDM", -1 }, { "JpsiJpsi_JpsiJpsi", +1 }, { "Jpsipi____Jpsipi_", +1 },
        { "Prot__Prot__Prot__Prot_", +1 }, { "Prot__Neut__Prot__Neut_", -1 },
        { "LambC_DbarZ_LambC_DbarZ", +1 }, { "LambC_DbarZ_SgCPP_DM___", +1 }, { "SgCPP_DM____LambC_DbarZ", -1 },
        { "SgCPP_DM____SgCPP_DM___", -1 }, { "SgCPP_DbarZ_SgCPP_DbarZ", -1 },
        { "LambC_DstbZ_LambC_DstbZ", +1 }, { "LambC_DstbZ_SgCPP_DstM_", +1 }, { "SgCPP_DstM__LambC_DstbZ", -1 },
        { "SgCPP_DstM__SgCPP_DstM_", -1 }, { "SgCPP_DstbZ_SgCPP_DstbZ", -1 },
        { "ScSPP_DstM__ScSPP_DstM_", +1 }, { "ScSPP_DstbZ_ScSPP_DstbZ", +1 } };
    for (const NameKappa& row : expected) CHECK(near(channel_named(row.name).sink().kappa(), row.kappa, 1e-15));
    CHECK(TwoHadronSink(LambdaC, Dbar0).slots() == std::vector<Flavor>({c, d, u, u, cbar}));
    const auto terms = TwoHadronSource(LambdaC, Dbar0).terms();
    CHECK(terms.size() == 3);
    CHECK(near(terms[2].coef_, -2.0 / std::sqrt(6.0), 1e-15) && terms[2].flavors_ == std::vector<Flavor>({d, u, c, u, cbar}));
    CHECK(TwoHadronSource(LambdaC, Dbar0).n_spin1() == 4 && TwoHadronSource(LambdaC, Dbar0).n_spin2() == 1);
    CHECK(TwoHadronSource(Proton, DstarM).n_spin2() == 3);
    CHECK(TwoHadronSink(SigmaCSPP, DstarM).slots() == std::vector<Flavor>({u, u, c, d, cbar}));
    CHECK(TwoHadronSource(SigmaCSPP, DstarM).n_spin1() == 12 && TwoHadronSource(SigmaCSPP, DstarM).n_spin2() == 3);
}
static void test_uca_names() {
    using namespace General;
    const char* expected[22] = {
        "ProtEtaC_ProtEtaC", "ProtJpsi_ProtJpsi", "EtaC_____EtaC____", "Dsstar____Ds___",
        "ProtDM____ProtDM___", "NeutDbarZ____ProtDM", "JpsiJpsi_JpsiJpsi", "Jpsipi____Jpsipi_",
        "Prot__Prot__Prot__Prot_", "Prot__Neut__Prot__Neut_",
        "LambC_DbarZ_LambC_DbarZ", "LambC_DbarZ_SgCPP_DM___", "SgCPP_DM____LambC_DbarZ", "SgCPP_DM____SgCPP_DM___", "SgCPP_DbarZ_SgCPP_DbarZ",
        "LambC_DstbZ_LambC_DstbZ", "LambC_DstbZ_SgCPP_DstM_", "SgCPP_DstM__LambC_DstbZ", "SgCPP_DstM__SgCPP_DstM_", "SgCPP_DstbZ_SgCPP_DstbZ",
        "ScSPP_DstM__ScSPP_DstM_", "ScSPP_DstbZ_ScSPP_DstbZ" };
    for (const char* name : expected)
        CHECK(std::any_of(channels.begin(), channels.end(), [name](const Channel& ch) { return ch.uca_name() == name; }));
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
static void test_hadron_validate_no_terms() {
    using namespace General;
    try {
        Hadron::baryon("NoTerms", "NoTrm", {u, d, u}, 0.5, {}).validate();
        CHECK(false);
    } catch (const std::invalid_argument& e) {
        CHECK(std::string(e.what()).find("Hadron NoTerms: ") != std::string::npos);
    }
}

// "31425" -> {2, 0, 3, 1, 4}
static std::vector<int> P(const char* digits) {
    std::vector<int> out;
    for (const char* ch = digits; *ch != '\0'; ++ch) out.push_back(*ch - '1');
    return out;
}
// Adds the values of rows with equal p.
static std::map<std::vector<int>, double> as_map(const std::vector<General::PRow>& rows) {
    std::map<std::vector<int>, double> out;
    for (const General::PRow& row : rows) out[row.p] += row.value;
    return out;
}
// Same keys, |difference| < tol.
static bool same_map(const std::map<std::vector<int>, double>& a, const std::map<std::vector<int>, double>& b, double tol) {
    if (a.size() != b.size()) return false;
    for (const auto& idx_value : a) {
        const auto found = b.find(idx_value.first);
        if (found == b.end()) return false;
        if (!(std::abs(idx_value.second - found->second) < tol)) return false;
    }
    return true;
}

static void check_P_W(const General::P_W& pw, const std::vector<General::PRow>& expected) {
    CHECK(pw.rows.size() == expected.size());
    if (pw.rows.size() != expected.size()) return;
    for (std::size_t i_row = 0; i_row < expected.size(); ++i_row) {
        CHECK(pw.rows[i_row].p == expected[i_row].p);
        CHECK(near(pw.rows[i_row].value, expected[i_row].value, 1e-12));
    }
}

static void test_P_W() {
    using namespace General;
    const double a = 1.0 / std::sqrt(6.0);
    const P_W pw_LcD0_LcD0 = make_P_W({LambdaC, Dbar0}, {LambdaC, Dbar0});
    check_P_W(pw_LcD0_LcD0, { {P("12345"), +a}, {P("31245"), +a}, {P("23145"), -2 * a} });
    check_P_W(make_P_W({LambdaC, Dbar0}, {SigmaCPP, DM}), { {P("31425"), +1} });
    check_P_W(make_P_W({SigmaCPP, DM}, {LambdaC, Dbar0}), { {P("24135"), -a}, {P("12435"), -a}, {P("41235"), +2 * a} });
    check_P_W(make_P_W({SigmaCPP, DM}, {SigmaCPP, DM}), { {P("12345"), -1} });
    check_P_W(make_P_W({SigmaCPP, Dbar0}, {SigmaCPP, Dbar0}), { {P("12345"), -1} });
    const double b = 1.0 / std::sqrt(3.0);
    check_P_W(make_P_W({SigmaCSPP, DstarM}, {SigmaCSPP, DstarM}), { {P("12345"), +b}, {P("13245"), -2 * b} });
    check_P_W(make_P_W({SigmaCSPP, Dstarbar0}, {SigmaCSPP, Dstarbar0}), { {P("12345"), +b}, {P("13245"), -2 * b} });
    CHECK(to_string(pw_LcD0_LcD0) == "+0.4082*{12345} +0.4082*{31245} -0.8165*{23145}");
}

static std::map<std::vector<int>, double> P_C_map(const General::TwoHadronSink& sink, const General::TwoHadronSource& source) {
    return as_map(General::make_P_C(General::make_P_W(sink, source), sink).rows);
}

static void test_P_C_hidden_charm() {
    using namespace General;
    const double a = 1.0 / std::sqrt(6.0);
    CHECK(same_map(P_C_map({LambdaC, Dbar0}, {LambdaC, Dbar0}),
                   { {P("12345"), +a}, {P("12435"), -a}, {P("31245"), +a}, {P("41235"), -a}, {P("23145"), -2 * a}, {P("24135"), +2 * a} }, 1e-12));
    CHECK(same_map(P_C_map({LambdaC, Dbar0}, {SigmaCPP, DM}),
                   { {P("31425"), +1}, {P("41325"), -1} }, 1e-12));
    CHECK(same_map(P_C_map({SigmaCPP, DM}, {LambdaC, Dbar0}),
                   { {P("24135"), +a}, {P("24315"), -a}, {P("12435"), +a}, {P("32415"), -a}, {P("41235"), -2 * a}, {P("43215"), +2 * a} }, 1e-12));
    CHECK(same_map(P_C_map({SigmaCPP, DM}, {SigmaCPP, DM}),
                   { {P("12345"), +1}, {P("32145"), -1} }, 1e-12));
    CHECK(same_map(P_C_map({SigmaCPP, Dbar0}, {SigmaCPP, Dbar0}),
                   { {P("12345"), +1}, {P("32145"), -1}, {P("12435"), -1}, {P("32415"), +1}, {P("42135"), +1}, {P("42315"), -1} }, 1e-12));

    const TwoHadronSink sink(LambdaC, Dbar0);
    const P_C pc_LcD0_LcD0 = make_P_C(make_P_W(sink, {LambdaC, Dbar0}), sink);
    const std::vector<std::string> expected_rows = {
        "+0.4082*{12345}", "-0.4082*{12435}", "+0.4082*{31245}", "-0.4082*{41235}", "-0.8165*{23145}", "+0.8165*{24135}" };
    CHECK(pc_LcD0_LcD0.rows.size() == expected_rows.size());
    if (pc_LcD0_LcD0.rows.size() == expected_rows.size())
        for (std::size_t i_row = 0; i_row < expected_rows.size(); ++i_row)
            CHECK(to_string(pc_LcD0_LcD0.rows[i_row]) == expected_rows[i_row]);
}
static void test_P_C_SigmaCS() {
    using namespace General;
    const double b = 1.0 / std::sqrt(3.0);
    CHECK(same_map(P_C_map({SigmaCSPP, DstarM}, {SigmaCSPP, DstarM}),
                   { {P("12345"), +b}, {P("21345"), -b}, {P("13245"), -2 * b}, {P("23145"), +2 * b} }, 1e-12));
    CHECK(same_map(P_C_map({SigmaCSPP, Dstarbar0}, {SigmaCSPP, Dstarbar0}),
                   { {P("12345"), +b}, {P("21345"), -b}, {P("13245"), -2 * b}, {P("23145"), +2 * b},
                     {P("42315"), -b}, {P("24315"), +b}, {P("43215"), +2 * b}, {P("23415"), -2 * b},
                     {P("14325"), -b}, {P("41325"), +b}, {P("13425"), +2 * b}, {P("43125"), -2 * b} }, 1e-12));

    const TwoHadronSink sink(SigmaCSPP, Dstarbar0);
    const P_C pc = make_P_C(make_P_W(sink, {SigmaCSPP, Dstarbar0}), sink);
    const std::vector<std::string> expected_rows = {
        "+0.5774*{12345}", "-0.5774*{14325}", "-0.5774*{21345}", "+0.5774*{24315}", "+0.5774*{41325}", "-0.5774*{42315}",
        "-1.1547*{13245}", "+1.1547*{13425}", "+1.1547*{23145}", "-1.1547*{23415}", "-1.1547*{43125}", "+1.1547*{43215}" };
    CHECK(pc.rows.size() == expected_rows.size());
    if (pc.rows.size() == expected_rows.size())
        for (std::size_t i_row = 0; i_row < expected_rows.size(); ++i_row)
            CHECK(to_string(pc.rows[i_row]) == expected_rows[i_row]);
}

static General::BuildResult build_channel(const General::Channel& ch, int i_spin1, int i_spin2) {
    const General::P_C pc = General::make_P_C(General::make_P_W(ch.sink(), ch.source()), ch.sink());
    return General::build_looplist(pc, ch.source(), i_spin1, i_spin2);
}
// Builds the list of the row of channels whose uca_name() is name.
static General::BuildResult build_row(const char* name, int i_spin1, int i_spin2) {
    return build_channel(channel_named(name), i_spin1, i_spin2);
}

// Slots: order of the propagator arguments of diag_snk_<hadron>_sub in Had_snk.Mps.C and Had_snk.Mvec.C of hadron_force.
static void test_bottom_catalog() {
    using namespace General;
    struct Expected { const Hadron& hadron; const char* abbr; ChiKind chi; std::vector<Flavor> slots; };
    const Expected expected[6] = {
        { EtaB,    "EtaB_", ChiKind::meson_g5, {b, bbar} }, { Upsilon, "Upsil", ChiKind::meson_gk, {b, bbar} },
        { BP,      "BP___", ChiKind::meson_g5, {u, bbar} }, { BZ,      "BZ___", ChiKind::meson_g5, {d, bbar} },
        { BstarP,  "BstP_", ChiKind::meson_gk, {u, bbar} }, { BstarZ,  "BstZ_", ChiKind::meson_gk, {d, bbar} } };
    for (const Expected& row : expected) {
        CHECK(!throws<std::invalid_argument>([&] { row.hadron.validate(); }));
        CHECK(row.hadron.abbr() == row.abbr && row.hadron.chi() == row.chi && row.hadron.slots() == row.slots);
        CHECK(row.hadron.n() == 1.0 && row.hadron.size_G() == 1);
    }
}

static void test_element_counts() {
    for (const char* name : { "ProtDM____ProtDM___", "NeutDbarZ____ProtDM" })
        for (int i_spin1 = 0; i_spin1 < 4; ++i_spin1) CHECK(build_row(name, i_spin1, 0).list.size() == 924);
    for (int i_spin1 = 0; i_spin1 < 3; ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < 3; ++i_spin2) {
            const bool off_01 = (i_spin1 == 0 && i_spin2 == 1) || (i_spin1 == 1 && i_spin2 == 0);
            const std::size_t expected = i_spin1 == i_spin2 ? 264 : (off_01 ? 120 : 480);
            CHECK(build_row("JpsiJpsi_JpsiJpsi", i_spin1, i_spin2).list.size() == expected);
        }
    for (int i_spin1 = 0; i_spin1 < 3; ++i_spin1) CHECK(build_row("Jpsipi____Jpsipi_", i_spin1, 0).list.size() == 144);
    for (int i_spin1 = 0; i_spin1 < 4; ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < 4; ++i_spin2)
            CHECK(build_row("Prot__Prot__Prot__Prot_", i_spin1, i_spin2).list.size() == (i_spin1 == i_spin2 ? 0u : 11088u));
    for (int i_spin1 = 0; i_spin1 < 4; ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < 4; ++i_spin2) {
            const bool pair_9432 = (i_spin1 == 0 && i_spin2 == 1) || (i_spin1 == 1 && i_spin2 == 0) ||
                                   (i_spin1 == 2 && i_spin2 == 3) || (i_spin1 == 3 && i_spin2 == 2);
            CHECK(build_row("Prot__Neut__Prot__Neut_", i_spin1, i_spin2).list.size() == (pair_9432 ? 9432u : 8316u));
        }
    const char* names_hc_ps[5] = {
        "LambC_DbarZ_LambC_DbarZ", "LambC_DbarZ_SgCPP_DM___", "SgCPP_DM____LambC_DbarZ", "SgCPP_DM____SgCPP_DM___", "SgCPP_DbarZ_SgCPP_DbarZ" };
    const char* names_hc_v[5] = {
        "LambC_DstbZ_LambC_DstbZ", "LambC_DstbZ_SgCPP_DstM_", "SgCPP_DstM__LambC_DstbZ", "SgCPP_DstM__SgCPP_DstM_", "SgCPP_DstbZ_SgCPP_DstbZ" };
    const std::size_t expected_hc[5] = { 1056, 504, 1056, 504, 1260 };
    for (std::size_t i_hc = 0; i_hc < 5; ++i_hc) {
        CHECK(build_row(names_hc_ps[i_hc], 0, 0).list.size() == expected_hc[i_hc]);
        for (int i_spin2 = 0; i_spin2 < 3; ++i_spin2) CHECK(build_row(names_hc_v[i_hc], 0, i_spin2).list.size() == expected_hc[i_hc]);
    }
    for (int i_spin1 = 0; i_spin1 < 12; ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < 3; ++i_spin2) {
            const bool k3 = i_spin1 / 4 == 2;
            CHECK(build_row("ScSPP_DstM__ScSPP_DstM_", i_spin1, i_spin2).list.size() == (k3 ? 648u : 720u));
            CHECK(build_row("ScSPP_DstbZ_ScSPP_DstbZ", i_spin1, i_spin2).list.size() == (k3 ? 1620u : 1800u));
        }
}

static void test_build_stats() {
    const auto pd = build_row("ProtDM____ProtDM___", 0, 0);
    CHECK(pd.list.size() == 924 && pd.stats.n_dropped == 42);
    CHECK(pd.stats.min_abs_kept.has_value() && *pd.stats.min_abs_kept == 1.0);
    CHECK(pd.stats.max_abs_dropped.has_value() && *pd.stats.max_abs_dropped < General::eps_coef);
    const auto pp = build_row("Prot__Prot__Prot__Prot_", 0, 0);
    CHECK(pp.list.size() == 0 && pp.stats.n_dropped == 7758);
    CHECK(!pp.stats.min_abs_kept.has_value());
    CHECK(pp.list.nq() == 6 && pp.list.nc() == 3 && pp.list.nd() == 4);
    const auto jp = build_row("Jpsipi____Jpsipi_", 0, 0);
    CHECK(jp.list.size() == 144 && jp.stats.n_dropped == 0 && !jp.stats.max_abs_dropped.has_value());
}

// Dense table of the coefficients of one hadron: size dim^n_slot, index = sum_i cd[i] * dim^i.
// Every element of nonzeros must have n_slot entries; the entries must be in 0..dim-1, which is not checked.
static std::vector<dcomplex> chi_dense(const std::vector<General::ChiElement>& nonzeros, int n_slot) {
    std::size_t n_entry = 1;
    for (int i_slot = 0; i_slot < n_slot; ++i_slot) n_entry *= General::dim;
    std::vector<dcomplex> out(n_entry, dcomplex(0.0, 0.0));
    for (const General::ChiElement& elem : nonzeros) {
        if (elem.cd.size() != static_cast<std::size_t>(n_slot))
            throw std::invalid_argument("chi_dense: n_slot=" + std::to_string(n_slot) + ", but an element has " +
                                        std::to_string(elem.cd.size()) + " entries");
        std::size_t flat = 0, stride = 1;
        for (int i_slot = 0; i_slot < n_slot; ++i_slot, stride *= General::dim)
            flat += static_cast<std::size_t>(elem.cd[i_slot]) * stride;
        out[flat] += elem.value;
    }
    return out;
}

// sum over the rows of pc of  row.value * chi1(xi[row.p[0..n_slot1-1]]) * chi2(xi[row.p[n_slot1..]])
// chi1 and chi2 are tables made by chi_dense with n_slot1 and n_slot2 slots;
// xi has n_slot1 + n_slot2 entries in 0..dim-1, and p of every row of pc has as many entries.
static dcomplex eval_dense(const General::P_C& pc,
                           const std::vector<dcomplex>& chi1, int n_slot1,
                           const std::vector<dcomplex>& chi2, int n_slot2,
                           const std::vector<int>& xi) {
    dcomplex out(0.0, 0.0);
    for (const General::PRow& row : pc.rows) {
        std::size_t flat1 = 0, stride1 = 1;
        for (int j_slot = 0; j_slot < n_slot1; ++j_slot, stride1 *= General::dim)
            flat1 += static_cast<std::size_t>(xi[row.p[j_slot]]) * stride1;
        std::size_t flat2 = 0, stride2 = 1;
        for (int j_slot = 0; j_slot < n_slot2; ++j_slot, stride2 *= General::dim)
            flat2 += static_cast<std::size_t>(xi[row.p[n_slot1 + j_slot]]) * stride2;
        out += row.value * chi1[flat1] * chi2[flat2];
    }
    return out;
}

// A baryon with two slots: its coefficient elements have three entries.
static void test_build_cd_length() {
    using namespace General;
    const Hadron X = Hadron::baryon("X", "Xxxx_", {u, d}, 0.5, { { 1.0, {u, d} } });
    const TwoHadronSource source(X, DM);
    CHECK(throws<std::invalid_argument>([&] { build_looplist({}, source, 0, 0); }));
    CHECK(throws<std::invalid_argument>([] { chi_dense(chi_nonzeros(ChiKind::baryon_Cg5, 0), 2); }));
    CHECK(!throws<std::invalid_argument>([] { chi_dense(chi_nonzeros(ChiKind::baryon_Cg5, 0), 3); }));
}

// Number of index tuples xi (out of dim^nq) at which build_looplist and eval_dense disagree.
static std::size_t n_mismatch_sparse_dense(const General::Channel& ch, int i_spin1, int i_spin2) {
    using namespace General;
    const P_C pc = make_P_C(make_P_W(ch.sink(), ch.source()), ch.sink());
    const int n_slot1 = static_cast<int>(ch.source().h1().slots().size());
    const int n_slot2 = static_cast<int>(ch.source().h2().slots().size());
    const int nq = n_slot1 + n_slot2;
    const std::vector<dcomplex> chi1 = chi_dense(chi_nonzeros(ch.source().h1().chi(), i_spin1), n_slot1);
    const std::vector<dcomplex> chi2 = chi_dense(chi_nonzeros(ch.source().h2().chi(), i_spin2), n_slot2);

    std::size_t n_xi = 1;
    for (int i_q = 0; i_q < nq; ++i_q) n_xi *= dim;
    std::vector<dcomplex> sparse(n_xi, dcomplex(0.0, 0.0));
    const LoopList list = build_looplist(pc, ch.source(), i_spin1, i_spin2).list;
    for (std::size_t k_elem = 0; k_elem < list.size(); ++k_elem) {
        std::size_t flat = 0, stride = 1;
        for (int i_q = 0; i_q < nq; ++i_q, stride *= dim) flat += static_cast<std::size_t>(list.idx(k_elem)[i_q]) * stride;
        sparse[flat] += list.value(k_elem);
    }

    std::size_t n_mismatch = 0;
    std::vector<int> work_xi(nq, 0);
    for (std::size_t flat = 0; flat < n_xi; ++flat) {
        const dcomplex dense = eval_dense(pc, chi1, n_slot1, chi2, n_slot2, work_xi);
        if (std::abs(dense) >= eps_coef) {
            if (std::abs(dense - sparse[flat]) >= 1e-12) ++n_mismatch;
        } else if (sparse[flat] != dcomplex(0.0, 0.0)) {
            ++n_mismatch;
        }
        for (int i_q = 0; i_q < nq; ++i_q) {      // xi[0] runs fastest, matching flat
            if (++work_xi[i_q] < dim) break;
            work_xi[i_q] = 0;
        }
    }
    return n_mismatch;
}

static void test_sparse_against_dense() {
    const auto check_spin_pair = [](const General::Channel& ch, int i_spin1, int i_spin2) {
        const std::size_t n_mismatch = n_mismatch_sparse_dense(ch, i_spin1, i_spin2);
        CHECK(n_mismatch == 0);
        if (n_mismatch != 0)
            std::cout << "  mismatch: " << ch.uca_name() << " i_spin1=" << i_spin1 << " i_spin2=" << i_spin2
                      << " n_mismatch=" << n_mismatch << "\n";
    };
    for (const General::Channel& ch : General::channels) {
        const General::TwoHadronSource& source = ch.source();
        const std::size_t nq = source.h1().slots().size() + source.h2().slots().size();
        if (nq == 6) {
            check_spin_pair(ch, 0, 0);
            check_spin_pair(ch, 0, 1);
            continue;
        }
        for (int i_spin1 = 0; i_spin1 < source.n_spin1(); ++i_spin1)
            for (int i_spin2 = 0; i_spin2 < source.n_spin2(); ++i_spin2)
                check_spin_pair(ch, i_spin1, i_spin2);
    }
}

static LoopList small_list() {
    LoopList list(4, 3, 4);
    list.push_back({0, 1, 2, 3}, dcomplex(1.0, 0.0));
    list.push_back({11, 0, 7, 5}, dcomplex(-0.5, 0.25));
    list.push_back({4, 4, 10, 9}, dcomplex(0.0, -2.0));
    return list;
}
// Adds the values of entries with equal idx.
static std::map<std::vector<int>, std::complex<double>> list_as_map(const LoopList& list) {
    std::map<std::vector<int>, std::complex<double>> out;
    for (std::size_t k_elem = 0; k_elem < list.size(); ++k_elem) out[list.idx(k_elem)] += list.value(k_elem);
    return out;
}
// Same set of idx tuples, |difference| <= tol (tol = 0 demands equal values).
static bool same_list(const LoopList& a, const LoopList& b, double tol) {
    if (a.nq() != b.nq()) return false;
    const auto map_a = list_as_map(a);
    const auto map_b = list_as_map(b);
    if (map_a.size() != map_b.size()) return false;
    for (const auto& idx_value : map_a) {
        const auto found = map_b.find(idx_value.first);
        if (found == map_b.end()) return false;
        if (!(std::abs(idx_value.second - found->second) <= tol)) return false;
    }
    return true;
}
// The bottom channels of NBS_*.C of hadron_force that Channel can express, with their perm_tab (0-based there) and
// the K_uca of their rfile_uca. The row of channels with that name must give the list of the bottom channel.
static void test_bottom_channels() {
    using namespace General;
    using PermMap = std::map<std::vector<int>, double>;
    const PermMap one  = { {P("1234"), +1} };
    const PermMap mm   = { {P("1234"), +1}, {P("3214"), -1}, {P("1432"), -1}, {P("3412"), +1} };
    const PermMap p_bb = { {P("12345"), +1}, {P("32145"), -1} };
    const PermMap p_p  = { {P("12345"), +1}, {P("32145"), -1}, {P("14325"), -1}, {P("34125"), +1} };
    const PermMap n_p  = { {P("21435"), -1}, {P("23415"), +1}, {P("41235"), +1}, {P("43215"), -1} };
    struct Expected { Channel channel; const PermMap& perms; const char* name; };
    const std::vector<Expected> expected = {
        { { { Proton,  EtaB    }, { Proton,  EtaB    } }, p_bb, "ProtEtaC_ProtEtaC" },
        { { { Proton,  BZ      }, { Proton,  BZ      } }, p_p,  "ProtDM____ProtDM___" },
        { { { Neutron, BP      }, { Proton,  BZ      } }, n_p,  "NeutDbarZ____ProtDM" },
        { { { Proton,  Upsilon }, { Proton,  Upsilon } }, p_bb, "ProtJpsi_ProtJpsi" },
        { { { Proton,  BstarZ  }, { Proton,  BstarZ  } }, p_p,  "ProtDstarM____ProtDstarM___" },
        { { { Neutron, BstarP  }, { Proton,  BstarZ  } }, n_p,  "NeutDstarbarZ____ProtDstarM" },
        { { { Proton,  BZ      }, { Proton,  BstarZ  } }, p_p,  "ProtDstarM____ProtDstarM___" },
        { { { Neutron, BP      }, { Proton,  BstarZ  } }, n_p,  "NeutDstarbarZ____ProtDstarM" },
        { { { Proton,  BstarZ  }, { Proton,  BZ      } }, p_p,  "ProtDM____ProtDM___" },
        { { { Neutron, BstarP  }, { Proton,  BZ      } }, n_p,  "NeutDbarZ____ProtDM" },
        { { { EtaB,    EtaB    }, { EtaB,    EtaB    } }, mm,   "EtaC_____EtaC____" },
        { { { BP,      BP      }, { BP,      BP      } }, mm,   "EtaC_____EtaC____" },
        { { { Upsilon, Upsilon }, { Upsilon, Upsilon } }, mm,   "JpsiJpsi_JpsiJpsi" },
        { { { BstarP,  BstarP  }, { BstarP,  BstarP  } }, mm,   "JpsiJpsi_JpsiJpsi" },
        { { { Upsilon, pi      }, { Upsilon, pi      } }, one,  "Jpsipi____Jpsipi_" },
        { { { BstarP,  BP      }, { BstarP,  BP      } }, mm,   "Dsstar____Ds___" },
        { { { Upsilon, Upsilon }, { EtaB,    EtaB    } }, mm,   "EtaC_____EtaC____" },
        { { { BstarP,  BstarP  }, { BP,      BP      } }, mm,   "EtaC_____EtaC____" },
        { { { EtaB,    EtaB    }, { Upsilon, Upsilon } }, mm,   "JpsiJpsi_JpsiJpsi" },
        { { { BP,      BP      }, { BstarP,  BstarP  } }, mm,   "JpsiJpsi_JpsiJpsi" } };
    CHECK(expected.size() == 20);
    for (const Expected& row : expected) {
        const TwoHadronSource& source = row.channel.source();
        const TwoHadronSource& source_row = channel_named(row.name).source();
        bool same = same_map(P_C_map(row.channel.sink(), source), row.perms, 1e-12) &&
                    source.n_spin1() == source_row.n_spin1() && source.n_spin2() == source_row.n_spin2();
        for (int i_spin1 = 0; same && i_spin1 < source.n_spin1(); ++i_spin1)
            for (int i_spin2 = 0; same && i_spin2 < source.n_spin2(); ++i_spin2) {
                const LoopList list = build_channel(row.channel, i_spin1, i_spin2).list;
                same = list.size() > 0 && spin_str(source, i_spin1, i_spin2) == spin_str(source_row, i_spin1, i_spin2) &&
                       same_list(list, build_row(row.name, i_spin1, i_spin2).list, 0.0);
            }
        CHECK(same);
        if (!same) std::cout << "  mismatch: " << row.channel.uca_name() << " vs row " << row.name << "\n";
    }
}

// Creates a new directory with a unique name under the system temporary directory.
static std::filesystem::path make_temp_dir() {
    std::random_device rd;
    std::mt19937_64 rng((static_cast<std::uint64_t>(rd()) << 32) ^ rd());
    for (int i_try = 0; i_try < 100; ++i_try) {
        const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("test_general_" + std::to_string(rng()));
        if (std::filesystem::create_directory(dir)) return dir;
    }
    throw std::runtime_error("make_temp_dir: no unused name found under " + std::filesystem::temp_directory_path().string());
}
static std::vector<unsigned char> read_file(const std::string& path) {
    std::ifstream is(path, std::ios::binary);
    if (!is) throw std::runtime_error("read_file: cannot open " + path);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(is), std::istreambuf_iterator<char>());
}
static void write_file(const std::string& path, const std::vector<unsigned char>& bytes) {
    std::ofstream os(path, std::ios::binary);
    os.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!os) throw std::runtime_error("write_file: cannot write " + path);
}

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
static void test_hal_roundtrip() {
    const std::filesystem::path dir = make_temp_dir();

    const std::string path = (dir / "small.hal").string();
    General::save_hal(small_list(), path);
    CHECK(std::filesystem::file_size(path) == 80);
    CHECK(!std::filesystem::exists(path + ".tmp"));
    const LoopList small_back = General::load_hal(path);
    const LoopList small = small_list();
    CHECK(small_back.nq() == 4 && small_back.nc() == General::nc && small_back.nd() == General::nd);
    CHECK(small_back.size() == small.size());
    if (small_back.size() == small.size())
        for (std::size_t k_elem = 0; k_elem < small.size(); ++k_elem)
            CHECK(small_back.idx(k_elem) == small.idx(k_elem) && small_back.value(k_elem) == small.value(k_elem));

    LoopList built = build_row("Jpsipi____Jpsipi_", 0, 0).list;
    built.sort_by_idx_reverse_lex();
    const std::string path_built = (dir / "built.hal").string();
    General::save_hal(built, path_built);
    CHECK(same_list(General::load_hal(path_built), built, 0.0));

    const std::string path_empty = (dir / "empty.hal").string();
    General::save_hal(LoopList(6, 3, 4), path_empty);
    const LoopList empty_back = General::load_hal(path_empty);
    CHECK(empty_back.size() == 0 && empty_back.nq() == 6);

    std::filesystem::remove_all(dir);
}
static void test_hal_corrupted() {
    const std::filesystem::path dir = make_temp_dir();

    const std::string path = (dir / "small.hal").string();
    General::save_hal(small_list(), path);
    const std::vector<unsigned char> bytes = read_file(path);
    CHECK(bytes.size() == 80);

    std::vector<unsigned char> flipped = bytes;
    flipped.at(25) ^= 0xFF;
    const std::string path_flipped = (dir / "flipped.hal").string();
    write_file(path_flipped, flipped);
    CHECK(throws<std::runtime_error>([&] { General::load_hal(path_flipped); }));
    try {
        General::load_hal(path_flipped);
    } catch (const std::runtime_error& e) {
        CHECK(std::string(e.what()).find(path_flipped) != std::string::npos);
    }

    std::vector<unsigned char> truncated = bytes;
    truncated.pop_back();
    const std::string path_truncated = (dir / "truncated.hal").string();
    write_file(path_truncated, truncated);
    CHECK(throws<std::runtime_error>([&] { General::load_hal(path_truncated); }));

    std::filesystem::remove_all(dir);
}

// Removes the directory when the test returns or throws.
struct TempDirGuard {
    std::filesystem::path dir;
    ~TempDirGuard() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};
static bool ends_with(const std::string& text, const std::string& tail) {
    return text.size() >= tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
}
static std::size_t n_files_under(const std::string& dir) {
    if (!std::filesystem::exists(dir)) return 0;
    std::size_t out = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(dir))
        if (entry.is_regular_file()) ++out;
    return out;
}
static bool has_line_starting(const std::string& text, const std::string& head) {
    std::istringstream is(text);
    std::string line;
    while (std::getline(is, line))
        if (line.compare(0, head.size(), head) == 0) return true;
    return false;
}

static void test_duplicate_paths() {
    using namespace General;
    CHECK(duplicate_paths({"a", "b", "a"}) == std::vector<std::string>({"a"}));
    CHECK(duplicate_paths({"a", "b"}).empty());
    CHECK(duplicate_paths({"a", "a", "a", "b", "b"}) == std::vector<std::string>({"a", "b"}));
    CHECK(duplicate_paths({}).empty());
}

static void test_spin_str_and_paths() {
    using namespace General;
    CHECK(spin_str(TwoHadronSource(Proton, DM), 2, 0) == "2");
    CHECK(spin_str(TwoHadronSource(Proton, Neutron), 1, 3) == "13");
    CHECK(spin_str(TwoHadronSource(rho, rho), 0, 2) == "02");
    CHECK(spin_str(TwoHadronSource(Jpsi, pi), 1, 0) == "1");
    CHECK(spin_str(TwoHadronSource(pi, pi), 0, 0) == "0");
    CHECK(spin_str(TwoHadronSource(LambdaC, Dstarbar0), 3, 1) == "31");
    CHECK(spin_str(TwoHadronSource(SigmaCSPP, DstarM), 4, 2) == "022");      // alp=0, k=2; gamma_3
    CHECK(spin_str(TwoHadronSource(SigmaCSPP, DstarM), 11, 0) == "330");     // alp=3, k=3; gamma_1
    CHECK(list_path("out", channel_named("ProtDM____ProtDM___"), 2, 0) =="out/loop.2b_______.lst/loop.ProtDM____ProtDM___.lst/spinor_rela/perm_full/loop_lst.2");
}

static void test_generate_channel() {
    using namespace General;
    const TempDirGuard guard{make_temp_dir()};
    const std::string opath = guard.dir.string();
    std::ostringstream log;

    const Channel& jpsi_pi = channel_named("Jpsipi____Jpsipi_");
    const ChannelReport report = generate_looplist(jpsi_pi, opath, GenerateOptions{}, log);
    CHECK(report.files.size() == 3);
    if (report.files.size() == 3)
        for (int i_spin1 = 0; i_spin1 < 3; ++i_spin1) {
            CHECK(ends_with(report.files[i_spin1].path, "loop_lst." + std::to_string(i_spin1)));
            const LoopList back = load_hal(report.files[i_spin1].path);
            CHECK(back.size() == 144);
            CHECK(same_list(back, build_row("Jpsipi____Jpsipi_", i_spin1, 0).list, 0.0));
        }

    const std::string path_info = channel_dir(opath, jpsi_pi) + "/info.txt";
    CHECK(std::filesystem::exists(path_info));
    const std::vector<unsigned char> info_bytes = read_file(path_info);
    const std::string info(info_bytes.begin(), info_bytes.end());
    CHECK(has_line_starting(info, "list_form = full"));
    CHECK(has_line_starting(info, "uca_name = Jpsipi____Jpsipi_"));
    CHECK(has_line_starting(info, "kappa = "));

    const Channel& proton_proton = channel_named("Prot__Prot__Prot__Prot_");
    generate_looplist(proton_proton, opath, GenerateOptions{}, log);
    CHECK(std::filesystem::file_size(list_path(opath, proton_proton, 0, 0)) == 20);
}

static void test_generate_no_overwrite() {
    using namespace General;
    const TempDirGuard guard{make_temp_dir()};
    const std::string opath = guard.dir.string();
    std::ostringstream log;

    const Channel& jpsi_pi = channel_named("Jpsipi____Jpsipi_");
    generate_looplist(jpsi_pi, opath, GenerateOptions{}, log);
    const std::string path0 = list_path(opath, jpsi_pi, 0, 0);
    const std::vector<unsigned char> bytes0 = read_file(path0);
    CHECK(throws<std::runtime_error>([&] { generate_looplist(jpsi_pi, opath, GenerateOptions{}, log); }));
    CHECK(read_file(path0) == bytes0);
    GenerateOptions options_overwrite;
    options_overwrite.overwrite = true;
    CHECK(!throws<std::runtime_error>([&] { generate_looplist(jpsi_pi, opath, options_overwrite, log); }));

    const TempDirGuard guard_new{make_temp_dir()};
    const std::string opath_new = guard_new.dir.string();
    const std::string path_existing = list_path(opath_new, jpsi_pi, 1, 0);
    std::filesystem::create_directories(std::filesystem::path(path_existing).parent_path());
    write_file(path_existing, {});
    try {
        generate_looplist(jpsi_pi, opath_new, GenerateOptions{}, log);
        CHECK(false);
    } catch (const std::runtime_error& e) {
        CHECK(std::string(e.what()).find(path_existing) != std::string::npos);
    }
    CHECK(!std::filesystem::exists(list_path(opath_new, jpsi_pi, 0, 0)));
    CHECK(!std::filesystem::exists(channel_dir(opath_new, jpsi_pi) + "/info.txt"));
}

// A list file replaced by a non-empty directory makes the overwriting run fail partway.
static void test_generate_overwrite_failure() {
    using namespace General;
    const TempDirGuard guard{make_temp_dir()};
    const std::string opath = guard.dir.string();
    std::ostringstream log;

    const Channel& jpsi_pi = channel_named("Jpsipi____Jpsipi_");
    generate_looplist(jpsi_pi, opath, GenerateOptions{}, log);
    const std::string path1 = list_path(opath, jpsi_pi, 1, 0);
    std::filesystem::remove(path1);
    std::filesystem::create_directory(path1);
    write_file(path1 + "/content", { 0x01 });
    GenerateOptions options_overwrite;
    options_overwrite.overwrite = true;
    CHECK(throws<std::runtime_error>([&] { generate_looplist(jpsi_pi, opath, options_overwrite, log); }));
    CHECK(!std::filesystem::exists(channel_dir(opath, jpsi_pi) + "/info.txt"));
}

static void test_generate_flavor_mismatch() {
    using namespace General;
    const TempDirGuard guard{make_temp_dir()};
    const std::string opath = guard.dir.string();
    std::ostringstream log;

    const Channel mismatch({ Proton, DM }, { LambdaC, Dbar0 });
    try {
        generate_looplist(mismatch, opath, GenerateOptions{}, log);
        CHECK(false);
    } catch (const std::invalid_argument& e) {
        const std::string text = e.what();
        CHECK(text.find("(u, d, u, d, cbar)") != std::string::npos);
        CHECK(text.find("(c, d, u, u, cbar)") != std::string::npos);
    }
    CHECK(n_files_under(channel_dir(opath, mismatch)) == 0);
}

// The second operator term of X is not a rearrangement of its slots; the first is.
static void test_generate_invalid_hadron() {
    using namespace General;
    const TempDirGuard guard{make_temp_dir()};
    const std::string opath = guard.dir.string();
    std::ostringstream log;

    const Hadron X = Hadron::baryon("X", "Xxxx_", {u, d, u}, 0.5, { { 1.0, {u, d, u} }, { 1.0, {u, d, d} } });
    const Channel ch({ X, DM }, { X, DM });
    CHECK(throws<std::invalid_argument>([&] { generate_looplist(ch, opath, GenerateOptions{}, log); }));
    CHECK(!std::filesystem::exists(channel_dir(opath, ch)));
}

// Writes small_list() as <dir>/small.bin (LoopList::save_binary) and <dir>/small.hal (save_hal).
static void write_small_list(const std::string& dir) {
    small_list().save_binary(dir + "/small.bin");
    General::save_hal(small_list(), dir + "/small.hal");
}

// Directories given on the command line; tests that need an absent one are skipped.
static std::optional<std::string> legacy_dir;
static std::optional<std::string> hf_dir;

static void run_or_skip(const char* name, void (*fn)(), const std::optional<std::string>& dir, const char* option) {
    if (!dir) {
        ++n_test_skip;
        std::cout << "SKIP " << name << " (no " << option << ")\n";
        return;
    }
    run(name, fn);
}

// Digit of one hadron in the file names written by the legacy gen_lst.
static int legacy_digit(General::ChiKind kind, int i_spin) {
    switch (kind) {
    case General::ChiKind::baryon_Cg5: return i_spin;
    case General::ChiKind::meson_gk:   return i_spin + 1;
    case General::ChiKind::meson_g5:   return 5;
    case General::ChiKind::baryon_Cgk: break;      // no reference list has a hadron of this kind
    }
    throw std::invalid_argument("legacy_digit: unknown ChiKind " + std::to_string(static_cast<int>(kind)));
}

// Compares a reference list read from path with build_row(name, i_spin1, i_spin2); prints path on mismatch.
static void check_against_reference(const std::string& path, const LoopList& reference, const char* name, int i_spin1, int i_spin2) {
    const LoopList built = build_row(name, i_spin1, i_spin2).list;
    const bool same = same_list(reference, built, 1e-12);
    CHECK(same);
    if (!same)
        std::cout << "  mismatch: " << path << " (" << reference.size() << " entries) vs build_row(" << name << ", "
                  << i_spin1 << ", " << i_spin2 << ") (" << built.size() << " entries)\n";
}

static void test_against_legacy_files() {
    using namespace General;
    const char* stems[6] = {
        "lst_ProtonDM_ProtonDM", "lst_NeutronDbar0_ProtonDM", "lst_rhorho_rhorho",
        "lst_Jpsipi_Jpsipi", "lst_ProtonProton__ProtonProton_", "lst_ProtonNeutron_ProtonNeutron" };
    const char* names[6] = {
        "ProtDM____ProtDM___", "NeutDbarZ____ProtDM", "JpsiJpsi_JpsiJpsi", "Jpsipi____Jpsipi_",
        "Prot__Prot__Prot__Prot_", "Prot__Neut__Prot__Neut_" };
    std::size_t n_compared = 0;
    for (std::size_t i_row = 0; i_row < 6; ++i_row) {
        const TwoHadronSource& source = channel_named(names[i_row]).source();
        for (int i_spin1 = 0; i_spin1 < source.n_spin1(); ++i_spin1)
            for (int i_spin2 = 0; i_spin2 < source.n_spin2(); ++i_spin2) {
                const std::string path = *legacy_dir + "/" + stems[i_row] + "." +
                                         std::to_string(legacy_digit(source.h1().chi(), i_spin1)) +
                                         std::to_string(legacy_digit(source.h2().chi(), i_spin2));
                const bool exists = std::filesystem::exists(path);
                CHECK(exists);
                if (!exists) {
                    std::cout << "  missing: " << path << "\n";
                    continue;
                }
                check_against_reference(path, LoopList::load_binary(path), names[i_row], i_spin1, i_spin2);
                ++n_compared;
            }
    }
    CHECK(n_compared == 52);
}

// dir is the K_uca of the shipped directory, name that of the row. The test requires the shipped files to have the names that spin_str gives.
static void test_against_hadron_force_files() {
    using namespace General;
    const auto compare_hal = [](const char* dir, const char* name, int i_spin1, int i_spin2) {
        const std::string path = *hf_dir + "/" + two_hadron_dir_name + "/loop." + dir + ".lst/spinor_rela/perm_full/loop_lst." +
                                 spin_str(channel_named(name).source(), i_spin1, i_spin2);
        const bool exists = std::filesystem::exists(path);
        CHECK(exists);
        if (!exists) {
            std::cout << "  missing: " << path << "\n";
            return;
        }
        check_against_reference(path, General::load_hal(path), name, i_spin1, i_spin2);
    };
    for (int i_spin1 = 0; i_spin1 < 2; ++i_spin1)
        compare_hal("ProtDM____ProtDM", "ProtDM____ProtDM___", i_spin1, 0);
    for (int i_spin1 = 0; i_spin1 < 3; ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < 3; ++i_spin2)
            compare_hal("JpsiJpsi_JpsiJpsi", "JpsiJpsi_JpsiJpsi", i_spin1, i_spin2);
}

// (1 / |G_H1||G_H2|) * sum over g in G_H1 x G_H2 of sgn(g) * list(xi[g[0]], xi[g[1]], ...).
// ProtEtaC_ProtEtaC and ProtJpsi_ProtJpsi of hadron_force hold one element of each pair related by g, with twice the
// coefficient; this gives the same contraction only because the proton block changes sign under g.
static LoopList antisymmetrized(const LoopList& list, const General::TwoHadronSink& sink) {
    const std::vector<std::vector<int>> G1 = sink.h1().G(), G2 = sink.h2().G();
    const int n_slot1 = static_cast<int>(sink.h1().slots().size());
    const double norm = 1.0 / static_cast<double>(G1.size() * G2.size());
    std::map<std::vector<int>, std::complex<double>> sum;
    for (std::size_t k_elem = 0; k_elem < list.size(); ++k_elem) {
        const std::vector<int> xi = list.idx(k_elem);
        for (const std::vector<int>& g1 : G1)
            for (const std::vector<int>& g2 : G2) {
                std::vector<int> work_xi;
                for (const int slot : g1) work_xi.push_back(xi.at(slot));
                for (const int slot : g2) work_xi.push_back(xi.at(n_slot1 + slot));
                sum[work_xi] += norm * General::sgn(g1) * General::sgn(g2) * list.value(k_elem);
            }
    }
    LoopList out(list.nq(), list.nc(), list.nd());
    for (const auto& idx_value : sum)
        if (std::abs(idx_value.second) >= General::eps_coef) out.push_back(idx_value.first, idx_value.second);
    return out;
}

static void test_bottom_against_hadron_force_files() {
    using namespace General;
    struct NameSpins { const char* name; int n_spin1; int n_spin2; };
    const NameSpins rows[4] = {
        { "ProtEtaC_ProtEtaC", 2, 1 },      // files for two of the four spinors
        { "ProtJpsi_ProtJpsi", 4, 3 },
        { "EtaC_____EtaC____", 1, 1 },
        { "Dsstar____Ds___",   3, 1 } };
    for (const NameSpins& row : rows)
        for (int i_spin1 = 0; i_spin1 < row.n_spin1; ++i_spin1)
            for (int i_spin2 = 0; i_spin2 < row.n_spin2; ++i_spin2) {
                const Channel& ch = channel_named(row.name);
                const std::string path = list_path(*hf_dir, ch, i_spin1, i_spin2);
                const bool exists = std::filesystem::exists(path);
                CHECK(exists);
                if (!exists) {
                    std::cout << "  missing: " << path << "\n";
                    continue;
                }
                check_against_reference(path, antisymmetrized(load_hal(path), ch.sink()), row.name, i_spin1, i_spin2);
            }
}

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--write-small-list") {
        write_small_list(argv[2]);
        return 0;
    }
    for (int i_arg = 1; i_arg < argc; i_arg += 2) {
        const std::string option = argv[i_arg];
        const bool has_value = i_arg + 1 < argc;
        if (has_value && option == "--legacy-dir" && !legacy_dir) {
            legacy_dir = argv[i_arg + 1];
        } else if (has_value && option == "--hf-dir" && !hf_dir) {
            hf_dir = argv[i_arg + 1];
        } else {
            std::cerr << "usage: " << argv[0] << " [--write-small-list <dir>]\n"
                      << "       " << argv[0] << " [--legacy-dir <dir>] [--hf-dir <dir>]\n";
            return 2;
        }
    }
    run("sgn", test_sgn);
    run("enumerate_G", test_enumerate_G);
    run("matching_orderings", test_matching_orderings);
    run("chi_counts", test_chi_counts);
    run("chi_elements", test_chi_elements);
    run("C_gamma_k_tables", test_C_gamma_k_tables);
    run("chi_elements_baryon_Cgk", test_chi_elements_baryon_Cgk);
    run("chi_spin_labels", test_chi_spin_labels);
    run("catalog", test_catalog);
    run("kappa_and_slots", test_kappa_and_slots);
    run("uca_names", test_uca_names);
    run("hadron_validate", test_hadron_validate);
    run("hadron_validate_no_terms", test_hadron_validate_no_terms);
    run("P_W", test_P_W);
    run("P_C_hidden_charm", test_P_C_hidden_charm);
    run("P_C_SigmaCS", test_P_C_SigmaCS);
    run("bottom_catalog", test_bottom_catalog);
    run("bottom_channels", test_bottom_channels);
    run("element_counts", test_element_counts);
    run("build_stats", test_build_stats);
    run("build_cd_length", test_build_cd_length);
    run("sparse_against_dense", test_sparse_against_dense);
    run("crc1", test_crc1);
    run("hal_bytes", test_hal_bytes);
    run("hal_roundtrip", test_hal_roundtrip);
    run("hal_corrupted", test_hal_corrupted);
    run("duplicate_paths", test_duplicate_paths);
    run("spin_str_and_paths", test_spin_str_and_paths);
    run("generate_channel", test_generate_channel);
    run("generate_no_overwrite", test_generate_no_overwrite);
    run("generate_overwrite_failure", test_generate_overwrite_failure);
    run("generate_flavor_mismatch", test_generate_flavor_mismatch);
    run("generate_invalid_hadron", test_generate_invalid_hadron);
    run_or_skip("against_legacy_files", test_against_legacy_files, legacy_dir, "--legacy-dir");
    run_or_skip("against_hadron_force_files", test_against_hadron_force_files, hf_dir, "--hf-dir");
    run_or_skip("bottom_against_hadron_force_files", test_bottom_against_hadron_force_files, hf_dir, "--hf-dir");

    std::cout << "test_general: " << n_test_fail << " failed, " << n_test_pass << " passed, "
              << n_test_skip << " skipped\n";
    return n_test_fail > 0 ? 1 : 0;
}
