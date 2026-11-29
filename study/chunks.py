"""Bytes per chunk tag over smg-ps2 slice packs (blob.c blob_chunk: 16-byte header {SMGS, ver, n}, then n x {tag, size, pad} + payload).
usage: python study/chunks.py <pack.bin>...   -> tag, KB, share; total"""
import struct, sys, collections

def tally(path, acc):
    b = open(path, "rb").read()
    if b[:4] != b"SMGS":
        return
    n = struct.unpack_from("<I", b, 8)[0]
    p = 16
    for _ in range(n):
        if p + 16 > len(b):
            break
        tag, sz = b[p:p + 4].decode("latin1"), struct.unpack_from("<I", b, p + 4)[0]
        acc[tag] += 16 + sz
        p += 16 + sz
    acc['(other)'] += max(0, len(b) - p)

if __name__ == "__main__":
    acc = collections.Counter()
    for f in sys.argv[1:]:
        tally(f, acc)
    tot = sum(acc.values())
    for t, v in acc.most_common():
        print(f"{t:5s} {v / 1024:9.1f} KB {100 * v / tot:5.1f} %")
    print(f"total {tot / 1024:.1f} KB")
