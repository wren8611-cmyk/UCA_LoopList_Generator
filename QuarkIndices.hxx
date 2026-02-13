#pragma once

#include <vector>
#include <stdexcept>
#include <cstddef>
#include "Permutation.hxx"

class QuarkIndices {
public:
    QuarkIndices() = default;

    QuarkIndices(int nc, int nd, std::size_t nq = 0)
        : nc_(nc), nd_(nd), cd_(nq, 0)
    {
        if (nc_ <= 0 || nd_ <= 0) {
            throw std::invalid_argument("QuarkIndices: nc and nd must be positive");
        }
    }

    // ---- metadata ----
    int nc() const noexcept { return nc_; }
    int nd() const noexcept { return nd_; }
    std::size_t nq() const noexcept { return cd_.size(); }

    // ---- storage ----
    const std::vector<int>& cd() const noexcept { return cd_; }
    std::vector<int>& cd() noexcept { return cd_; } // allow filling in loops

    void resize(std::size_t nq) { cd_.resize(nq); }

    // ---- pack/unpack (scalar) ----
    int pack(int color, int dirac) const {
        check_dims_();
        if (color < 0 || color >= nc_) throw std::out_of_range("QuarkIndices::pack: color out of range");
        if (dirac < 0 || dirac >= nd_) throw std::out_of_range("QuarkIndices::pack: dirac out of range");
        return color + nc_ * dirac;
    }

    int color_of(int cd) const {
        check_dims_();
        check_cd_(cd);
        return cd % nc_;
    }

    int dirac_of(int cd) const {
        check_dims_();
        check_cd_(cd);
        return cd / nc_;
    }

    // ---- pack/unpack (per-quark access) ----
    int color(std::size_t q) const {
        return color_of(at_cd_(q));
    }

    int dirac(std::size_t q) const {
        return dirac_of(at_cd_(q));
    }

    void set(std::size_t q, int color, int dirac) {
        if (q >= cd_.size()) throw std::out_of_range("QuarkIndices::set: q out of range");
        cd_[q] = pack(color, dirac);
    }

    // optional: validate all entries
    void validate() const {
        check_dims_();
        for (std::size_t q = 0; q < cd_.size(); ++q) {
            check_cd_(cd_[q]);
        }
    }

private:
    int nc_ = 0;
    int nd_ = 0;
    std::vector<int> cd_;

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
};

// ====== PERMUTATION OF QUARK INDICES ====== //
inline QuarkIndices apply_permutation(const QuarkIndices& qi,
                                      const Permutation& P)
{
    const std::size_t n = qi.nq();
    P.validate(n);

    QuarkIndices out(qi.nc(), qi.nd(), n);

    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = static_cast<std::size_t>(P.idx[i]);
        out.cd()[i] = qi.cd()[j];
    }
    return out;
}

inline void apply_permutation(const QuarkIndices& qi,
                              const Permutation& P,
                              QuarkIndices& out)
{
    const std::size_t n = qi.nq();
    P.validate(n);

    if (out.nc() != qi.nc() || out.nd() != qi.nd()) {
        throw std::invalid_argument("apply_permutation: out has different nc/nd than qi");
    }
    out.resize(n);

    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = static_cast<std::size_t>(P.idx[i]);
        out.cd()[i] = qi.cd()[j];
    }
}