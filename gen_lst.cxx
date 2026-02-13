#include "rhorho_rhorho.hxx"
#include "piJpsi_piJpsi.hxx"

int main() {
    constexpr int nq = 4;
    constexpr int nc = 3;
    constexpr int nd = 4;

    Invariants::validate_invariants_tables();

    ListgenHadrons::Eval_rhorho_rhorho(nq, nc, nd);     // rhorho <- rhorho
    ListgenHadrons::Eval_piJpsi_piJpsi(nq, nc, nd);     // piJpsi <- piJpsi

    std::cout << "UCA list generation: success\n";
    return 0;
}