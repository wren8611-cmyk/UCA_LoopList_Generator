# Prototype of the "table form" of the General rule, to be checked against
#  (1) the 6 hand-typed tables, (2) element counts of the existing channels, (3) the tex note's tables and counts.
import itertools, math, re, sys
from collections import defaultdict

# ---- gamma tables (copied from include/Core/Invariants.hxx) ----
igm = [[0,1,2,3],[3,2,1,0],[3,2,1,0],[2,3,0,1],[0,1,2,3],[2,3,0,1],[1,0,3,2],[1,0,3,2]]
zgm = [[1,1,1,1],[-1j,-1j,1j,1j],[-1,1,1,-1],[-1j,1j,1j,-1j],[1,1,-1,-1],[-1,-1,-1,-1],[1,-1,1,-1],[1,-1,1,-1]]
CG5 = 6
def eps(i,j,k):
    if len({i,j,k}) < 3: return 0
    return 1 if (i,j,k) in ((0,1,2),(1,2,0),(2,0,1)) else -1
def sgn(p):
    s, seen = 1, [False]*len(p)
    for i in range(len(p)):
        if seen[i]: continue
        j, n = i, 0
        while not seen[j]: seen[j] = True; j = p[j]; n += 1
        if n % 2 == 0: s = -s
    return s

# ---- block formulas: rows (coef, sigma), sigma[i] = sink position contracted with source argument i ----
r6 = math.sqrt(6.0)
BLOCK = {
  "proton": [(0.5,(0,1,2)), (-0.5,(2,1,0))],
  "lambda": [(1/r6,(0,1,2)), (1/r6,(1,2,0)), (-2/r6,(2,0,1))],
}
def canon(sig):               # the sink factor eps*(C g5) is symmetric under sink positions 0 <-> 1
    sw = tuple({0:1,1:0,2:2}[x] for x in sig)
    return min(sig, sw)
def n_h_baryon(f, terms, block):
    op = defaultdict(float)
    for c, g in terms:
        for sig in itertools.permutations(range(3)):
            if all(g[sig[i]] == f[i] for i in range(3)): op[canon(sig)] += c*sgn(sig)
    bl = defaultdict(float)
    for c, sig in BLOCK[block]: bl[canon(sig)] += c
    keys = {k for k in set(op)|set(bl) if abs(op[k])>1e-12 or abs(bl[k])>1e-12}
    ratios = {round(bl[k]/op[k], 12) if abs(op[k])>1e-12 else None for k in keys}
    if len(ratios) != 1 or None in ratios: raise ValueError(f"block not proportional: {dict(op)} vs {dict(bl)}")
    return ratios.pop()

class Hadron:
    def __init__(s, name, kind, f, terms, block=None, gam=None, spins=None):
        s.name, s.kind, s.f, s.terms, s.block, s.gam = name, kind, tuple(f), [(c,tuple(g)) for c,g in terms], block, gam
        s.spins = spins if spins is not None else ([0,1,2,3] if kind=="B" else [gam] if gam==5 else [1,2,3])
        s.n = n_h_baryon(s.f, s.terms, block) if kind=="B" else 1.0
        s.nG = sum(1 for p in itertools.permutations(range(len(f))) if all(s.f[p[i]]==s.f[i] for i in range(len(f))))
    def chi_nonzeros(s, spin):    # nonzero components of chi [(y tuple, value)]
        out = []
        if s.kind == "B":
            for a in itertools.permutations(range(3)):
                for b0 in range(4):
                    out.append(((a[0]+3*b0, a[1]+3*igm[CG5][b0], a[2]+3*spin), eps(*a)*zgm[CG5][b0]))
        else:
            for a in range(3):
                for b0 in range(4):
                    out.append(((a+3*b0, a+3*igm[spin][b0]), zgm[spin][b0]))
        return out

def perm_table(snk, src):
    f = snk[0].f + snk[1].f
    kappa = 1.0/(snk[0].n*snk[0].nG*snk[1].n*snk[1].nG)
    rows, W = [], []
    for c0,g0 in src[0].terms:
        for c1,g1 in src[1].terms:
            g, c = g0+g1, c0*c1
            Ps = [P for P in itertools.permutations(range(len(f))) if all(f[P[j]]==g[j] for j in range(len(f)))]
            if Ps: W.append((c*sgn(min(Ps)), min(Ps)))
            rows += [(P, kappa*c*sgn(P)) for P in Ps]
    return rows, W, kappa

def looplist(rows, src, S):
    C = defaultdict(complex)
    v0, v1 = src[0].chi_nonzeros(S[0]), src[1].chi_nonzeros(S[1])
    nq = len(rows[0][0]) if rows else 0
    for y0,a in v0:
        for y1,b in v1:
            y = y0+y1
            for P,val in rows:
                xi = [0]*nq
                for j in range(nq): xi[P[j]] = y[j]
                C[tuple(xi)] += val*a*b
    return {k:v for k,v in C.items() if abs(v) >= 1e-12}

u,d,c,cb,db = "u","d","c","cbar","dbar"
Proton  = Hadron("Proton","B",(u,d,u),[(1,(u,d,u))],"proton")
Neutron = Hadron("Neutron","B",(d,u,d),[(-1,(d,u,d))],"proton")      # n = I_- p = -[dud]
LambdaC = Hadron("LambdaC","B",(c,d,u),[(1/r6,(c,d,u)),(1/r6,(u,c,d)),(-2/r6,(d,u,c))],"lambda")
SigCpp  = Hadron("SigmaCpp","B",(u,c,u),[(1,(u,c,u))],"proton")
SigCp   = Hadron("SigmaCp","B",(u,c,d),[(1/math.sqrt(2),(u,c,d)),(1/math.sqrt(2),(d,c,u))],"proton")
DM      = Hadron("DM","M",(d,cb),[(1,(d,cb))],gam=5)
Dbar0   = Hadron("Dbar0","M",(u,cb),[(1,(u,cb))],gam=5)
DstM    = Hadron("DstarM","M",(d,cb),[(1,(d,cb))],gam=1)
Dstbar0 = Hadron("Dstarbar0","M",(u,cb),[(1,(u,cb))],gam=1)
rho     = Hadron("rho","M",(u,db),[(1,(u,db))],gam=1)
pi      = Hadron("pi","M",(u,db),[(1,(u,db))],gam=5)
Jpsi    = Hadron("Jpsi","M",(c,cb),[(1,(c,cb))],gam=1)

print("== n_h computed from block formulas ==")
for h in (Proton,Neutron,LambdaC,SigCpp,SigCp): print(f"  {h.name:9s} n_h={h.n:+.6f}  |G_h|={h.nG}")

# ---- (1) the 6 hand-typed tables ----
txt = open(sys.argv[1]).read(); hand = {}
for m in re.finditer(r"const std::vector<Permutation>\s+(\w+)\s*=\s*\{(.*?)\n\};", txt, re.S):
    hand[m.group(1)] = {tuple(int(x) for x in r[0].split(",")): float(r[1]) for r in re.findall(r"\{\s*\{([^}]*)\}\s*,\s*([+-]?[0-9.]+)\s*\}", m.group(2))}
cases = {"perms_ProtonProton_ProtonProton":((Proton,Proton),(Proton,Proton)), "perms_ProtonNeutron_ProtonNeutron":((Proton,Neutron),(Proton,Neutron)),
         "perms_rhorho_rhorho":((rho,rho),(rho,rho)), "perms_Jpsipi_Jpsipi":((Jpsi,pi),(Jpsi,pi)),
         "perms_protDm_protDm":((Proton,DM),(Proton,DM)), "perms_neuDbz_protDm":((Neutron,Dbar0),(Proton,DM))}
print("== (1) generated table vs hand-typed table ==")
for name,(snk,src) in cases.items():
    rows,W,kap = perm_table(snk,src); gen = dict(rows)
    same = gen.keys()==hand[name].keys() and all(abs(gen[k]-hand[name][k])<1e-12 for k in gen)
    print(f"  {name:36s} rows={len(rows):2d} kappa={kap:+.3f} identical={same}")

# ---- (2) element counts of the existing channels ----
print("== (2) existing channels: sample coefficients and nentries ==")
rows,_,_ = perm_table((Proton,DM),(Proton,DM)); L = looplist(rows,(Proton,DM),(0,5))
print("  ProtonDM S=(0,5): nentries =", len(L), " C(2,6,1,3,0) =", L.get((2,6,1,3,0)), " C(5,6,1,0,0) =", L.get((5,6,1,0,0)), " C(4,6,2,0,0) =", L.get((4,6,2,0,0)))
def counts(snk,src):
    rows,_,_ = perm_table(snk,src); out = {}
    for s0 in src[0].spins:
        for s1 in src[1].spins: out[(s0,s1)] = len(looplist(rows,src,(s0,s1)))
    return out
for label,snk,src in (("NeutronDbar0<-ProtonDM",(Neutron,Dbar0),(Proton,DM)),("rhorho",(rho,rho),(rho,rho)),("Jpsipi",(Jpsi,pi),(Jpsi,pi)),
                      ("pp",(Proton,Proton),(Proton,Proton)),("pn",(Proton,Neutron),(Proton,Neutron))):
    cn = counts(snk,src); print(f"  {label}: files={len(cn)} distinct nentries={sorted(set(cn.values()))}")

# ---- (3) the tex note: W (tab:slots), C (tab:Ccoeff), counts ----
def show(lst): return " ".join(f"{v:+.4f}*{{{''.join(str(x+1) for x in P)}}}" for v,P in lst)
print("== (3) hidden-charm channels: W, C, nonzero counts for alpha'=0 ==")
for label,snkB,snkM,srcB,srcM in (("LD0<-LD0",LambdaC,Dbar0,LambdaC,Dbar0),("LD0<-SppDm",LambdaC,Dbar0,SigCpp,DM),("SppDm<-LD0",SigCpp,DM,LambdaC,Dbar0),
                                  ("SppDm<-SppDm",SigCpp,DM,SigCpp,DM),("SppD0<-SppD0",SigCpp,Dbar0,SigCpp,Dbar0)):
    rows,W,kap = perm_table((snkB,snkM),(srcB,srcM))
    nps = len(looplist(rows,(srcB,srcM),(0,5)))
    srcV = Dstbar0 if srcM is Dbar0 else DstM
    nv = [len(looplist(rows,(srcB,srcV),(0,k))) for k in (1,2,3)]
    print(f"  {label}: kappa={kap:+.3f}\n     W = {show(W)}\n     C = {show(sorted([(v,P) for P,v in rows], key=lambda t:t[1]))}\n     count PS={nps} V(k=1,2,3)={nv}")

# ---- per-S element counts for the proton-neutron channel ----
print("== pn: nentries per S=(s0,s1) ==")
cn = counts((Proton,Neutron),(Proton,Neutron))
for s0 in range(4): print("  s0=%d: " % s0 + " ".join("%5d" % cn[(s0,s1)] for s1 in range(4)))
print("== rhorho: nentries per S ==")
cn = counts((rho,rho),(rho,rho))
for s0 in (1,2,3): print("  s0=%d: " % s0 + " ".join("%4d" % cn[(s0,s1)] for s1 in (1,2,3)))
