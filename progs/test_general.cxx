#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "General/Chi.hxx"
#include "General/Flavor.hxx"
#include "General/Ordering.hxx"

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
    if (Ps.size() == 2) {
        CHECK(Ps[0] == std::vector<int>({2, 0, 3, 1, 4}));
        CHECK(Ps[1] == std::vector<int>({3, 0, 2, 1, 4}));
    }
    CHECK(matching_orderings({u, d, u}, {c, d, u}).empty());
    CHECK(matching_orderings({u, d, u}, {u, d}).empty());
    CHECK(matching_orderings({u, d}, {u, d, u}).empty());
    CHECK(is_antiquark(cbar) && !is_antiquark(c));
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

int main() {
    run("sign_of", test_sign_of);
    run("enumerate_G", test_enumerate_G);
    run("matching_orderings", test_matching_orderings);
    run("chi_counts", test_chi_counts);
    run("chi_elements", test_chi_elements);
    run("chi_spin_labels", test_chi_spin_labels);

    std::cout << "test_general: " << n_test_fail << " failed, " << n_test_pass << " passed, "
              << n_test_skip << " skipped\n";
    return n_test_fail > 0 ? 1 : 0;
}
