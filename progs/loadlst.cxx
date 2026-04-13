#include <iostream>
#include "../include/Core/LoopList.hxx"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <binary_file>\n";
        return 1;
    }

    std::string fname = argv[1];

    try {
        LoopList lst = LoopList::load_binary(fname);
        lst.print_info(std::cout);
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}