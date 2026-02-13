#pragma once

#include <vector>
#include <stdexcept>
#include <cstddef>
#include "Permutation.hxx"

namespace QIndexUtil {

class QuarkIndices {
public:
    // ===== constructor ===== //
    QuarkIndices() = delete;
    QuarkIndices(int nc, int nd, std::size_t nq = 0): nc_(nc), nd_(nd), cd_(nq, 0) {
        check_dims_();
    }

    // ===== accessor ===== //
    int nc() const noexcept { return nc_; }
    int nd() const noexcept { return nd_; }
    std::size_t nq() const noexcept { return cd_.size(); }
    int dim() const noexcept { return nc_ * nd_; }

    const std::vector<int>& cd() const noexcept { return cd_; }


    // ===== pack/unpack (per quark) ===== //
    int pack(int color, int dirac) const {
        if (color < 0 || color >= nc_) throw std::out_of_range("QuarkIndices::pack: color out of range");
        if (dirac < 0 || dirac >= nd_) throw std::out_of_range("QuarkIndices::pack: dirac out of range");
        return color + nc_ * dirac;
    }

    int color(std::size_t q) const {
        return color_of_(at_cd_(q));
    }

    int dirac(std::size_t q) const {
        return dirac_of_(at_cd_(q));
    }

    // ===== setting entries ===== //
    void set(std::size_t q, int color, int dirac) {
        int cd = pack(color, dirac);
        check_cd_(cd);

        if (q >= cd_.size()) throw std::out_of_range("QuarkIndices::set: q out of range");
        cd_[q] = cd;
    }

    void set_cd(std::size_t q, int cd) {
        check_cd_(cd);

        if (q >= cd_.size()) throw std::out_of_range("QuarkIndices::set: q out of range");
        cd_[q] = cd;
    }

    // ===== validate entries ===== //
    void validate() const {
        for (int cd : cd_) check_cd_(cd);
    }

private:
    const int nc_;  // number of color
    const int nd_;  // number of dirac indices
    std::vector<int> cd_;   // store color-dirac idx (size nq)

    void check_dims_() const {
        if (nc_ <= 0 || nd_ <= 0) {
            throw std::invalid_argument("QuarkIndices: nc and nd must be positive");
        }
    }

    void check_cd_(int cd) const {
        const int dim = nc_ * nd_;
        if (cd < 0 || cd >= dim) {
            throw std::out_of_range("QuarkIndices: cd out of range");
        }
    }

    int at_cd_(std::size_t q) const {
        if (q >= cd_.size()) throw std::out_of_range("QuarkIndices: q out of range");
        return cd_[q];
    }

    int color_of_(int cd) const {
        check_cd_(cd);
        return cd % nc_;
    }

    int dirac_of_(int cd) const {
        check_cd_(cd);
        return cd / nc_;
    }
    
};  // class QuarkIndices

// ====== PERMUTATION OF QUARK INDICES ====== //
inline QuarkIndices apply_permutation(const QuarkIndices& qi, const Permutation& P) {
    const std::size_t n = qi.nq();
    P.validate(n);  // make sure the permidx has the same number of quarks

    QuarkIndices out(qi.nc(), qi.nd(), n);

    const auto& in = qi.cd();
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = static_cast<std::size_t>(P.idx[i]);
        out.set_cd(i, in[j]);
    }
    return out;
}

inline void apply_permutation(const QuarkIndices& qi, const Permutation& P, QuarkIndices& out) {
    const std::size_t n = qi.nq();
    P.validate(n);  // make sure the permidx has the same number of quarks

    if (out.nc() != qi.nc() || out.nd() != qi.nd()) {
        throw std::invalid_argument("apply_permutation: out has different nc/nd than qi");
    }
    if (out.nq() != n) {
        throw std::invalid_argument("apply_permutation: out has different nq than qi");
    }   // make sure qi and out have same shape

    const auto& in = qi.cd();
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = static_cast<std::size_t>(P.idx[i]);
        out.set_cd(i, in[j]);
    }
}

}   // namespace QIndexUtil