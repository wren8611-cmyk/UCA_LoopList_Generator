#pragma once 

#include <iostream>
#include <vector>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <boost/format.hpp>

#include "Core/Invariants.hxx"
#include "Core/Permutation.hxx"
#include "Core/QIndexUtil.hxx"
#include "Core/LoopList.hxx"

namespace ListgenHadrons {
using dcomplex = std::complex<double>;

void Eval_Jpsipi_Jpsipi(const int, const int, const int, const std::string&);
dcomplex Eval_Jpsipi_Jpsipi_sub(const QIndexUtil::QuarkIndices&, const std::vector<Permutation>&, const int, const int);

void Eval_Jpsipi_Jpsipi(const int nq, const int nc, const int nd, const std::string& opath) {
    // Hard requirement
    if (nq != 4) {
        throw std::invalid_argument("Eval_Jpsipi_Jpsipi: requires nq == 4");
    }
    if (nc <= 0 || nd <= 0) {
        throw std::invalid_argument("Eval_Jpsipi_Jpsipi: nc, nd must be positive");
    }

    // permutations for Jpsipi <- Jpsipi
    const std::vector<Permutation> perms = {
        { {0, 1, 2, 3}, +1.0 }
    };

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-12;
    const int dim = nc * nd;

    for (int mu = 1; mu <= 3; ++mu) {
        const int nu = 5;

        LoopList out(nq, nc, nd);

        QIndexUtil::QuarkIndices qi(nc, nd, nq);
        for (int cd3 = 0; cd3 < dim; ++cd3)
        for (int cd2 = 0; cd2 < dim; ++cd2)
        for (int cd1 = 0; cd1 < dim; ++cd1)
        for (int cd0 = 0; cd0 < dim; ++cd0)
        {
            qi.set_cd(0, cd0);
            qi.set_cd(1, cd1);
            qi.set_cd(2, cd2);
            qi.set_cd(3, cd3);

            //const dcomplex c = Eval_Jpsipi_Jpsipi_sub(qi, perms, mu, nu);     // nu = 5
            dcomplex c = Eval_Jpsipi_Jpsipi_sub(qi, perms, mu, nu);     // nu = 5 
            c *= -1.0;  // 2026.0215 added minus factor (to match NBS_base.src_non-uca ?)
            if (std::abs(c) >= eps) {
                out.push_back(qi.cd(), c);
            }
        }

        out.validate();

        // "lst_Jpsipi_Jpsipi._{mu}" e.g. lst_Jpsipi_Jpsipi._1
        std::string fname;
        if (opath.empty())  fname = (boost::format("lst_Jpsipi_Jpsipi.%1d%1d") %mu %nu).str();
        else                fname = (boost::format("%s/lst_Jpsipi_Jpsipi.%1d%1d") %opath %mu %nu).str();
        out.save_binary(fname);
    }
}

dcomplex Eval_Jpsipi_Jpsipi_sub(const QIndexUtil::QuarkIndices& qi, const std::vector<Permutation>& perms, const int mu, const int nu) {
    // Hard invariant
    const int nq = 4;

    if (mu < 1 || mu > 3)   throw std::invalid_argument("Eval_Jpsipi_Jpsipi_sub: requires mu in {1,2,3}");
    if (nu != 5)            throw std::invalid_argument("Eval_Jpsipi_Jpsipi_sub: requires nu == 5");
    if (qi.nq() != nq)      throw std::invalid_argument("Eval_Jpsipi_Jpsipi_sub: qi.color and qi.dirac must have size 4");

    // Validate permutations once
    for (const auto& P : perms) {
        P.validate(nq);
    }

    dcomplex sum(0.0, 0.0);
    QIndexUtil::QuarkIndices qip(qi.nc(), qi.nd(), nq);

    for (const auto& P : perms) {
        QIndexUtil::apply_permutation(qi, P, qip); // qi --(P)--> qip

        // color constraints
        if (qip.color(0) != qip.color(1)) continue;
        if (qip.color(2) != qip.color(3)) continue;

        // dirac constraints
        const int a0 = qip.dirac(0);
        const int a2 = qip.dirac(2);

        if (qip.dirac(1) != Invariants::igm[mu][a0]) continue;
        if (qip.dirac(3) != Invariants::igm[nu][a2]) continue;

        sum += P.value * Invariants::zgm[mu][a0] * Invariants::zgm[nu][a2];
    }

    return sum;
}

}   // namespace ListgenHadrons