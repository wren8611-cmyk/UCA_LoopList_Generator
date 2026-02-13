#pragma once

#include <vector>
#include <stdexcept>
#include <cstddef>
#include <string>

struct Permutation {
    std::vector<int> idx;   // convention: out[i] = in[idx[i]]
    double value = 1.0;     // weight/sign

    Permutation() = default;

    // Convenience constructor (moves vectors in)
    Permutation(std::vector<int> perm_idx, double perm_value = 1.0)
        : idx(std::move(perm_idx)), value(perm_value) {}

    // Validate that idx is a permutation of [0, n-1].
    // If n == 0, uses idx.size() as n (validates against its own length).
    void validate(std::size_t n = 0) const {
        if (n == 0) n = idx.size();

        if (idx.size() != n) {
            throw std::invalid_argument("Permutation::validate: idx.size() != n");
        }

        std::vector<char> seen(n, 0);
        for (std::size_t i = 0; i < n; ++i) {
            const int j = idx[i];
            if (j < 0 || static_cast<std::size_t>(j) >= n) {
                throw std::out_of_range("Permutation::validate: entry out of range");
            }
            if (seen[static_cast<std::size_t>(j)]++) {
                throw std::invalid_argument("Permutation::validate: duplicate entry (not a permutation)");
            }
        }
    }
};  // struct Permutation