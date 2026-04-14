#pragma once

#include "LoadCore.hxx"

namespace ListgenHadrons {

using dcomplex = std::complex<double>;

void Eval_rhorho_rhorho(const int, const int, const int, const std::string&);
dcomplex Eval_rhorho_rhorho_sub(const QIndexUtil::QuarkIndices&, QIndexUtil::QuarkIndices&, const std::vector<Permutation>&, const int, const int);

void Eval_rhorho_rhorho(const int nq, const int nc, const int nd, const std::string& opath) {
    if (nq != 4)                throw std::invalid_argument("Eval_rhorho_rhorho: requires nq == 4");
    if (nc <= 0 || nd <= 0)     throw std::invalid_argument("Eval_rhorho_rhorho: nc, nd must be positive");

    const auto& perms = PermutationTables::perms_rhorho_rhorho; // permutations for rhorho <- rhorho
    if (perms.size() != 4) throw std::runtime_error("Eval_rhorho_rhorho: perms must contain 4 permutations");

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-12;
    const int dim = nc * nd;

    for (int mu = 1; mu <= 3; ++mu)
    for (int nu = 1; nu <= 3; ++nu) {
        LoopList out(nq, nc, nd);

        #pragma omp parallel
        {
            QIndexUtil::QuarkIndices qi(nc, nd, nq);
            QIndexUtil::QuarkIndices qiperm(nc, nd, nq);
            
            LoopList local(nq, nc, nd);

            #pragma omp for collapse(4) schedule(dynamic)
            for (int cd3 = 0; cd3 < dim; ++cd3)
            for (int cd2 = 0; cd2 < dim; ++cd2)
            for (int cd1 = 0; cd1 < dim; ++cd1)
            for (int cd0 = 0; cd0 < dim; ++cd0)
            {
                qi.set_cd(0, cd0);
                qi.set_cd(1, cd1);
                qi.set_cd(2, cd2);
                qi.set_cd(3, cd3);

                const dcomplex c = Eval_rhorho_rhorho_sub(qi, qiperm, perms, mu, nu);

                if (std::abs(c) >= eps) local.push_back(qi.cd(), c);
            } // omp for

            #pragma omp critical
            {
                out.append(local);
            } // omp critical

        } // omp parallel

        out.validate();
        out.sort_by_idx_reverse_lex();

        // "lst_rhorho_rhorho.{mu}{nu}" e.g. lst_rhorho_rhorho.21
        std::string fname;
        if (opath.empty())  fname = (boost::format("lst_rhorho_rhorho.%1d%1d") %mu %nu).str();
        else                fname = (boost::format("%s/lst_rhorho_rhorho.%1d%1d") %opath %mu %nu).str();
        try {
            out.save_binary(fname);
            std::cout << "Successfully saved ucalist: " << fname << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error saving ucalist: " << fname << " | " << e.what() << std::endl;
        }
    }
}

dcomplex Eval_rhorho_rhorho_sub(const QIndexUtil::QuarkIndices& qi, QIndexUtil::QuarkIndices& qiperm, const std::vector<Permutation>& perms, const int mu, const int nu) {
    LG_ASSERT(mu >= 1 && mu < 4);
    LG_ASSERT(nu >= 1 && nu < 4);
    LG_ASSERT(qi.nq() == 4);
    LG_ASSERT(qiperm.nq() == qi.nq());
    LG_ASSERT(qiperm.nc() == qi.nc());
    LG_ASSERT(qiperm.nd() == qi.nd());

    dcomplex sum(0.0, 0.0);

    // gamma matrices
    const auto& igm_mu = Invariants::igm[mu];   // gamma_mu index
    const auto& igm_nu = Invariants::igm[nu];   // gamma_nu index
    const auto& zgm_mu = Invariants::zgm[mu];   // gamma_mu vals
    const auto& zgm_nu = Invariants::zgm[nu];   // gamma_nu vals

    for (const auto& P : perms) {
        QIndexUtil::apply_permutation(qi, P, qiperm); // qi --(P)--> qiperm

        // color constraints
        if (qiperm.color(0) != qiperm.color(1)) continue;
        if (qiperm.color(2) != qiperm.color(3)) continue;

        // dirac constraints
        const int a0 = qiperm.dirac(0);
        const int a2 = qiperm.dirac(2);

        if (qiperm.dirac(1) != igm_mu[a0]) continue;
        if (qiperm.dirac(3) != igm_nu[a2]) continue;

        sum += P.value * zgm_mu[a0] * zgm_nu[a2];
    }

    return sum;
}

}   // namespace ListgenHadrons