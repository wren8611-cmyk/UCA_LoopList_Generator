#pragma once

#include <algorithm>
#include <stdexcept>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "Core/LoopList.hxx"
#include "Core/Permutation.hxx"
#include "General/BuildLoopList.hxx"
#include "General/Chi.hxx"
#include "General/Flavor.hxx"
#include "General/HalFormat.hxx"
#include "General/Ordering.hxx"
#include "General/Perms.hxx"
#include "General/TwoHadron.hxx"
#include "General/WTensor.hxx"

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

struct GenerateOptions { bool overwrite = false; std::string revision = "unknown"; };
struct SpinFileRecord  { int i_spin1; int i_spin2; std::string path; std::size_t n_entries; BuildStats stats; HalCrc crc; };
struct ChannelReport   { std::string uca_name; std::vector<SpinFileRecord> files; };

// Writes one loop list per (i_spin1, i_spin2) and then channel_dir + "/info.txt".
// Unless options.overwrite, every target path is checked before anything is created,
// so an existing target leaves the output directory unchanged.
// With options.overwrite, an existing info.txt is removed before the first list file is written.
inline ChannelReport generate_looplist(const Channel& channel, const std::string& opath, const GenerateOptions& options,
                                       std::ostream& log) {
    // make_W assumes every operator term is a rearrangement of the slots; a term that is not gives no row.
    channel.validate();
    const auto fmt = [](double x) {
        char work_buf[32];
        std::snprintf(work_buf, sizeof(work_buf), "%.17g", x);
        return std::string(work_buf);
    };
    const auto fmt_opt = [&fmt](const std::optional<double>& x) { return x ? fmt(*x) : std::string("none"); };
    const auto hex8 = [](std::uint32_t x) {
        char work_buf[16];
        std::snprintf(work_buf, sizeof(work_buf), "%08X", static_cast<unsigned>(x));
        return std::string(work_buf);
    };

    const TwoHadronSink& sink = channel.sink();
    const TwoHadronSource& source = channel.source();
    const std::string name = channel.uca_name();
    const std::string prefix = "[" + name + "] ";
    const std::vector<Flavor> slots = sink.slots();

    log << prefix << "sink " << sink.h1().name() << " " << sink.h2().name() << ": f = " << to_string(slots)
        << ", n_H1 = " << fmt(sink.h1().n()) << ", n_H2 = " << fmt(sink.h2().n()) << ", size_G_H1 = "
        << sink.h1().size_G() << ", size_G_H2 = " << sink.h2().size_G() << ", kappa = " << fmt(sink.kappa()) << "\n";
    const std::vector<OperatorTerm> terms = source.terms();
    for (std::size_t i_term = 0; i_term < terms.size(); ++i_term)
        log << prefix << "source " << source.h1().name() << " " << source.h2().name() << " term " << i_term
            << ": c = " << fmt(terms[i_term].coef_) << ", q = " << to_string(terms[i_term].flavors_) << "\n";
    const WTensor W = make_W(sink, source);
    log << prefix << "W = " << to_string(W) << "\n";
    const std::vector<Permutation> perms = make_perms(W, sink);
    const std::size_t size_G = enumerate_G(slots).size();
    log << prefix << "perm rows per source term:";
    for (const OperatorTerm& term : terms)
        log << " " << (matching_orderings(slots, term.flavors_).empty() ? std::size_t(0) : size_G);
    log << " (total " << perms.size() << ")\n";

    if (perms.empty()) {
        std::string text = "generate_looplist: " + name + ": the permutation table is empty; sink flavors f = " +
                           to_string(slots) + ", source term flavors q =";
        for (const OperatorTerm& term : terms) text += " " + to_string(term.flavors_);
        throw std::invalid_argument(text);
    }

    const std::string dir = channel_dir(opath, channel);
    const std::string path_info = dir + "/info.txt";
    std::vector<std::string> paths_target;
    for (int i_spin1 = 0; i_spin1 < source.n_spin1(); ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < source.n_spin2(); ++i_spin2)
            paths_target.push_back(list_path(opath, channel, i_spin1, i_spin2));
    const std::vector<std::string> paths_duplicate = duplicate_paths(paths_target);
    if (!paths_duplicate.empty()) {
        std::string text = "generate_looplist: " + name + ": several source spin pairs map to one list file:";
        for (const std::string& path_duplicate : paths_duplicate) {
            text += " " + path_duplicate + " <-";
            for (int i_spin1 = 0; i_spin1 < source.n_spin1(); ++i_spin1)
                for (int i_spin2 = 0; i_spin2 < source.n_spin2(); ++i_spin2)
                    if (list_path(opath, channel, i_spin1, i_spin2) == path_duplicate)
                        text += " (" + chi_spin_text(source.h1().chi(), i_spin1) + ", " +
                                chi_spin_text(source.h2().chi(), i_spin2) + ")";
            text += ";";
        }
        throw std::invalid_argument(text);
    }
    paths_target.push_back(path_info);
    if (!options.overwrite) {
        std::string existing;
        for (const std::string& path : paths_target)
            if (std::filesystem::exists(path)) existing += (existing.empty() ? "" : ", ") + path;
        if (!existing.empty())
            throw std::runtime_error("generate_looplist: " + name +
                                     ": output files exist and overwrite is not set: " + existing);
    }
    // An info.txt present in the directory must describe every list file beside it.
    if (options.overwrite && std::filesystem::exists(path_info)) {
        std::filesystem::remove(path_info);
        log << prefix << "removed " << path_info << "\n";
    }

    std::filesystem::create_directories(dir + "/spinor_rela/perm_full");
    ChannelReport out{name, {}};
    for (int i_spin1 = 0; i_spin1 < source.n_spin1(); ++i_spin1)
        for (int i_spin2 = 0; i_spin2 < source.n_spin2(); ++i_spin2) {
            BuildResult built = build_looplist(perms, source, i_spin1, i_spin2);
            built.list.validate();
            built.list.sort_by_idx_reverse_lex();
            const std::string path = list_path(opath, channel, i_spin1, i_spin2);
            const HalCrc crc = save_hal(built.list, path);
            out.files.push_back(SpinFileRecord{i_spin1, i_spin2, path, built.list.size(), built.stats, crc});
            log << prefix << "wrote " << path << ": n_entries = " << built.list.size() << ", n_dropped = "
                << built.stats.n_dropped << ", max_abs_dropped = " << fmt_opt(built.stats.max_abs_dropped)
                << ", min_abs_kept = " << fmt_opt(built.stats.min_abs_kept) << "\n";
        }

    std::ostringstream info;
    info << "list_form = full\n";
    info << "uca_name = " << name << "\n";
    info << "sink = " << sink.h1().name() << " " << sink.h2().name() << "\n";
    info << "source = " << source.h1().name() << " " << source.h2().name() << "\n";
    info << "slots = " << to_string(slots) << "\n";
    info << "n_H1 = " << fmt(sink.h1().n()) << "\n";
    info << "n_H2 = " << fmt(sink.h2().n()) << "\n";
    info << "size_G_H1 = " << sink.h1().size_G() << "\n";
    info << "size_G_H2 = " << sink.h2().size_G() << "\n";
    info << "kappa = " << fmt(sink.kappa()) << "\n";
    for (const OperatorTerm& term : terms)
        info << "source_term = c=" << fmt(term.coef_) << " q=" << to_string(term.flavors_) << "\n";
    info << "W = " << to_string(W) << "\n";
    for (const Permutation& perm : perms) {
        info << "perm = idx=(";
        for (std::size_t j_slot = 0; j_slot < perm.idx.size(); ++j_slot)
            info << (j_slot > 0 ? ", " : "") << perm.idx[j_slot];
        info << ") value=" << fmt(perm.value) << "\n";
    }
    for (const SpinFileRecord& record : out.files)
        info << "file = " << std::filesystem::path(record.path).filename().string() << " "
             << chi_spin_text(source.h1().chi(), record.i_spin1) << " " << chi_spin_text(source.h2().chi(), record.i_spin2)
             << " n_entries=" << record.n_entries << " n_dropped=" << record.stats.n_dropped
             << " max_abs_dropped=" << fmt_opt(record.stats.max_abs_dropped)
             << " min_abs_kept=" << fmt_opt(record.stats.min_abs_kept) << " crc_idx=" << hex8(record.crc.idx)
             << " crc_coeff=" << hex8(record.crc.coeff) << "\n";
    info << "revision = " << options.revision << "\n";
    info << "compiler = " << __VERSION__ << "\n";
    const std::time_t now = std::time(nullptr);
    char created[64];
    std::strftime(created, sizeof(created), "%Y-%m-%dT%H:%M:%S%z", std::localtime(&now));
    info << "created = " << created << "\n";

    // info.txt exists only in complete form: it is written to path_info + ".tmp" and renamed.
    const std::string path_info_tmp = path_info + ".tmp";
    {
        std::ofstream os(path_info_tmp, std::ios::trunc);
        if (!os) throw std::runtime_error("generate_looplist: cannot open " + path_info_tmp);
        os << info.str();
        os.close();
        if (!os) throw std::runtime_error("generate_looplist: writing " + path_info_tmp + " failed");
    }
    std::filesystem::rename(path_info_tmp, path_info);
    return out;
}

}  // namespace General
