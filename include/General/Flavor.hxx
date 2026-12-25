#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace General {

enum class Flavor { u, d, s, c, b, ubar, dbar, sbar, cbar, bbar };

inline constexpr Flavor u = Flavor::u, d = Flavor::d, s = Flavor::s, c = Flavor::c, b = Flavor::b,
                        ubar = Flavor::ubar, dbar = Flavor::dbar, sbar = Flavor::sbar, cbar = Flavor::cbar,
                        bbar = Flavor::bbar;

inline bool is_antiquark(Flavor f) {
    return f == Flavor::ubar || f == Flavor::dbar || f == Flavor::sbar || f == Flavor::cbar ||
           f == Flavor::bbar;
}

inline std::string to_string(Flavor f) {
    // Entries must follow the declaration order of Flavor.
    static const char* const flavor_names[] = {"u", "d", "s", "c", "b", "ubar", "dbar", "sbar", "cbar", "bbar"};
    static_assert(sizeof(flavor_names) / sizeof(flavor_names[0]) == static_cast<std::size_t>(Flavor::bbar) + 1,
                  "flavor_names must have one entry per enumerator of Flavor");
    return flavor_names[static_cast<int>(f)];
}

inline std::string to_string(const std::vector<Flavor>& f) {
    std::string out = "(";
    for (std::size_t i_slot = 0; i_slot < f.size(); ++i_slot) {
        if (i_slot > 0) out += ", ";
        out += to_string(f[i_slot]);
    }
    out += ")";
    return out;
}

}  // namespace General
