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
};  // struct Permutation