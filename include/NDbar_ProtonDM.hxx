#pragma once 

#include "LoadCore.hxx"

namespace ListgenHadrons {

using dcomplex = std::complex<double>;

void Eval_NDbar_ProtonDM(const int, const int, const int, const std::string&);
void Eval_ProtonDM_ProtonDM(const int, const int, const int, const std::string&);
void Eval_NeutronDbar0_ProtonDM(const int, const int, const int, const std::string&);
dcomplex Eval_NDbar_ProtonDM_sub(const QIndexUtil::QuarkIndices&, QIndexUtil::QuarkIndices&, const std::vector<Permutation>&, const int, const int);

void Eval_NDbar_ProtonDM(const int nq, const int nc, const int nd, const std::string& opath) {
    Eval_ProtonDM_ProtonDM    (nq, nc, nd, opath);
    Eval_NeutronDbar0_ProtonDM(nq, nc, nd, opath);
}

void Eval_NeutronDbar0_ProtonDM(const int nq, const int nc, const int nd, const std::string& opath) {
    if (nq != 5)                throw std::invalid_argument("Eval_NeutronDbar0_ProtonDM: requires nq == 5");
    if (nc <= 0 || nd <= 0)     throw std::invalid_argument("Eval_NeutronDbar0_ProtonDM: nc, nd must be positive");

    const auto& perms = PermutationTables::perms_neuDbz_protDm;     // permutations for NeutronDbar0 <- ProtonDM
    if (perms.size() != 4) throw std::runtime_error("Eval_NeutronDbar0_ProtonDM: perms must contain 4 permutations");

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-12;
    const int dim = nc * nd;

    const int nu = 5;
    for (int alp = 0; alp < nd; ++alp) {
        LoopList out(nq, nc, nd);

        #pragma omp parallel
        {
            QIndexUtil::QuarkIndices qi(nc, nd, nq);
            QIndexUtil::QuarkIndices qiperm(nc, nd, nq);

            LoopList local(nq, nc, nd);

            #pragma omp for collapse(5) schedule(dynamic)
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

                const dcomplex c = Eval_NDbar_ProtonDM_sub(qi, qiperm, perms, alp, nu);     // nu = 5

                if (std::abs(c) >= eps)     local.push_back(qi.cd(), c);
            } // omp for

            #pragma omp critical
            {
                out.append(local);
            } // omp critical

        } // omp parallel

        out.validate();
        out.sort_by_idx_reverse_lex();

        // "lst_NeutronDbar0_ProtonDM.{alp}_" e.g. lst_NeutronDbar0_ProtonDM.15
        std::string fname;
        if (opath.empty())  fname = (boost::format("lst_NeutronDbar0_ProtonDM.%1d%1d") %alp %nu).str();
        else                fname = (boost::format("%s/lst_NeutronDbar0_ProtonDM.%1d%1d") %opath %alp %nu).str();
        try {
            out.save_binary(fname);
            std::cout << "Successfully saved ucalist: " << fname << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error saving ucalist: " << fname << " | " << e.what() << std::endl;
        }
    }
}

void Eval_ProtonDM_ProtonDM(const int nq, const int nc, const int nd, const std::string& opath) {
    if (nq != 5)                throw std::invalid_argument("Eval_ProtonDM_ProtonDM: requires nq == 5");
    if (nc <= 0 || nd <= 0)     throw std::invalid_argument("Eval_ProtonDM_ProtonDM: nc, nd must be positive");

    const auto& perms = PermutationTables::perms_protDm_protDm;     // permutations for ProtonDM <- ProtonDM
    if (perms.size() != 4) throw std::runtime_error("Eval_ProtonDM_ProtonDM: perms must contain 4 permutations");

    for (const auto& P : perms) P.validate(nq);

    constexpr double eps = 1.0e-12;
    const int dim = nc * nd;

    const int nu = 5;
    for (int alp = 0; alp < nd; ++alp) {
        LoopList out(nq, nc, nd);

        #pragma omp parallel
        {
            QIndexUtil::QuarkIndices qi(nc, nd, nq);
            QIndexUtil::QuarkIndices qiperm(nc, nd, nq);

            LoopList local(nq, nc, nd);

            #pragma omp for collapse(5) schedule(dynamic)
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

                const dcomplex c = Eval_NDbar_ProtonDM_sub(qi, qiperm, perms, alp, nu);     // nu = 5

                if (std::abs(c) >= eps)     local.push_back(qi.cd(), c);
            } // omp for

            #pragma omp critical
            {
                out.append(local);
            } // omp critical

        } // omp parallel

        out.validate();
        out.sort_by_idx_reverse_lex();

        // "lst_ProtonDM_ProtonDM.{alp}_" e.g. lst_ProtonDM_ProtonDM.15
        std::string fname;
        if (opath.empty())  fname = (boost::format("lst_ProtonDM_ProtonDM.%1d%1d") %alp %nu).str();
        else                fname = (boost::format("%s/lst_ProtonDM_ProtonDM.%1d%1d") %opath %alp %nu).str();
        try {
            out.save_binary(fname);
            std::cout << "Successfully saved ucalist: " << fname << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error saving ucalist: " << fname << " | " << e.what() << std::endl;
        }
    }
}

dcomplex Eval_NDbar_ProtonDM_sub(const QIndexUtil::QuarkIndices& qi, QIndexUtil::QuarkIndices& qiperm, const std::vector<Permutation>& perms, const int alp, const int nu) {
    LG_ASSERT(alp >= 0 && alp < 4);
    LG_ASSERT(nu == 5);
    LG_ASSERT(qi.nq() == 5);
    LG_ASSERT(qiperm.nq() == qi.nq());
    LG_ASSERT(qiperm.nc() == qi.nc());
    LG_ASSERT(qiperm.nd() == qi.nd());

    dcomplex sum(0.0, 0.0);

    // gamma matrices
    const auto& [icgm, zcgm] = Invariants::get_gm(Invariants::Gamma::C_gamma5);    // C*gamma5
    const auto& igm_nu = Invariants::igm[nu];   // gamma5 index
    const auto& zgm_nu = Invariants::zgm[nu];   // gamma5 vals

    for (const auto& P : perms) {
        QIndexUtil::apply_permutation(qi, P, qiperm); // qi --(P)--> qiperm

        if (qiperm.color(3) != qiperm.color(4)) continue;
        if (qiperm.dirac(2) != alp)             continue;

        const double Factor_eps = Invariants::eps(qiperm.color(0), qiperm.color(1), qiperm.color(2));

        const int alp0 = qiperm.dirac(0);
        const int alp3 = qiperm.dirac(3);
        if (qiperm.dirac(1) != icgm[alp0])      continue;
        if (qiperm.dirac(4) != igm_nu[alp3])    continue;

        sum += P.value * Factor_eps * zcgm[alp0] * zgm_nu[alp3];
    }

    return sum;
}

}   // namespace ListgenHadrons