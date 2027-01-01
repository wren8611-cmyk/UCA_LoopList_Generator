#pragma once

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "General/Flavor.hxx"
#include "General/Hadron.hxx"
#include "General/Ordering.hxx"
#include "General/TwoHadron.hxx"

namespace General {

// One row (p, value) of P_W or P_C. p is a permutation of 1..nq, stored from 0: p[j] = p_{j+1} - 1.
struct PRow {
    std::vector<int> p;
    double value;
};

// The permutations p of 1..nq with P_W(p) != 0 and the values P_W(p), nq = number of sink slots.
// P_W(p) is the sum of value over the rows with this p, and 0 if no row has this p.
struct P_W {
    std::vector<PRow> rows;
};

// One row per source term that has an ordering ltilde, in the order of source.terms():
//   p = ltilde,  value = c * sgn(ltilde).
// ltilde is the first element of matching_orderings(sink.slots(), term.flavors_): ltilde[j] is the sink slot
// (0-based) that receives the source quark at position j, i.e. sink.slots()[ltilde[j]] == term.flavors_[j].
// A term without an ordering gives no row.
inline P_W make_P_W(const TwoHadronSink& sink, const TwoHadronSource& source) {
    const std::vector<Flavor> slots = sink.slots();
    P_W out;
    for (const OperatorTerm& term : source.terms()) {
        const std::vector<std::vector<int>> orderings = matching_orderings(slots, term.flavors_);
        if (orderings.empty()) continue;
        out.rows.push_back(PRow{orderings.front(), term.coef_ * sgn(orderings.front())});
    }
    return out;
}

// "%+.4f*{digits}" with digits[j] = p[j] + 1. The digit form assumes p[j] + 1 < 10.
inline std::string to_string(const PRow& row) {
    std::string digits;
    for (const int slot : row.p) digits += std::to_string(slot + 1);
    char work_buf[64];
    std::snprintf(work_buf, sizeof(work_buf), "%+.4f", row.value);
    return std::string(work_buf) + "*{" + digits + "}";
}

// Rows joined by one space.
inline std::string to_string(const P_W& pw) {
    std::string out;
    for (std::size_t i_row = 0; i_row < pw.rows.size(); ++i_row) out += (i_row > 0 ? " " : "") + to_string(pw.rows[i_row]);
    return out;
}

}  // namespace General
