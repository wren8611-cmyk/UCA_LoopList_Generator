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
#include "Core/Permutation.hxx"
#include "General/Chi.hxx"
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
// Every row of perms must have nq entries forming a permutation of 0..nq-1; this is not checked.
// For each pair (e1, e2) of nonzero elements of the two source coefficients, eta = e1.cd followed by e2.cd,
// and for each row P:  xi[P.idx[j]] = eta[j],  coefficient(xi) += P.value * e1.value * e2.value.
// Contributions are summed per xi before the comparison with eps_coef.
inline BuildResult build_looplist(const std::vector<Permutation>& perms, const TwoHadronSource& source, int i_spin1,
                                  int i_spin2) {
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
            for (const Permutation& perm : perms) {
                for (std::size_t j_slot = 0; j_slot < nq; ++j_slot) work_xi[perm.idx[j_slot]] = work_eta[j_slot];
                work_sum[work_xi] += perm.value * chi_value;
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

// Dense table of the coefficients of one hadron: size dim^n_slot, index = sum_i cd[i] * dim^i.
// Every element of nonzeros must have n_slot entries; the entries must be in 0..dim-1, which is not checked.
inline std::vector<dcomplex> chi_dense(const std::vector<ChiElement>& nonzeros, int n_slot) {
    std::size_t n_entry = 1;
    for (int i_slot = 0; i_slot < n_slot; ++i_slot) n_entry *= dim;
    std::vector<dcomplex> out(n_entry, dcomplex(0.0, 0.0));
    for (const ChiElement& elem : nonzeros) {
        if (elem.cd.size() != static_cast<std::size_t>(n_slot))
            throw std::invalid_argument("chi_dense: n_slot=" + std::to_string(n_slot) + ", but an element has " +
                                        std::to_string(elem.cd.size()) + " entries");
        std::size_t flat = 0, stride = 1;
        for (int i_slot = 0; i_slot < n_slot; ++i_slot, stride *= dim)
            flat += static_cast<std::size_t>(elem.cd[i_slot]) * stride;
        out[flat] += elem.value;
    }
    return out;
}

// sum over rows P of  P.value * chi1(xi[P.idx[0..n_slot1-1]]) * chi2(xi[P.idx[n_slot1..]])
// chi1 and chi2 are tables made by chi_dense with n_slot1 and n_slot2 slots;
// xi has n_slot1 + n_slot2 entries in 0..dim-1, and every row of perms has as many entries.
inline dcomplex eval_dense(const std::vector<Permutation>& perms,
                           const std::vector<dcomplex>& chi1, int n_slot1,
                           const std::vector<dcomplex>& chi2, int n_slot2,
                           const std::vector<int>& xi) {
    dcomplex out(0.0, 0.0);
    for (const Permutation& perm : perms) {
        std::size_t flat1 = 0, stride1 = 1;
        for (int j_slot = 0; j_slot < n_slot1; ++j_slot, stride1 *= dim)
            flat1 += static_cast<std::size_t>(xi[perm.idx[j_slot]]) * stride1;
        std::size_t flat2 = 0, stride2 = 1;
        for (int j_slot = 0; j_slot < n_slot2; ++j_slot, stride2 *= dim)
            flat2 += static_cast<std::size_t>(xi[perm.idx[n_slot1 + j_slot]]) * stride2;
        out += perm.value * chi1[flat1] * chi2[flat2];
    }
    return out;
}

}  // namespace General
