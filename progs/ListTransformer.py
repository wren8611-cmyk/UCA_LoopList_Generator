import os
import sys
import LoopWrapper as lwrap

OUTPUT_DIR = "uca_lst.hal"

def ListTransform(inpath):
    fname = os.path.basename(inpath)
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    outpath = os.path.join(OUTPUT_DIR, f"{fname}.hal.transformed")

    w = lwrap.LoopListTransformer.load_original(inpath, endian="=", validate=True)
    crci, crcc = w.write_wrapped(outpath, coeff_dtype=">c16", validate=True)

    print("===== Loop List Transformation =====")
    print("input  FILE >    ", inpath)
    print("output FILE >    ", outpath)
    print(f"crcsum idx  : 0x{crci:08X}")
    print(f"crcsum coef : 0x{crcc:08X}")
    print("====================================")
    print()

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python script.py <file1> <file2> ...")
        sys.exit(1)

    for fname in sys.argv[1:]:
        ListTransform(fname)