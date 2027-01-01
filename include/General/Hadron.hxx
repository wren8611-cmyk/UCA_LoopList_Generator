#pragma once

#include <algorithm>
#include <stdexcept>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "General/Chi.hxx"
#include "General/Flavor.hxx"
#include "General/Ordering.hxx"

namespace General {

enum class HadronKind { baryon, meson };

// coef_ * (operator built from the quark fields flavors_, in this order).
struct OperatorTerm {
    double coef_;
    std::vector<Flavor> flavors_;
};

// The factory functions only store their arguments and never throw: catalog constants are
// initialized before main, where an exception would call std::terminate. All checks are in validate().
class Hadron {
public:
    static Hadron baryon(std::string name, std::string abbr, std::vector<Flavor> slots, double n,
                         std::vector<OperatorTerm> terms) {
        return Hadron(std::move(name), std::move(abbr), HadronKind::baryon, std::move(slots), n,
                      std::move(terms), ChiKind::baryon_Cg5);
    }
    static Hadron baryon_dec(std::string name, std::string abbr, std::vector<Flavor> slots, double n,
                             std::vector<OperatorTerm> terms) {
        return Hadron(std::move(name), std::move(abbr), HadronKind::baryon, std::move(slots), n,
                      std::move(terms), ChiKind::baryon_Cgk);
    }
    static Hadron meson_ps(std::string name, std::string abbr, std::vector<Flavor> slots, double n) {
        std::vector<OperatorTerm> terms = {{1.0, slots}};
        return Hadron(std::move(name), std::move(abbr), HadronKind::meson, std::move(slots), n,
                      std::move(terms), ChiKind::meson_g5);
    }
    static Hadron meson_vec(std::string name, std::string abbr, std::vector<Flavor> slots, double n) {
        std::vector<OperatorTerm> terms = {{1.0, slots}};
        return Hadron(std::move(name), std::move(abbr), HadronKind::meson, std::move(slots), n,
                      std::move(terms), ChiKind::meson_gk);
    }

    const std::string& name() const { return name_; }
    const std::string& abbr() const { return abbr_; }
    HadronKind kind() const { return kind_; }
    const std::vector<Flavor>& slots() const { return slots_; }
    double n() const { return n_; }
    const std::vector<OperatorTerm>& terms() const { return terms_; }
    ChiKind chi() const { return chi_; }

    std::vector<std::vector<int>> G() const { return enumerate_G(slots_); }
    std::size_t size_G() const { return G().size(); }

    void validate() const {
        if (abbr_.size() != 5)
            throw std::invalid_argument("Hadron " + name_ + ": abbreviation \"" + abbr_ + "\" has " +
                                        std::to_string(abbr_.size()) + " characters, expected 5");
        if (!slots_match_kind())
            throw std::invalid_argument("Hadron " + name_ + ": slots " + to_string(slots_) +
                                        " do not match its kind (baryon: 3 quarks; meson: quark, antiquark)");
        if (kind_ == HadronKind::baryon && terms_.empty())
            throw std::invalid_argument("Hadron " + name_ + ": a baryon needs at least one operator term, found none");
        for (std::size_t i_term = 0; i_term < terms_.size(); ++i_term)
            if (matching_orderings(slots_, terms_[i_term].flavors_).empty())
                throw std::invalid_argument("Hadron " + name_ + ": term " + std::to_string(i_term) +
                                            " has flavors " + to_string(terms_[i_term].flavors_) +
                                            ", which are not a rearrangement of the slots " +
                                            to_string(slots_));
        if (n_ == 0.0)
            throw std::invalid_argument("Hadron " + name_ + ": n = " + std::to_string(n_) + " must not be zero");
    }

private:
    Hadron(std::string name, std::string abbr, HadronKind kind, std::vector<Flavor> slots, double n,
           std::vector<OperatorTerm> terms, ChiKind chi)
        : name_(std::move(name)), abbr_(std::move(abbr)), kind_(kind), slots_(std::move(slots)), n_(n),
          terms_(std::move(terms)), chi_(chi) {}

    bool slots_match_kind() const {
        if (kind_ == HadronKind::baryon)
            return slots_.size() == 3 && std::none_of(slots_.begin(), slots_.end(), is_antiquark);
        return slots_.size() == 2 && !is_antiquark(slots_[0]) && is_antiquark(slots_[1]);
    }

    std::string name_;
    std::string abbr_;
    HadronKind kind_;
    std::vector<Flavor> slots_;
    double n_;
    std::vector<OperatorTerm> terms_;
    ChiKind chi_;
};

}  // namespace General
