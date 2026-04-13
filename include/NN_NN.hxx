#pragma once

#include "LoadCore.hxx"

namespace ListgenHadrons {

using dcomplex = std::complex<double>;

void Eval_NN_NN(const int, const int, const int, const std::string&);
dcomplex Eval_NN_NN_sub(const QIndexUtil::QuarkIndices&, QIndexUtil::QuarkIndices&, const std::vector<Permutation>&, const int, const int);

void Eval_NN_NN(const int nq, const int nc, const int nd, const std::string& opath) {
    if (nq != 6)                throw std::invalid_argument("Eval_NN_NN: requires nq == 6");
    if (nc <= 0 || nd <= 0)     throw std::invalid_argument("Eval_NN_NN: nc and nd must be positive");

    const auto& perms_pp = PermutationTables::perms_ProtonProton_ProtonProton;      // permutations for pp <- pp
    const auto& perms_pn = PermutationTables::perms_ProtonNeutron_ProtonNeutron;    // permutations for pn <- pn

    if (perms_pp.size() != 48) throw std::runtime_error("Eval_NN_NN: perms_pp_pp must contain 48 permutations");
    if (perms_pn.size() != 36) throw std::runtime_error("Eval_NN_NN: perms_pn_pn must contain 36 permutations");

    for (const auto& P : perms_pp) P.validate(nq);
    for (const auto& P : perms_pn) P.validate(nq);

    constexpr double eps = 1.0e-12;
    const int dim = nc * nd;

    for (int bet = 0; bet < nd; ++bet) 
    for (int alp = 0; alp < nd; ++alp) {
        LoopList out_pp(nq, nc, nd);
        LoopList out_pn(nq, nc, nd);

        #pragma omp parallel
        {
            QIndexUtil::QuarkIndices qi(nc, nd, nq);
            QIndexUtil::QuarkIndices qiperm_pp(nc, nd, nq);
            QIndexUtil::QuarkIndices qiperm_pn(nc, nd, nq);

            LoopList local_pp(nq, nc, nd);
            LoopList local_pn(nq, nc, nd);

            #pragma omp for collapse(6) schedule(dynamic)
            for (int cd5 = 0; cd5 < dim; ++cd5)
            for (int cd4 = 0; cd4 < dim; ++cd4)
            for (int cd3 = 0; cd3 < dim; ++cd3)
            for (int cd2 = 0; cd2 < dim; ++cd2)
            for (int cd1 = 0; cd1 < dim; ++cd1)
            for (int cd0 = 0; cd0 < dim; ++cd0) 
            {
                    qi.set_cd(0, cd0);
                    qi.set_cd(1, cd1);
                    qi.set_cd(2, cd2);
                    qi.set_cd(3, cd3);
                    qi.set_cd(4, cd4);
                    qi.set_cd(5, cd5);

                    const dcomplex c_pp = Eval_NN_NN_sub(qi, qiperm_pp, perms_pp, alp, bet);
                    const dcomplex c_pn = Eval_NN_NN_sub(qi, qiperm_pn, perms_pn, alp, bet);

                    if (std::abs(c_pp) >= eps) local_pp.push_back(qi.cd(), c_pp);
                    if (std::abs(c_pn) >= eps) local_pn.push_back(qi.cd(), c_pn);
            } // omp for

            #pragma omp critical
            {
                out_pp.append(local_pp);
                out_pn.append(local_pn);
            } // omp critical
            
        } // omp parallel

        out_pp.validate();
        out_pp.sort_by_idx_reverse_lex();
        out_pn.validate();
        out_pn.sort_by_idx_reverse_lex();

        std::string fname_pp, fname_pn;
        if (opath.empty()) {
            fname_pp = (boost::format("lst_ProtonProton__ProtonProton_.%1d%1d") % alp % bet).str();
            fname_pn = (boost::format("lst_ProtonNeutron_ProtonNeutron.%1d%1d") % alp % bet).str();
        } else {
            fname_pp = (boost::format("%s/lst_ProtonProton__ProtonProton_.%1d%1d") % opath % alp % bet).str();
            fname_pn = (boost::format("%s/lst_ProtonNeutron_ProtonNeutron.%1d%1d") % opath % alp % bet).str();
        }

        try {
            out_pp.save_binary(fname_pp);
            out_pn.save_binary(fname_pn);
            std::cout << "Successfully saved ucalist: " << fname_pp << std::endl;
            std::cout << "Successfully saved ucalist: " << fname_pn << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error saving ucalist: " << fname_pp << " | " << e.what() << std::endl;
            std::cerr << "Error saving ucalist: " << fname_pn << " | " << e.what() << std::endl;
        }
    }
}

dcomplex Eval_NN_NN_sub(const QIndexUtil::QuarkIndices& qi, QIndexUtil::QuarkIndices& qiperm, const std::vector<Permutation>& perms, const int alp, const int bet) {
    LG_ASSERT(alp >= 0 && alp < qi.nd());
    LG_ASSERT(bet >= 0 && bet < qi.nd());
    LG_ASSERT(qi.nq() == 6);
    LG_ASSERT(qiperm.nq() == qi.nq());
    LG_ASSERT(qiperm.nc() == qi.nc());
    LG_ASSERT(qiperm.nd() == qi.nd());

    dcomplex sum(0.0, 0.0);

    const auto& [icgm, zcgm] = Invariants::get_gm(Invariants::Gamma::C_gamma5); // C*gamma5
    for (const auto& P : perms) {
        QIndexUtil::apply_permutation(qi, P, qiperm);

        if (qiperm.dirac(2) != alp) continue;
        if (qiperm.dirac(5) != bet) continue;

        const int alp0 = qiperm.dirac(0);
        const int alp3 = qiperm.dirac(3);

        if (qiperm.dirac(1) != icgm[alp0]) continue;
        if (qiperm.dirac(4) != icgm[alp3]) continue;

        const double factor_eps1 = Invariants::eps(qiperm.color(0), qiperm.color(1), qiperm.color(2));
        const double factor_eps2 = Invariants::eps(qiperm.color(3), qiperm.color(4), qiperm.color(5));

        sum += P.value * factor_eps1 * factor_eps2 * zcgm[alp0] * zcgm[alp3];
    }

    return sum;
}

} // namespace ListgenHadrons