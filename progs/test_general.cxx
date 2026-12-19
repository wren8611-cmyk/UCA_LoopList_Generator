#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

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

int main() {
    run("sign_of", test_sign_of);
    run("enumerate_G", test_enumerate_G);
    run("matching_orderings", test_matching_orderings);

    std::cout << "test_general: " << n_test_fail << " failed, " << n_test_pass << " passed, "
              << n_test_skip << " skipped\n";
    return n_test_fail > 0 ? 1 : 0;
}
