#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

#include "General/Flavor.hxx"

namespace General {

// idx must be a permutation of 0..n-1; otherwise the returned sign is meaningless.
inline int sign_of(const std::vector<int>& idx) {
    int n_inversion = 0;
    for (std::size_t i_pos = 0; i_pos < idx.size(); ++i_pos)
        for (std::size_t j_pos = i_pos + 1; j_pos < idx.size(); ++j_pos)
            if (idx[i_pos] > idx[j_pos]) ++n_inversion;
    return (n_inversion % 2 == 0) ? +1 : -1;
}

// All permutations P of 0..n-1 with f[P[j]] == q[j] for every j, in lexicographic order of P.
// Empty when f.size() != q.size(); callers rely on this to detect differing quark content.
inline std::vector<std::vector<int>> matching_orderings(const std::vector<Flavor>& f,
                                                        const std::vector<Flavor>& q) {
    std::vector<std::vector<int>> out;
    if (f.size() != q.size()) return out;
    std::vector<int> work_perm(f.size());
    std::iota(work_perm.begin(), work_perm.end(), 0);
    do {
        bool matches = true;
        for (std::size_t j_slot = 0; j_slot < work_perm.size(); ++j_slot) {
            if (f[work_perm[j_slot]] != q[j_slot]) {
                matches = false;
                break;
            }
        }
        if (matches) out.push_back(work_perm);
    } while (std::next_permutation(work_perm.begin(), work_perm.end()));
    return out;
}

inline std::vector<std::vector<int>> enumerate_G(const std::vector<Flavor>& slots) {
    return matching_orderings(slots, slots);
}

}  // namespace General
