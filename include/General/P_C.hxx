#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "General/Ordering.hxx"
#include "General/P_W.hxx"
#include "General/TwoHadron.hxx"

namespace General {

// The permutations p with P_C(p) != 0 and the values P_C(p), stored in the same way as in P_W.
struct P_C {
    std::vector<PRow> rows;
};

// pw must have been built by make_P_W with the same sink, so that every p has
// sink.slots().size() entries. Rows with equal p are not merged.
// For each row of pw and each pi in enumerate_G(sink.slots()):
//   p[j] = pi[row.p[j]],  value = sink.kappa() * row.value * sgn(pi).
inline P_C make_P_C(const P_W& pw, const TwoHadronSink& sink) {
    const std::vector<std::vector<int>> G = enumerate_G(sink.slots());
    const double kappa = sink.kappa();
    P_C out;
    for (const PRow& row : pw.rows) {
        for (const std::vector<int>& pi : G) {
            std::vector<int> work_p(row.p.size());
            for (std::size_t j_slot = 0; j_slot < row.p.size(); ++j_slot) work_p[j_slot] = pi[row.p[j_slot]];
            out.rows.push_back(PRow{std::move(work_p), kappa * row.value * sgn(pi)});
        }
    }
    return out;
}

}  // namespace General
