# SPDX-License-Identifier: GPL-3.0-only
"""KZ: the Kursaal sketch for Vibe (D-199): LZ77 over palette indices, Huffman coded (as DEFLATE: lengths and literals
one alphabet, distances another; codes canonical, bits LSB first, each code MSB first). decode() is vibe.c's algorithm."""
import heapq
from collections import defaultdict

LBASE = [3, 4, 5, 6, 7, 8, 10, 12, 16, 20, 28, 36, 52, 68, 100, 132]
LBITS = [0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 7]
DBASE, DBITS = [], []
b = 1
for c in range(34):
    e = max(0, c // 2 - 1)
    DBASE.append(b); DBITS.append(e); b += 1 << e
CH = 200                       # the greedy parse's hash chain (the first round only)
MAXL = LBASE[-1] + (1 << LBITS[-1]) - 1


def lcode(l):
    for c in range(15, -1, -1):
        if l >= LBASE[c]: return c, l - LBASE[c]


def dcode(d):
    for c in range(len(DBASE) - 1, -1, -1):
        if d >= DBASE[c]: return c, d - DBASE[c]


def parse(idx, maxoff):
    N = len(idx); heads = defaultdict(list); toks = []; i = 0; added = 0
    def best_at(i):
        best, bo = 0, 0
        if i + 2 < N:
            for j in reversed(heads.get((idx[i], idx[i+1], idx[i+2]), [])[-CH:]):
                if i - j > maxoff: break
                l = 0
                while i + l < N and l < MAXL and idx[j + l] == idx[i + l]: l += 1
                if l > best: best, bo = l, i - j
                if best == MAXL: break
        return best, bo
    while i < N:
        while added < i:
            if added + 2 < N: heads[(idx[added], idx[added+1], idx[added+2])].append(added)
            added += 1
        l, o = best_at(i)
        if l >= 3:
            if added <= i and i + 2 < N: heads[(idx[i], idx[i+1], idx[i+2])].append(i); added = i + 1
            l2, o2 = best_at(i + 1) if i + 1 < N else (0, 0)
            if l2 > l + 1:
                toks.append(("L", idx[i])); i += 1; continue
            toks.append(("M", l, o)); i += l
        else:
            toks.append(("L", idx[i])); i += 1
    return toks


def huff_lengths(freq, n, maxlen=15):
    syms = [(f, s) for s, f in enumerate(freq[:n]) if f]
    if len(syms) == 1: L = [0] * n; L[syms[0][1]] = 1; return L
    while True:
        h = [(f, k, [s]) for k, (f, s) in enumerate(syms)]; heapq.heapify(h); L = [0] * n; k = len(h)
        while len(h) > 1:
            f1, _, a = heapq.heappop(h); f2, _, b2 = heapq.heappop(h)
            for s in a + b2: L[s] += 1
            heapq.heappush(h, (f1 + f2, k, a + b2)); k += 1
        if max(L) <= maxlen: return L
        syms = [(max(1, f // 2), s) for f, s in syms]


def canon(L):
    codes = [0] * len(L); code = 0
    for ln in range(1, 16):
        for s in range(len(L)):
            if L[s] == ln: codes[s] = code; code += 1
        code <<= 1
    return codes


def rev(c, n):
    r = 0
    for _ in range(n): r = (r << 1) | (c & 1); c >>= 1
    return r


def encode(idx, ncol, maxoff, rounds=3, chain=512):
    """LZ77 tokens, the cheapest parse under the Huffman codes of the previous round (the first from a greedy parse)"""
    toks = parse(idx, maxoff)
    for _ in range(rounds):
        fl, fd = stats(toks, ncol)
        toks = parse_opt(idx, ncol, maxoff, huff_lengths(fl, ncol + 16), huff_lengths(fd, len(DBASE)), chain)
    return emit(toks, ncol)


def decode(data, LL, LD, ncol, n):
    """the C decoder's algorithm, to check the stream"""
    pos = [0]; out = []
    def bit():
        v = data[pos[0] >> 3] >> (pos[0] & 7) & 1; pos[0] += 1; return v
    def getn(k):
        v = 0
        for i in range(k): v |= bit() << i
        return v
    def sym(L):
        C = canon(L); code = 0
        for ln in range(1, 16):
            code = code << 1 | bit()
            for s in range(len(L)):
                if L[s] == ln and C[s] == code: return s
        raise ValueError
    while len(out) < n:
        s = sym(LL)
        if s < ncol: out.append(s); continue
        c = s - ncol; l = LBASE[c] + getn(LBITS[c]); dc = sym(LD); d = DBASE[dc] + getn(DBITS[dc])
        for _ in range(l): out.append(out[-d])
    return out


def stats(toks, ncol):
    fl = [0] * (ncol + 16); fd = [0] * len(DBASE)
    for t in toks:
        if t[0] == "L": fl[t[1]] += 1
        else: fl[ncol + lcode(t[1])[0]] += 1; fd[dcode(t[2])[0]] += 1
    return fl, fd


def parse_opt(idx, ncol, maxoff, LL, LD, chain=64):
    """the cheapest parse under the codes' lengths LL, LD (a symbol not coded yet costs 12 bits)"""
    N = len(idx); INF = 1 << 30
    lc = [l if l else 12 for l in LL]; dcost = [(l if l else 12) + DBITS[c] for c, l in enumerate(LD)]
    lenc = [0] * (MAXL + 1)
    for l in range(3, MAXL + 1):
        c, _ = lcode(l); lenc[l] = lc[ncol + c] + LBITS[c]
    dc = [0] * (maxoff + 1)
    for dd in range(1, maxoff + 1): dc[dd] = dcost[dcode(dd)[0]]
    cost = [INF] * (N + 1); cost[0] = 0; step = [None] * (N + 1)
    heads = defaultdict(list)
    for i in range(N):
        ci = cost[i]
        c = ci + lc[idx[i]]
        if c < cost[i + 1]: cost[i + 1] = c; step[i + 1] = ("L", idx[i])
        if i + 2 < N:
            key = (idx[i], idx[i + 1], idx[i + 2]); seen = 0
            for j in reversed(heads[key][-chain:]):
                dd = i - j
                if dd > maxoff: break
                l = 0
                while i + l < N and l < MAXL and idx[j + l] == idx[i + l]: l += 1
                if l <= seen: continue
                cd = ci + dc[dd]
                for k in range(max(3, seen + 1), l + 1):
                    c = cd + lenc[k]
                    if c < cost[i + k]: cost[i + k] = c; step[i + k] = ("M", k, dd)
                seen = l
            heads[key].append(i)
    toks = []; i = N
    while i > 0:
        t = step[i]; toks.append(t); i -= 1 if t[0] == "L" else t[1]
    return toks[::-1]


def emit(toks, ncol):
    fl, fd = stats(toks, ncol)
    LL, LD = huff_lengths(fl, ncol + 16), huff_lengths(fd, len(DBASE))
    CL, CD = canon(LL), canon(LD)
    bits = []
    def put(v, n):
        for k in range(n): bits.append((v >> k) & 1)
    for t in toks:
        if t[0] == "L": put(rev(CL[t[1]], LL[t[1]]), LL[t[1]])
        else:
            c, e = lcode(t[1]); s = ncol + c; put(rev(CL[s], LL[s]), LL[s]); put(e, LBITS[c])
            c, e = dcode(t[2]); put(rev(CD[c], LD[c]), LD[c]); put(e, DBITS[c])
    data = bytearray((len(bits) + 7) // 8 + 4)
    for k, bt in enumerate(bits): data[k >> 3] |= bt << (k & 7)
    return data, LL, LD, len(toks)
