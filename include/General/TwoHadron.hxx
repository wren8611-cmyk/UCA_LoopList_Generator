#pragma once

#include <algorithm>
#include <stdexcept>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "General/Chi.hxx"
#include "General/Flavor.hxx"
#include "General/Hadron.hxx"

namespace General {

// Constructors only store their arguments and never throw (see Hadron).
class TwoHadronSink {
public:
    TwoHadronSink(Hadron h1, Hadron h2) : h1_(std::move(h1)), h2_(std::move(h2)) {}
    const Hadron& h1() const { return h1_; }
    const Hadron& h2() const { return h2_; }

    // Slots of h1 followed by slots of h2.
    std::vector<Flavor> slots() const {
        std::vector<Flavor> out = h1_.slots();
        out.insert(out.end(), h2_.slots().begin(), h2_.slots().end());
        return out;
    }
    // kappa = 1 / (n_H1 * |G_H1| * n_H2 * |G_H2|)
    double kappa() const {
        return 1.0 / (h1_.n() * static_cast<double>(h1_.size_G()) * h2_.n() * static_cast<double>(h2_.size_G()));
    }

private:
    Hadron h1_;
    Hadron h2_;
};

class TwoHadronSource {
public:
    TwoHadronSource(Hadron h1, Hadron h2) : h1_(std::move(h1)), h2_(std::move(h2)) {}
    const Hadron& h1() const { return h1_; }
    const Hadron& h2() const { return h2_; }

    // Outer loop over the terms of h1, inner loop over the terms of h2;
    // coef_ is the product of the two coefficients, flavors_ the concatenation (h1 first).
    std::vector<OperatorTerm> terms() const {
        std::vector<OperatorTerm> out;
        for (const OperatorTerm& term1 : h1_.terms())
            for (const OperatorTerm& term2 : h2_.terms()) {
                OperatorTerm work_term{term1.coef_ * term2.coef_, term1.flavors_};
                work_term.flavors_.insert(work_term.flavors_.end(), term2.flavors_.begin(), term2.flavors_.end());
                out.push_back(std::move(work_term));
            }
        return out;
    }
    int n_spin1() const { return chi_n_spin(h1_.chi()); }
    int n_spin2() const { return chi_n_spin(h2_.chi()); }

private:
    Hadron h1_;
    Hadron h2_;
};

class Channel {
public:
    Channel(TwoHadronSink sink, TwoHadronSource source, std::string uca_name = "")
        : sink_(std::move(sink)), source_(std::move(source)), uca_name_(std::move(uca_name)) {}
    const TwoHadronSink& sink() const { return sink_; }
    const TwoHadronSource& source() const { return source_; }

    // The name given to the constructor if not empty; otherwise the four 5-character
    // abbreviations (sink h1, sink h2, source h1, source h2) joined by "_".
    std::string uca_name() const {
        if (!uca_name_.empty()) return uca_name_;
        return sink_.h1().abbr() + "_" + sink_.h2().abbr() + "_" + source_.h1().abbr() + "_" + source_.h2().abbr();
    }
    void validate() const {
        sink_.h1().validate();
        sink_.h2().validate();
        source_.h1().validate();
        source_.h2().validate();
    }

private:
    TwoHadronSink sink_;
    TwoHadronSource source_;
    std::string uca_name_;
};

// Each name that occurs in more than one row, once, in lexicographic order.
inline std::vector<std::string> duplicate_uca_names(const std::vector<Channel>& table) {
    std::map<std::string, int> n_rows_by_name;
    for (const Channel& row : table) ++n_rows_by_name[row.uca_name()];
    std::vector<std::string> out;
    for (const auto& name_count : n_rows_by_name)
        if (name_count.second > 1) out.push_back(name_count.first);
    return out;
}

}  // namespace General
