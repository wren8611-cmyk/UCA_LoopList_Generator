#include "Core/LoopList.hxx"

int main() {
    LoopList lst = LoopList::load_binary("lst_rhorho_rhorho.11");
    lst.print_info(std::cout);

    return 0;
}