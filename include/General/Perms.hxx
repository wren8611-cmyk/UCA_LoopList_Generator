#pragma once

#include <algorithm>
#include <stdexcept>

#include <cstddef>
#include <utility>
#include <vector>

#include "Core/Permutation.hxx"
#include "General/Flavor.hxx"
#include "General/Ordering.hxx"
#include "General/TwoHadron.hxx"
#include "General/WTensor.hxx"

namespace General {

// W must have been built by make_W with the same sink, so that every ltilde has
// sink.slots().size() entries. Rows with equal idx are not merged.
// For each row of W and each pi in enumerate_G(sink.slots()):
//   idx[j] = pi[ltilde[j]],  value = sink.kappa() * coef * sign_of(pi).
inline std::vector<Permutation> make_perms(const WTensor& W, const TwoHadronSink& sink) {
    const std::vector<std::vector<int>> G = enumerate_G(sink.slots());
    const double kappa = sink.kappa();
    std::vector<Permutation> out;
    for (const WRow& row : W.rows) {
        for (const std::vector<int>& pi : G) {
            std::vector<int> work_idx(row.ltilde.size());
            for (std::size_t j_slot = 0; j_slot < row.ltilde.size(); ++j_slot) work_idx[j_slot] = pi[row.ltilde[j_slot]];
            out.emplace_back(std::move(work_idx), kappa * row.coef * sign_of(pi));
        }
    }
    return out;
}

}  // namespace General
