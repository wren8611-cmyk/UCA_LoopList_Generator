#pragma once

#include <map>
#include <string>
#include <vector>

#include "General/Chi.hxx"
#include "General/TwoHadron.hxx"

namespace General {

// Spinor digits of H1', H2', then vector digits of H1', H2'. "0" if there is no digit.
inline std::string spin_str(const TwoHadronSource& source, int i_spin1, int i_spin2) {
    const SpinDigits digits1 = chi_spin_digits(source.h1().chi(), i_spin1);
    const SpinDigits digits2 = chi_spin_digits(source.h2().chi(), i_spin2);
    const std::string out = digits1.spinor + digits2.spinor + digits1.vector + digits2.vector;
    return out.empty() ? "0" : out;
}

// Directory level between opath and loop.<uca_name>.lst. opath corresponds to the directory that hadron_force reads as ./loop.lst.
inline const std::string two_hadron_dir_name = "loop.2b_______.lst";

// opath + "/" + two_hadron_dir_name + "/loop." + uca_name + ".lst"
inline std::string channel_dir(const std::string& opath, const Channel& channel) {
    return opath + "/" + two_hadron_dir_name + "/loop." + channel.uca_name() + ".lst";
}

// channel_dir + "/spinor_rela/perm_full/loop_lst." + spin_str
inline std::string list_path(const std::string& opath, const Channel& channel, int i_spin1, int i_spin2) {
    return channel_dir(opath, channel) + "/spinor_rela/perm_full/loop_lst." + spin_str(channel.source(), i_spin1, i_spin2);
}

// Each path that occurs more than once, once, in lexicographic order.
inline std::vector<std::string> duplicate_paths(const std::vector<std::string>& paths) {
    std::map<std::string, int> n_occurrences_by_path;
    for (const std::string& path : paths) ++n_occurrences_by_path[path];
    std::vector<std::string> out;
    for (const auto& path_count : n_occurrences_by_path)
        if (path_count.second > 1) out.push_back(path_count.first);
    return out;
}

}  // namespace General
