#pragma once

#include <algorithm>
#include <stdexcept>

#include <complex>
#include <cstddef>
#include <string>
#include <vector>

#include "Core/Invariants.hxx"

namespace General {

using dcomplex = std::complex<double>;

// Packed quark index: cd = color + nc*dirac, with 0 <= color < nc and 0 <= dirac < nd.
inline constexpr int nc = 3, nd = 4, dim = nc * nd;

// baryon_Cgk: i_spin = alp + nd*(k-1), with the spinor index alp = 0,...,3 and the vector index k = 1,2,3.
enum class ChiKind { baryon_Cg5, baryon_Cgk, meson_g5, meson_gk };

// cd[i_slot] is the packed index of the i_slot-th quark slot of the hadron operator.
struct ChiElement {
    std::vector<int> cd;
    dcomplex value;
};

struct SpinDigits {
    std::string spinor;
    std::string vector;
};

inline int chi_n_spin(ChiKind kind) {
    switch (kind) {
    case ChiKind::baryon_Cg5: return 4;
    case ChiKind::baryon_Cgk: return 12;
    case ChiKind::meson_g5:   return 1;
    case ChiKind::meson_gk:   return 3;
    default:
        throw std::logic_error("chi_n_spin: unknown ChiKind " + std::to_string(static_cast<int>(kind)));
    }
}

inline void require_i_spin(ChiKind kind, int i_spin, const char* caller) {
    const int n_spin = chi_n_spin(kind);
    if (i_spin < 0 || i_spin >= n_spin)
        throw std::out_of_range(std::string(caller) + ": i_spin=" + std::to_string(i_spin) +
                                " out of range for ChiKind " + std::to_string(static_cast<int>(kind)) +
                                " (n_spin=" + std::to_string(n_spin) + ")");
}

inline std::vector<ChiElement> chi_nonzeros(ChiKind kind, int i_spin) {
    require_i_spin(kind, i_spin, "chi_nonzeros");
    std::vector<ChiElement> out;
    std::size_t g = 0;
    switch (kind) {
    case ChiKind::baryon_Cg5: {
        const std::size_t g6 = static_cast<std::size_t>(Invariants::Gamma::C_gamma5);
        for (int a1 = 0; a1 < nc; ++a1)
            for (int a2 = 0; a2 < nc; ++a2)
                for (int a3 = 0; a3 < nc; ++a3) {
                    const double e = Invariants::eps(a1, a2, a3);
                    if (e == 0.0) continue;
                    for (int alp1 = 0; alp1 < nd; ++alp1) {
                        const int alp2 = Invariants::igm[g6][alp1];
                        out.push_back({{a1 + nc * alp1, a2 + nc * alp2, a3 + nc * i_spin},
                                       e * Invariants::zgm[g6][alp1]});
                    }
                }
        return out;
    }
    case ChiKind::baryon_Cgk: {
        // Assumes C_gamma1, C_gamma2, C_gamma3 are consecutive in Invariants::Gamma.
        static_assert(static_cast<std::size_t>(Invariants::Gamma::C_gamma2) == static_cast<std::size_t>(Invariants::Gamma::C_gamma1) + 1 &&
                          static_cast<std::size_t>(Invariants::Gamma::C_gamma3) == static_cast<std::size_t>(Invariants::Gamma::C_gamma1) + 2,
                      "C_gamma1, C_gamma2, C_gamma3 must be consecutive in Invariants::Gamma");
        g = static_cast<std::size_t>(Invariants::Gamma::C_gamma1) + static_cast<std::size_t>(i_spin / nd);
        const int alp3 = i_spin % nd;
        for (int a1 = 0; a1 < nc; ++a1)
            for (int a2 = 0; a2 < nc; ++a2)
                for (int a3 = 0; a3 < nc; ++a3) {
                    const double e = Invariants::eps(a1, a2, a3);
                    if (e == 0.0) continue;
                    for (int alp1 = 0; alp1 < nd; ++alp1) {
                        const int alp2 = Invariants::igm[g][alp1];
                        // The source operator has the complex conjugate of C*gamma_k.
                        out.push_back({{a1 + nc * alp1, a2 + nc * alp2, a3 + nc * alp3},
                                       e * std::conj(Invariants::zgm[g][alp1])});
                    }
                }
        return out;
    }
    case ChiKind::meson_g5:
        g = static_cast<std::size_t>(Invariants::Gamma::gamma5);
        break;
    case ChiKind::meson_gk:
        // Assumes gamma1, gamma2, gamma3 are consecutive in Invariants::Gamma.
        static_assert(static_cast<std::size_t>(Invariants::Gamma::gamma2) == static_cast<std::size_t>(Invariants::Gamma::gamma1) + 1 &&
                          static_cast<std::size_t>(Invariants::Gamma::gamma3) == static_cast<std::size_t>(Invariants::Gamma::gamma1) + 2,
                      "gamma1, gamma2, gamma3 must be consecutive in Invariants::Gamma");
        g = static_cast<std::size_t>(Invariants::Gamma::gamma1) + static_cast<std::size_t>(i_spin);
        break;
    default:
        throw std::logic_error("chi_nonzeros: unknown ChiKind " + std::to_string(static_cast<int>(kind)));
    }
    for (int a = 0; a < nc; ++a)
        for (int alp4 = 0; alp4 < nd; ++alp4) {
            const int alp3 = Invariants::igm[g][alp4];
            out.push_back({{a + nc * alp4, a + nc * alp3}, Invariants::zgm[g][alp4]});
        }
    return out;
}

inline SpinDigits chi_spin_digits(ChiKind kind, int i_spin) {
    require_i_spin(kind, i_spin, "chi_spin_digits");
    switch (kind) {
    case ChiKind::baryon_Cg5: return {std::to_string(i_spin), ""};
    case ChiKind::baryon_Cgk: return {std::to_string(i_spin % nd), std::to_string(i_spin / nd + 1)};
    case ChiKind::meson_g5:   return {"", ""};
    case ChiKind::meson_gk:   return {"", std::to_string(i_spin)};
    default:
        throw std::logic_error("chi_spin_digits: unknown ChiKind " + std::to_string(static_cast<int>(kind)));
    }
}

inline std::string chi_spin_text(ChiKind kind, int i_spin) {
    require_i_spin(kind, i_spin, "chi_spin_text");
    switch (kind) {
    case ChiKind::baryon_Cg5: return "alp=" + std::to_string(i_spin);
    case ChiKind::baryon_Cgk: return "alp=" + std::to_string(i_spin % nd) + ",k=" + std::to_string(i_spin / nd + 1);
    case ChiKind::meson_g5:   return "gamma_5";
    case ChiKind::meson_gk:   return "gamma_" + std::to_string(i_spin + 1);
    default:
        throw std::logic_error("chi_spin_text: unknown ChiKind " + std::to_string(static_cast<int>(kind)));
    }
}

}  // namespace General
