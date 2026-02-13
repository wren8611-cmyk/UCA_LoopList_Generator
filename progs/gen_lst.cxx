#include "rhorho_rhorho.hxx"
#include "piJpsi_piJpsi.hxx"

int main() {
    constexpr int nc = 3;   // number of color idx
    constexpr int nd = 4;   // number of dirac idx 

    // ===== validate gamma matrices, eps tensors ===== //
    Invariants::validate_invariants_tables();

    // ===== list generation ===== //
    ListgenHadrons::Eval_rhorho_rhorho(4, nc, nd, "uca_lst");      // rhorho <- rhorho  (nq, nc, nd, outdir)
    ListgenHadrons::Eval_piJpsi_piJpsi(4, nc, nd, "uca_lst");      // piJpsi <- piJpsi  (nq, nc, nd, outdir)

    std::cout << "UCA list generation: success\n";
    return 0;
}