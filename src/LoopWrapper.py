#############################################
## UCA LoopList Wrapper                    
## Wren Format -> HALQCD Format            
#############################################

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import os
import numpy as np


# ================= CRC (module scope) =================

CRCPOLY1 = 0x04C11DB7
MASK32 = 0xFFFFFFFF


def makecrctable1() -> list[int]:
    table = [0] * 256
    for i in range(256):
        r = (i << 24) & MASK32
        for _ in range(8):
            if r & 0x80000000:
                r = ((r << 1) ^ CRCPOLY1) & MASK32
            else:
                r = (r << 1) & MASK32
        table[i] = r
    return table


_CRCTABLE1 = makecrctable1()


def crc1(data: bytes | bytearray | memoryview) -> int:
    r = 0xFFFFFFFF
    for b in data:
        idx = ((r >> 24) ^ b) & 0xFF
        r = ((r << 8) & MASK32) ^ _CRCTABLE1[idx]
    return (~r) & MASK32


# ================= Writer header packers =================

def _pack_u32_be(x: int) -> bytes:
    return np.array([int(x)], dtype=">u4").tobytes()


def _pack_u64_be(x: int) -> bytes:
    return np.array([int(x)], dtype=">u8").tobytes()


# ================= Main wrapper class =================

@dataclass(frozen=True)
class LoopListTransformer:
    """
    Original (interleaved) -> New (big-endian) wrapper.

    Original format:
      magic[8]
      int32 nq, nc, nd
      uint64 nentries
      repeat nentries:
          int32 cdidx[nq]
          float64 re
          float64 im

    Output format:
      u32 nq
      u64 nentries
      u32 crcsum_idx
      u32 crcsum_coeff
      u8  idx[nentries*nq]
      coeff_dtype coeff[nentries]   (stored big-endian)
    """
    nq: int
    nc: int
    nd: int
    nentries: int
    cdidx: np.ndarray          # (nentries, nq) integer
    coeff: np.ndarray          # (nentries,) typically complex128
    magic: bytes
    label: str
    src_endian: str            # "<", ">", or "="

    # ---------- load original ----------

    @staticmethod
    def load_original(
        path: str | os.PathLike,
        *,
        endian: str = "<",
        validate: bool = True,
    ) -> "LoopListTransformer":
        p = Path(path)
        with p.open("rb") as f:
            magic = f.read(8)
            if len(magic) != 8:
                raise ValueError("load_original: file too short (magic)")
            if magic[7] != 2:
                raise ValueError(f"load_original: unsupported version (magic[7]={magic[7]})")

            hdr = np.fromfile(f, dtype=np.dtype(endian + "i4"), count=3)
            if hdr.size != 3:
                raise ValueError("load_original: file too short (nq/nc/nd)")
            nq, nc, nd = map(int, hdr)

            cnt = np.fromfile(f, dtype=np.dtype(endian + "u8"), count=1)
            if cnt.size != 1:
                raise ValueError("load_original: file too short (nentries)")
            nentries = int(cnt[0])

            entry_dtype = np.dtype([
                ("cdidx", np.dtype(endian + "i4"), (nq,)),
                ("re",    np.dtype(endian + "f8")),
                ("im",    np.dtype(endian + "f8")),
            ])

            if validate:
                expected = 8 + 12 + 8 + nentries * entry_dtype.itemsize
                actual = p.stat().st_size
                if expected != actual:
                    raise ValueError(
                        f"load_original: size mismatch for endian={endian}: "
                        f"expected {expected}, got {actual}"
                    )

            data = np.fromfile(f, dtype=entry_dtype, count=nentries)
            if data.size != nentries:
                raise ValueError("load_original: file too short (entries)")

            if validate and f.read(1) != b"":
                raise ValueError("load_original: trailing bytes detected")

        cdidx = data["cdidx"].astype(np.int32, copy=False)
        coeff = (data["re"] + 1j * data["im"]).astype(np.complex128, copy=False)

        return LoopListTransformer(
            nq=nq, nc=nc, nd=nd, nentries=nentries,
            cdidx=cdidx, coeff=coeff,
            magic=magic, label=str(p),
            src_endian=endian,
        )

    # ---------- output blocks ----------

    def idx_u8_bytes(self, *, validate: bool = True) -> bytes:
        """
        idx[nentries*nq] as u8, row-major flatten (entry-major, then q).
        """
        flat = np.ascontiguousarray(self.cdidx.reshape(-1))

        if validate:
            if not np.issubdtype(flat.dtype, np.integer):
                raise ValueError(f"idx_u8_bytes: cdidx must be integer, got {flat.dtype}")
            mn = int(flat.min(initial=0))
            mx = int(flat.max(initial=0))
            if mn < 0 or mx > 255:
                raise ValueError(f"idx_u8_bytes: cdidx must fit u8 (0..255). min={mn}, max={mx}")

        return flat.astype(np.uint8, copy=False).tobytes()

    def coeff_be_bytes(self, *, coeff_dtype: str = ">c16") -> bytes:
        """
        coeff[nentries] as big-endian bytes of coeff_dtype.
        Default: >c16 (complex128 big-endian; re/im are float64 big-endian).
        """
        dt = np.dtype(coeff_dtype)
        if dt.itemsize > 1 and dt.byteorder not in (">", "="):
            raise ValueError(f"coeff_be_bytes: coeff_dtype must be big-endian (start with '>'), got {coeff_dtype}")
        arr = np.ascontiguousarray(self.coeff.astype(dt, copy=False))
        return arr.tobytes()

    # ---------- CRCs over exact output bytes ----------

    def output_crcs(
        self,
        *,
        coeff_dtype: str = ">c16",
        validate_idx: bool = True,
    ) -> tuple[int, int]:
        idx_bytes = self.idx_u8_bytes(validate=validate_idx)
        coeff_bytes = self.coeff_be_bytes(coeff_dtype=coeff_dtype)
        return crc1(idx_bytes), crc1(coeff_bytes)

    # ---------- write output format ----------

    def write_wrapped(
        self,
        out_path: str | os.PathLike,
        *,
        coeff_dtype: str = ">c16",
        validate: bool = True,
    ) -> tuple[int, int]:
        """
        Writes:
          u32 nq
          u64 nentries
          u32 crcsum_idx
          u32 crcsum_coeff
          u8  idx[nentries*nq]
          coeff_dtype coeff[nentries]  (big-endian)
        """
        out_path = Path(out_path)

        idx_bytes = self.idx_u8_bytes(validate=validate)
        coeff_bytes = self.coeff_be_bytes(coeff_dtype=coeff_dtype)

        crcsum_idx = crc1(idx_bytes)
        crcsum_coeff = crc1(coeff_bytes)

        with out_path.open("wb") as f:
            f.write(_pack_u32_be(self.nq))
            f.write(_pack_u64_be(self.nentries))
            f.write(_pack_u32_be(crcsum_idx))
            f.write(_pack_u32_be(crcsum_coeff))
            f.write(idx_bytes)
            f.write(coeff_bytes)

        return crcsum_idx, crcsum_coeff