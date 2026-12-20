#pragma once

#include <algorithm>
#include <stdexcept>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

#include "Core/LoopList.hxx"
#include "General/Chi.hxx"

namespace General {

struct HalCrc { std::uint32_t idx; std::uint32_t coeff; };

inline const std::array<std::uint32_t, 256>& crc1_table() {
    static const std::array<std::uint32_t, 256> table = [] {
        std::array<std::uint32_t, 256> out{};
        for (std::uint32_t i_byte = 0; i_byte < 256; ++i_byte) {
            std::uint32_t r = i_byte << 24;
            for (int i_bit = 0; i_bit < 8; ++i_bit) r = (r & 0x80000000u) ? ((r << 1) ^ 0x04C11DB7u) : (r << 1);
            out[i_byte] = r;
        }
        return out;
    }();
    return table;
}

// Polynomial 0x04C11DB7, initial value 0xFFFFFFFF, most significant bit first, all bits inverted at the end.
inline std::uint32_t crc1(const unsigned char* data, std::size_t n) {
    const std::array<std::uint32_t, 256>& table = crc1_table();
    std::uint32_t r = 0xFFFFFFFFu;
    for (std::size_t i_byte = 0; i_byte < n; ++i_byte) r = (r << 8) ^ table[((r >> 24) ^ data[i_byte]) & 0xFFu];
    return ~r;
}

// The byte image does not depend on the byte order of the host: integers are split with shifts,
// doubles go through their 64-bit pattern.
inline void hal_put_be(std::vector<unsigned char>& out, std::uint64_t value, int n_byte) {
    for (int i_byte = n_byte - 1; i_byte >= 0; --i_byte) out.push_back(static_cast<unsigned char>(value >> (8 * i_byte)));
}

inline std::uint64_t hal_get_be(const unsigned char* data, int n_byte) {
    std::uint64_t value = 0;
    for (int i_byte = 0; i_byte < n_byte; ++i_byte) value = (value << 8) | data[i_byte];
    return value;
}

inline std::uint64_t hal_double_bits(double x) {
    static_assert(sizeof(double) == sizeof(std::uint64_t), "double must be 64 bits");
    std::uint64_t bits;
    std::memcpy(&bits, &x, sizeof(bits));
    return bits;
}

inline double hal_bits_double(std::uint64_t bits) {
    double x;
    std::memcpy(&x, &bits, sizeof(x));
    return x;
}

// File image: u32 nq, u64 nentries, u32 crc of the index bytes, u32 crc of the coefficient bytes,
// u8 idx[nentries*nq] (entry by entry), then (re, im) as IEEE-754 doubles for each entry. All big-endian.
// Each packed index is stored in one byte; validate() bounds it by nc*nd.
inline std::vector<unsigned char> hal_bytes(const LoopList& list, HalCrc* crc = nullptr) {
    list.validate();
    const std::size_t nq = static_cast<std::size_t>(list.nq());
    const std::size_t n_entry = list.size();

    std::vector<unsigned char> idx_bytes;
    idx_bytes.reserve(n_entry * nq);
    std::vector<unsigned char> coeff_bytes;
    coeff_bytes.reserve(n_entry * 16);
    for (std::size_t k_elem = 0; k_elem < n_entry; ++k_elem) {
        const std::vector<int>& cd = list.idx(k_elem);
        for (std::size_t i_q = 0; i_q < nq; ++i_q) idx_bytes.push_back(static_cast<unsigned char>(cd[i_q]));
        const dcomplex value = list.value(k_elem);
        hal_put_be(coeff_bytes, hal_double_bits(value.real()), 8);
        hal_put_be(coeff_bytes, hal_double_bits(value.imag()), 8);
    }
    const HalCrc sums{ crc1(idx_bytes.data(), idx_bytes.size()), crc1(coeff_bytes.data(), coeff_bytes.size()) };
    if (crc != nullptr) *crc = sums;

    std::vector<unsigned char> out;
    out.reserve(20 + idx_bytes.size() + coeff_bytes.size());
    hal_put_be(out, nq, 4);
    hal_put_be(out, n_entry, 8);
    hal_put_be(out, sums.idx, 4);
    hal_put_be(out, sums.coeff, 4);
    out.insert(out.end(), idx_bytes.begin(), idx_bytes.end());
    out.insert(out.end(), coeff_bytes.begin(), coeff_bytes.end());
    return out;
}

// Writes path + ".tmp" and renames it to path. Throws std::runtime_error with the path if writing fails.
// The directory of path must exist.
inline HalCrc save_hal(const LoopList& list, const std::string& path) {
    HalCrc crc{};
    const std::vector<unsigned char> bytes = hal_bytes(list, &crc);
    const std::string path_tmp = path + ".tmp";
    {
        std::ofstream os(path_tmp, std::ios::binary | std::ios::trunc);
        if (!os) throw std::runtime_error("save_hal: cannot open " + path_tmp);
        os.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        os.close();
        if (!os) throw std::runtime_error("save_hal: writing " + std::to_string(bytes.size()) + " bytes to " + path_tmp + " failed");
    }
    std::error_code ec;
    std::filesystem::rename(path_tmp, path, ec);
    if (ec) throw std::runtime_error("save_hal: renaming " + path_tmp + " to " + path + " failed: " + ec.message());
    return crc;
}

// Returns LoopList(nq, General::nc, General::nd). Throws std::runtime_error with the path if the file cannot be
// opened or read, is shorter than the 20-byte header, or its size or one of the two checksums disagrees with the
// header (the message gives the expected and found values). LoopList::validate() throws std::invalid_argument if
// the header nq, converted to int, is not positive, and std::out_of_range if a stored packed index is >= nc * nd.
inline LoopList load_hal(const std::string& path) {
    std::ifstream is(path, std::ios::binary);
    if (!is) throw std::runtime_error("load_hal: cannot open " + path);
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(is)), std::istreambuf_iterator<char>());
    if (is.bad()) throw std::runtime_error("load_hal: reading " + path + " failed");

    if (bytes.size() < 20)
        throw std::runtime_error("load_hal: " + path + ": file size " + std::to_string(bytes.size()) +
                                 " bytes is shorter than the 20-byte header");
    const std::uint64_t nq = hal_get_be(bytes.data(), 4);
    const std::uint64_t n_entry = hal_get_be(bytes.data() + 4, 8);
    const std::uint32_t crc_idx_header = static_cast<std::uint32_t>(hal_get_be(bytes.data() + 12, 4));
    const std::uint32_t crc_coeff_header = static_cast<std::uint32_t>(hal_get_be(bytes.data() + 16, 4));

    // Compared by division so that a corrupted nentries cannot overflow the expected size.
    const std::uint64_t n_body = bytes.size() - 20;
    if (n_body % (nq + 16) != 0 || n_body / (nq + 16) != n_entry)
        throw std::runtime_error("load_hal: " + path + ": header nq=" + std::to_string(nq) + " nentries=" +
                                 std::to_string(n_entry) + " expects 20 + (nq + 16) * nentries = " +
                                 std::to_string(20 + (nq + 16) * n_entry) + " bytes, found " +
                                 std::to_string(bytes.size()) + " bytes");

    const unsigned char* idx_begin = bytes.data() + 20;
    const unsigned char* coeff_begin = idx_begin + nq * n_entry;
    const std::uint32_t crc_idx_found = crc1(idx_begin, nq * n_entry);
    const std::uint32_t crc_coeff_found = crc1(coeff_begin, 16 * n_entry);
    const auto hex = [](std::uint32_t value) {
        char text[11];
        std::snprintf(text, sizeof(text), "0x%08X", static_cast<unsigned>(value));
        return std::string(text);
    };
    if (crc_idx_found != crc_idx_header)
        throw std::runtime_error("load_hal: " + path + ": index checksum in header " + hex(crc_idx_header) +
                                 ", computed " + hex(crc_idx_found));
    if (crc_coeff_found != crc_coeff_header)
        throw std::runtime_error("load_hal: " + path + ": coefficient checksum in header " + hex(crc_coeff_header) +
                                 ", computed " + hex(crc_coeff_found));

    LoopList out(static_cast<int>(nq), nc, nd);
    out.reserve(static_cast<std::size_t>(n_entry));
    std::vector<int> work_cd(static_cast<std::size_t>(nq));
    for (std::size_t k_elem = 0; k_elem < n_entry; ++k_elem) {
        for (std::size_t i_q = 0; i_q < nq; ++i_q) work_cd[i_q] = idx_begin[k_elem * nq + i_q];
        const double re = hal_bits_double(hal_get_be(coeff_begin + 16 * k_elem, 8));
        const double im = hal_bits_double(hal_get_be(coeff_begin + 16 * k_elem + 8, 8));
        out.push_back(work_cd, dcomplex(re, im));
    }
    out.validate();
    return out;
}

}  // namespace General
