#include <omp.h>

#include "../include/rhorho_rhorho.hxx"
#include "../include/Jpsipi_Jpsipi.hxx"
#include "../include/NDbar_ProtonDM.hxx"
#include "../include/NN_NN.hxx"

// g++ -O0 -g -DLISTGEN_DEBUG -fopenmp path/to/gen_lst.cxx -o run_debug
// g++ -O3 -fopenmp path/to/gen_lst.cxx -o run

int main() {
    constexpr int nc = 3;   // number of color idx
    constexpr int nd = 4;   // number of dirac idx 

    // ===== validate gamma matrices, eps tensors ===== //
    Invariants::validate_invariants_tables();

    // ===== list generation ===== //
    omp_set_num_threads(32);    // OMP_NUM_THREADS=32 hardcode

    ListgenHadrons::Eval_rhorho_rhorho(4, nc, nd, "uca_lst");             // rhorho       <- rhorho    (nq, nc, nd, outdir)
    ListgenHadrons::Eval_Jpsipi_Jpsipi(4, nc, nd, "uca_lst");             // Jpsipi       <- Jpsipi    (nq, nc, nd, outdir)
    ListgenHadrons::Eval_NDbar_ProtonDM(5, nc, nd, "uca_lst");            // NDbar        <- ProtonDM  (nq, nc, nd, outdir)
    ListgenHadrons::Eval_NN_NN(6, nc, nd, "uca_lst");                     // NN           <- NN        (nq, nc, nd, outdir)

    std::cout << "UCA list generation: success\n";
    return 0;
}