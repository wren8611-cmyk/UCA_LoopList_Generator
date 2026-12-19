# Compare the loop lists of the prototype (general rule) with the files written by the existing gen_lst.
# usage: python3 compare_legacy.py <proto_general_rule.py> <uca_lst dir>
import sys, os, struct, itertools, math
from collections import defaultdict
_src = open(sys.argv[1]).read().split("\n")
_cut = next(i for i, line in enumerate(_src) if "sys.argv[1]" in line)
exec("\n".join(_src[:_cut]))          # helper functions and hadron definitions only

def read_legacy(path):
    with open(path, "rb") as f: raw = f.read()
    assert raw[:8] == b"LOOPLST\x02", raw[:8]
    nq, nc, nd = struct.unpack_from("<iii", raw, 8)
    (n,) = struct.unpack_from("<Q", raw, 20)
    out, off = {}, 28
    for _ in range(n):
        idx = struct.unpack_from("<%di" % nq, raw, off); off += 4*nq
        re, im = struct.unpack_from("<dd", raw, off); off += 16
        assert idx not in out
        out[idx] = complex(re, im)
    assert off == len(raw)
    return out

_cases = [("lst_ProtonDM_ProtonDM",                (Proton, DM),       (Proton, DM)),
          ("lst_NeutronDbar0_ProtonDM",            (Neutron, Dbar0),   (Proton, DM)),
          ("lst_rhorho_rhorho",                    (rho, rho),         (rho, rho)),
          ("lst_Jpsipi_Jpsipi",                    (Jpsi, pi),         (Jpsi, pi)),
          ("lst_ProtonProton__ProtonProton_",      (Proton, Proton),   (Proton, Proton)),
          ("lst_ProtonNeutron_ProtonNeutron",      (Proton, Neutron),  (Proton, Neutron))]
_nfile = _nok = 0
for _stem, _snk, _srcH in _cases:
    _rows, _, _kappa = perm_table(_snk, _srcH)
    _res = []
    for _s0 in _srcH[0].spins:
        for _s1 in _srcH[1].spins:
            _path = os.path.join(sys.argv[2], "%s.%d%d" % (_stem, _s0, _s1))
            _leg = read_legacy(_path)
            _new = looplist(_rows, _srcH, (_s0, _s1))
            _same_keys = set(_leg) == set(_new)
            _maxdiff = max((abs(_leg[k] - _new[k]) for k in _leg if k in _new), default=0.0)
            _ok = _same_keys and _maxdiff < 1e-12
            _nfile += 1; _nok += _ok
            _res.append((_s0, _s1, len(_leg), len(_new), _same_keys, _maxdiff, _ok))
    print("%-34s kappa=%+.3f files=%2d identical=%2d  nentries(legacy)=%s" % (
        _stem, _kappa, len(_res), sum(r[6] for r in _res), sorted(set(r[2] for r in _res))))
    for r in _res:
        if not r[6]: print("   MISMATCH S=(%d,%d) legacy=%d new=%d same_keys=%s maxdiff=%g" % r[:6])
print("files compared: %d   identical (same index sets, |diff|<1e-12): %d" % (_nfile, _nok))
print("files in dir: %d" % len(os.listdir(sys.argv[2])))
