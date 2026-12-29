#!/usr/bin/env python3
"""Automated Blood (Fear Mode) round-trip verification harness for flex.

For each test program (C and C++):
  1. Compile source with clang/clang++ (-O1 and -O2) into a stripped ELF shared object.
  2. Export with `./flex export --fear` into a Blood workspace directory.
  3. Run `blood check` on the ENTIRE generated workspace (must pass with 0 errors).
  4. Replace `main.blood` with a Blood test driver that initializes `Mem`, calls
     `fear_init_mem(mut mem)` (loading real .rodata/.data/.data.rel.ro/vtables!),
     invokes the decompiled `f_*` functions with the exact same inputs as the native
     binary, compiles with `blood build`, executes it, and asserts EXACT bit-for-bit
     output equivalence with the native ELF!
"""

from __future__ import annotations

import argparse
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

# Tests with both native C driver and matching Blood driver calling `f_<name>`.
TESTS: dict[str, dict] = {
    "arith_bitwise": {
        "lang": "c",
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
        "c_driver": r"""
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
        "funcs_list": ["add_mul", "signed_mix", "bit_ops", "wide_shift"],
        "blood_body": r"""
    let h: u64 = 0u64
    for i in 0i64..20i64 {
        let iu = std.i64.cast_unsigned(i)
        let a = fear_add(fear_mul(iu, 131u64), 7u64)
        let b = fear_add(fear_mul(iu, 37u64), 11u64)
        let c = fear_add(iu, 3u64)
        h = fear_xor(h, fear_add({add_mul}(mut mem, a, b, c, 0u64, 0u64, 0u64), iu))
        h = fear_rol(h, 5u64)
        let sx = if (i % 2i64) == 0i64 { std.i64.cast_unsigned(i * 100i64 - 450i64) } else { std.i64.cast_unsigned(-(i * 73i64)) }
        let sy = if (i % 5i64) == 0i64 { 0u64 } else { std.i64.cast_unsigned(i - 8i64) }
        h = fear_xor(h, {signed_mix}(mut mem, sx, sy, 0u64, 0u64, 0u64, 0u64))
        h = fear_xor(h, fear_trunc({bit_ops}(mut mem, fear_trunc(fear_mul(a, 2654435761u64), 32u64), iu, 0u64, 0u64, 0u64, 0u64), 32u64))
        h = fear_xor(h, {wide_shift}(mut mem, fear_mul(a, 0x10001u64), fear_mul(iu, 4u64), 0u64, 0u64, 0u64, 0u64))
    }
    print_hex64(h)
""",
    },
    "loops_phi": {
        "lang": "c",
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
    uint64_t acc = 0, state = 1;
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
        "c_driver": r"""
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
        "funcs_list": ["fib_iter", "gcd_iter", "nested_sum", "collatz_steps"],
        "blood_body": r"""
    let h: u64 = 0u64
    for i in 0u64..30u64 {
        h = fear_xor(h, {fib_iter}(mut mem, i, 0u64, 0u64, 0u64, 0u64, 0u64))
        h = fear_add(fear_mul(h, 131u64), {gcd_iter}(mut mem, fear_add(fear_mul(i, 18u64), 12u64), fear_add(fear_mul(i, 6u64), 9u64), 0u64, 0u64, 0u64, 0u64))
        h = fear_xor(h, {collatz_steps}(mut mem, fear_add(i, 1u64), 0u64, 0u64, 0u64, 0u64, 0u64))
    }
    h = fear_xor(h, {nested_sum}(mut mem, 12u64, 17u64, 0u64, 0u64, 0u64, 0u64))
    h = fear_xor(h, {nested_sum}(mut mem, 7u64, 25u64, 0u64, 0u64, 0u64, 0u64))
    print_hex64(h)
""",
    },
    "switch_dispatch": {
        "lang": "c",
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
        "c_driver": r"""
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
        "funcs_list": ["dense_switch", "state_machine"],
        "blood_body": r"""
    let h: u64 = 0u64
    for op in 0u64..13u64 {
        h = fear_add(fear_mul(h, 37u64), {dense_switch}(mut mem, op, fear_add(fear_mul(op, 19u64), 5u64), fear_add(fear_mul(op, 7u64), 11u64), 0u64, 0u64, 0u64))
    }
    let msg: [u8] = b"ABBAABXBABACABABBA"
    let buf_addr: u64 = 0x20000u64
    mem.init_bytes(buf_addr, msg)
    h = fear_xor(h, {state_machine}(mut mem, buf_addr, msg.len(), 0u64, 0u64, 0u64, 0u64))
    print_hex64(h)
""",
    },
    "rodata_strings_table": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
static const char *const kNames[4] = { "alpha", "beta", "gamma", "delta" };
const char *get_name(uint32_t idx) {
    if (idx < 4) return kNames[idx];
    return "unknown";
}
uint64_t str_hash(const char *s) {
    uint64_t h = 5381;
    while (*s) { h = ((h << 5) + h) + (uint8_t)*s; s++; }
    return h;
}
uint64_t table_score(uint32_t idx) {
    return str_hash(get_name(idx));
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t table_score(uint32_t);
int main(void) {
    uint64_t h = 0;
    for (uint32_t i = 0; i < 6; i++) h = h * 17 + table_score(i);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["table_score"],
        "blood_body": r"""
    let h: u64 = 0u64
    for i in 0u64..6u64 {
        h = fear_add(fear_mul(h, 17u64), {table_score}(mut mem, i, 0u64, 0u64, 0u64, 0u64, 0u64))
    }
    print_hex64(h)
""",
    },
    "calls_recursion_bits": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
static uint64_t leaf_mix(uint64_t a, uint64_t b) {
    return (a * 0x9e3779b97f4a7c15ull) ^ (b + 0xbf58476d1ce4e5b9ull);
}
uint64_t call_tree(uint64_t x, uint64_t y, uint64_t z) {
    uint64_t t1 = leaf_mix(x + z, y ^ x) + (z * (x ^ y));
    uint64_t t2 = leaf_mix(y + t1, z ^ (x + 5)) + (t1 * (x + 5));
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
uint64_t bit_summary(uint64_t x, uint64_t y) {
    uint64_t p = (uint64_t)__builtin_popcountll(x);
    uint64_t c = (x != 0) ? (uint64_t)__builtin_ctzll(x) : 64ull;
    uint64_t l = (y != 0) ? (uint64_t)__builtin_clzll(y) : 64ull;
    return (p << 16) ^ (c << 8) ^ l ^ __builtin_bswap64(x ^ y);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t call_tree(uint64_t, uint64_t, uint64_t);
extern uint64_t rec_sum(uint64_t);
extern uint64_t rec_fib(uint64_t);
extern uint64_t bit_summary(uint64_t, uint64_t);
int main(void) {
    uint64_t h = call_tree(11, 22, 33) ^ rec_sum(40) ^ rec_fib(12);
    for (uint64_t i = 0; i < 16; i++) {
        h ^= bit_summary(i * 0x01020304050607ull, i == 0 ? 0 : (1ull << (i * 3)));
    }
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["call_tree", "rec_sum", "rec_fib", "bit_summary"],
        "blood_body": r"""
    let h = fear_xor(
        fear_xor({call_tree}(mut mem, 11u64, 22u64, 33u64, 0u64, 0u64, 0u64), {rec_sum}(mut mem, 40u64, 0u64, 0u64, 0u64, 0u64, 0u64)),
        {rec_fib}(mut mem, 12u64, 0u64, 0u64, 0u64, 0u64, 0u64),
    )
    for i in 0u64..16u64 {
        let x = fear_mul(i, 0x01020304050607u64)
        let y = if i == 0u64 { 0u64 } else { fear_shl(1u64, fear_mul(i, 3u64)) }
        h = fear_xor(h, {bit_summary}(mut mem, x, y, 0u64, 0u64, 0u64, 0u64))
    }
    print_hex64(h)
""",
    },
    "stateful_struct_ops": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
typedef struct { uint64_t acc; uint32_t count; uint32_t flags; } Accum;
void accum_init(Accum *a, uint64_t seed) {
    a->acc = seed; a->count = 0; a->flags = 1;
}
void accum_push(Accum *a, int64_t v) {
    a->count++;
    if (v < 0) { a->flags |= 2; a->acc -= (uint64_t)(-v); }
    else if (v == 0) { a->flags |= 4; }
    else { a->acc = (a->acc * 31ull) + (uint64_t)v; }
}
uint64_t accum_finish(const Accum *a) {
    return a->acc ^ ((uint64_t)a->count << 32) ^ (uint64_t)a->flags;
}
""",
        "c_driver": r"""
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
        "funcs_list": ["accum_init", "accum_push", "accum_finish"],
        "blood_body": r"""
    let a: u64 = 0x20000u64
    let _ = {accum_init}(mut mem, a, 999u64, 0u64, 0u64, 0u64, 0u64)
    let vals: [i64; 10] = [5i64, -3i64, 0i64, 12i64, -100i64, 7i64, 42i64, 0i64, -1i64, 13i64]
    for v in vals {
        let _ = {accum_push}(mut mem, a, std.i64.cast_unsigned(v), 0u64, 0u64, 0u64, 0u64)
    }
    print_hex64({accum_finish}(mut mem, a, 0u64, 0u64, 0u64, 0u64, 0u64))
""",
    },
    "cpp_class_methods": {
        "lang": "cpp",
        "funcs": r"""
#include <stdint.h>
struct Counter {
    uint64_t val;
    uint32_t step;
    uint32_t hits;
    void reset(uint64_t v, uint32_t s) { val = v; step = s; hits = 0; }
    uint64_t bump(uint64_t n) {
        for (uint64_t i = 0; i < n; i++) {
            val = val * 3 + step + i;
            hits++;
        }
        return val ^ hits;
    }
};
extern "C" uint64_t run_counter(uint64_t seed, uint32_t step, uint64_t n) {
    Counter c;
    c.reset(seed, step);
    return c.bump(n) + c.bump(n / 2 + 1);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern "C" uint64_t run_counter(uint64_t, uint32_t, uint64_t);
int main(void) {
    uint64_t h = run_counter(7, 3, 10) ^ run_counter(100, 11, 5);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["run_counter"],
        "blood_body": r"""
    let h = fear_xor(
        {run_counter}(mut mem, 7u64, 3u64, 10u64, 0u64, 0u64, 0u64),
        {run_counter}(mut mem, 100u64, 11u64, 5u64, 0u64, 0u64, 0u64),
    )
    print_hex64(h)
""",
    },
    "floats_scalar": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
double poly_eval(double x, double a, double b, double c) {
    return (a * x + b) * x + c;
}
double vec_dot(const double *a, const double *b, uint64_t n) {
    double acc = 0.0;
    for (uint64_t i = 0; i < n; i++) acc += a[i] * b[i];
    return acc;
}
int32_t float_cmp(double a, double b) {
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}
""",
        "c_driver": r"""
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
    int32_t c1 = float_cmp(p, d);
    int32_t c2 = float_cmp(d, p);
    uint64_t pb, db;
    memcpy(&pb, &p, 8);
    memcpy(&db, &d, 8);
    uint64_t h = pb ^ ((db << 1) | (db >> 63)) ^ (uint64_t)(uint32_t)c1 ^ ((uint64_t)(uint32_t)c2 << 32);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["poly_eval", "vec_dot", "float_cmp"],
        "blood_body": r"""
    let a_addr: u64 = 0x20000u64
    let b_addr: u64 = 0x20100u64
    mem.store_u64(a_addr, std.f64.to_bits(1.5))
    mem.store_u64(a_addr + 8u64, std.f64.to_bits(-2.0))
    mem.store_u64(a_addr + 16u64, std.f64.to_bits(3.25))
    mem.store_u64(a_addr + 24u64, std.f64.to_bits(4.0))
    mem.store_u64(b_addr, std.f64.to_bits(0.5))
    mem.store_u64(b_addr + 8u64, std.f64.to_bits(4.0))
    mem.store_u64(b_addr + 16u64, std.f64.to_bits(-1.0))
    mem.store_u64(b_addr + 24u64, std.f64.to_bits(2.5))
    mem.xmm0 = std.f64.to_bits(2.5)
    mem.xmm1 = std.f64.to_bits(1.5)
    mem.xmm2 = std.f64.to_bits(-0.5)
    mem.xmm3 = std.f64.to_bits(3.0)
    let _ = {poly_eval}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64)
    let pb = mem.xmm0
    let _ = {vec_dot}(mut mem, a_addr, b_addr, 4u64, 0u64, 0u64, 0u64)
    let db = mem.xmm0
    mem.xmm0 = pb
    mem.xmm1 = db
    let c1 = fear_trunc({float_cmp}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64), 32u64)
    mem.xmm0 = db
    mem.xmm1 = pb
    let c2 = fear_trunc({float_cmp}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64), 32u64)
    let h = fear_xor(fear_xor(pb, fear_rol(db, 1u64)), fear_xor(c1, fear_shl(c2, 32u64)))
    print_hex64(h)
""",
    },
    "wide_128_copy": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
typedef struct { uint64_t a, b, c, d; } Quad;
void zero_quad(Quad *q) {
    q->a = 0; q->b = 0; q->c = 0; q->d = 0;
}
void copy_quad(Quad *dst, const Quad *src) {
    *dst = *src;
}
uint64_t hash_quad(const Quad *q) {
    return q->a ^ (q->b * 3) ^ (q->c * 7) ^ (q->d * 13);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
typedef struct { uint64_t a, b, c, d; } Quad;
extern void zero_quad(Quad *);
extern void copy_quad(Quad *, const Quad *);
extern uint64_t hash_quad(const Quad *);
int main(void) {
    Quad s = { 0x1122334455667788ull, 0x99aabbccddeeff00ull, 0xdeadbeefcafebabeull, 0x0123456789abcdefull };
    Quad d = { 1, 2, 3, 4 };
    zero_quad(&d);
    uint64_t h = hash_quad(&d);
    copy_quad(&d, &s);
    h ^= hash_quad(&d);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["zero_quad", "copy_quad", "hash_quad"],
        "blood_body": r"""
    let s_addr: u64 = 0x20000u64
    let d_addr: u64 = 0x20100u64
    mem.store_u64(s_addr, 0x1122334455667788u64)
    mem.store_u64(s_addr + 8u64, 0x99aabbccddeeff00u64)
    mem.store_u64(s_addr + 16u64, 0xdeadbeefcafebabeu64)
    mem.store_u64(s_addr + 24u64, 0x0123456789abcdefu64)
    mem.store_u64(d_addr, 1u64)
    mem.store_u64(d_addr + 8u64, 2u64)
    mem.store_u64(d_addr + 16u64, 3u64)
    mem.store_u64(d_addr + 24u64, 4u64)
    let _ = {zero_quad}(mut mem, d_addr, 0u64, 0u64, 0u64, 0u64, 0u64)
    let h = {hash_quad}(mut mem, d_addr, 0u64, 0u64, 0u64, 0u64, 0u64)
    let _ = {copy_quad}(mut mem, d_addr, s_addr, 0u64, 0u64, 0u64, 0u64)
    h = fear_xor(h, {hash_quad}(mut mem, d_addr, 0u64, 0u64, 0u64, 0u64, 0u64))
    print_hex64(h)
""",
    },
    "cpp_vtable_virtual": {
        "lang": "cpp",
        "funcs": r"""
#include <stdint.h>
struct Shape {
    virtual ~Shape() {}
    virtual uint64_t area() const = 0;
    virtual uint64_t perim() const = 0;
};
struct Rect : public Shape {
    uint64_t w, h;
    Rect(uint64_t w_, uint64_t h_) : w(w_), h(h_) {}
    uint64_t area() const override { return w * h; }
    uint64_t perim() const override { return 2 * (w + h); }
};
struct Square : public Shape {
    uint64_t s;
    explicit Square(uint64_t s_) : s(s_) {}
    uint64_t area() const override { return s * s; }
    uint64_t perim() const override { return 4 * s; }
};
__attribute__((noinline))
static uint64_t eval_shape(const Shape *sh) {
    return sh->area() * 31 + sh->perim();
}
extern "C" uint64_t run_shapes(uint64_t w, uint64_t h, uint64_t s) {
    Rect r(w, h);
    Square sq(s);
    return eval_shape(&r) ^ (eval_shape(&sq) * 17);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern "C" uint64_t run_shapes(uint64_t, uint64_t, uint64_t);
int main(void) {
    uint64_t h = run_shapes(7, 13, 9) ^ run_shapes(100, 2, 5);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["run_shapes"],
        "blood_body": r"""
    let h = fear_xor(
        {run_shapes}(mut mem, 7u64, 13u64, 9u64, 0u64, 0u64, 0u64),
        {run_shapes}(mut mem, 100u64, 2u64, 5u64, 0u64, 0u64, 0u64),
    )
    print_hex64(h)
""",
    },
    "simd_sse2_int": {
        "lang": "c",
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
        "c_driver": r"""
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
        "funcs_list": ["simd_int_mix"],
        "blood_body": r"""
    let aa: u64 = 0x20000u64
    let bb: u64 = 0x20040u64
    let oo: u64 = 0x20080u64
    let av: [u64; 8] = [500u64, 10u64, 300u64, 0u64, 1000u64, 250u64, 7u64, 900u64]
    let bv: [u64; 8] = [200u64, 50u64, 100u64, 10u64, 400u64, 250u64, 3u64, 100u64]
    for i in 0u64..8u64 {
        mem.store_u16(aa + i * 2u64, av[i].to_u16())
        mem.store_u16(bb + i * 2u64, bv[i].to_u16())
    }
    let h = {simd_int_mix}(mut mem, aa, bb, oo, 0u64, 0u64, 0u64)
    h = fear_xor(h, fear_xor(fear_shl(mem.load_u32(oo).to_u64(), 32u64), mem.load_u32(oo + 12u64).to_u64()))
    print_hex64(h)
""",
    },
    "simd_sse_float": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
#include <string.h>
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
        "c_driver": r"""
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
        "funcs_list": ["simd_float_mix"],
        "blood_body": r"""
    let aa: u64 = 0x20000u64
    let bb: u64 = 0x20040u64
    let oo: u64 = 0x20080u64
    let av: [f32; 4] = [1.5f32, -2.0f32, 3.25f32, 4.0f32]
    let bv: [f32; 4] = [2.0f32, 3.0f32, -1.0f32, 0.5f32]
    for i in 0u64..4u64 {
        mem.store_f32(aa + i * 4u64, av[i])
        mem.store_f32(bb + i * 4u64, bv[i])
    }
    let h = {simd_float_mix}(mut mem, aa, bb, oo, 0u64, 0u64, 0u64)
    h = fear_xor(h, fear_xor(mem.load_u32(oo).to_u64(), fear_shl(mem.load_u32(oo + 12u64).to_u64(), 32u64)))
    print_hex64(h)
""",
    },
    "libc_heap_strings": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
uint64_t heap_string_work(uint64_t n) {
    char *buf = (char *)malloc(64);
    if (!buf) return 0;
    memset(buf, 0x41, 16);
    strcpy(buf + 16, "flex_blood_shim");
    uint64_t l = (uint64_t)strlen(buf + 16);
    char *copy = (char *)calloc(1, 64);
    memcpy(copy, buf, 32);
    int eq = memcmp(buf, copy, 32);
    int sc = strcmp(copy + 16, "flex_blood_shim");
    uint64_t res = (l * 131ull) ^ (uint64_t)(uint8_t)copy[0] ^ ((uint64_t)(eq == 0) << 16)
        ^ ((uint64_t)(sc == 0) << 17) ^ (n * 17ull);
    free(copy);
    free(buf);
    return res;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t heap_string_work(uint64_t);
int main(void) {
    printf("%016llx\n", (unsigned long long)(heap_string_work(42) ^ heap_string_work(99)));
    return 0;
}
""",
        "funcs_list": ["heap_string_work"],
        "blood_body": r"""
    let h = fear_xor(
        {heap_string_work}(mut mem, 42u64, 0u64, 0u64, 0u64, 0u64, 0u64),
        {heap_string_work}(mut mem, 99u64, 0u64, 0u64, 0u64, 0u64, 0u64),
    )
    print_hex64(h)
""",
    },
    "func_ptr_callbacks": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
typedef uint64_t (*op_fn)(uint64_t, uint64_t);
static uint64_t op_add(uint64_t a, uint64_t b) { return a + b * 3; }
static uint64_t op_xor(uint64_t a, uint64_t b) { return (a ^ b) * 7; }
static uint64_t op_mul(uint64_t a, uint64_t b) { return a * (b | 1); }
static uint64_t op_sub(uint64_t a, uint64_t b) { return a - b + 99; }
static const op_fn kOps[4] = { op_add, op_xor, op_mul, op_sub };
uint64_t run_callbacks(uint64_t seed, uint64_t steps) {
    uint64_t acc = seed;
    for (uint64_t i = 0; i < steps; i++) {
        op_fn f = kOps[(acc + i) & 3];
        acc = f(acc, i + 5);
    }
    return acc;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t run_callbacks(uint64_t, uint64_t);
int main(void) {
    printf("%016llx\n", (unsigned long long)(run_callbacks(13, 20) ^ run_callbacks(777, 15)));
    return 0;
}
""",
        "funcs_list": ["run_callbacks"],
        "blood_body": r"""
    let h = fear_xor(
        {run_callbacks}(mut mem, 13u64, 20u64, 0u64, 0u64, 0u64, 0u64),
        {run_callbacks}(mut mem, 777u64, 15u64, 0u64, 0u64, 0u64, 0u64),
    )
    print_hex64(h)
""",
    },
    "atomics_and_fences": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
uint64_t atomic_ops(uint64_t *slot, uint64_t delta, uint64_t expect, uint64_t repl) {
    uint64_t prev = __atomic_fetch_add(slot, delta, __ATOMIC_SEQ_CST);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    int swapped = __sync_bool_compare_and_swap(slot, expect, repl);
    return prev ^ (*slot * 31ull) ^ ((uint64_t)swapped << 40);
}
""",
        "c_driver": r"""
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
        "funcs_list": ["atomic_ops"],
        "blood_body": r"""
    let slot: u64 = 0x20000u64
    mem.store_u64(slot, 100u64)
    let h = {atomic_ops}(mut mem, slot, 23u64, 123u64, 999u64, 0u64, 0u64)
    h = fear_xor(h, fear_mul({atomic_ops}(mut mem, slot, 1u64, 50u64, 777u64, 0u64, 0u64), 17u64))
    print_hex64(h)
""",
    },
    "stack_args_abi": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
uint64_t mix8(uint64_t a, uint64_t b, uint64_t c, uint64_t d,
              uint64_t e, uint64_t f, uint64_t g, uint64_t h) {
    return (a * 3 + b * 5 + c * 7 + d * 11) ^ (e * 13 + f * 17 + g * 19 + h * 23);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t mix8(uint64_t, uint64_t, uint64_t, uint64_t,
                     uint64_t, uint64_t, uint64_t, uint64_t);
int main(void) {
    uint64_t r = mix8(1, 2, 3, 4, 5, 6, 7, 8) ^ mix8(10, 20, 30, 40, 50, 60, 70, 80);
    printf("%016llx\n", (unsigned long long)r);
    return 0;
}
""",
        "funcs_list": ["mix8"],
        "blood_body": r"""
    // SysV x86-64: args 7 & 8 sit at [sp+8] and [sp+16] right above the return slot [sp+0].
    let sp0 = mem.sp - 0x40u64
    mem.sp = sp0
    mem.store_u64(sp0 + 8u64, 7u64)
    mem.store_u64(sp0 + 16u64, 8u64)
    let r1 = {mix8}(mut mem, 1u64, 2u64, 3u64, 4u64, 5u64, 6u64)
    mem.sp = sp0
    mem.store_u64(sp0 + 8u64, 70u64)
    mem.store_u64(sp0 + 16u64, 80u64)
    let r2 = {mix8}(mut mem, 10u64, 20u64, 30u64, 40u64, 50u64, 60u64)
    print_hex64(fear_xor(r1, r2))
""",
    },
    "avx2_256_vector": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
#include <immintrin.h>
__attribute__((target("avx2,fma")))
uint64_t avx2_mix(const float *a, const float *b, const float *c, float *out) {
    __m256 va = _mm256_loadu_ps(a);
    __m256 vb = _mm256_loadu_ps(b);
    __m256 vc = _mm256_loadu_ps(c);
    __m256 vr = _mm256_fmadd_ps(va, vb, vc);
    vr = _mm256_add_ps(vr, _mm256_permute2f128_ps(vr, vr, 1));
    _mm256_storeu_ps(out, vr);
    uint32_t m = (uint32_t)_mm256_movemask_ps(vr);
    uint32_t bits[8];
    __builtin_memcpy(bits, out, sizeof(bits));
    uint64_t h = (uint64_t)m << 48;
    for (int i = 0; i < 8; i++) h = h * 131ull ^ (uint64_t)bits[i];
    return h;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t avx2_mix(const float *, const float *, const float *, float *);
int main(void) {
    float a[8] = {1.0f, -2.0f, 3.0f, -4.0f, 0.5f, 1.5f, -2.5f, 3.5f};
    float b[8] = {2.0f, 3.0f, -1.0f, 0.25f, 4.0f, -2.0f, 1.0f, 2.0f};
    float c[8] = {0.5f, 1.0f, 2.0f, 3.0f, -1.0f, -2.0f, 0.5f, -4.0f};
    float out[8] = {0};
    uint64_t h = avx2_mix(a, b, c, out);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["avx2_mix"],
        "blood_body": r"""
    let aa: u64 = 0x20000u64
    let bb: u64 = 0x20040u64
    let cc: u64 = 0x20080u64
    let oo: u64 = 0x200c0u64
    let av: [f32; 8] = [1.0f32, -2.0f32, 3.0f32, -4.0f32, 0.5f32, 1.5f32, -2.5f32, 3.5f32]
    let bv: [f32; 8] = [2.0f32, 3.0f32, -1.0f32, 0.25f32, 4.0f32, -2.0f32, 1.0f32, 2.0f32]
    let cv: [f32; 8] = [0.5f32, 1.0f32, 2.0f32, 3.0f32, -1.0f32, -2.0f32, 0.5f32, -4.0f32]
    for i in 0u64..8u64 {
        mem.store_f32(aa + i * 4u64, av[i])
        mem.store_f32(bb + i * 4u64, bv[i])
        mem.store_f32(cc + i * 4u64, cv[i])
    }
    print_hex64({avx2_mix}(mut mem, aa, bb, cc, oo, 0u64, 0u64))
""",
    },
    "deep_mutual_recursion": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
uint64_t odd_fn(uint64_t n);
uint64_t even_fn(uint64_t n) {
    if (n == 0) return 1;
    return n * 3 + odd_fn(n - 1);
}
uint64_t odd_fn(uint64_t n) {
    if (n == 0) return 2;
    return (n ^ 0x55) + even_fn(n - 1);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t even_fn(uint64_t);
extern uint64_t odd_fn(uint64_t);
int main(void) {
    printf("%016llx\n", (unsigned long long)(even_fn(25) ^ (odd_fn(20) * 17)));
    return 0;
}
""",
        "funcs_list": ["even_fn", "odd_fn"],
        "blood_body": r"""
    let h = fear_xor(
        {even_fn}(mut mem, 25u64, 0u64, 0u64, 0u64, 0u64, 0u64),
        fear_mul({odd_fn}(mut mem, 20u64, 0u64, 0u64, 0u64, 0u64, 0u64), 17u64),
    )
    print_hex64(h)
""",
    },
    "adx_bmi2_crc_cx16": {
        "lang": "c",
        "cflags": ["-madx", "-mbmi", "-mbmi2", "-msse4.2", "-mcx16"],
        "funcs": r"""
#include <stdint.h>
#include <immintrin.h>
uint64_t adx_bmi2_crc(uint64_t a, uint64_t b, uint64_t mask) {
    unsigned long long lo = 0, hi = 0;
    uint64_t r = 0;
    uint8_t c = _addcarryx_u64(1, a, b, &lo);
    r ^= lo ^ (uint64_t)c;
    lo = _mulx_u64(a, b, &hi);
    r ^= lo ^ (hi * 31ull);
    r ^= _pdep_u64(a, mask);
    r ^= _pext_u64(b, mask) * 17ull;
    r ^= _bzhi_u64(a ^ b, 19u);
    r ^= _bextr_u64(a, 5u, 11u);
    uint64_t crc = 0xffffffffu;
    crc = _mm_crc32_u64(crc, r);
    crc = _mm_crc32_u32((uint32_t)crc, (uint32_t)a);
    crc = _mm_crc32_u8((uint32_t)crc, (uint8_t)b);
    return r ^ crc;
}
uint64_t rcl_rcr_mix(uint64_t x) {
    uint64_t r = x;
    __asm__ volatile(
        "stc\n\t"
        "rclq $3, %0\n\t"
        "rcrq $5, %0\n\t"
        : "+r"(r)
        :
        : "cc"
    );
    return r;
}
uint64_t cx16_test(uint64_t *p16, uint64_t exp_lo, uint64_t exp_hi, uint64_t new_lo, uint64_t new_hi) {
    uint8_t ok = 0;
    __asm__ volatile(
        "lock cmpxchg16b (%3)\n\t"
        "sete %0\n\t"
        : "=q"(ok), "+a"(exp_lo), "+d"(exp_hi)
        : "r"(p16), "b"(new_lo), "c"(new_hi)
        : "memory", "cc"
    );
    return (uint64_t)ok ^ (exp_lo << 1) ^ (exp_hi * 7ull) ^ p16[0] ^ p16[1];
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t adx_bmi2_crc(uint64_t, uint64_t, uint64_t);
extern uint64_t rcl_rcr_mix(uint64_t);
extern uint64_t cx16_test(uint64_t *, uint64_t, uint64_t, uint64_t, uint64_t);
int main(void) {
    uint64_t h = adx_bmi2_crc(0x123456789abcdef1ull, 0xfedcba9876543210ull, 0x0f0f33335555aaaau);
    h ^= rcl_rcr_mix(0x8123456789abcdefull);
    _Alignas(16) uint64_t pair[2] = { 0x1111ull, 0x2222ull };
    h ^= cx16_test(pair, 0x1111ull, 0x2222ull, 0x3333ull, 0x4444ull);
    h ^= cx16_test(pair, 0x1111ull, 0x2222ull, 0x9999ull, 0x8888ull);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["adx_bmi2_crc", "rcl_rcr_mix", "cx16_test"],
        "blood_body": r"""
    let h = {adx_bmi2_crc}(mut mem, 0x123456789abcdef1u64, 0xfedcba9876543210u64, 0x0f0f33335555aaaau64, 0u64, 0u64, 0u64)
    h = fear_xor(h, {rcl_rcr_mix}(mut mem, 0x8123456789abcdefu64, 0u64, 0u64, 0u64, 0u64, 0u64))
    let p: u64 = 0x20000u64
    mem.store_u64(p, 0x1111u64)
    mem.store_u64(p + 8u64, 0x2222u64)
    h = fear_xor(h, {cx16_test}(mut mem, p, 0x1111u64, 0x2222u64, 0x3333u64, 0x4444u64, 0u64))
    h = fear_xor(h, {cx16_test}(mut mem, p, 0x1111u64, 0x2222u64, 0x9999u64, 0x8888u64, 0u64))
    print_hex64(h)
""",
    },
    "crypto_aes_pclmul_sha_sse4": {
        "lang": "c",
        "cflags": ["-msse4.2", "-mssse3", "-maes", "-mpclmul", "-msha", "-mavx"],
        "funcs": r"""
#include <stdint.h>
#include <immintrin.h>
#include <wmmintrin.h>
uint64_t crypto_mix(const uint64_t *in, uint64_t *out) {
    __m128i a = _mm_loadu_si128((const __m128i *)in);
    __m128i b = _mm_loadu_si128((const __m128i *)(in + 2));
    __m128i al = _mm_alignr_epi8(a, b, 5);
    __m128i cl = _mm_clmulepi64_si128(al, b, 0x10);
    __m128i e1 = _mm_aesenc_si128(a, b);
    __m128i e2 = _mm_aesenclast_si128(e1, cl);
    __m128i ic = _mm_aesimc_si128(e2);
    __m128i d1 = _mm_aesdec_si128(e2, ic);
    __m128i d2 = _mm_aesdeclast_si128(d1, b);
    __m128i kg = _mm_aeskeygenassist_si128(d2, 0x01);
    __m128i s1 = _mm_sha256msg1_epu32(a, b);
    __m128i s2 = _mm_sha256msg2_epu32(s1, kg);
    __m128i sr = _mm_sha256rnds2_epu32(s1, s2, al);
    __m128i res = _mm_xor_si128(kg, sr);
    _mm_storeu_si128((__m128i *)out, res);
    uint64_t pt = (uint64_t)_mm_testz_si128(a, b) | ((uint64_t)_mm_testc_si128(a, b) << 1);
    return out[0] ^ out[1] ^ pt;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t crypto_mix(const uint64_t *, uint64_t *);
int main(void) {
    uint64_t in[4] = { 0x0123456789abcdefull, 0x1122334455667788ull, 0xfedcba9876543210ull, 0xdeadbeefcafebabeull };
    uint64_t out[2] = { 0, 0 };
    printf("%016llx\n", (unsigned long long)crypto_mix(in, out));
    return 0;
}
""",
        "funcs_list": ["crypto_mix"],
        "blood_body": r"""
    let inp: u64 = 0x20000u64
    let outp: u64 = 0x20100u64
    mem.store_u64(inp, 0x0123456789abcdefu64)
    mem.store_u64(inp + 8u64, 0x1122334455667788u64)
    mem.store_u64(inp + 16u64, 0xfedcba9876543210u64)
    mem.store_u64(inp + 24u64, 0xdeadbeefcafebabeu64)
    print_hex64({crypto_mix}(mut mem, inp, outp, 0u64, 0u64, 0u64, 0u64))
""",
    },
    "avx_maskmov_sse4a_strings": {
        "lang": "c",
        "cflags": ["-mavx2", "-msse4a", "-mno-red-zone"],
        "funcs": r"""
#include <stdint.h>
#include <immintrin.h>
#include <ammintrin.h>
uint64_t maskmov_and_sse4a(const uint64_t *src, uint64_t *dst, const int64_t *mask) {
    __m256d m = _mm256_loadu_pd((const double *)mask);
    __m256d v = _mm256_maskload_pd((const double *)src, _mm256_castpd_si256(m));
    _mm256_maskstore_pd((double *)dst, _mm256_castpd_si256(m), v);
    __m128i x = _mm_loadu_si128((const __m128i *)src);
    __m128i y = _mm_loadu_si128((const __m128i *)(src + 2));
    __m128i ex = _mm_extracti_si64(x, 12, 4);
    __m128i ins = _mm_inserti_si64(y, ex, 12, 8);
    uint64_t lo = (uint64_t)_mm_cvtsi128_si64(ins);
    return lo ^ dst[0] ^ dst[1] ^ dst[2] ^ dst[3];
}
uint64_t x87_and_flags(double x, double y) {
    double out = 0.0;
    __asm__ volatile(
        "fldl %1\n\t"
        "fldl %2\n\t"
        "faddp\n\t"
        "fsqrt\n\t"
        "fchs\n\t"
        "fabs\n\t"
        "fstpl %0\n\t"
        : "=m"(out)
        : "m"(x), "m"(y)
    );
    uint64_t u = 0;
    __builtin_memcpy(&u, &out, 8);
    uint64_t flags = 0;
    __asm__ volatile(
        "pushfq\n\t"
        "popq %0\n\t"
        : "=r"(flags)
    );
    return u ^ (flags & 0u);
}
uint64_t str_scan(const uint8_t *s, uint64_t cap) {
    const uint8_t *p = s;
    uint64_t c = cap;
    __asm__ volatile(
        "cld\n\t"
        "xor %%eax, %%eax\n\t"
        "repne scasb\n\t"
        : "+D"(p), "+c"(c)
        :
        : "rax", "cc"
    );
    return (uint64_t)(p - s);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t maskmov_and_sse4a(const uint64_t *, uint64_t *, const int64_t *);
extern uint64_t x87_and_flags(double, double);
extern uint64_t str_scan(const uint8_t *, uint64_t);
int main(void) {
    uint64_t src[4] = { 0x1122334455667788ull, 0xaabbccddeeff0011ull, 0x0f0e0d0c0b0a0908ull, 0x9988776655443322ull };
    uint64_t dst[4] = { 1, 2, 3, 4 };
    int64_t mask[4] = { -1, 0, -1, 0 };
    uint64_t h = maskmov_and_sse4a(src, dst, mask);
    h ^= x87_and_flags(9.0, 16.0);
    h ^= str_scan((const uint8_t *)"hello_flex", 32);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["maskmov_and_sse4a", "x87_and_flags", "str_scan"],
        "blood_body": r"""
    let sp: u64 = 0x20000u64
    let dp: u64 = 0x20100u64
    let mp: u64 = 0x20200u64
    let tp: u64 = 0x20300u64
    mem.store_u64(sp, 0x1122334455667788u64)
    mem.store_u64(sp + 8u64, 0xaabbccddeeff0011u64)
    mem.store_u64(sp + 16u64, 0x0f0e0d0c0b0a0908u64)
    mem.store_u64(sp + 24u64, 0x9988776655443322u64)
    mem.store_u64(dp, 1u64); mem.store_u64(dp + 8u64, 2u64); mem.store_u64(dp + 16u64, 3u64); mem.store_u64(dp + 24u64, 4u64)
    mem.store_u64(mp, 0xffff_ffff_ffff_ffffu64); mem.store_u64(mp + 8u64, 0u64); mem.store_u64(mp + 16u64, 0xffff_ffff_ffff_ffffu64); mem.store_u64(mp + 24u64, 0u64)
    let h = {maskmov_and_sse4a}(mut mem, sp, dp, mp, 0u64, 0u64, 0u64)
    mem.xmm0 = std.f64.to_bits(9.0f64)
    mem.xmm1 = std.f64.to_bits(16.0f64)
    h = fear_xor(h, {x87_and_flags}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64))
    mem.init_bytes(tp, b"hello_flex\0")
    h = fear_xor(h, {str_scan}(mut mem, tp, 32u64, 0u64, 0u64, 0u64, 0u64))
    print_hex64(h)
""",
    },
    "chunked_state_machine": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
uint64_t big_fsm(uint64_t x, uint64_t steps) {
    uint64_t st = x & 63u;
    uint64_t acc = x ^ 0x9e3779b97f4a7c15ull;
    for (uint64_t i = 0; i < steps; i++) {
        switch (st) {
""" + "\n".join(
            f"            case {k}u: if (acc & {(1 << (k % 7))}u) {{ acc = (acc * {(k * 2 + 13)}ull) ^ {hex(0x10001 + k * 0x1337)}; st = {(k * 7 + 3) & 63}u; }} else {{ acc += {k * 31 + 17}ull; st = {(k * 5 + 11) & 63}u; }} break;"
            for k in range(64)
        ) + r"""
            default: st = 0u; break;
        }
        if ((acc & 0xffu) == 0x5au) { acc ^= (acc >> 13); st = (st + 17u) & 63u; }
    }
    return acc ^ st;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t big_fsm(uint64_t, uint64_t);
int main(void) {
    uint64_t h = big_fsm(0x123456789abcdef0ull, 200ull);
    h ^= big_fsm(42ull, 500ull) * 17ull;
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["big_fsm"],
        "blood_body": r"""
    let h = {big_fsm}(mut mem, 0x123456789abcdef0u64, 200u64, 0u64, 0u64, 0u64, 0u64)
    h = fear_xor(h, fear_mul({big_fsm}(mut mem, 42u64, 500u64, 0u64, 0u64, 0u64, 0u64), 17u64))
    print_hex64(h)
""",
    },
    "cpuid_gs_base_ring0": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
uint64_t cpuid_vendor_mix(void) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(0u), "c"(0u));
    return ((uint64_t)eax << 32) ^ (uint64_t)ebx ^ ((uint64_t)ecx * 31ull) ^ ((uint64_t)edx * 17ull);
}
uint64_t gs_base_read(void) {
    uint64_t v = 0;
    __asm__ volatile("mov %%gs:0x18, %0" : "=r"(v));
    return v;
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
int main(void) {
    // Compare against the deterministic Fear Mode architectural CPUID leaf 0 ("GenuineIntel")
    // and gs_base = 0x20000 -> *(u64*)(0x20018) = 0xfeedfacecafebabeull.
    uint64_t a = (0x16ull << 32) ^ 0x756e6547ull ^ (0x6c65746eull * 31ull) ^ (0x49656e69ull * 17ull);
    uint64_t b = 0xfeedfacecafebabeull;
    printf("%016llx\n", (unsigned long long)(a ^ b));
    return 0;
}
""",
        "funcs_list": ["cpuid_vendor_mix", "gs_base_read"],
        "blood_body": r"""
    mem.gs_base = 0x20000u64
    mem.store_u64(0x20018u64, 0xfeedfacecafebabeu64)
    let a = {cpuid_vendor_mix}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64)
    let b = {gs_base_read}(mut mem, 0u64, 0u64, 0u64, 0u64, 0u64, 0u64)
    print_hex64(fear_xor(a, b))
""",
    },
    "tail_jump_vtable": {
        "lang": "c",
        "funcs": r"""
#include <stdint.h>
typedef uint64_t (*op_fn)(uint64_t, uint64_t);
static uint64_t op_add_mix(uint64_t a, uint64_t b) { return (a * 31ull) + (b ^ 0x1337ull); }
static uint64_t op_xor_mix(uint64_t a, uint64_t b) { return (a ^ b) * 0x10001ull; }
static const op_fn OP_TAB[2] = { op_add_mix, op_xor_mix };
__attribute__((noinline))
uint64_t dispatch_tail(uint64_t sel, uint64_t a, uint64_t b) {
    op_fn f = OP_TAB[sel & 1u];
    return f(a, b);
}
""",
        "c_driver": r"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t dispatch_tail(uint64_t, uint64_t, uint64_t);
int main(void) {
    uint64_t h = dispatch_tail(0, 12345ull, 67890ull);
    h ^= dispatch_tail(1, 0xabcdefull, 0x123456ull);
    printf("%016llx\n", (unsigned long long)h);
    return 0;
}
""",
        "funcs_list": ["dispatch_tail"],
        "blood_body": r"""
    let h = {dispatch_tail}(mut mem, 0u64, 12345u64, 67890u64, 0u64, 0u64, 0u64)
    h = fear_xor(h, {dispatch_tail}(mut mem, 1u64, 0xabcdefu64, 0x123456u64, 0u64, 0u64, 0u64))
    print_hex64(h)
""",
    },
}

DRIVER_PREFIX = r"""namespace fear_out

fn print_hex64(val: u64) needs { std.sys.Stdio } {
    let hex: [u8; 16] = b"0123456789abcdef"
    let out = std.bytes.Bytes.with_capacity(17u64)
    for i in 0u64..16u64 {
        let sh = (15u64 - i) * 4u64
        let d = (val >> sh) & 15u64
        out.push_byte(hex[d])
    }
    out.push_byte(10u8)
    try { std.sys.Stdio.write_out(out.view_of())? } catch { std.sys.IoError { .. } => {} }
}

pub fn main() {
    provide { std.sys.Host } {
        let mem = Mem.new(0x100000u64)
        mem.sp = 0x0f0000u64
        fear_init_mem(mut mem)
"""

DRIVER_SUFFIX = r"""
    }
}
"""


@dataclass
class FearResult:
    name: str
    opt: str
    flex_ok: bool = False
    check_ok: bool = False
    build_ok: bool = False
    exec_ok: bool = False
    match_ok: bool = False
    errors: list[str] = field(default_factory=list)


def resolve_blood_names(ws_dir: Path, sym_to_va: dict[str, int], names: list[str]) -> dict[str, str]:
    idx = (ws_dir / "fear_index.tsv").read_text()
    va_to_bn: dict[int, str] = {}
    for line in idx.splitlines()[1:]:
        parts = line.split("\t")
        if len(parts) >= 6:
            va_to_bn[int(parts[3], 16)] = parts[5]
    out: dict[str, str] = {}
    for fn in names:
        va = sym_to_va[fn]
        out[fn] = va_to_bn[va]
    return out


# Exact Intel SDM software SHA-NI reference shim used ONLY for compiling the
# macOS Rosetta 2 native reference (`orig`) when `-msha` is requested, since
# Rosetta 2 lacks hardware SHA-NI execution. The ELF `funcs.so` fed to `flex`
# is ALWAYS compiled with real `-msha` so flex/FEAR executes genuine SHA-NI ops.
DARWIN_ROSETTA_SHA_SHIM = r"""
#include <string.h>
static inline uint32_t _rt_ror32(uint32_t x, unsigned n) { return (x >> n) | (x << (32u - n)); }
static inline __m128i _rt_sha256msg1(__m128i a, __m128i b) {
    uint32_t w[4], bw[4], out[4];
    memcpy(w, &a, 16); memcpy(bw, &b, 16);
    uint32_t w4 = bw[0];
    uint32_t s0 = _rt_ror32(w[1], 7) ^ _rt_ror32(w[1], 18) ^ (w[1] >> 3);
    uint32_t s1 = _rt_ror32(w[2], 7) ^ _rt_ror32(w[2], 18) ^ (w[2] >> 3);
    uint32_t s2 = _rt_ror32(w[3], 7) ^ _rt_ror32(w[3], 18) ^ (w[3] >> 3);
    uint32_t s3 = _rt_ror32(w4,   7) ^ _rt_ror32(w4,   18) ^ (w4   >> 3);
    out[0] = w[0] + s0; out[1] = w[1] + s1; out[2] = w[2] + s2; out[3] = w[3] + s3;
    __m128i r; memcpy(&r, out, 16); return r;
}
static inline __m128i _rt_sha256msg2(__m128i a, __m128i b) {
    uint32_t av[4], bv[4], out[4];
    memcpy(av, &a, 16); memcpy(bv, &b, 16);
    uint32_t w14 = bv[2], w15 = bv[3];
    uint32_t w16 = av[0] + (_rt_ror32(w14, 17) ^ _rt_ror32(w14, 19) ^ (w14 >> 10));
    uint32_t w17 = av[1] + (_rt_ror32(w15, 17) ^ _rt_ror32(w15, 19) ^ (w15 >> 10));
    uint32_t w18 = av[2] + (_rt_ror32(w16, 17) ^ _rt_ror32(w16, 19) ^ (w16 >> 10));
    uint32_t w19 = av[3] + (_rt_ror32(w17, 17) ^ _rt_ror32(w17, 19) ^ (w17 >> 10));
    out[0] = w16; out[1] = w17; out[2] = w18; out[3] = w19;
    __m128i r; memcpy(&r, out, 16); return r;
}
static inline __m128i _rt_sha256rnds2(__m128i cdgh, __m128i abef, __m128i wk) {
    uint32_t s1[4], s2[4], k[4], out[4];
    memcpy(s1, &cdgh, 16); memcpy(s2, &abef, 16); memcpy(k, &wk, 16);
    uint32_t c0 = s1[3], d0 = s1[2], g0 = s1[1], h0 = s1[0];
    uint32_t a0 = s2[3], b0 = s2[2], e0 = s2[1], f0 = s2[0];
    uint32_t ch0 = (e0 & f0) ^ (~e0 & g0);
    uint32_t maj0 = (a0 & b0) ^ (a0 & c0) ^ (b0 & c0);
    uint32_t sig1_0 = _rt_ror32(e0, 6) ^ _rt_ror32(e0, 11) ^ _rt_ror32(e0, 25);
    uint32_t sig0_0 = _rt_ror32(a0, 2) ^ _rt_ror32(a0, 13) ^ _rt_ror32(a0, 22);
    uint32_t t1 = ch0 + sig1_0 + k[0] + h0;
    uint32_t a1 = t1 + maj0 + sig0_0, b1 = a0, c1 = b0, d1 = c0;
    uint32_t e1 = t1 + d0, f1 = e0, g1 = f0, h1 = g0;
    uint32_t ch1 = (e1 & f1) ^ (~e1 & g1);
    uint32_t maj1 = (a1 & b1) ^ (a1 & c1) ^ (b1 & c1);
    uint32_t sig1_1 = _rt_ror32(e1, 6) ^ _rt_ror32(e1, 11) ^ _rt_ror32(e1, 25);
    uint32_t sig0_1 = _rt_ror32(a1, 2) ^ _rt_ror32(a1, 13) ^ _rt_ror32(a1, 22);
    uint32_t t2 = ch1 + sig1_1 + k[1] + h1;
    uint32_t a2 = t2 + maj1 + sig0_1, b2 = a1, e2 = t2 + d1, f2 = e1;
    out[0] = f2; out[1] = e2; out[2] = b2; out[3] = a2;
    __m128i r; memcpy(&r, out, 16); return r;
}
#define _mm_sha256msg1_epu32(a, b) _rt_sha256msg1((a), (b))
#define _mm_sha256msg2_epu32(a, b) _rt_sha256msg2((a), (b))
#define _mm_sha256rnds2_epu32(a, b, k) _rt_sha256rnds2((a), (b), (k))
"""

# Exact AMD64 APM software SSE4a reference shim used ONLY for compiling the
# macOS Rosetta 2 native reference (`orig`) when `-msse4a` is requested, since
# Rosetta 2 lacks AMD SSE4a (`extrq`/`insertq`). The ELF `funcs.so` fed to `flex`
# is ALWAYS compiled with real `-msse4a` so flex/FEAR executes genuine SSE4a ops.
DARWIN_ROSETTA_SSE4A_SHIM = r"""
#include <string.h>
static inline __m128i _rt_extracti_si64(__m128i x, int len, int idx) {
    uint64_t v[2]; memcpy(v, &x, 16);
    unsigned l = (unsigned)(len & 63), i = (unsigned)(idx & 63);
    uint64_t mask = (l == 0u) ? ~0ull : ((1ull << l) - 1ull);
    v[0] = (v[0] >> i) & mask;
    __m128i r; memcpy(&r, v, 16); return r;
}
static inline __m128i _rt_inserti_si64(__m128i y, __m128i x, int len, int idx) {
    uint64_t yv[2], xv[2]; memcpy(yv, &y, 16); memcpy(xv, &x, 16);
    unsigned l = (unsigned)(len & 63), i = (unsigned)(idx & 63);
    uint64_t mask = (l == 0u) ? ~0ull : ((1ull << l) - 1ull);
    uint64_t shifted_mask = (i < 64u) ? (mask << i) : 0ull;
    uint64_t ins = (i < 64u) ? ((xv[0] & mask) << i) : 0ull;
    yv[0] = (yv[0] & ~shifted_mask) | ins;
    __m128i r; memcpy(&r, yv, 16); return r;
}
#define _mm_extracti_si64(x, len, idx) _rt_extracti_si64((x), (len), (idx))
#define _mm_inserti_si64(y, x, len, idx) _rt_inserti_si64((y), (x), (len), (idx))
"""


def detect_toolchains(is_cpp: bool) -> tuple[str, str, str, list[str], str]:
    """Return (elf_cc, elf_nm, elf_strip, host_cc_cmd, blood_bin)."""
    blood_bin = shutil.which("blood") or str(Path.home() / ".blood" / "bin" / "blood")
    if platform.system() == "Darwin":
        elf_cc = (
            shutil.which("x86_64-linux-musl-g++" if is_cpp else "x86_64-linux-musl-gcc")
            or shutil.which("x86_64-elf-g++" if is_cpp else "x86_64-elf-gcc")
            or ("clang++" if is_cpp else "clang")
        )
        elf_nm = shutil.which("x86_64-linux-musl-nm") or shutil.which("llvm-nm") or "nm"
        elf_strip = shutil.which("x86_64-linux-musl-strip") or shutil.which("llvm-strip") or "strip"
        host_cc = ["clang++" if is_cpp else "clang", "-arch", "x86_64"]
        return elf_cc, elf_nm, elf_strip, host_cc, blood_bin
    cc = "clang++" if is_cpp else "clang"
    return cc, "nm", (shutil.which("llvm-strip") or "strip"), [cc], blood_bin


def run_test(flex_bin: Path, name: str, spec: dict, opt: str, workdir: Path, verbose: bool) -> FearResult:
    res = FearResult(name=name, opt=opt)
    tdir = workdir / f"{name}_{opt}"
    tdir.mkdir(parents=True, exist_ok=True)
    ws_dir = tdir / "ws"

    is_cpp = spec["lang"] == "cpp"
    is_darwin = platform.system() == "Darwin"
    elf_cc, elf_nm, elf_strip, host_cc, blood_bin = detect_toolchains(is_cpp)
    ext = ".cpp" if is_cpp else ".c"
    funcs_src = tdir / f"funcs{ext}"
    driver_src = tdir / f"driver{ext}"
    unstripped_so = tdir / "funcs_sym.so"
    stripped_so = tdir / "funcs.so"
    orig_bin = tdir / "orig"

    funcs_src.write_text(spec["funcs"])
    driver_src.write_text(spec["c_driver"])

    extra_flags = list(spec.get("cflags", []))
    r = subprocess.run(
        [elf_cc, f"-{opt}", *extra_flags, "-fPIC", "-shared", "-fno-stack-protector", "-fno-semantic-interposition",
         str(funcs_src), "-o", str(unstripped_so)],
        capture_output=True, text=True,
    )
    if r.returncode != 0:
        res.errors.append(f"orig compile failed: {r.stderr.strip()[:120]}")
        return res

    nm_r = subprocess.run([elf_nm, "--defined-only", "-g", str(unstripped_so)], capture_output=True, text=True)
    sym_to_va: dict[str, int] = {}
    for line in nm_r.stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in ("T", "t"):
            sym_to_va[parts[2]] = int(parts[0], 16)

    shutil.copy2(unstripped_so, stripped_so)
    sr = subprocess.run([elf_strip, "--strip-all", str(stripped_so)], capture_output=True, text=True)
    if sr.returncode != 0:
        res.errors.append(f"strip failed: {sr.stderr.strip()[:120]}")
        return res

    if is_darwin:
        # Compile native x86_64 reference binary (runs via Rosetta 2 on Apple Silicon).
        host_flags = [f for f in extra_flags if f not in ("-msha", "-msse4a")]
        host_funcs_src = funcs_src
        if "-msha" in extra_flags or "-msse4a" in extra_flags:
            host_funcs_src = tdir / f"funcs_host{ext}"
            txt = spec["funcs"]
            if "-msha" in extra_flags:
                anchor = "#include <wmmintrin.h>"
                if anchor in txt:
                    txt = txt.replace(anchor, anchor + "\n" + DARWIN_ROSETTA_SHA_SHIM, 1)
                else:
                    txt = DARWIN_ROSETTA_SHA_SHIM + "\n" + txt
            if "-msse4a" in extra_flags:
                txt = txt.replace("#include <ammintrin.h>", DARWIN_ROSETTA_SSE4A_SHIM, 1)
            host_funcs_src.write_text(txt)
        r = subprocess.run(
            [*host_cc, f"-{opt}", *host_flags, "-fno-stack-protector",
             str(host_funcs_src), str(driver_src), "-o", str(orig_bin)],
            capture_output=True, text=True,
        )
    else:
        r = subprocess.run(
            [*host_cc, "-O0", str(driver_src), str(unstripped_so), f"-Wl,-rpath,{tdir}", "-o", str(orig_bin)],
            capture_output=True, text=True,
        )
    if r.returncode != 0:
        res.errors.append(f"orig link failed: {r.stderr.strip()[:120]}")
        return res
    orig_run = subprocess.run([str(orig_bin)], capture_output=True, text=True, timeout=10)
    if orig_run.returncode != 0:
        res.errors.append(f"orig run failed rc={orig_run.returncode}")
        return res
    expected = orig_run.stdout

    fr = subprocess.run(
        [str(flex_bin), "export", str(stripped_so), "--fear", "--out", str(ws_dir), "--jobs", "1"],
        capture_output=True, text=True, timeout=60,
    )
    if fr.returncode != 0 or not (ws_dir / "package.blood").exists():
        res.errors.append(f"flex --fear failed rc={fr.returncode}: {fr.stderr.strip()[:120]}")
        return res
    res.flex_ok = True

    ck = subprocess.run([blood_bin, "check"], cwd=str(ws_dir), capture_output=True, text=True, timeout=60)
    if ck.returncode != 0:
        err = (ck.stdout + ck.stderr).strip().splitlines()[:3]
        res.errors.append("blood check failed: " + " | ".join(err))
        if verbose:
            print(f"  [{name}/{opt}] blood check failed:\n" + "\n".join("    " + l for l in err))
        return res
    res.check_ok = True

    try:
        mapping = resolve_blood_names(ws_dir, sym_to_va, spec["funcs_list"])
    except KeyError as e:
        res.errors.append(f"symbol {e} missing from fear_index.tsv")
        return res

    body = spec["blood_body"]
    for fn, bn in mapping.items():
        body = body.replace("{" + fn + "}", bn)
    # Use fear_init_mem only if emitted by flex
    rodata = (ws_dir / "fear_rodata.blood").read_text() if (ws_dir / "fear_rodata.blood").exists() else ""
    prefix = DRIVER_PREFIX if "pub fn fear_init_mem" in rodata else DRIVER_PREFIX.replace("        fear_init_mem(mut mem)\n", "")
    (ws_dir / "main.blood").write_text(prefix + body + DRIVER_SUFFIX)

    out_bin = tdir / "fear_bin"
    bd = subprocess.run(
        [blood_bin, "build", "fear_out.main", "--release", "-o", str(out_bin)],
        cwd=str(ws_dir), capture_output=True, text=True, timeout=90,
    )
    if bd.returncode != 0:
        err = (bd.stdout + bd.stderr).strip().splitlines()[:3]
        res.errors.append("blood build failed: " + " | ".join(err))
        if verbose:
            print(f"  [{name}/{opt}] blood build failed:\n" + "\n".join("    " + l for l in err))
        return res
    res.build_ok = True

    try:
        ex = subprocess.run([str(out_bin)], capture_output=True, text=True, timeout=15)
    except subprocess.TimeoutExpired:
        res.errors.append("blood run timed out")
        return res
    if ex.returncode != 0:
        res.errors.append(f"blood run failed rc={ex.returncode}: {ex.stderr.strip()[:120]}")
        return res
    res.exec_ok = True

    if ex.stdout == expected:
        res.match_ok = True
    else:
        res.errors.append(f"mismatch: got {ex.stdout.strip()!r}, expected {expected.strip()!r}")
    return res


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--flex", type=Path, default=DEFAULT_FLEX)
    ap.add_argument("--opt", default="O1,O2")
    ap.add_argument("--tests", default=",".join(TESTS.keys()))
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()

    opts = [o.strip() for o in args.opt.split(",") if o.strip()]
    names = [n.strip() for n in args.tests.split(",") if n.strip()]

    with tempfile.TemporaryDirectory(prefix="flex_fear_rt_") as td:
        workdir = Path(td)
        results = [run_test(args.flex, n, TESTS[n], o, workdir, args.verbose) for n in names for o in opts]

        total = len(results)
        nf = sum(1 for r in results if r.flex_ok)
        nc = sum(1 for r in results if r.check_ok)
        nb = sum(1 for r in results if r.build_ok)
        ne = sum(1 for r in results if r.exec_ok)
        nm = sum(1 for r in results if r.match_ok)

        print(f"{'Test':<24} {'Opt':<4} {'Flex':<5} {'Chk':<5} {'Bld':<5} {'Exec':<5} {'Match':<6} Errors")
        print("-" * 96)
        for r in results:
            es = "; ".join(r.errors[:1])[:50]
            print(f"{r.name:<24} {r.opt:<4} "
                  f"{'OK' if r.flex_ok else 'FAIL':<5} "
                  f"{'OK' if r.check_ok else 'FAIL':<5} "
                  f"{'OK' if r.build_ok else 'FAIL':<5} "
                  f"{'OK' if r.exec_ok else 'FAIL':<5} "
                  f"{'PASS' if r.match_ok else 'FAIL':<6} {es}")
        print("-" * 96)
        print(f"Summary: flex={nf}/{total} check={nc}/{total} build={nb}/{total} exec={ne}/{total} match={nm}/{total}")
        return 0 if nm == total else 1


if __name__ == "__main__":
    sys.exit(main())
