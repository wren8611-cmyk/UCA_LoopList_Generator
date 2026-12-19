# For the hadron_force files whose entry count is smaller than the prototype's: ratio of coefficients at the same index.
import sys, os, struct, itertools, math
from collections import defaultdict, Counter
_src = open(sys.argv[1]).read().split("\n")
_cut = next(i for i, line in enumerate(_src) if "sys.argv[1]" in line)
exec("\n".join(_src[:_cut]))
def read_hal(path):
    raw = open(path, "rb").read()
    nq, n, crc_i, crc_c = struct.unpack_from(">IQII", raw, 0)
    return {tuple(raw[20+nq*k:20+nq*(k+1)]): complex(*struct.unpack_from(">dd", raw, 20+nq*n+16*k)) for k in range(n)}
Jpsi_ = Hadron("Jpsi","M",(c,cb),[(1,(c,cb))],gam=1)
for label, name, snk, srcH, dmap in (
    ("ProtonNeutron", "loop.Prot__Neut__Prot__Neut_.lst", (Proton, Neutron), (Proton, Neutron), lambda g: (int(g[0]), int(g[1]))),
    ("ProtonJpsi",    "loop.ProtJpsi_ProtJpsi.lst",       (Proton, Jpsi_),   (Proton, Jpsi_),   lambda g: (int(g[0]), int(g[1])+1))):
    rows, _, kappa = perm_table(snk, srcH)
    d = os.path.join(sys.argv[2], name, "spinor_rela", "perm_full")
    ratios, nmiss, ntot = Counter(), 0, 0
    order = Counter()
    for fn in sorted(os.listdir(d)):
        hal = read_hal(os.path.join(d, fn)); new = looplist(rows, srcH, dmap(fn.split(".")[-1]))
        for idx, v in hal.items():
            ntot += 1
            if idx not in new: nmiss += 1; continue
            r = v / new[idx]; ratios[(round(r.real, 9), round(r.imag, 9))] += 1
            order[(idx[0] < idx[2])] += 1
    print("%-14s entries=%d  not in new list=%d  ratio hf/new at the same index: %s   idx[0]<idx[2]: %s" % (label, ntot, nmiss, dict(ratios), dict(order)))
