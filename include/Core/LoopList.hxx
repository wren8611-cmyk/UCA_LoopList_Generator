#pragma once

#include <vector>
#include <string>
#include <stdexcept>
#include <cstddef>
#include <complex>
#include <fstream>
#include <cstdint>
#include <limits>
#include <utility>
#include <iostream>
#include <iomanip>

using dcomplex = std::complex<double>;

class LoopList {
public:
    LoopList() = default;

    explicit LoopList(int nq_, int nc_, int nd_)
        : nq_(nq_), nc_(nc_), nd_(nd_) {}

    LoopList(int nq_, int nc_, int nd_,
             std::vector<std::vector<int>> cdidx_,
             std::vector<dcomplex> values_)
        : nq_(nq_), nc_(nc_), nd_(nd_),
          nentries_(cdidx_.size()),
          cdidx_(std::move(cdidx_)),
          values_(std::move(values_))
    {
        if (cdidx_.size() != values_.size()) {
            throw std::invalid_argument("LoopList ctor: idx and values size mismatch");
        }
    }

    // ---- metadata ----
    int nq() const noexcept { return nq_; }
    int nc() const noexcept { return nc_; }
    int nd() const noexcept { return nd_; }

    std::size_t size() const noexcept { return nentries_; }
    bool empty() const noexcept { return nentries_ == 0; }

    // ---- modifiers ----
    void reserve(std::size_t n) {
        cdidx_.reserve(n);
        values_.reserve(n);
    }

    void clear() noexcept {
        cdidx_.clear();
        values_.clear();
        nentries_ = 0;
    }

    void push_back(const std::vector<int>& cd, const dcomplex& v) {
        cdidx_.push_back(cd);
        values_.push_back(v);
        nentries_ = cdidx_.size();
    }

    // ---- access ----
    const std::vector<int>& idx(std::size_t k) const {
        if (k >= nentries_) throw std::out_of_range("LoopList::idx: k out of range");
        return cdidx_[k];
    }

    dcomplex value(std::size_t k) const {
        if (k >= nentries_) throw std::out_of_range("LoopList::value: k out of range");
        return values_[k];
    }

    std::pair<const std::vector<int>&, dcomplex>
    entry(std::size_t k) const {
        if (k >= nentries_) throw std::out_of_range("LoopList::entry: k out of range");
        return { cdidx_[k], values_[k] };
    }

    // ---- utility ----
    const std::vector<std::vector<int>>& idx_data() const noexcept { return cdidx_; }
    const std::vector<dcomplex>& values_data() const noexcept { return values_; }

    const std::string& label() const noexcept { return label_; }
    void set_label(const std::string& lbl) { label_ = lbl; }

    // ---- integrity ----
    void validate() const {
        if (nq_ <= 0 || nc_ <= 0 || nd_ <= 0) {
            throw std::invalid_argument("LoopList::validate: nq, nc, nd must be positive");
        }
        if (cdidx_.size() != values_.size()) {
            throw std::invalid_argument("LoopList::validate: idx and values size mismatch");
        }
        if (nentries_ != cdidx_.size()) {
            throw std::invalid_argument("LoopList::validate: nentries mismatch");
        }

        const int dim = nc_ * nd_;
        if (dim <= 0) {
            throw std::invalid_argument("LoopList::validate: invalid nc*nd");
        }

        for (std::size_t k = 0; k < nentries_; ++k) {
            if (cdidx_[k].size() != static_cast<std::size_t>(nq_)) {
                throw std::invalid_argument("LoopList::validate: idx[k] must have size nq");
            }
            for (int q = 0; q < nq_; ++q) {
                const int s = cdidx_[k][q];
                if (s < 0 || s >= dim) {
                    throw std::out_of_range("LoopList::validate: packed index out of range");
                }
            }
        }
    }

    // ---------------- Binary I/O (v2) ----------------
    //
    // magic[8] = {'L','O','O','P','L','S','T', 2}
    // int32 nq, nc, nd
    // uint64 nentries
    // rows:
    //   int32 cdidx[nq]
    //   double re, im
    //
    void save_binary(const std::string& path) const {
        validate();

        std::ofstream os(path, std::ios::binary);
        if (!os) throw std::runtime_error("save_binary: cannot open file");

        const unsigned char magic[8] = {'L','O','O','P','L','S','T', 2};
        os.write(reinterpret_cast<const char*>(magic), 8);

        const std::int32_t nq32 = nq_, nc32 = nc_, nd32 = nd_;
        os.write(reinterpret_cast<const char*>(&nq32), sizeof(nq32));
        os.write(reinterpret_cast<const char*>(&nc32), sizeof(nc32));
        os.write(reinterpret_cast<const char*>(&nd32), sizeof(nd32));

        const std::uint64_t count = nentries_;
        os.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (std::size_t k = 0; k < nentries_; ++k) {
            for (int q = 0; q < nq_; ++q) {
                const std::int32_t s = cdidx_[k][q];
                os.write(reinterpret_cast<const char*>(&s), sizeof(s));
            }
            const double re = values_[k].real();
            const double im = values_[k].imag();
            os.write(reinterpret_cast<const char*>(&re), sizeof(re));
            os.write(reinterpret_cast<const char*>(&im), sizeof(im));
        }
    }

    static LoopList load_binary(const std::string& path, bool do_validate = true) {
        std::ifstream is(path, std::ios::binary);
        if (!is) throw std::runtime_error("load_binary: cannot open file");

        unsigned char magic[8]{};
        is.read(reinterpret_cast<char*>(magic), 8);
        if (magic[7] != 2) {
            throw std::runtime_error("load_binary: unsupported version");
        }

        std::int32_t nq32, nc32, nd32;
        is.read(reinterpret_cast<char*>(&nq32), sizeof(nq32));
        is.read(reinterpret_cast<char*>(&nc32), sizeof(nc32));
        is.read(reinterpret_cast<char*>(&nd32), sizeof(nd32));

        std::uint64_t count;
        is.read(reinterpret_cast<char*>(&count), sizeof(count));

        LoopList out(nq32, nc32, nd32);
        out.nentries_ = static_cast<std::size_t>(count);
        out.cdidx_.assign(out.nentries_, std::vector<int>(out.nq_));
        out.values_.resize(out.nentries_);

        for (std::size_t k = 0; k < out.nentries_; ++k) {
            for (int q = 0; q < out.nq_; ++q) {
                std::int32_t s;
                is.read(reinterpret_cast<char*>(&s), sizeof(s));
                out.cdidx_[k][q] = s;
            }
            double re, im;
            is.read(reinterpret_cast<char*>(&re), sizeof(re));
            is.read(reinterpret_cast<char*>(&im), sizeof(im));
            out.values_[k] = dcomplex(re, im);
        }

        if (do_validate) out.validate();
        out.label_ = path;
        return out;
    }

    void sort_by_idx_reverse_lex() {
        std::vector<std::pair<std::vector<int>, dcomplex>> zipped;
        zipped.reserve(nentries_);
    
        for (std::size_t k = 0; k < nentries_; ++k) {
            zipped.emplace_back(std::move(cdidx_[k]), values_[k]);
        }
    
        std::sort(zipped.begin(), zipped.end(),
            [this](const auto& a, const auto& b) {
                const auto& va = a.first;
                const auto& vb = b.first;
    
                for (int q = nq_ - 1; q >= 0; --q) {
                    if (va[q] != vb[q])
                        return va[q] < vb[q];
                }
                return false;
            });
    
        for (std::size_t k = 0; k < nentries_; ++k) {
            cdidx_[k] = std::move(zipped[k].first);
            values_[k] = zipped[k].second;
        }
    }

private:
    int nq_ = 0, nc_ = 0, nd_ = 0;
    std::size_t nentries_ = 0;

    std::vector<std::vector<int>> cdidx_;
    std::vector<dcomplex> values_;

    std::string label_;
};