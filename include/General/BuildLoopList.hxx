#pragma once

#include <algorithm>
#include <stdexcept>

#include <cmath>
#include <complex>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Core/LoopList.hxx"
#include "General/Chi.hxx"
#include "General/P_C.hxx"
#include "General/TwoHadron.hxx"

namespace General {

inline constexpr double eps_coef = 1.0e-12;

struct BuildStats {
    std::size_t n_dropped = 0;                 // elements whose summed coefficient has absolute value < eps_coef
    std::optional<double> max_abs_dropped;     // no value if n_dropped == 0
    std::optional<double> min_abs_kept;        // no value if the list is empty
};

struct BuildResult {
    LoopList list;
    BuildStats stats;
};

// The list is not sorted. Its metadata are (nq, nc, nd), nq = number of slots of h1 + number of slots of h2.
// In every row of pc, p must have nq entries forming a permutation of 0..nq-1; this is not checked.
// For each pair (e1, e2) of nonzero elements of the two source coefficients, eta = e1.cd followed by e2.cd,
// and for each row of pc:  xi[row.p[j]] = eta[j],  coefficient(xi) += row.value * e1.value * e2.value.
// Contributions are summed per xi before the comparison with eps_coef.
inline BuildResult build_looplist(const P_C& pc, const TwoHadronSource& source, int i_spin1, int i_spin2) {
    const std::vector<ChiElement> chi1 = chi_nonzeros(source.h1().chi(), i_spin1);
    const std::vector<ChiElement> chi2 = chi_nonzeros(source.h2().chi(), i_spin2);
    const std::size_t n_slot1 = source.h1().slots().size();
    const std::size_t nq = n_slot1 + source.h2().slots().size();
    // The copies into work_eta assume every element has as many entries as its hadron has slots.
    const auto require_cd_length = [](const std::vector<ChiElement>& nonzeros, const Hadron& hadron, int i_spin) {
        for (const ChiElement& elem : nonzeros)
            if (elem.cd.size() != hadron.slots().size())
                throw std::invalid_argument("build_looplist: hadron " + hadron.name() + " has " +
                                            std::to_string(hadron.slots().size()) +
                                            " slots, but an element of its coefficient for i_spin=" +
                                            std::to_string(i_spin) + " has " + std::to_string(elem.cd.size()) +
                                            " entries");
    };
    require_cd_length(chi1, source.h1(), i_spin1);
    require_cd_length(chi2, source.h2(), i_spin2);

    std::map<std::vector<int>, dcomplex> work_sum;
    std::vector<int> work_eta(nq);
    std::vector<int> work_xi(nq);
    for (const ChiElement& e1 : chi1) {
        std::copy(e1.cd.begin(), e1.cd.end(), work_eta.begin());
        for (const ChiElement& e2 : chi2) {
            std::copy(e2.cd.begin(), e2.cd.end(), work_eta.begin() + static_cast<std::ptrdiff_t>(n_slot1));
            const dcomplex chi_value = e1.value * e2.value;
            for (const PRow& row : pc.rows) {
                for (std::size_t j_slot = 0; j_slot < nq; ++j_slot) work_xi[row.p[j_slot]] = work_eta[j_slot];
                work_sum[work_xi] += row.value * chi_value;
            }
        }
    }

    BuildResult out{LoopList(static_cast<int>(nq), nc, nd), BuildStats{}};
    for (const auto& xi_value : work_sum) {
        const double abs_value = std::abs(xi_value.second);
        if (abs_value < eps_coef) {
            ++out.stats.n_dropped;
            if (!out.stats.max_abs_dropped || abs_value > *out.stats.max_abs_dropped)
                out.stats.max_abs_dropped = abs_value;
        } else {
            out.list.push_back(xi_value.first, xi_value.second);
            if (!out.stats.min_abs_kept || abs_value < *out.stats.min_abs_kept) out.stats.min_abs_kept = abs_value;
        }
    }
    return out;
}

}  // namespace General
