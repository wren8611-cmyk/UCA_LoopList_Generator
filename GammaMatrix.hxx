#pragma once

#include <vector>
#include <complex>

using dcomplex = std::complex<double>;

const std::vector<std::vector<int>> igm = {
    {0, 1, 2, 3},   // unity
    {3, 2, 1, 0},   // gamma1
    {3, 2, 1, 0},   // gamma2
    {2, 3, 0, 1},   // gamma3
    {0, 1, 2, 3},   // gamma4
    {2, 3, 0, 1}    // gamma5
};  // non-zero idx of gamma matrix

const std::vector<std::vector<dcomplex>> zgm = {
    { {+1, 0}, {+1, 0}, {+1, 0}, {+1, 0} },     // unity
    { { 0,-1}, { 0,-1}, { 0,+1}, { 0,+1} },     // gamma1
    { {-1, 0}, {+1, 0}, {+1, 0}, {-1, 0} },     // gamma2
    { { 0,-1}, { 0,+1}, { 0,+1}, { 0,-1} },     // gamma3
    { {+1, 0}, {+1, 0}, {-1, 0}, {-1, 0} },     // gamma4
    { {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0} }      // gamma5
};  // non-zero val of gamma matrix
