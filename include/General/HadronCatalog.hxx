#pragma once

#include <cmath>

#include "General/Flavor.hxx"
#include "General/Hadron.hxx"

namespace General {

inline const double sqrt3 = std::sqrt(3.0);
inline const double sqrt6 = std::sqrt(6.0);

// Each baryon entry is (name, 5-character abbreviation, slot flavors (f_1, f_2, f_3), n, operator terms).
// n is the prefactor of the sink block:
//   Blk(x; xi'_1, xi'_2, xi'_3) = n * < H(x) fbar_3(xi'_3) fbar_2(xi'_2) fbar_1(xi'_1) >_F
// An operator term { c, {q_1, q_2, q_3} } stands for c * [q_1 q_2 q_3].
// n and the operator terms must refer to the same operator H.
inline const Hadron Proton   = Hadron::baryon("Proton",   "Prot_", {u, d, u}, +0.5, { { +1.0, {u, d, u} } });
inline const Hadron Neutron  = Hadron::baryon("Neutron",  "Neut_", {d, u, d}, -0.5, { { -1.0, {d, u, d} } });
inline const Hadron LambdaC  = Hadron::baryon("LambdaC",  "LambC", {c, d, u}, +1.0,
                                              { { +1.0/sqrt6, {c, d, u} }, { +1.0/sqrt6, {u, c, d} }, { -2.0/sqrt6, {d, u, c} } });
inline const Hadron SigmaCPP = Hadron::baryon("SigmaCPP", "SgCPP", {u, c, u}, -0.5, { { -1.0, {u, c, u} } });

// Baryons with a vector index k (C*gamma_k in the place of C*gamma_5); entries as above, with
// [q_1 q_2 q_3]^k in the place of [q_1 q_2 q_3]. SigmaCSPP = Sigma_c^{*++}.
inline const Hadron SigmaCSPP = Hadron::baryon_dec("SigmaCSPP", "ScSPP", {u, u, c}, +0.5,
                                                   { { +1.0/sqrt3, {u, u, c} }, { +2.0/sqrt3, {u, c, u} } });

// Each meson entry is (name, 5-character abbreviation, slot flavors (f_1, f_2) = (quark, antiquark), n),
// where f_2 is the antiquark of the quark flavor fhat_2. n is the prefactor of the sink block:
//   Blk(x; xi'_1, xi'_2) = n * < H(x) fbar_1(xi'_1) fhat_2(xi'_2) >_F
inline const Hadron DM        = Hadron::meson_ps ("DM",        "DM___", {d, cbar}, +1.0);
inline const Hadron Dbar0     = Hadron::meson_ps ("Dbar0",     "DbarZ", {u, cbar}, +1.0);
inline const Hadron DstarM    = Hadron::meson_vec("DstarM",    "DstM_", {d, cbar}, +1.0);
inline const Hadron Dstarbar0 = Hadron::meson_vec("Dstarbar0", "DstbZ", {u, cbar}, +1.0);
inline const Hadron rho       = Hadron::meson_vec("rho",       "Rho__", {u, dbar}, +1.0);
inline const Hadron pi        = Hadron::meson_ps ("pi",        "PiP__", {u, dbar}, +1.0);
inline const Hadron EtaC      = Hadron::meson_ps ("EtaC",      "EtaC_", {c, cbar}, +1.0);
inline const Hadron Jpsi      = Hadron::meson_vec("Jpsi",      "Jpsi_", {c, cbar}, +1.0);
// BP = B^+, BZ = B^0. The name B0 is a macro of termios.h.
inline const Hadron BP        = Hadron::meson_ps ("BP",        "BP___", {u, bbar}, +1.0);
inline const Hadron BZ        = Hadron::meson_ps ("BZ",        "BZ___", {d, bbar}, +1.0);
inline const Hadron BstarP    = Hadron::meson_vec("BstarP",    "BstP_", {u, bbar}, +1.0);
inline const Hadron BstarZ    = Hadron::meson_vec("BstarZ",    "BstZ_", {d, bbar}, +1.0);
inline const Hadron EtaB      = Hadron::meson_ps ("EtaB",      "EtaB_", {b, bbar}, +1.0);
inline const Hadron Upsilon   = Hadron::meson_vec("Upsilon",   "Upsil", {b, bbar}, +1.0);

}  // namespace General
