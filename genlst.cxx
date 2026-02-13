#include "List2M.hxx"

int main() {
    constexpr int nq = 4;
    constexpr int nc = 3;
    constexpr int nd = 4;

    Eval_rhorho_rhorho(nq, nc, nd);
    Eval_piJpsi_piJpsi(nq, nc, nd);

    //LoopList lst = LoopList::load_binary("lst_rhorho_rhorho.11");
    //lst.print_info(std::cout);

    std::cout << "done\n";
    return 0;
}