#pragma once

#include <vector>
#include <complex>
#include <cstddef>
#include <utility>

namespace Invariants {
using dcomplex = std::complex<double>;

enum class Gamma : std::size_t {
    unity = 0,      // unity
    gamma1,         // gamma1
    gamma2,         // gamma2
    gamma3,         // gamma3
    gamma4,         // gamma4
    gamma5,         // gamma5
    C_gamma5,       // C*gamma5
    gamma5_C,       // gamma5*C
    COUNT
};  // ordering of gamma matrices


// ===== constants ===== //
inline const std::vector<std::vector<int>> igm = {
    {0, 1, 2, 3},   // unity
    {3, 2, 1, 0},   // gamma1
    {3, 2, 1, 0},   // gamma2
    {2, 3, 0, 1},   // gamma3
    {0, 1, 2, 3},   // gamma4
    {2, 3, 0, 1},   // gamma5
    {1, 0, 3, 2},   // C*gamma5
    {1, 0, 3, 2},   // gamma5*C
};  // non-zero idx of gamma matrix

inline const std::vector<std::vector<dcomplex>> zgm = {
    { {+1, 0}, {+1, 0}, {+1, 0}, {+1, 0} },     // unity
    { { 0,-1}, { 0,-1}, { 0,+1}, { 0,+1} },     // gamma1
    { {-1, 0}, {+1, 0}, {+1, 0}, {-1, 0} },     // gamma2
    { { 0,-1}, { 0,+1}, { 0,+1}, { 0,-1} },     // gamma3
    { {+1, 0}, {+1, 0}, {-1, 0}, {-1, 0} },     // gamma4
    { {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0} },     // gamma5
    { {+1, 0}, {-1, 0}, {+1, 0}, {-1, 0} },     // C*gamma5
    { {+1, 0}, {-1, 0}, {+1, 0}, {-1, 0} },     // gamma5*C
};  // non-zero val of gamma matrix

inline const std::vector<std::pair<std::vector<int>, double>> epstab = {
    {{0, 1, 2}, +1.0},
    {{1, 2, 0}, +1.0},
    {{2, 0, 1}, +1.0},
    {{2, 1, 0}, -1.0},
    {{0, 2, 1}, -1.0},
    {{1, 0, 2}, -1.0},
};  // SU(3) Levi-Civita tensor

constexpr double eps(const int i, const int j, const int k) noexcept {
    if (i == j || j == k || i == k) return 0.0;

    if ((i == 0 && j == 1 && k == 2) ||
        (i == 1 && j == 2 && k == 0) ||
        (i == 2 && j == 0 && k == 1)) {
        return +1.0;
    }

    return -1.0;
}   // SU(3) Levi-Civita tensor


// ===== accessor ===== //
inline std::pair<const std::vector<int>&,const std::vector<dcomplex>&> get_gm(std::size_t gm) {
    return { igm.at(gm), zgm.at(gm) };
}

inline std::pair<const std::vector<int>&, const std::vector<dcomplex>&> get_gm(Gamma g) {
    return get_gm(static_cast<std::size_t>(g));
}




// ===== error check (require c++17) ===== //
inline void validate_invariants_tables() {
    const auto count = static_cast<std::size_t>(Gamma::COUNT);

    if (igm.size()      != count) throw std::logic_error("igm size mismatch");
    if (zgm.size()      != count) throw std::logic_error("zgm size mismatch");
    if (epstab.size()   != 6)     throw std::logic_error("eps size mismatch");
}

}   // namespace Invariants