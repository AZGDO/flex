#!/usr/bin/env python3
"""Automated C/C++ round-trip verification harness for flex.

For each test program:
  1. Compile source with clang (-O1 and -O2) into a stripped ELF executable/shared lib.
  2. Decompile with `./flex export --single-file` (or per-function).
  3. Check strict C compilability with `clang -fsyntax-only`.
  4. Recompile the decompiled C linked against a small host driver and compare
     exact runtime outputs against the original binary.
  5. Track error categories (undeclared vars, syntax errors, missing helpers,
     type errors, runtime mismatches).

Also checks Chromium focus functions if available on disk (read-only).
"""

from __future__ import annotations

import argparse
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FLEX = REPO_ROOT / "flex"
DEFAULT_PRELUDE = REPO_ROOT / "emit" / "fd_prelude.h"

# Each test defines:
#   - funcs_src: compiled into a stripped shared object (no libc calls unless noted)
#   - driver_src: C program declaring the test functions and printing checksums
#   - func_names: exported function symbols to decompile & re-link
#   - opt_levels: clang optimization levels to test
TESTS: dict[str, dict] = {
    "arith_bitwise": {
        "funcs": r"""
#include <stdint.h>

uint64_t add_mul(uint64_t a, uint64_t b, uint64_t c) {
    return (a + b) * c - (a ^ b);
}

int64_t signed_mix(int64_t x, int64_t y) {
    int64_t q = (y != 0) ? (x / y) : 0;
    int64_t r = (y != 0) ? (x % y) : x;
    return (q << 3) - (r >> 1) + ((x < y) ? 17 : -19);
}

uint32_t bit_ops(uint32_t x, uint32_t k) {
    uint32_t s = k & 31u;
    uint32_t rot = (s == 0u) ? x : ((x << s) | (x >> (32u - s)));
    return (rot ^ 0x9e3779b9u) + (x & 0x00ff00ffu);
}

uint64_t wide_shift(uint64_t x, uint64_t n) {
    if (n >= 64) return 0;
    return (x << n) ^ (x >> (63 - n));
}
""",
        "funcs_list": ["add_mul", "signed_mix", "bit_ops", "wide_shift"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t add_mul(uint64_t, uint64_t, uint64_t);
extern int64_t signed_mix(int64_t, int64_t);
extern uint32_t bit_ops(uint32_t, uint32_t);
extern uint64_t wide_shift(uint64_t, uint64_t);
int main(void) {
    uint64_t h = 0;
    for (int i = 0; i < 20; i++) {
        uint64_t a = (uint64_t)(i * 131 + 7);
        uint64_t b = (uint64_t)(i * 37 + 11);
        uint64_t c = (uint64_t)(i + 3);
        h ^= add_mul(a, b, c) + (uint64_t)i;
        h = (h << 5) | (h >> 59);
        int64_t sx = (i % 2 == 0) ? (int64_t)(i * 100 - 450) : -(int64_t)(i * 73);
        int64_t sy = (i % 5 == 0) ? 0 : (int64_t)(i - 8);
        h ^= (uint64_t)signed_mix(sx, sy);
        h ^= (uint64_t)bit_ops((uint32_t)(a * 2654435761u), (uint32_t)i);
        h ^= wide_shift(a * 0x10001ull, (uint64_t)(i * 4));
    }
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "branches_else": {
        "funcs": r"""
#include <stdint.h>

uint64_t classify_else(uint64_t x, uint64_t y, uint64_t z) {
    uint64_t r = 0;
    if (x == 0) {
        r = y + 1;
    } else {
        uint64_t t = y ^ z;
        uint64_t u = (t * 3) + 7;
        if (u == 0) {
            r = x + 100;
        } else {
            r = u - x;
        }
    }
    return r + (z & 15);
}

int32_t nested_chain(int32_t a, int32_t b, int32_t c) {
    if (a < 0) {
        return -a + b;
    } else {
        int32_t d = a + b;
        if (d > 50) {
            return d - c;
        } else if (d == 50) {
            return c * 2;
        } else {
            int32_t e = d ^ c;
            if (e & 1) return e + 9;
            return e - 9;
        }
    }
}
""",
        "funcs_list": ["classify_else", "nested_chain"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t classify_else(uint64_t, uint64_t, uint64_t);
extern int32_t nested_chain(int32_t, int32_t, int32_t);
int main(void) {
    uint64_t h = 0;
    for (int i = -10; i < 30; i++) {
        uint64_t x = (uint64_t)(i % 4 == 0 ? 0 : i + 15);
        uint64_t y = (uint64_t)(i * 7 + 3);
        uint64_t z = (uint64_t)(i * 11 - 5);
        h = h * 31 + classify_else(x, y, z);
        h ^= (uint64_t)(uint32_t)nested_chain(i, i * 3 + 20, i - 5);
    }
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "loops_phi": {
        "funcs": r"""
#include <stdint.h>

uint64_t fib_iter(uint64_t n) {
    uint64_t a = 0, b = 1;
    for (uint64_t i = 0; i < n; i++) {
        uint64_t t = a + b;
        a = b;
        b = t;
    }
    return a;
}

uint64_t gcd_iter(uint64_t a, uint64_t b) {
    while (b != 0) {
        uint64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

uint64_t nested_sum(uint64_t n, uint64_t m) {
    uint64_t acc = 0;
    uint64_t state = 1;
    for (uint64_t i = 0; i < n; i++) {
        uint64_t inner = 0;
        for (uint64_t j = 0; j < m; j++) {
            if (((i + j) & 7) == 5) continue;
            inner += (i * 3 + j) ^ state;
            if (inner > 100000) break;
        }
        acc += inner;
        state = (state * 6364136223846793005ull) + 1442695040888963407ull;
    }
    return acc ^ state;
}

uint64_t collatz_steps(uint64_t x) {
    uint64_t steps = 0;
    while (x > 1 && steps < 500) {
        if (x & 1) x = 3 * x + 1;
        else x = x >> 1;
        steps++;
    }
    return steps;
}
""",
        "funcs_list": ["fib_iter", "gcd_iter", "nested_sum", "collatz_steps"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t fib_iter(uint64_t);
extern uint64_t gcd_iter(uint64_t, uint64_t);
extern uint64_t nested_sum(uint64_t, uint64_t);
extern uint64_t collatz_steps(uint64_t);
int main(void) {
    uint64_t h = 0;
    for (uint64_t i = 0; i < 30; i++) {
        h ^= fib_iter(i);
        h = h * 131 + gcd_iter(i * 18 + 12, i * 6 + 9);
        h ^= collatz_steps(i + 1);
    }
    h ^= nested_sum(12, 17);
    h ^= nested_sum(7, 25);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "switch_dispatch": {
        "funcs": r"""
#include <stdint.h>

uint64_t dense_switch(uint32_t op, uint64_t a, uint64_t b) {
    switch (op) {
        case 0: return a + b;
        case 1: return a - b;
        case 2: return a * b;
        case 3: return a ^ b;
        case 4: return a | b;
        case 5: return a & b;
        case 6: return a + (b << 2);
        case 7: return (a >> 1) + b;
        case 8: return (a + 1) * (b + 3);
        case 9: return (a ^ 0x55aa) - b;
        default: return a + b + op;
    }
}

uint64_t state_machine(const uint8_t *buf, uint64_t n) {
    uint32_t st = 0;
    uint64_t acc = 17;
    for (uint64_t i = 0; i < n; i++) {
        uint8_t c = buf[i];
        switch (st) {
            case 0:
                if (c == 'A') { st = 1; acc += 1; }
                else if (c == 'B') { st = 2; acc += 5; }
                else { acc ^= c; }
                break;
            case 1:
                if (c == 'B') { st = 3; acc *= 3; }
                else { st = 0; acc += c; }
                break;
            case 2:
                if (c == 'A') { st = 3; acc = acc * 7 + 1; }
                else { st = 0; acc -= c; }
                break;
            case 3:
                acc = (acc << 2) ^ c;
                st = (c & 3);
                break;
        }
    }
    return acc ^ ((uint64_t)st << 48);
}
""",
        "funcs_list": ["dense_switch", "state_machine"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
#include <string.h>
extern uint64_t dense_switch(uint32_t, uint64_t, uint64_t);
extern uint64_t state_machine(const uint8_t *, uint64_t);
int main(void) {
    uint64_t h = 0;
    for (uint32_t op = 0; op < 13; op++) {
        h = h * 37 + dense_switch(op, op * 19 + 5, op * 7 + 11);
    }
    const char *msg = "ABBAABXBABACABABBA";
    h ^= state_machine((const uint8_t *)msg, strlen(msg));
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "memory_structs": {
        "funcs": r"""
#include <stdint.h>

typedef struct {
    uint32_t tag;
    uint32_t len;
    uint64_t sum;
    int64_t delta;
} Item;

void fill_items(Item *arr, uint64_t n, uint64_t seed) {
    for (uint64_t i = 0; i < n; i++) {
        arr[i].tag = (uint32_t)(i + 1);
        arr[i].len = (uint32_t)((seed + i * 7) & 255);
        arr[i].sum = seed + i * 13;
        arr[i].delta = (int64_t)i - (int64_t)(n / 2);
        seed = seed * 1103515245ull + 12345ull;
    }
}

uint64_t reduce_items(const Item *arr, uint64_t n) {
    uint64_t acc = 0;
    for (uint64_t i = 0; i < n; i++) {
        if (arr[i].delta >= 0) {
            acc += arr[i].sum + (uint64_t)arr[i].tag * (uint64_t)arr[i].len;
        } else {
            acc ^= arr[i].sum - (uint64_t)(-arr[i].delta);
        }
    }
    return acc;
}

uint64_t hash_bytes(const uint8_t *p, uint64_t n) {
    uint64_t h = 14695981039346656037ull;
    for (uint64_t i = 0; i < n; i++) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ull;
    }
    return h;
}
""",
        "funcs_list": ["fill_items", "reduce_items", "hash_bytes"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
typedef struct {
    uint32_t tag;
    uint32_t len;
    uint64_t sum;
    int64_t delta;
} Item;
extern void fill_items(Item *, uint64_t, uint64_t);
extern uint64_t reduce_items(const Item *, uint64_t);
extern uint64_t hash_bytes(const uint8_t *, uint64_t);
int main(void) {
    Item items[16];
    fill_items(items, 16, 42);
    uint64_t r = reduce_items(items, 16);
    uint64_t hb = hash_bytes((const uint8_t *)items, sizeof(items));
    printf("%016llx\n", (unsigned long long)(r ^ hb));
    return 0;
}
""",
    },
    "calls_recursion": {
        "funcs": r"""
#include <stdint.h>

static uint64_t leaf_mix(uint64_t a, uint64_t b) {
    return (a * 0x9e3779b97f4a7c15ull) ^ (b + 0xbf58476d1ce4e5b9ull);
}

static uint64_t helper_step(uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    return leaf_mix(a + c, b ^ d) + (c * d);
}

uint64_t call_tree(uint64_t x, uint64_t y, uint64_t z) {
    uint64_t t1 = helper_step(x, y, z, x ^ y);
    uint64_t t2 = helper_step(y, z, t1, x + 5);
    return leaf_mix(t1, t2);
}

uint64_t rec_sum(uint64_t n) {
    if (n == 0) return 0;
    return n + rec_sum(n - 1);
}

uint64_t rec_fib(uint64_t n) {
    if (n <= 1) return n;
    return rec_fib(n - 1) + rec_fib(n - 2);
}
""",
        "funcs_list": ["call_tree", "rec_sum", "rec_fib"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t call_tree(uint64_t, uint64_t, uint64_t);
extern uint64_t rec_sum(uint64_t);
extern uint64_t rec_fib(uint64_t);
int main(void) {
    uint64_t h = 0;
    h ^= call_tree(11, 22, 33);
    h ^= call_tree(99, 7, 12345);
    h ^= rec_sum(40);
    h ^= rec_fib(12);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "floats_scalar": {
        "funcs": r"""
#include <stdint.h>

double poly_eval(double x, double a, double b, double c) {
    return ((a * x + b) * x) + c;
}

double vec_dot(const double *a, const double *b, uint64_t n) {
    double s = 0.0;
    for (uint64_t i = 0; i < n; i++) {
        s += a[i] * b[i];
    }
    return s;
}

int32_t float_cmp(double x, double y) {
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}
""",
        "funcs_list": ["poly_eval", "vec_dot", "float_cmp"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
#include <string.h>
extern double poly_eval(double, double, double, double);
extern double vec_dot(const double *, const double *, uint64_t);
extern int32_t float_cmp(double, double);
int main(void) {
    double a[4] = {1.5, -2.0, 3.25, 4.0};
    double b[4] = {0.5, 4.0, -1.0, 2.5};
    double p = poly_eval(2.5, 1.5, -0.5, 3.0);
    double d = vec_dot(a, b, 4);
    int c1 = float_cmp(p, d);
    int c2 = float_cmp(d, p);
    uint64_t pb, db;
    memcpy(&pb, &p, 8);
    memcpy(&db, &d, 8);
    printf("%016llx %016llx %d %d\n", (unsigned long long)pb, (unsigned long long)db, c1, c2);
    return 0;
}
""",
    },
    "strings_rodata": {
        "funcs": r"""
#include <stdint.h>

const char *pick_label(uint32_t code) {
    if (code == 100) return "alpha";
    if (code == 200) return "beta";
    if (code == 300) return "gamma";
    return "unknown";
}

uint64_t str_hash(const char *s) {
    uint64_t h = 5381;
    while (*s) {
        h = ((h << 5) + h) + (uint8_t)*s;
        s++;
    }
    return h;
}

uint64_t label_score(uint32_t code) {
    return str_hash(pick_label(code));
}
""",
        "funcs_list": ["pick_label", "str_hash", "label_score"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern const char *pick_label(uint32_t);
extern uint64_t str_hash(const char *);
extern uint64_t label_score(uint32_t);
int main(void) {
    uint64_t h = 0;
    uint32_t codes[6] = {100, 200, 300, 0, 100, 999};
    for (int i = 0; i < 6; i++) {
        const char *s = pick_label(codes[i]);
        h = h * 17 + str_hash(s) + label_score(codes[i]);
    }
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "bit_tricks": {
        "funcs": r"""
#include <stdint.h>

uint64_t bit_summary(uint64_t x, uint64_t y) {
    uint64_t p = (uint64_t)__builtin_popcountll(x);
    uint64_t c = (x != 0) ? (uint64_t)__builtin_ctzll(x) : 64ull;
    uint64_t l = (y != 0) ? (uint64_t)__builtin_clzll(y) : 64ull;
    uint64_t b = __builtin_bswap64(x ^ y);
    return (p << 16) ^ (c << 8) ^ l ^ b;
}

uint64_t funnel_shift(uint64_t hi, uint64_t lo, uint32_t s) {
    s &= 63u;
    if (s == 0u) return hi;
    return (hi << s) | (lo >> (64u - s));
}

uint32_t bswap32_mix(uint32_t a, uint32_t b) {
    return __builtin_bswap32(a) + (__builtin_bswap32(b) ^ 0x12345678u);
}
""",
        "funcs_list": ["bit_summary", "funnel_shift", "bswap32_mix"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t bit_summary(uint64_t, uint64_t);
extern uint64_t funnel_shift(uint64_t, uint64_t, uint32_t);
extern uint32_t bswap32_mix(uint32_t, uint32_t);
int main(void) {
    uint64_t h = 0;
    for (uint64_t i = 0; i < 16; i++) {
        uint64_t x = i * 0x01020304050607ull;
        uint64_t y = (i == 0) ? 0 : (1ull << (i * 3));
        h ^= bit_summary(x, y);
        h ^= funnel_shift(x ^ 0xdeadbeefull, y + 12345, (uint32_t)(i * 7));
        h ^= (uint64_t)bswap32_mix((uint32_t)x, (uint32_t)(y + i));
    }
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "stateful_struct_ops": {
        "funcs": r"""
#include <stdint.h>

typedef struct {
    uint64_t acc;
    uint32_t count;
    uint32_t flags;
} Accum;

void accum_init(Accum *a, uint64_t seed) {
    a->acc = seed;
    a->count = 0;
    a->flags = 1;
}

void accum_push(Accum *a, int64_t v) {
    a->count++;
    if (v < 0) {
        a->flags |= 2;
        a->acc -= (uint64_t)(-v);
    } else if (v == 0) {
        a->flags |= 4;
    } else {
        a->acc = (a->acc * 31ull) + (uint64_t)v;
    }
}

uint64_t accum_finish(const Accum *a) {
    return a->acc ^ ((uint64_t)a->count << 32) ^ (uint64_t)a->flags;
}
""",
        "funcs_list": ["accum_init", "accum_push", "accum_finish"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
typedef struct { uint64_t acc; uint32_t count; uint32_t flags; } Accum;
extern void accum_init(Accum *, uint64_t);
extern void accum_push(Accum *, int64_t);
extern uint64_t accum_finish(const Accum *);
int main(void) {
    Accum a;
    accum_init(&a, 999);
    int64_t vals[] = {5, -3, 0, 12, -100, 7, 42, 0, -1, 13};
    for (int i = 0; i < 10; i++) accum_push(&a, vals[i]);
    printf("%016llx\n", (unsigned long long)accum_finish(&a));
    return 0;
}
""",
    },
    "simd_sse2_int": {
        "funcs": r"""
#include <stdint.h>
#include <emmintrin.h>
uint64_t simd_int_mix(const uint16_t *a, const uint16_t *b, uint32_t *out32) {
    __m128i va = _mm_loadu_si128((const __m128i *)a);
    __m128i vb = _mm_loadu_si128((const __m128i *)b);
    __m128i sub_sat = _mm_subs_epu16(va, vb);
    __m128i madd = _mm_madd_epi16(sub_sat, vb);
    __m128i added = _mm_add_epi32(madd, _mm_shuffle_epi32(madd, 0x1b));
    __m128i shifted = _mm_srai_epi32(added, 1);
    _mm_storeu_si128((__m128i *)out32, shifted);
    __m128i eq = _mm_cmpeq_epi16(sub_sat, _mm_setzero_si128());
    uint32_t mask = (uint32_t)_mm_movemask_epi8(eq);
    return ((uint64_t)out32[0] ^ ((uint64_t)out32[1] << 16))
        ^ ((uint64_t)out32[2] * 31ull) ^ ((uint64_t)out32[3] * 131ull)
        ^ ((uint64_t)mask << 40);
}
""",
        "funcs_list": ["simd_int_mix"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t simd_int_mix(const uint16_t *, const uint16_t *, uint32_t *);
int main(void) {
    uint16_t a[8] = {500, 10, 300, 0, 1000, 250, 7, 900};
    uint16_t b[8] = {200, 50, 100, 10, 400, 250, 3, 100};
    uint32_t out[4] = {0};
    uint64_t h = simd_int_mix(a, b, out);
    h ^= ((uint64_t)out[0] << 32) ^ (uint64_t)out[3];
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "simd_sse_float": {
        "funcs": r"""
#include <stdint.h>
#include <xmmintrin.h>
#include <emmintrin.h>
uint64_t simd_float_mix(const float *a, const float *b, float *out) {
    __m128 va = _mm_loadu_ps(a);
    __m128 vb = _mm_loadu_ps(b);
    __m128 prod = _mm_mul_ps(va, vb);
    __m128 sum = _mm_add_ps(prod, _mm_shuffle_ps(va, vb, 0x4e));
    __m128 diff = _mm_sub_ps(sum, _mm_set1_ps(1.5f));
    __m128 mx = _mm_max_ps(diff, _mm_set1_ps(0.0f));
    _mm_storeu_ps(out, mx);
    uint32_t m = (uint32_t)_mm_movemask_ps(diff);
    __m128i qi = _mm_cvttps_epi32(mx);
    uint32_t tmp[4];
    _mm_storeu_si128((__m128i *)tmp, qi);
    return ((uint64_t)tmp[0] ^ ((uint64_t)tmp[1] << 16))
        ^ ((uint64_t)tmp[2] * 37ull) ^ ((uint64_t)tmp[3] * 139ull)
        ^ ((uint64_t)m << 48);
}
""",
        "funcs_list": ["simd_float_mix"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t simd_float_mix(const float *, const float *, float *);
int main(void) {
    float a[4] = {1.5f, -2.0f, 3.25f, 4.0f};
    float b[4] = {2.0f, 3.0f, -1.0f, 0.5f};
    float out[4] = {0};
    uint64_t h = simd_float_mix(a, b, out);
    uint32_t bits[4];
    __builtin_memcpy(bits, out, sizeof(bits));
    h ^= (uint64_t)bits[0] ^ ((uint64_t)bits[3] << 32);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
    "atomics_and_fences": {
        "funcs": r"""
#include <stdint.h>
uint64_t atomic_ops(uint64_t *slot, uint64_t delta, uint64_t expect, uint64_t repl) {
    uint64_t prev = __atomic_fetch_add(slot, delta, __ATOMIC_SEQ_CST);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    int swapped = __sync_bool_compare_and_swap(slot, expect, repl);
    return prev ^ (*slot * 31ull) ^ ((uint64_t)swapped << 40);
}
""",
        "funcs_list": ["atomic_ops"],
        "driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t atomic_ops(uint64_t *, uint64_t, uint64_t, uint64_t);
int main(void) {
    uint64_t s = 100;
    uint64_t h = atomic_ops(&s, 23, 123, 999);
    h ^= atomic_ops(&s, 1, 50, 777) * 17;
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
    },
}


@dataclass
class TestResult:
    name: str
    opt: str
    flex_ok: bool = False
    syntax_ok: bool = False
    link_ok: bool = False
    exec_ok: bool = False
    match_ok: bool = False
    errors: list[str] = field(default_factory=list)
    undeclared_count: int = 0
    missing_helper_count: int = 0
    syntax_err_count: int = 0
    other_err_count: int = 0


def classify_clang_errors(stderr: str) -> tuple[int, int, int, int]:
    undecl = 0
    helper = 0
    syntax = 0
    other = 0
    for line in stderr.splitlines():
        if ": error:" not in line:
            continue
        if "use of undeclared identifier" in line:
            if re.search(r"'v\d+'", line):
                undecl += 1
            else:
                helper += 1
        elif "call to undeclared function" in line:
            helper += 1
        elif "expected " in line or "invalid operands" in line or "extraneous closing brace" in line:
            syntax += 1
        else:
            other += 1
    return undecl, helper, syntax, other


def run_test(
    flex_bin: Path,
    name: str,
    spec: dict,
    opt: str,
    workdir: Path,
    verbose: bool = False,
) -> TestResult:
    res = TestResult(name=name, opt=opt)
    tdir = workdir / f"{name}_{opt}"
    tdir.mkdir(parents=True, exist_ok=True)

    funcs_c = tdir / "funcs.c"
    driver_c = tdir / "driver.c"
    funcs_so = tdir / "funcs.so"
    orig_bin = tdir / "orig"
    decomp_c = tdir / "decomp.c"
    decomp_bin = tdir / "decomp_bin"

    funcs_c.write_text(spec["funcs"])
    driver_c.write_text(spec["driver"])

    # 1. Compile original shared object (keep symbols in an unstripped copy for driver, strip copy for flex).
    is_darwin = platform.system() == "Darwin"
    if is_darwin:
        elf_cc = shutil.which("x86_64-linux-musl-gcc") or shutil.which("x86_64-elf-gcc") or "clang"
        elf_nm = shutil.which("x86_64-linux-musl-nm") or shutil.which("llvm-nm") or "nm"
        elf_strip = shutil.which("x86_64-linux-musl-strip") or shutil.which("llvm-strip") or "strip"
    else:
        elf_cc = "clang"
        elf_nm = "nm"
        elf_strip = shutil.which("llvm-strip") or "strip"

    unstripped_so = tdir / "funcs_sym.so"
    r = subprocess.run(
        [elf_cc, f"-{opt}", "-fPIC", "-shared", "-fno-stack-protector", "-fno-semantic-interposition", str(funcs_c), "-o", str(unstripped_so)],
        capture_output=True, text=True,
    )
    if r.returncode != 0:
        res.errors.append(f"orig compile failed: {r.stderr.strip()}")
        return res

    # Map original function names -> VAs via nm (before stripping) so we can alias decompiled sub_VA -> name.
    nm_r = subprocess.run([elf_nm, "--defined-only", "-g", str(unstripped_so)], capture_output=True, text=True)
    sym_to_va: dict[str, int] = {}
    for line in nm_r.stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in ("T", "t"):
            sym_to_va[parts[2]] = int(parts[0], 16)

    # Strip the binary so flex sees a realistic stripped ELF.
    shutil.copy2(unstripped_so, funcs_so)
    subprocess.run([elf_strip, "--strip-all", str(funcs_so)], check=False, capture_output=True)

    # Build & run original binary.
    if is_darwin:
        r = subprocess.run(
            ["clang", "-arch", "x86_64", f"-{opt}", "-fno-stack-protector", str(funcs_c), str(driver_c), "-lm", "-o", str(orig_bin)],
            capture_output=True, text=True,
        )
    else:
        r = subprocess.run(
            ["clang", "-O0", str(driver_c), str(unstripped_so), f"-Wl,-rpath,{tdir}", "-o", str(orig_bin)],
            capture_output=True, text=True,
        )
    if r.returncode != 0:
        res.errors.append(f"orig link failed: {r.stderr.strip()}")
        return res
    orig_run = subprocess.run([str(orig_bin)], capture_output=True, text=True, timeout=10)
    if orig_run.returncode != 0:
        res.errors.append(f"orig run failed rc={orig_run.returncode}")
        return res
    expected_out = orig_run.stdout

    # 2. Decompile stripped binary with flex.
    fr = subprocess.run(
        [str(flex_bin), "export", str(funcs_so), "--out", str(decomp_c), "--single-file", "--jobs", "1"],
        capture_output=True, text=True, timeout=30,
    )
    if fr.returncode != 0 or not decomp_c.exists():
        res.errors.append(f"flex failed rc={fr.returncode}: {fr.stderr.strip()}")
        return res
    res.flex_ok = True

    # 3. Check strict syntax-only compilation (raw flex output + its emitted fd_prelude.h).
    syn = subprocess.run(
        ["clang", "-std=gnu11", "-fwrapv", "-fno-strict-aliasing", "-ffp-contract=off",
         "-fsyntax-only", "-Wno-everything", str(decomp_c)],
        capture_output=True, text=True,
    )
    u, h, s, o = classify_clang_errors(syn.stderr)
    res.undeclared_count = u
    res.missing_helper_count = h
    res.syntax_err_count = s
    res.other_err_count = o
    res.syntax_ok = syn.returncode == 0
    if not res.syntax_ok:
        err_lines = [l for l in syn.stderr.splitlines() if ": error:" in l][:5]
        res.errors.extend(err_lines)
        if verbose:
            print(f"  [{name}/{opt}] syntax errors:\n" + "\n".join("    " + l for l in err_lines))
        return res

    # 4. Build tiny wrapper aliasing original names -> flex's sub_<va> names and link with driver!
    decomp_text = decomp_c.read_text()
    # Match function definitions in decomp.c to know their exact C signatures.
    wrappers = ['#include <stdint.h>']
    wrapper_c = tdir / "wrapper.c"
    for fn in spec["funcs_list"]:
        va = sym_to_va.get(fn)
        if va is None:
            res.errors.append(f"symbol {fn} missing from nm")
            return res
        # Check if flex emitted a function named fn or sub_<hex>.
        hex_name = f"sub_{va:x}"
        target_name = fn if re.search(rf'\b{re.escape(fn)}\s*\(', decomp_text) else hex_name
        if target_name != fn:
            wrappers.append(f"__attribute__((alias(\"{target_name}\"))) extern void {fn}(void);")
    # Compile decomp.c to object first (with runtime stubs for __fdp_unknown / __undef* / __trap / __clobbered_*).
    stubs_c = tdir / "stubs.c"
    stubs_c.write_text(r"""
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
typedef unsigned __int128 uint128_t;
void __fdp_unknown(const char *what, ...) { fprintf(stderr, "TRAP unknown: %s\n", what); abort(); }
_Noreturn void __indirect_jump(uint64_t target, ...) { fprintf(stderr, "TRAP ijump: %llx\n", (unsigned long long)target); abort(); }
_Noreturn void __fdp_trap(const char *kind) { fprintf(stderr, "TRAP: %s\n", kind); abort(); }
uint8_t __undef8(void) { return 0; }
uint16_t __undef16(void) { return 0; }
uint32_t __undef32(void) { return 0; }
uint64_t __undef64(void) { return 0; }
uint128_t __undef128(void) { return 0; }
#define DEF_CLOB(T, R) const T __clobbered_##R = 0;
DEF_CLOB(uint64_t, rax) DEF_CLOB(uint64_t, rcx) DEF_CLOB(uint64_t, rdx) DEF_CLOB(uint64_t, rbx)
DEF_CLOB(uint64_t, rsp) DEF_CLOB(uint64_t, rbp) DEF_CLOB(uint64_t, rsi) DEF_CLOB(uint64_t, rdi)
DEF_CLOB(uint64_t, r8) DEF_CLOB(uint64_t, r9) DEF_CLOB(uint64_t, r10) DEF_CLOB(uint64_t, r11)
DEF_CLOB(uint64_t, r12) DEF_CLOB(uint64_t, r13) DEF_CLOB(uint64_t, r14) DEF_CLOB(uint64_t, r15)
DEF_CLOB(bool, cf) DEF_CLOB(bool, pf) DEF_CLOB(bool, af) DEF_CLOB(bool, zf) DEF_CLOB(bool, sf) DEF_CLOB(bool, of)
DEF_CLOB(uint128_t, xmm0) DEF_CLOB(uint128_t, xmm1) DEF_CLOB(uint128_t, xmm2) DEF_CLOB(uint128_t, xmm3)
DEF_CLOB(uint128_t, xmm4) DEF_CLOB(uint128_t, xmm5) DEF_CLOB(uint128_t, xmm6) DEF_CLOB(uint128_t, xmm7)
DEF_CLOB(uint128_t, xmm8) DEF_CLOB(uint128_t, xmm9) DEF_CLOB(uint128_t, xmm10) DEF_CLOB(uint128_t, xmm11)
DEF_CLOB(uint128_t, xmm12) DEF_CLOB(uint128_t, xmm13) DEF_CLOB(uint128_t, xmm14) DEF_CLOB(uint128_t, xmm15)
""")
    # Stub out any unresolved import-thunk declarations (`extern uint64_t sub_XXXX();`).
    for m in re.finditer(r'^extern\s+uint64_t\s+(sub_[0-9a-fA-F]+)\(\);', decomp_text, re.M):
        thunk_name = m.group(1)
        stubs_c.write_text(stubs_c.read_text() + f"uint64_t {thunk_name}(void) {{ return 0; }}\n")
    decomp_obj = tdir / "decomp.o"
    # Build symbol aliases via objcopy/inline wrapper only if needed.
    extra_src = decomp_c
    if len(wrappers) > 1:
        wrapped_c = tdir / "decomp_wrapped.c"
        lines = [decomp_text]
        for fn in spec["funcs_list"]:
            va = sym_to_va[fn]
            hex_name = f"sub_{va:x}"
            if re.search(rf'\b{re.escape(hex_name)}\s*\(', decomp_text) and not re.search(rf'\b{re.escape(fn)}\s*\(', decomp_text):
                lines.append(f'\nextern void {hex_name}();')
                # Use linker --defsym or asm alias so signatures don't conflict.
        # Pass --defsym to lld!
        extra_src = decomp_c

    c_r = subprocess.run(
        ["clang", "-std=gnu11", "-O0", "-fwrapv", "-fno-strict-aliasing", "-ffp-contract=off",
         "-Wno-everything", "-c", str(extra_src), "-o", str(decomp_obj)],
        capture_output=True, text=True,
    )
    if c_r.returncode != 0:
        res.errors.append(f"decomp obj compile failed: {c_r.stderr.splitlines()[:3]}")
        return res

    # Map fn -> sub_<va> using linker symbol aliases where needed (avoid re-aliasing if flex already used fn).
    link_cmd = [
        "clang", "-O0", str(driver_c), str(decomp_obj), str(stubs_c), "-lm",
        "-o", str(decomp_bin),
    ]
    for fn in spec["funcs_list"]:
        va = sym_to_va[fn]
        hex_name = f"sub_{va:x}"
        if not re.search(rf'^\s*(?:void|uint\w+_t|int\w+_t|float|double|bool|__regs_t)\s+{re.escape(fn)}\s*\(', decomp_text, re.M):
            if is_darwin:
                link_cmd.append(f"-Wl,-alias,_{hex_name},_{fn}")
            else:
                link_cmd.append(f"-Wl,--defsym={fn}={hex_name}")

    l_r = subprocess.run(link_cmd, capture_output=True, text=True)
    if l_r.returncode != 0:
        res.errors.append("link failed: " + " | ".join(l_r.stderr.strip().splitlines()[:3]))
        return res
    res.link_ok = True

    try:
        dr = subprocess.run([str(decomp_bin)], capture_output=True, text=True, timeout=10)
    except subprocess.TimeoutExpired:
        res.errors.append("decomp run timed out")
        return res
    if dr.returncode != 0:
        res.errors.append(f"decomp run failed rc={dr.returncode}: {dr.stderr.strip()[:120]}")
        return res
    res.exec_ok = True
    if dr.stdout == expected_out:
        res.match_ok = True
    else:
        res.errors.append(f"output mismatch: got {dr.stdout.strip()!r}, expected {expected_out.strip()!r}")
    return res


def check_chromium_focus(flex_bin: Path, workdir: Path) -> None:
    bin_path = Path("/home/azgd0/l1-clean/binary/tesla-chromium-main")
    if not bin_path.exists():
        return
    print("\n--- Chromium focus checks ---")
    for va in ("0x8d75620", "0x8d52a80"):
        out_c = workdir / f"chromium_{va}.c"
        r = subprocess.run(
            [str(flex_bin), "decompile", str(bin_path), "--address", va],
            capture_output=True, text=True, timeout=120,
        )
        if r.returncode != 0:
            print(f"  {va}: flex failed rc={r.returncode}: {r.stderr.strip()}")
            continue
        text = f'#include "{DEFAULT_PRELUDE}"\n' + r.stdout
        out_c.write_text(text)
        # Check for broken else pattern and undeclared vars.
        broken_else = len(re.findall(r'\belse\s{2,}\S', r.stdout))
        syn = subprocess.run(
            ["clang", "-std=gnu11", "-fwrapv", "-fno-strict-aliasing", "-fsyntax-only",
             "-Wno-everything", str(out_c)],
            capture_output=True, text=True,
        )
        u, h, s, o = classify_clang_errors(syn.stderr)
        print(f"  {va}: syntax={'OK' if syn.returncode == 0 else 'FAIL'} "
              f"broken_else={broken_else} undecl_v={u} missing_helper={h} syntax_err={s} other_err={o}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--flex", type=Path, default=DEFAULT_FLEX)
    ap.add_argument("--opt", default="O1,O2")
    ap.add_argument("--tests", default=",".join(TESTS.keys()))
    ap.add_argument("--chromium", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()

    opts = [o.strip() for o in args.opt.split(",") if o.strip()]
    names = [n.strip() for n in args.tests.split(",") if n.strip()]

    with tempfile.TemporaryDirectory(prefix="flex_rt_") as td:
        workdir = Path(td)
        results: list[TestResult] = []
        for name in names:
            spec = TESTS[name]
            for opt in opts:
                r = run_test(args.flex, name, spec, opt, workdir, args.verbose)
                results.append(r)

        total = len(results)
        n_flex = sum(1 for r in results if r.flex_ok)
        n_syn = sum(1 for r in results if r.syntax_ok)
        n_link = sum(1 for r in results if r.link_ok)
        n_exec = sum(1 for r in results if r.exec_ok)
        n_match = sum(1 for r in results if r.match_ok)
        tot_u = sum(r.undeclared_count for r in results)
        tot_h = sum(r.missing_helper_count for r in results)
        tot_s = sum(r.syntax_err_count for r in results)
        tot_o = sum(r.other_err_count for r in results)

        print(f"{'Test':<20} {'Opt':<4} {'Flex':<5} {'Syn':<5} {'Link':<5} {'Exec':<5} {'Match':<6} Errors")
        print("-" * 90)
        for r in results:
            err_s = "; ".join(r.errors[:2])[:55]
            print(f"{r.name:<20} {r.opt:<4} "
                  f"{'OK' if r.flex_ok else 'FAIL':<5} "
                  f"{'OK' if r.syntax_ok else 'FAIL':<5} "
                  f"{'OK' if r.link_ok else 'FAIL':<5} "
                  f"{'OK' if r.exec_ok else 'FAIL':<5} "
                  f"{'PASS' if r.match_ok else 'FAIL':<6} {err_s}")
        print("-" * 90)
        print(f"Summary: flex={n_flex}/{total} syntax={n_syn}/{total} link={n_link}/{total} "
              f"exec={n_exec}/{total} match={n_match}/{total}")
        print(f"Clang errors: undecl_v={tot_u} missing_helper={tot_h} syntax={tot_s} other={tot_o}")

        if args.chromium:
            check_chromium_focus(args.flex, workdir)

        return 0 if n_match == total else 1


if __name__ == "__main__":
    sys.exit(main())
