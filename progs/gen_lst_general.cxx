#include <algorithm>
#include <stdexcept>

#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "General/Channels.hxx"
#include "General/Generate.hxx"
#include "General/TwoHadron.hxx"

#if defined(GENERAL_GIT_REVISION)
static const std::string revision_macro = GENERAL_GIT_REVISION;
#else
static const std::string revision_macro;
#endif

static void print_usage(const char* prog) {
    std::cerr << "usage: " << prog << " --list\n"
              << "       " << prog << " <opath> [--overwrite] [K_uca ...]\n";
}

static void print_table_names(std::ostream& os) {
    for (const General::Channel& row : General::channels) os << "  " << row.uca_name() << "\n";
}

int main(int argc, char** argv) {
    using namespace General;

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    try {
        for (const Channel& row : channels) row.validate();
    } catch (const std::invalid_argument& e) {
        std::cerr << "gen_lst_general: invalid row in the channel table: " << e.what() << "\n";
        return 1;
    }
    const std::vector<std::string> duplicates = duplicate_uca_names(channels);
    if (!duplicates.empty()) {
        std::cerr << "gen_lst_general: names used by more than one row of the channel table:";
        for (const std::string& name : duplicates) std::cerr << " " << name;
        std::cerr << "\n";
        return 1;
    }

    const std::string arg1 = argv[1];
    if (arg1 == "--list") {
        if (argc != 2) {
            print_usage(argv[0]);
            return 1;
        }
        for (const Channel& row : channels)
            std::cout << row.uca_name() << "  " << row.sink().h1().name() << " " << row.sink().h2().name() << " <- "
                      << row.source().h1().name() << " " << row.source().h2().name() << "\n";
        return 0;
    }
    if (arg1.rfind("--", 0) == 0) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string opath = arg1;
    GenerateOptions options;
    options.revision = revision_macro.empty() ? "unknown" : revision_macro;
    std::vector<std::string> names_requested;
    for (int i_arg = 2; i_arg < argc; ++i_arg) {
        const std::string arg = argv[i_arg];
        if (arg == "--overwrite")
            options.overwrite = true;
        else if (arg.rfind("--", 0) == 0) {
            print_usage(argv[0]);
            return 1;
        } else
            names_requested.push_back(arg);
    }

    std::vector<const Channel*> selected;
    if (names_requested.empty()) {
        for (const Channel& row : channels) selected.push_back(&row);
    } else {
        std::vector<std::string> unknown;
        for (const std::string& name : names_requested) {
            const auto found = std::find_if(channels.begin(), channels.end(),
                                            [&name](const Channel& row) { return row.uca_name() == name; });
            if (found == channels.end())
                unknown.push_back(name);
            else
                selected.push_back(&*found);
        }
        if (!unknown.empty()) {
            std::cerr << "gen_lst_general: not in the channel table:";
            for (const std::string& name : unknown) std::cerr << " " << name;
            std::cerr << "\nnames in the channel table:\n";
            print_table_names(std::cerr);
            return 1;
        }
    }

    std::size_t n_success = 0;
    std::vector<std::pair<std::string, std::string>> failures;  // (K_uca, exception text)
    for (const Channel* channel : selected) {
        try {
            generate_looplist(*channel, opath, options, std::cout);
            ++n_success;
        } catch (const std::invalid_argument& e) {
            failures.emplace_back(channel->uca_name(), std::string("std::invalid_argument: ") + e.what());
        } catch (const std::out_of_range& e) {
            failures.emplace_back(channel->uca_name(), std::string("std::out_of_range: ") + e.what());
        } catch (const std::runtime_error& e) {
            failures.emplace_back(channel->uca_name(), std::string("std::runtime_error: ") + e.what());
        }
    }

    std::cout << "gen_lst_general: " << n_success << " channels succeeded, " << failures.size() << " failed\n";
    for (const auto& failure : failures) std::cout << "  FAILED " << failure.first << ": " << failure.second << "\n";
    return failures.empty() ? 0 : 1;
}
