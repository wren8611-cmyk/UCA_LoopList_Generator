#pragma once 

#include <iostream>
#include <vector>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <boost/format.hpp>
#include "GammaMatrix.hxx"
#include "Permutation.hxx"
#include "QuarkIndices.hxx"
#include "LoopList.hxx"

void Eval_rhorho_rhorho(const int, const int, const int);
void Eval_piJpsi_piJpsi(const int, const int, const int);
dcomplex Eval_rhorho_rhorho_sub(const QuarkIndices&, const std::vector<Permutation>&, const int, const int);
dcomplex Eval_piJpsi_piJpsi_sub(const QuarkIndices&, const std::vector<Permutation>&, const int);


void Eval_rhorho_rhorho(const int nq, const int nc, const int nd) {
    // Hard requirement
    if (nq != 4) {
        throw std::invalid_argument("Eval_rhorho_rhorho: requires nq == 4");
    }
    if (nc <= 0 || nd <= 0) {
        throw std::invalid_argument("Eval_rhorho_rhorho: nc, nd must be positive");
    }

    // permutations for rhorho_rhorho
    const std::vector<Permutation> perms = {
        { {0, 1, 2, 3}, +1.0 },
        { {2, 1, 0, 3}, -1.0 },
        { {0, 3, 2, 1}, -1.0 },
        { {2, 3, 0, 1}, +1.0 }
    };

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-08;
    const int dim = nc * nd;

    for (int mu = 1; mu <= 3; ++mu) {
        for (int nu = 1; nu <= 3; ++nu) {
            LoopList out(nq, nc, nd);

            QuarkIndices qi(nc, nd, nq);
            auto& cd = qi.cd();

            for (int cd3 = 0; cd3 < dim; ++cd3) 
            for (int cd2 = 0; cd2 < dim; ++cd2)
            for (int cd1 = 0; cd1 < dim; ++cd1)
            for (int cd0 = 0; cd0 < dim; ++cd0)
            {
                cd[0] = cd0;
                cd[1] = cd1;
                cd[2] = cd2;
                cd[3] = cd3;

                const dcomplex c = Eval_rhorho_rhorho_sub(qi, perms, mu, nu);
                if (std::abs(c) >= eps) {
                    out.push_back(cd, c); // copies 4 ints; OK for now
                }
            }

            out.validate();

            // "lst_rhorho_rhorho.{mu}{nu}" e.g. lst_rhorho_rhorho.21
            const std::string fname =
                (boost::format("lst_rhorho_rhorho.%1d%1d") % mu % nu).str();

            out.save_binary(fname);
        }
    }
}

void Eval_piJpsi_piJpsi(const int nq, const int nc, const int nd) {
    // Hard requirement
    if (nq != 4) {
        throw std::invalid_argument("Eval_piJpsi_piJpsi: requires nq == 4");
    }
    if (nc <= 0 || nd <= 0) {
        throw std::invalid_argument("Eval_piJpsi_piJpsi: nc, nd must be positive");
    }

    // permutations for piJpsi_piJpsi
    const std::vector<Permutation> perms = {
        { {0, 1, 2, 3}, +1.0 }
    };

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-08;
    const int dim = nc * nd;

    for (int nu = 1; nu <= 3; ++nu) {
        LoopList out(nq, nc, nd);

        QuarkIndices qi(nc, nd, nq);
        auto& cd = qi.cd();

        for (int cd3 = 0; cd3 < dim; ++cd3) 
        for (int cd2 = 0; cd2 < dim; ++cd2)
        for (int cd1 = 0; cd1 < dim; ++cd1)
        for (int cd0 = 0; cd0 < dim; ++cd0)
        {
            cd[0] = cd0;
            cd[1] = cd1;
            cd[2] = cd2;
            cd[3] = cd3;

            const dcomplex c = Eval_piJpsi_piJpsi_sub(qi, perms, nu);
            if (std::abs(c) >= eps) {
                out.push_back(cd, c); // copies 4 ints; OK for now
            }
        }

        out.validate();

        // "lst_piJpsi_piJpsi._{nu}" e.g. lst_piJpsi_piJpsi._1
        const std::string fname =
            (boost::format("lst_piJpsi_piJpsi._%1d") % nu).str();

        out.save_binary(fname);
    }
}

dcomplex Eval_rhorho_rhorho_sub(const QuarkIndices& qi, const std::vector<Permutation>& perms, const int mu, const int nu) {
    // Hard invariant
    const int nq = 4;

    if (mu < 1 || mu > 3 || nu < 1 || nu > 3) {
        throw std::invalid_argument("Eval_rhorho_rhorho_sub: requires mu, nu in {1,2,3}");
    }
    if (qi.nq() != nq) {
        throw std::invalid_argument("Eval_rhorho_rhorho_sub: qi.color and qi.dirac must have size 4");
    }

    // Validate permutations once
    for (const auto& P : perms) {
        P.validate(nq);
    }

    dcomplex sum(0.0, 0.0);
    QuarkIndices qip(qi.nc(), qi.nd(), nq);

    for (const auto& P : perms) {
        apply_permutation(qi, P, qip); // qi --(P)--> qip

        // color constraints
        if (qip.color(0) != qip.color(1)) continue;
        if (qip.color(2) != qip.color(3)) continue;

        // dirac constraints
        const int a0 = qip.dirac(0);
        const int a2 = qip.dirac(2);

        if (qip.dirac(1) != igm[mu][a0]) continue;
        if (qip.dirac(3) != igm[nu][a2]) continue;

        sum += P.value * zgm[mu][a0] * zgm[nu][a2];
    }

    return sum;
}

dcomplex Eval_piJpsi_piJpsi_sub(const QuarkIndices& qi, const std::vector<Permutation>& perms, const int nu) {
    // Hard invariant
    const int nq = 4;
    const int mu = 5;   // auto choose gamma5

    if (nu < 1 || nu > 3) {
        throw std::invalid_argument("Eval_piJpsi_piJpsi_sub: requires nu in {1,2,3}");
    }
    if (qi.nq() != nq) {
        throw std::invalid_argument("Eval_piJpsi_piJpsi_sub: qi.color and qi.dirac must have size 4");
    }

    // Validate permutations once
    for (const auto& P : perms) {
        P.validate(nq);
    }

    dcomplex sum(0.0, 0.0);
    QuarkIndices qip(qi.nc(), qi.nd(), nq);

    for (const auto& P : perms) {
        apply_permutation(qi, P, qip); // qi --(P)--> qip

        // color constraints
        if (qip.color(0) != qip.color(1)) continue;
        if (qip.color(2) != qip.color(3)) continue;

        // dirac constraints
        const int a0 = qip.dirac(0);
        const int a2 = qip.dirac(2);

        if (qip.dirac(1) != igm[mu][a0]) continue;
        if (qip.dirac(3) != igm[nu][a2]) continue;

        sum += P.value * zgm[mu][a0] * zgm[nu][a2];
    }

    return sum;
}