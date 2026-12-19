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

// ltilde[j] is the sink slot (0-based) that receives the source quark at position j,
// i.e. sink.slots()[ltilde[j]] == term.flavors_[j]; coef = c * sign_of(ltilde).
struct WRow {
    std::vector<int> ltilde;
    double coef;
};
struct WTensor {
    std::vector<WRow> rows;
};

// One row per source term that has an ordering, in the order of source.terms().
// The ordering is the first element of matching_orderings(sink.slots(), term.flavors_);
// a term without an ordering gives no row.
inline WTensor make_W(const TwoHadronSink& sink, const TwoHadronSource& source) {
    const std::vector<Flavor> slots = sink.slots();
    WTensor out;
    for (const OperatorTerm& term : source.terms()) {
        const std::vector<std::vector<int>> orderings = matching_orderings(slots, term.flavors_);
        if (orderings.empty()) continue;
        out.rows.push_back(WRow{orderings.front(), term.coef_ * sign_of(orderings.front())});
    }
    return out;
}

// Rows joined by one space; a row is "%+.4f*{digits}" with digits[j] = ltilde[j] + 1.
// The digit form assumes ltilde[j] + 1 < 10.
inline std::string to_string(const WTensor& W) {
    std::string out;
    for (std::size_t i_row = 0; i_row < W.rows.size(); ++i_row) {
        const WRow& row = W.rows[i_row];
        std::string digits;
        for (const int slot : row.ltilde) digits += std::to_string(slot + 1);
        char work_buf[64];
        std::snprintf(work_buf, sizeof(work_buf), "%+.4f", row.coef);
        if (i_row > 0) out += " ";
        out += std::string(work_buf) + "*{" + digits + "}";
    }
    return out;
}

}  // namespace General
