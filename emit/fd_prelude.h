/* fd_prelude.h: the types and helpers of flex's C-like output.
 *
 * The dialect is C as gcc compiles it for x86-64 with -fwrapv -fno-strict-aliasing: arithmetic
 * on a printed type is modular, a conversion to a signed type keeps the low bits, `>>` of a
 * negative value is arithmetic. With this header, emitted functions that use only scalar
 * integer operations compile; the integer helpers are checked against the IR's semantics by
 * emit's tests (compiled and run on random inputs). Float helpers follow the IR's
 * definitions but are not executed by those tests; lane-wise (`v_*`) and wider-than-128-bit
 * operations are named in the text but not defined here.
 *
 * Every helper is exact on all inputs: shift counts at or above the width, the most negative
 * value, zero operands of bit counts. Helpers named with a width (`rol32`) take and return
 * values of that width; the `_w` forms take values of a width C has no type for in a wider
 * container, with the width as last argument, and return the exact zero-extended result.
 */
#ifndef FD_PRELUDE_H
#define FD_PRELUDE_H

/* Only headers that declare no function: decompiled functions may be named like libc's. */
#include <stdbool.h>
#include <stdint.h>

/* <stddef.h>'s null pointer constant (<stddef.h> declares no function either). */
#include <stddef.h>

typedef unsigned __int128 uint128_t;
typedef __int128 int128_t;
typedef uint128_t v128_t;
typedef struct { uint64_t limb[4]; } v256_t;
typedef struct { uint64_t limb[8]; } v512_t;
typedef uint64_t (*fn_t)();
/* A virtual call through slot k of the vtable of the object at p (its vtable pointer is the
   8 bytes at p), when the object's class is not known; VTCALL takes the vtable pointer itself.
   With a known class the text calls through the class layout instead: p->vt->vf35(p, ..). */
#define VCALL(p, k) ((fn_t)*(uint64_u *)(*(uint64_u *)(p) + 8 * (k)))
#define VTCALL(vt, k) ((fn_t)*(uint64_u *)((char *)(vt) + 8 * (k)))
/* Memory is accessed through types of alignment 1: machine code may use any address. */
typedef uint16_t __attribute__((aligned(1))) uint16_u;
typedef uint32_t __attribute__((aligned(1))) uint32_u;
typedef uint64_t __attribute__((aligned(1))) uint64_u;
typedef uint128_t __attribute__((aligned(1))) uint128_u;
typedef v256_t __attribute__((aligned(1))) v256_u;
typedef int16_t __attribute__((aligned(1))) int16_u;
typedef int32_t __attribute__((aligned(1))) int32_u;
typedef int64_t __attribute__((aligned(1))) int64_u;
typedef float __attribute__((aligned(1))) float_u;
typedef double __attribute__((aligned(1))) double_u;
typedef void *__attribute__((aligned(1))) ptr_u;
_Static_assert(sizeof(ptr_u) == 8 && _Alignof(ptr_u) == 1, "ptr_u: 8 bytes at any address");
typedef struct { uint128_t reg[16]; } __regs_t;

#define FD_INLINE static inline __attribute__((unused))

/* ---- literals and markers ---- */

FD_INLINE uint128_t u128(uint64_t high, uint64_t low) { return (uint128_t)high << 64 | low; }

/* What the machine does is not modelled here; the arguments are what it reads. */
void __fdp_unknown(const char *what, ...);
#define __unknown(...) __fdp_unknown(__VA_ARGS__)
_Noreturn void __indirect_jump(uint64_t target, ...);
_Noreturn void __fdp_trap(const char *kind);
#define __trap(kind) __fdp_trap(kind)
#define __unreachable() __builtin_unreachable()
#define __regs(...) ((__regs_t){ { __VA_ARGS__ } })
/* A tail call returns whatever the callee returns. When the callee's prototype in scope is
 * `void` (a library function), the value is unknown; these forms compile either way and
 * evaluate the call once: `__tailcall` in a function returning several registers,
 * `__tailcall_value(T, ..)` in one returning an integer of type `T`. */
#define __fd_is_void(call) __builtin_types_compatible_p(__typeof__(call), void)
#define __fd_value(call) __builtin_choose_expr(__fd_is_void(call), 0, (call))
#define __tailcall(call) \
    __builtin_choose_expr(__fd_is_void(call), ((call), (__regs_t){ { 0 } }), ((__regs_t){ { __fd_value(call) } }))
#define __tailcall_value(T, call) ((T)__builtin_choose_expr(__fd_is_void(call), ((call), 0), (call)))

/* What a call or unknown effect left in a register it clobbers (premise P1): a value nothing
 * meaningful depends on, named after the register. The x86-64 ones; another ISA declares its own. */
#define FD_CLOBBERED(T, R) extern const T __clobbered_##R;
#define FD_CLOBBERED_GPRS(X) X(uint64_t, rax) X(uint64_t, rcx) X(uint64_t, rdx) X(uint64_t, rbx) \
    X(uint64_t, rsp) X(uint64_t, rbp) X(uint64_t, rsi) X(uint64_t, rdi) X(uint64_t, r8) X(uint64_t, r9) \
    X(uint64_t, r10) X(uint64_t, r11) X(uint64_t, r12) X(uint64_t, r13) X(uint64_t, r14) X(uint64_t, r15) \
    X(bool, cf) X(bool, pf) X(bool, af) X(bool, zf) X(bool, sf) X(bool, of) X(bool, df)
FD_CLOBBERED_GPRS(FD_CLOBBERED)
#define FD_CLOBBERED_XMM(X) X(uint128_t, xmm0) X(uint128_t, xmm1) X(uint128_t, xmm2) X(uint128_t, xmm3) \
    X(uint128_t, xmm4) X(uint128_t, xmm5) X(uint128_t, xmm6) X(uint128_t, xmm7) X(uint128_t, xmm8) \
    X(uint128_t, xmm9) X(uint128_t, xmm10) X(uint128_t, xmm11) X(uint128_t, xmm12) X(uint128_t, xmm13) \
    X(uint128_t, xmm14) X(uint128_t, xmm15)
FD_CLOBBERED_XMM(FD_CLOBBERED)
#define FD_CLOBBERED_ARM64(X) \
    X(uint64_t, x0) X(uint64_t, x1) X(uint64_t, x2) X(uint64_t, x3) \
    X(uint64_t, x4) X(uint64_t, x5) X(uint64_t, x6) X(uint64_t, x7) \
    X(uint64_t, x8) X(uint64_t, x9) X(uint64_t, x10) X(uint64_t, x11) \
    X(uint64_t, x12) X(uint64_t, x13) X(uint64_t, x14) X(uint64_t, x15) \
    X(uint64_t, x16) X(uint64_t, x17) X(uint64_t, x18) X(uint64_t, x19) \
    X(uint64_t, x20) X(uint64_t, x21) X(uint64_t, x22) X(uint64_t, x23) \
    X(uint64_t, x24) X(uint64_t, x25) X(uint64_t, x26) X(uint64_t, x27) \
    X(uint64_t, x28) X(uint64_t, x29) X(uint64_t, x30) X(uint64_t, sp) \
    X(bool, nzcv_n) X(bool, nzcv_z) X(bool, nzcv_c) X(bool, nzcv_v) \
    X(uint128_t, q0) X(uint128_t, q1) X(uint128_t, q2) X(uint128_t, q3) \
    X(uint128_t, q4) X(uint128_t, q5) X(uint128_t, q6) X(uint128_t, q7) \
    X(uint128_t, q8) X(uint128_t, q9) X(uint128_t, q10) X(uint128_t, q11) \
    X(uint128_t, q12) X(uint128_t, q13) X(uint128_t, q14) X(uint128_t, q15) \
    X(uint128_t, q16) X(uint128_t, q17) X(uint128_t, q18) X(uint128_t, q19) \
    X(uint128_t, q20) X(uint128_t, q21) X(uint128_t, q22) X(uint128_t, q23) \
    X(uint128_t, q24) X(uint128_t, q25) X(uint128_t, q26) X(uint128_t, q27) \
    X(uint128_t, q28) X(uint128_t, q29) X(uint128_t, q30) X(uint128_t, q31) \
    X(uint128_t, v0) X(uint128_t, v1) X(uint128_t, v2) X(uint128_t, v3) \
    X(uint128_t, v4) X(uint128_t, v5) X(uint128_t, v6) X(uint128_t, v7) \
    X(uint128_t, v8) X(uint128_t, v9) X(uint128_t, v10) X(uint128_t, v11) \
    X(uint128_t, v12) X(uint128_t, v13) X(uint128_t, v14) X(uint128_t, v15) \
    X(uint128_t, v16) X(uint128_t, v17) X(uint128_t, v18) X(uint128_t, v19) \
    X(uint128_t, v20) X(uint128_t, v21) X(uint128_t, v22) X(uint128_t, v23) \
    X(uint128_t, v24) X(uint128_t, v25) X(uint128_t, v26) X(uint128_t, v27) \
    X(uint128_t, v28) X(uint128_t, v29) X(uint128_t, v30) X(uint128_t, v31) \
    X(uint64_t, tpidr_el0) X(uint64_t, tpidrro_el0) \
    X(uint32_t, fpcr) X(uint32_t, fpsr)
FD_CLOBBERED_ARM64(FD_CLOBBERED)

/* A stack argument of a call the analysis did not find written; `where` names its slot. */
#define __unset(where) __undef64()

/* A position of a call's argument list that the callee does not read (an unused parameter of
 * its list, below a used one): nothing is passed there. The same name at every such position,
 * no register: it names no variable and stands for no value of the caller. */
#define __noarg __undef64()

/* Some value: architecturally undefined or not modelled (an `undef` of the IR). */
uint8_t __undef8(void);
uint16_t __undef16(void);
uint32_t __undef32(void);
uint64_t __undef64(void);
uint128_t __undef128(void);

/* ---- reinterpretation ---- */

FD_INLINE float as_f32(uint32_t bits) { float f; __builtin_memcpy(&f, &bits, 4); return f; }
FD_INLINE double as_f64(uint64_t bits) { double f; __builtin_memcpy(&f, &bits, 8); return f; }
FD_INLINE uint32_t as_u32(float f) { uint32_t bits; __builtin_memcpy(&bits, &f, 4); return bits; }
FD_INLINE uint64_t as_u64(double f) { uint64_t bits; __builtin_memcpy(&bits, &f, 8); return bits; }
FD_INLINE uint128_t __fd_f64_to_u128(double x) { return (uint128_t)as_u64(x); }
FD_INLINE uint128_t __fd_f32_to_u128(float x) { return (uint128_t)as_u32(x); }
FD_INLINE uint128_t __fd_regs_to_u128(__regs_t r) { return r.reg[0]; }
FD_INLINE uint128_t __fd_v256_to_u128(v256_t v) { return (uint128_t)v.limb[1] << 64 | v.limb[0]; }
FD_INLINE uint128_t __fd_ptr_to_u128(const void *p) { return (uint128_t)(uintptr_t)p; }
FD_INLINE uint128_t __fd_fn_to_u128(fn_t p) { return (uint128_t)(uintptr_t)p; }
FD_INLINE uint128_t __fd_u128_id(uint128_t x) { return x; }
#define __fd_xmm_ret(call) \
    __builtin_choose_expr(__fd_is_void(call), ((void)(call), (uint128_t)0), \
        _Generic(__fd_value(call), \
            double: __fd_f64_to_u128, \
            float: __fd_f32_to_u128, \
            _Bool: __fd_u128_id, \
            char: __fd_u128_id, \
            signed char: __fd_u128_id, \
            unsigned char: __fd_u128_id, \
            short: __fd_u128_id, \
            unsigned short: __fd_u128_id, \
            int: __fd_u128_id, \
            unsigned int: __fd_u128_id, \
            long: __fd_u128_id, \
            unsigned long: __fd_u128_id, \
            long long: __fd_u128_id, \
            unsigned long long: __fd_u128_id, \
            int128_t: __fd_u128_id, \
            uint128_t: __fd_u128_id, \
            fn_t: __fd_fn_to_u128, \
            __regs_t: __fd_regs_to_u128, \
            v256_t: __fd_v256_to_u128, \
            default: __fd_ptr_to_u128)(__fd_value(call)))
FD_INLINE double __fd_f64_id(double x) { return x; }
FD_INLINE double __fd_f32_to_f64(float x) { return (double)x; }
FD_INLINE double __fd_u128_to_f64(uint128_t x) { return as_f64((uint64_t)x); }
FD_INLINE double __fd_ptr_to_f64(const void *p) { return as_f64((uint64_t)(uintptr_t)p); }
FD_INLINE double __fd_fn_to_f64(fn_t p) { return as_f64((uint64_t)(uintptr_t)p); }
FD_INLINE double __fd_regs_to_f64(__regs_t r) { return as_f64((uint64_t)r.reg[0]); }
FD_INLINE double __fd_v256_to_f64(v256_t v) { return as_f64(v.limb[0]); }
#define __fd_to_f64(x) \
    __builtin_choose_expr(__fd_is_void(x), ((void)(x), 0.0), \
        _Generic(__fd_value(x), \
            double: __fd_f64_id, \
            float: __fd_f32_to_f64, \
            _Bool: __fd_u128_to_f64, \
            char: __fd_u128_to_f64, \
            signed char: __fd_u128_to_f64, \
            unsigned char: __fd_u128_to_f64, \
            short: __fd_u128_to_f64, \
            unsigned short: __fd_u128_to_f64, \
            int: __fd_u128_to_f64, \
            unsigned int: __fd_u128_to_f64, \
            long: __fd_u128_to_f64, \
            unsigned long: __fd_u128_to_f64, \
            long long: __fd_u128_to_f64, \
            unsigned long long: __fd_u128_to_f64, \
            int128_t: __fd_u128_to_f64, \
            uint128_t: __fd_u128_to_f64, \
            fn_t: __fd_fn_to_f64, \
            __regs_t: __fd_regs_to_f64, \
            v256_t: __fd_v256_to_f64, \
            default: __fd_ptr_to_f64)(__fd_value(x)))
FD_INLINE float __fd_f32_id(float x) { return x; }
FD_INLINE float __fd_f64_to_f32(double x) { return (float)x; }
FD_INLINE float __fd_u128_to_f32(uint128_t x) { return as_f32((uint32_t)x); }
FD_INLINE float __fd_ptr_to_f32(const void *p) { return as_f32((uint32_t)(uintptr_t)p); }
FD_INLINE float __fd_fn_to_f32(fn_t p) { return as_f32((uint32_t)(uintptr_t)p); }
FD_INLINE float __fd_regs_to_f32(__regs_t r) { return as_f32((uint32_t)r.reg[0]); }
FD_INLINE float __fd_v256_to_f32(v256_t v) { return as_f32((uint32_t)v.limb[0]); }
#define __fd_to_f32(x) \
    __builtin_choose_expr(__fd_is_void(x), ((void)(x), 0.0f), \
        _Generic(__fd_value(x), \
            float: __fd_f32_id, \
            double: __fd_f64_to_f32, \
            _Bool: __fd_u128_to_f32, \
            char: __fd_u128_to_f32, \
            signed char: __fd_u128_to_f32, \
            unsigned char: __fd_u128_to_f32, \
            short: __fd_u128_to_f32, \
            unsigned short: __fd_u128_to_f32, \
            int: __fd_u128_to_f32, \
            unsigned int: __fd_u128_to_f32, \
            long: __fd_u128_to_f32, \
            unsigned long: __fd_u128_to_f32, \
            long long: __fd_u128_to_f32, \
            unsigned long long: __fd_u128_to_f32, \
            int128_t: __fd_u128_to_f32, \
            uint128_t: __fd_u128_to_f32, \
            fn_t: __fd_fn_to_f32, \
            __regs_t: __fd_regs_to_f32, \
            v256_t: __fd_v256_to_f32, \
            default: __fd_ptr_to_f32)(__fd_value(x)))

/* ---- widths without a C type ---- */

FD_INLINE uint128_t fdp_mask(unsigned bits) { return bits >= 128 ? ~(uint128_t)0 : ((uint128_t)1 << bits) - 1; }
/* The low `bits` bits of `x` read as a signed number. */
FD_INLINE int128_t sext(uint128_t x, unsigned bits) {
    return (int128_t)(x << (128 - bits)) >> (128 - bits);
}
FD_INLINE void store_w(void *addr, uint128_t value, unsigned bytes) { __builtin_memcpy(addr, &value, bytes); }
FD_INLINE uint128_t load_w(const void *addr, unsigned bytes) {
    uint128_t value = 0;
    __builtin_memcpy(&value, addr, bytes);
    return value;
}
FD_INLINE uint128_t insert128(uint128_t a, uint128_t b, unsigned lo, unsigned bits) {
    uint128_t m = fdp_mask(bits) << lo;
    return (a & ~m) | ((b << lo) & m);
}

/* ---- per standard width ---- */

#define FD_INT(W, U, S)                                                                            \
    FD_INLINE U shl##W(U a, uint128_t n) { return n >= W ? 0 : (U)(a << n); }                    \
    FD_INLINE U lshr##W(U a, uint128_t n) { return n >= W ? 0 : (U)(a >> n); }                   \
    FD_INLINE U ashr##W(U a, uint128_t n) { return (U)((S)a >> (n >= W ? W - 1 : (unsigned)n)); } \
    FD_INLINE U rol##W(U a, uint128_t n) {                                                       \
        unsigned k = (unsigned)(n % W);                                                         \
        return k == 0 ? a : (U)(a << k | a >> (W - k));                                         \
    }                                                                                            \
    FD_INLINE U ror##W(U a, uint128_t n) {                                                       \
        unsigned k = (unsigned)(n % W);                                                         \
        return k == 0 ? a : (U)(a >> k | a << (W - k));                                         \
    }                                                                                            \
    FD_INLINE U umin##W(U a, U b) { return a < b ? a : b; }                                      \
    FD_INLINE U umax##W(U a, U b) { return a > b ? a : b; }                                      \
    FD_INLINE U smin##W(U a, U b) { return (S)a < (S)b ? a : b; }                                \
    FD_INLINE U smax##W(U a, U b) { return (S)a > (S)b ? a : b; }                                \
    FD_INLINE U addsat_u##W(U a, U b) { U s = (U)(a + b); return s < a ? (U)~(U)0 : s; }       \
    FD_INLINE U subsat_u##W(U a, U b) { return a > b ? (U)(a - b) : 0; }                         \
    FD_INLINE U addsat_s##W(U a, U b) {                                                          \
        U s = (U)(a + b);                                                                        \
        if ((S)((s ^ a) & (s ^ b)) < 0) return (S)a < 0 ? (U)1 << (W - 1) : ((U)1 << (W - 1)) - 1; \
        return s;                                                                                \
    }                                                                                            \
    FD_INLINE U subsat_s##W(U a, U b) {                                                          \
        U d = (U)(a - b);                                                                        \
        if ((S)((a ^ b) & (a ^ d)) < 0) return (S)a < 0 ? (U)1 << (W - 1) : ((U)1 << (W - 1)) - 1; \
        return d;                                                                                \
    }                                                                                            \
    FD_INLINE U popcnt##W(U a) {                                                                 \
        U n = 0;                                                                                 \
        for (; a; a &= (U)(a - 1)) n++;                                                          \
        return n;                                                                                \
    }                                                                                            \
    FD_INLINE U clz##W(U a) {                                                                    \
        U n = 0;                                                                                 \
        for (U bit = (U)1 << (W - 1); bit && !(a & bit); bit >>= 1) n++;                        \
        return n;                                                                                \
    }                                                                                            \
    FD_INLINE U ctz##W(U a) {                                                                    \
        U n = 0;                                                                                 \
        for (U bit = 1; bit && !(a & bit); bit = (U)(bit << 1)) n++;                            \
        return n;                                                                                \
    }                                                                                            \
    FD_INLINE U bswap##W(U a) {                                                                  \
        U r = 0;                                                                                 \
        for (int i = 0; i < W / 8; i++) r = (U)(r << 8 | ((U)(a >> (8 * i)) & 0xff));           \
        return r;                                                                                \
    }                                                                                            \
    FD_INLINE bool add_carry_u##W(U a, U b) { return (U)(a + b) < a; }                          \
    FD_INLINE bool adc_carry_u##W(U a, U b, bool c) {                                            \
        U s = (U)(a + b);                                                                        \
        return s < a || (U)(s + c) < s;                                                          \
    }                                                                                            \
    FD_INLINE bool sub_borrow_u##W(U a, U b) { return a < b; }                                   \
    FD_INLINE bool sbb_borrow_u##W(U a, U b, bool c) { return a < b || (U)(a - b) < (U)c; }     \
    FD_INLINE bool adc_overflow_s##W(U a, U b, bool c) {                                         \
        U s = (U)(a + b + c);                                                                    \
        return (S)((s ^ a) & (s ^ b)) < 0;                                                       \
    }                                                                                            \
    FD_INLINE bool add_overflow_s##W(U a, U b) { return adc_overflow_s##W(a, b, 0); }           \
    FD_INLINE bool sbb_overflow_s##W(U a, U b, bool c) {                                         \
        U d = (U)(a - b - c);                                                                    \
        return (S)((a ^ b) & (a ^ d)) < 0;                                                       \
    }                                                                                            \
    FD_INLINE bool sub_overflow_s##W(U a, U b) { return sbb_overflow_s##W(a, b, 0); }           \
    FD_INLINE U truncsat_u##W(uint128_t a) { return a > (U)~(U)0 ? (U)~(U)0 : (U)a; }          \
    FD_INLINE U truncsat_s##W(int128_t a) {                                                      \
        int128_t hi = (int128_t)fdp_mask(W - 1), lo = -hi - 1;                                     \
        return (U)(a < lo ? lo : a > hi ? hi : a);                                               \
    }                                                                                            \
    FD_INLINE U truncsat_su##W(int128_t a) { return a < 0 ? 0 : (uint128_t)a > (U)~(U)0 ? (U)~(U)0 : (U)a; }

FD_INT(8, uint8_t, int8_t)
FD_INT(16, uint16_t, int16_t)
FD_INT(32, uint32_t, int32_t)
FD_INT(64, uint64_t, int64_t)

FD_INLINE uint8_t mulhi_u8(uint8_t a, uint8_t b) { return (uint8_t)((unsigned)a * b >> 8); }
FD_INLINE uint8_t mulhi_s8(uint8_t a, uint8_t b) { return (uint8_t)((int)(int8_t)a * (int8_t)b >> 8); }
FD_INLINE uint16_t mulhi_u16(uint16_t a, uint16_t b) { return (uint16_t)((uint32_t)a * b >> 16); }
FD_INLINE uint16_t mulhi_s16(uint16_t a, uint16_t b) { return (uint16_t)((int32_t)(int16_t)a * (int16_t)b >> 16); }
FD_INLINE uint32_t mulhi_u32(uint32_t a, uint32_t b) { return (uint32_t)((uint64_t)a * b >> 32); }
FD_INLINE uint32_t mulhi_s32(uint32_t a, uint32_t b) { return (uint32_t)((int64_t)(int32_t)a * (int32_t)b >> 32); }
FD_INLINE uint64_t mulhi_u64(uint64_t a, uint64_t b) { return (uint64_t)((uint128_t)a * b >> 64); }
FD_INLINE uint64_t mulhi_s64(uint64_t a, uint64_t b) { return (uint64_t)((int128_t)(int64_t)a * (int64_t)b >> 64); }

FD_INLINE bool parity8(uint128_t a) { return !(popcnt8((uint8_t)a) & 1); }

/* ---- the same in a container: `bits` < the container's width ---- */

FD_INLINE uint128_t shl_w(uint128_t a, uint128_t n, unsigned bits) { return n >= bits ? 0 : (a << n) & fdp_mask(bits); }
FD_INLINE uint128_t lshr_w(uint128_t a, uint128_t n, unsigned bits) { return n >= bits ? 0 : (a & fdp_mask(bits)) >> n; }
FD_INLINE uint128_t ashr_w(uint128_t a, uint128_t n, unsigned bits) {
    return (uint128_t)(sext(a, bits) >> (n >= bits ? bits - 1 : (unsigned)n)) & fdp_mask(bits);
}
FD_INLINE uint128_t rol_w(uint128_t a, uint128_t n, unsigned bits) {
    unsigned k = (unsigned)(n % bits);
    a &= fdp_mask(bits);
    return k == 0 ? a : ((a << k) | (a >> (bits - k))) & fdp_mask(bits);
}
FD_INLINE uint128_t ror_w(uint128_t a, uint128_t n, unsigned bits) { return rol_w(a, bits - n % bits, bits); }
FD_INLINE uint128_t umin_w(uint128_t a, uint128_t b, unsigned bits) { a &= fdp_mask(bits); b &= fdp_mask(bits); return a < b ? a : b; }
FD_INLINE uint128_t umax_w(uint128_t a, uint128_t b, unsigned bits) { a &= fdp_mask(bits); b &= fdp_mask(bits); return a > b ? a : b; }
FD_INLINE uint128_t smin_w(uint128_t a, uint128_t b, unsigned bits) { return (sext(a, bits) < sext(b, bits) ? a : b) & fdp_mask(bits); }
FD_INLINE uint128_t smax_w(uint128_t a, uint128_t b, unsigned bits) { return (sext(a, bits) > sext(b, bits) ? a : b) & fdp_mask(bits); }
FD_INLINE uint128_t addsat_u_w(uint128_t a, uint128_t b, unsigned bits) {
    uint128_t s = (a & fdp_mask(bits)) + (b & fdp_mask(bits));
    return s > fdp_mask(bits) ? fdp_mask(bits) : s;
}
FD_INLINE uint128_t subsat_u_w(uint128_t a, uint128_t b, unsigned bits) {
    a &= fdp_mask(bits); b &= fdp_mask(bits);
    return a > b ? a - b : 0;
}
FD_INLINE uint128_t fdp_clamp_s(int128_t v, unsigned bits) {
    int128_t hi = (int128_t)fdp_mask(bits - 1), lo = -hi - 1;
    return (uint128_t)(v < lo ? lo : v > hi ? hi : v) & fdp_mask(bits);
}
FD_INLINE uint128_t addsat_s_w(uint128_t a, uint128_t b, unsigned bits) { return fdp_clamp_s(sext(a, bits) + sext(b, bits), bits); }
FD_INLINE uint128_t subsat_s_w(uint128_t a, uint128_t b, unsigned bits) { return fdp_clamp_s(sext(a, bits) - sext(b, bits), bits); }
FD_INLINE uint128_t popcnt_w(uint128_t a, unsigned bits) {
    a &= fdp_mask(bits);
    unsigned n = 0;
    for (; a; a &= a - 1) n++;
    return n;
}
FD_INLINE uint128_t clz_w(uint128_t a, unsigned bits) {
    unsigned n = 0;
    while (n < bits && !(a >> (bits - 1 - n) & 1)) n++;
    return n;
}
FD_INLINE uint128_t ctz_w(uint128_t a, unsigned bits) {
    unsigned n = 0;
    while (n < bits && !(a >> n & 1)) n++;
    return n;
}
FD_INLINE uint128_t bswap_w(uint128_t a, unsigned bits) {
    uint128_t r = 0;
    for (unsigned i = 0; i < bits / 8; i++) r = r << 8 | (a >> (8 * i) & 0xff);
    return r;
}
FD_INLINE uint128_t mulhi_u_w(uint128_t a, uint128_t b, unsigned bits) {
    /* bits <= 63: the product fits 126 bits. */
    return ((a & fdp_mask(bits)) * (b & fdp_mask(bits))) >> bits & fdp_mask(bits);
}
FD_INLINE uint128_t mulhi_s_w(uint128_t a, uint128_t b, unsigned bits) {
    return (uint128_t)((sext(a, bits) * sext(b, bits)) >> bits) & fdp_mask(bits);
}
FD_INLINE uint128_t truncsat_u_w(uint128_t a, unsigned bits) { return a > fdp_mask(bits) ? fdp_mask(bits) : a; }
FD_INLINE uint128_t truncsat_s_w(int128_t a, unsigned bits) { return fdp_clamp_s(a, bits); }
FD_INLINE uint128_t truncsat_su_w(int128_t a, unsigned bits) {
    return a < 0 ? 0 : (uint128_t)a > fdp_mask(bits) ? fdp_mask(bits) : (uint128_t)a;
}
FD_INLINE bool add_carry_u_w(uint128_t a, uint128_t b, unsigned bits) {
    return (a & fdp_mask(bits)) + (b & fdp_mask(bits)) > fdp_mask(bits);
}
FD_INLINE bool adc_carry_u_w(uint128_t a, uint128_t b, bool c, unsigned bits) {
    return (a & fdp_mask(bits)) + (b & fdp_mask(bits)) + c > fdp_mask(bits);
}
FD_INLINE bool sub_borrow_u_w(uint128_t a, uint128_t b, unsigned bits) { return (a & fdp_mask(bits)) < (b & fdp_mask(bits)); }
FD_INLINE bool sbb_borrow_u_w(uint128_t a, uint128_t b, bool c, unsigned bits) {
    return (a & fdp_mask(bits)) < (b & fdp_mask(bits)) + c;
}
FD_INLINE bool adc_overflow_s_w(uint128_t a, uint128_t b, bool c, unsigned bits) {
    int128_t s = sext(a, bits) + sext(b, bits) + c;
    return s != sext((uint128_t)s, bits);
}
FD_INLINE bool add_overflow_s_w(uint128_t a, uint128_t b, unsigned bits) { return adc_overflow_s_w(a, b, 0, bits); }
FD_INLINE bool sbb_overflow_s_w(uint128_t a, uint128_t b, bool c, unsigned bits) {
    int128_t d = sext(a, bits) - sext(b, bits) - c;
    return d != sext((uint128_t)d, bits);
}
FD_INLINE bool sub_overflow_s_w(uint128_t a, uint128_t b, unsigned bits) { return sbb_overflow_s_w(a, b, 0, bits); }

/* ---- 128 bits ---- */

FD_INT(128, uint128_t, int128_t)

FD_INLINE uint128_t mulhi_u128(uint128_t a, uint128_t b) {
    uint128_t al = (uint64_t)a, ah = a >> 64, bl = (uint64_t)b, bh = b >> 64;
    uint128_t ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
    uint128_t mid = (ll >> 64) + (uint64_t)lh + (uint64_t)hl;
    return hh + (lh >> 64) + (hl >> 64) + (mid >> 64);
}
FD_INLINE uint128_t mulhi_s128(uint128_t a, uint128_t b) {
    uint128_t high = mulhi_u128(a, b);
    if ((int128_t)a < 0) high -= b;
    if ((int128_t)b < 0) high -= a;
    return high;
}

/* ---- floats (IR semantics under the default environment; compile with -ffp-contract=off) ----
 * A NaN result is the NaN operand quieted (`a + a` on x86), as the IR's evaluator gives it. */

#define FD_FLOAT(F, T, SUFFIX)                                                                     \
    FD_INLINE T F##_abs(T a) { return __builtin_fabs##SUFFIX(a); }                                \
    FD_INLINE T F##_sqrt(T a) { return __builtin_sqrt##SUFFIX(a); }                               \
    FD_INLINE T F##_fma(T a, T b, T c) { return __builtin_fma##SUFFIX(a, b, c); }                 \
    FD_INLINE T F##_round_nearest(T a) { return __builtin_isnan(a) ? a + a : __builtin_nearbyint##SUFFIX(a); } \
    FD_INLINE T F##_round_trunc(T a) { return __builtin_isnan(a) ? a + a : __builtin_trunc##SUFFIX(a); } \
    FD_INLINE T F##_round_floor(T a) { return __builtin_isnan(a) ? a + a : __builtin_floor##SUFFIX(a); } \
    FD_INLINE T F##_round_ceil(T a) { return __builtin_isnan(a) ? a + a : __builtin_ceil##SUFFIX(a); } \
    FD_INLINE T F##_round_away(T a) { return __builtin_isnan(a) ? a + a : __builtin_round##SUFFIX(a); } \
    FD_INLINE bool F##_lessgreater(T a, T b) { return __builtin_islessgreater(a, b); }            \
    FD_INLINE bool F##_unordered(T a, T b) { return __builtin_isunordered(a, b); }               \
    /* x86 MINSS/MAXSS: the second operand when either is a NaN or both are zeros. */            \
    FD_INLINE T F##_min_x86(T a, T b) { return a < b ? a : b; }                                   \
    FD_INLINE T F##_max_x86(T a, T b) { return a > b ? a : b; }                                   \
    FD_INLINE T F##_min_ieee(T a, T b) { return fdp_##F##_nan2(a, b, F##_lt_ieee(a, b) ? a : b); } \
    FD_INLINE T F##_max_ieee(T a, T b) { return fdp_##F##_nan2(a, b, F##_lt_ieee(b, a) ? a : b); } \
    FD_INLINE T F##_min_num(T a, T b) { return fdp_##F##_num(a, b) ? fdp_##F##_numpick(a, b) : F##_min_ieee(a, b); } \
    FD_INLINE T F##_max_num(T a, T b) { return fdp_##F##_num(a, b) ? fdp_##F##_numpick(a, b) : F##_max_ieee(a, b); }
/* AArch64 FMIN/FMAX (`ieee`): a NaN operand gives a quiet NaN, a signalling one first, then the
 * first operand; -0 < +0. FMINNM/FMAXNM (`num`): exactly one quiet NaN operand is ignored. */
#define FD_FLOAT_NAN(F, T, U, AS_U, AS_F, QUIET)                                                   \
    FD_INLINE bool fdp_##F##_snan(T a) { return __builtin_isnan(a) && !(AS_U(a) & QUIET); }        \
    FD_INLINE T fdp_##F##_quiet(T a) { return AS_F(AS_U(a) | QUIET); }                              \
    FD_INLINE T fdp_##F##_nan2(T a, T b, T otherwise) {                                             \
        if (fdp_##F##_snan(a)) return fdp_##F##_quiet(a);                                           \
        if (fdp_##F##_snan(b)) return fdp_##F##_quiet(b);                                           \
        if (__builtin_isnan(a)) return fdp_##F##_quiet(a);                                         \
        if (__builtin_isnan(b)) return fdp_##F##_quiet(b);                                         \
        return otherwise;                                                                        \
    }                                                                                            \
    /* a < b with -0 below +0 (neither is a NaN). */                                             \
    FD_INLINE bool F##_lt_ieee(T a, T b) {                                                       \
        return a < b || (a == b && __builtin_signbit(a) && !__builtin_signbit(b));                \
    }                                                                                            \
    FD_INLINE bool fdp_##F##_qnan(T a) { return __builtin_isnan(a) && !fdp_##F##_snan(a); }        \
    FD_INLINE bool fdp_##F##_num(T a, T b) {                                                      \
        return (fdp_##F##_qnan(a) && !__builtin_isnan(b)) || (fdp_##F##_qnan(b) && !__builtin_isnan(a)); \
    }                                                                                            \
    FD_INLINE T fdp_##F##_numpick(T a, T b) { return __builtin_isnan(a) ? b : a; }
FD_FLOAT_NAN(f32, float, uint32_t, as_u32, as_f32, 0x400000u)
FD_FLOAT_NAN(f64, double, uint64_t, as_u64, as_f64, 0x8000000000000ull)

FD_FLOAT(f32, float, f)
FD_FLOAT(f64, double, )

/* Float to integer: round with the named mode; out of range and NaN give the "integer
 * indefinite" value (x86), or with `_sat` the nearest bound and 0 for NaN. */
/* The results are unsigned like every helper's: `(int32_t)f32_to_i32_trunc(x)` reads them signed. */
#define FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, MODE, ROUND)                           \
    FD_INLINE uint##W##_t F##_to_##KIND##W##_##MODE(FN x) {                                       \
        FN r = ROUND(x);                                                                         \
        return r >= LO && r < HI ? (uint##W##_t)(T)r : (uint##W##_t)(INDEF);                     \
    }                                                                                            \
    FD_INLINE uint##W##_t F##_to_##KIND##W##_##MODE##_sat(FN x) {                                 \
        FN r = ROUND(x);                                                                         \
        return __builtin_isnan(r) ? 0 : r < LO ? (uint##W##_t)(T)(LO) : r >= HI ? (uint##W##_t)(MAX) : (uint##W##_t)(T)r; \
    }
#define FD_FTOI(F, FN, W, KIND, T, LO, HI, MAX, INDEF)                                             \
    FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, trunc, __builtin_trunc)                   \
    FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, nearest, __builtin_nearbyint)             \
    FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, floor, __builtin_floor)                   \
    FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, ceil, __builtin_ceil)                     \
    FD_FTOI_MODE(F, FN, W, KIND, T, LO, HI, MAX, INDEF, away, __builtin_round)
FD_FTOI(f32, float, 32, i, int32_t, -2147483648.0f, 2147483648.0f, INT32_MAX, INT32_MIN)
FD_FTOI(f64, double, 32, i, int32_t, -2147483648.0, 2147483648.0, INT32_MAX, INT32_MIN)
FD_FTOI(f32, float, 64, i, int64_t, -9223372036854775808.0f, 9223372036854775808.0f, INT64_MAX, INT64_MIN)
FD_FTOI(f64, double, 64, i, int64_t, -9223372036854775808.0, 9223372036854775808.0, INT64_MAX, INT64_MIN)
FD_FTOI(f32, float, 32, u, uint32_t, 0.0f, 4294967296.0f, UINT32_MAX, UINT32_MAX)
FD_FTOI(f64, double, 32, u, uint32_t, 0.0, 4294967296.0, UINT32_MAX, UINT32_MAX)
FD_FTOI(f32, float, 64, u, uint64_t, 0.0f, 18446744073709551616.0f, UINT64_MAX, UINT64_MAX)
FD_FTOI(f64, double, 64, u, uint64_t, 0.0, 18446744073709551616.0, UINT64_MAX, UINT64_MAX)


/* ---- lane-wise operations on 128-bit values: v_<op><lane bits>x<lanes> ----
 * Lane 0 is the least significant. Inside a body, `a`, `b` (and `m`) are the lanes zero-extended
 * to 128 bits and `bits_` is the lane width; the result is cut to the lane. 256- and 512-bit
 * vectors (AVX) are named in the text but not defined here. */

#define FD_LANE(x_, i_, L) (((x_) >> ((L) * (i_))) & fdp_mask(L))
#define FD_V1(NAME, L, N, BODY)                                                                    \
    FD_INLINE uint128_t v_##NAME##L##x##N(uint128_t a_) {                                        \
        const unsigned bits_ = L;                                                                \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            uint128_t a = FD_LANE(a_, i_, L);                                                    \
            r_ |= ((uint128_t)(BODY) & fdp_mask(L)) << (L * i_);                                  \
        }                                                                                        \
        (void)bits_;                                                                             \
        return r_;                                                                               \
    }
#define FD_V2(NAME, L, N, BODY)                                                                    \
    FD_INLINE uint128_t v_##NAME##L##x##N(uint128_t a_, uint128_t b_) {                          \
        const unsigned bits_ = L;                                                                \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            uint128_t a = FD_LANE(a_, i_, L), b = FD_LANE(b_, i_, L);                            \
            r_ |= ((uint128_t)(BODY) & fdp_mask(L)) << (L * i_);                                  \
        }                                                                                        \
        (void)bits_;                                                                             \
        return r_;                                                                               \
    }
/* Every lane shifted by the one count `b_`. */
#define FD_VS(NAME, L, N, BODY)                                                                    \
    FD_INLINE uint128_t v_##NAME##L##x##N(uint128_t a_, uint128_t b) {                           \
        const unsigned bits_ = L;                                                                \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            uint128_t a = FD_LANE(a_, i_, L);                                                    \
            r_ |= ((uint128_t)(BODY) & fdp_mask(L)) << (L * i_);                                  \
        }                                                                                        \
        return r_;                                                                               \
    }
#define FD_V_ALL(KIND, NAME, BODY) KIND(NAME, 8, 16, BODY) KIND(NAME, 16, 8, BODY) KIND(NAME, 32, 4, BODY) KIND(NAME, 64, 2, BODY)

FD_V_ALL(FD_V2, add, a + b)
FD_V_ALL(FD_V2, sub, a - b)
FD_V_ALL(FD_V2, mul, a * b)
FD_V_ALL(FD_V2, mulhiu, mulhi_u_w(a, b, bits_))
FD_V_ALL(FD_V2, mulhis, mulhi_s_w(a, b, bits_))
FD_V_ALL(FD_V2, and, a & b)
FD_V_ALL(FD_V2, or, a | b)
FD_V_ALL(FD_V2, xor, a ^ b)
FD_V_ALL(FD_V2, umin, umin_w(a, b, bits_))
FD_V_ALL(FD_V2, umax, umax_w(a, b, bits_))
FD_V_ALL(FD_V2, smin, smin_w(a, b, bits_))
FD_V_ALL(FD_V2, smax, smax_w(a, b, bits_))
FD_V_ALL(FD_V2, addsatu, addsat_u_w(a, b, bits_))
FD_V_ALL(FD_V2, subsatu, subsat_u_w(a, b, bits_))
FD_V_ALL(FD_V2, addsats, addsat_s_w(a, b, bits_))
FD_V_ALL(FD_V2, subsats, subsat_s_w(a, b, bits_))
FD_V_ALL(FD_V2, eq, a == b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, ne, a != b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, ult, a < b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, ule, a <= b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, ugt, a > b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, uge, a >= b ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, slt, sext(a, bits_) < sext(b, bits_) ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, sle, sext(a, bits_) <= sext(b, bits_) ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, sgt, sext(a, bits_) > sext(b, bits_) ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, sge, sext(a, bits_) >= sext(b, bits_) ? fdp_mask(bits_) : 0)
FD_V_ALL(FD_V2, shlv, shl_w(a, b, bits_))
FD_V_ALL(FD_V2, lshrv, lshr_w(a, b, bits_))
FD_V_ALL(FD_V2, ashrv, ashr_w(a, b, bits_))
FD_V_ALL(FD_V2, rolv, rol_w(a, b, bits_))
FD_V_ALL(FD_V2, rorv, ror_w(a, b, bits_))
FD_V_ALL(FD_VS, shl, shl_w(a, b, bits_))
FD_V_ALL(FD_VS, lshr, lshr_w(a, b, bits_))
FD_V_ALL(FD_VS, ashr, ashr_w(a, b, bits_))
FD_V_ALL(FD_VS, rol, rol_w(a, b, bits_))
FD_V_ALL(FD_VS, ror, ror_w(a, b, bits_))
FD_V_ALL(FD_V1, not, ~a)
FD_V_ALL(FD_V1, neg, -a)
FD_V_ALL(FD_V1, clz, clz_w(a, bits_))
FD_V_ALL(FD_V1, ctz, ctz_w(a, bits_))
FD_V_ALL(FD_V1, popcnt, popcnt_w(a, bits_))
FD_V_ALL(FD_V1, bswap, bswap_w(a, bits_))

/* A lane of `a` where the most significant bit of the mask lane is set, else of `b`. */
#define FD_VSEL(NAME, L, N, BODY)                                                                  \
    FD_INLINE uint128_t v_select##L##x##N(uint128_t m_, uint128_t a_, uint128_t b_) {            \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            uint128_t lane_ = FD_LANE(m_, i_, L) >> (L - 1) ? FD_LANE(a_, i_, L) : FD_LANE(b_, i_, L); \
            r_ |= lane_ << (L * i_);                                                             \
        }                                                                                        \
        return r_;                                                                               \
    }
FD_V_ALL(FD_VSEL, select, 0)

/* Lane `i` of the result is lane `t_i` of `a` (0 .. N-1) then `b` (N .. 2N-1); -1 is a zero lane. */
#define FD_VSHUF(NAME, L, N, BODY)                                                                 \
    FD_INLINE uint128_t v_shuffle##L##x##N(uint128_t a_, uint128_t b_, ...) {                    \
        __builtin_va_list table_;                                                                \
        __builtin_va_start(table_, b_);                                                          \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            int t_ = __builtin_va_arg(table_, int);                                              \
            uint128_t lane_ = t_ < 0 ? 0 : t_ < N ? FD_LANE(a_, t_, L) : FD_LANE(b_, t_ - N, L); \
            r_ |= lane_ << (L * i_);                                                             \
        }                                                                                        \
        __builtin_va_end(table_);                                                                \
        return r_;                                                                               \
    }
FD_V_ALL(FD_VSHUF, shuffle, 0)

/* Float lanes: `a`, `b` are the lanes as float (32x4) or double (64x2). */
#define FD_VF2(NAME, BODY)                                                                         \
    FD_INLINE uint128_t v_##NAME##32x4(uint128_t a_, uint128_t b_) {                             \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 4; i_++) {                                                    \
            float a = as_f32((uint32_t)FD_LANE(a_, i_, 32)), b = as_f32((uint32_t)FD_LANE(b_, i_, 32)); \
            r_ |= (uint128_t)(uint32_t)(BODY(float, f32)) << (32 * i_);                          \
        }                                                                                        \
        return r_;                                                                               \
    }                                                                                            \
    FD_INLINE uint128_t v_##NAME##64x2(uint128_t a_, uint128_t b_) {                             \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 2; i_++) {                                                    \
            double a = as_f64((uint64_t)FD_LANE(a_, i_, 64)), b = as_f64((uint64_t)FD_LANE(b_, i_, 64)); \
            r_ |= (uint128_t)(uint64_t)(BODY(double, f64)) << (64 * i_);                         \
        }                                                                                        \
        return r_;                                                                               \
    }
#define FD_VF1(NAME, BODY)                                                                         \
    FD_INLINE uint128_t v_##NAME##32x4(uint128_t a_) {                                           \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 4; i_++) {                                                    \
            float a = as_f32((uint32_t)FD_LANE(a_, i_, 32));                                     \
            r_ |= (uint128_t)(uint32_t)(BODY(float, f32)) << (32 * i_);                          \
        }                                                                                        \
        return r_;                                                                               \
    }                                                                                            \
    FD_INLINE uint128_t v_##NAME##64x2(uint128_t a_) {                                           \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 2; i_++) {                                                    \
            double a = as_f64((uint64_t)FD_LANE(a_, i_, 64));                                    \
            r_ |= (uint128_t)(uint64_t)(BODY(double, f64)) << (64 * i_);                         \
        }                                                                                        \
        return r_;                                                                               \
    }
#define FD_BITS_OF(T, F, x) (sizeof(T) == 4 ? (uint64_t)as_u32((float)(x)) : as_u64((double)(x)))
#define FD_MASK_OF(T, cond) ((cond) ? (sizeof(T) == 4 ? (uint64_t)UINT32_MAX : UINT64_MAX) : 0)
#define FD_FADD(T, F) FD_BITS_OF(T, F, (T)(a + b))
#define FD_FSUB(T, F) FD_BITS_OF(T, F, (T)(a - b))
#define FD_FMUL(T, F) FD_BITS_OF(T, F, (T)(a * b))
#define FD_FDIV(T, F) FD_BITS_OF(T, F, (T)(a / b))
#define FD_FMIN_X86(T, F) FD_BITS_OF(T, F, F##_min_x86(a, b))
#define FD_FMAX_X86(T, F) FD_BITS_OF(T, F, F##_max_x86(a, b))
#define FD_FMIN_IEEE(T, F) FD_BITS_OF(T, F, F##_min_ieee(a, b))
#define FD_FMAX_IEEE(T, F) FD_BITS_OF(T, F, F##_max_ieee(a, b))
#define FD_FMIN_NUM(T, F) FD_BITS_OF(T, F, F##_min_num(a, b))
#define FD_FMAX_NUM(T, F) FD_BITS_OF(T, F, F##_max_num(a, b))
#define FD_FSQRT(T, F) FD_BITS_OF(T, F, F##_sqrt(a))
#define FD_FNEG(T, F) FD_BITS_OF(T, F, -a)
#define FD_FABS(T, F) FD_BITS_OF(T, F, F##_abs(a))
#define FD_OEQ(T, F) FD_MASK_OF(T, a == b)
#define FD_OGT(T, F) FD_MASK_OF(T, a > b)
#define FD_OGE(T, F) FD_MASK_OF(T, a >= b)
#define FD_OLT(T, F) FD_MASK_OF(T, a < b)
#define FD_OLE(T, F) FD_MASK_OF(T, a <= b)
#define FD_ONE(T, F) FD_MASK_OF(T, __builtin_islessgreater(a, b))
#define FD_ORD(T, F) FD_MASK_OF(T, !__builtin_isunordered(a, b))
#define FD_UNO(T, F) FD_MASK_OF(T, __builtin_isunordered(a, b))
#define FD_UEQ(T, F) FD_MASK_OF(T, !__builtin_islessgreater(a, b))
#define FD_UGT(T, F) FD_MASK_OF(T, !(a <= b))
#define FD_UGE(T, F) FD_MASK_OF(T, !(a < b))
#define FD_ULT(T, F) FD_MASK_OF(T, !(a >= b))
#define FD_ULE(T, F) FD_MASK_OF(T, !(a > b))
#define FD_UNE(T, F) FD_MASK_OF(T, !(a == b))
FD_VF2(fadd, FD_FADD)
FD_VF2(fsub, FD_FSUB)
FD_VF2(fmul, FD_FMUL)
FD_VF2(fdiv, FD_FDIV)
FD_VF2(fmin_x86_, FD_FMIN_X86)
FD_VF2(fmax_x86_, FD_FMAX_X86)
FD_VF2(fmin_ieee, FD_FMIN_IEEE)
FD_VF2(fmax_ieee, FD_FMAX_IEEE)
FD_VF2(fmin_num, FD_FMIN_NUM)
FD_VF2(fmax_num, FD_FMAX_NUM)
FD_VF1(fsqrt, FD_FSQRT)
FD_VF1(fneg, FD_FNEG)
FD_VF1(fabs, FD_FABS)
FD_VF2(fcmp_oeq, FD_OEQ)
FD_VF2(fcmp_ogt, FD_OGT)
FD_VF2(fcmp_oge, FD_OGE)
FD_VF2(fcmp_olt, FD_OLT)
FD_VF2(fcmp_ole, FD_OLE)
FD_VF2(fcmp_one, FD_ONE)
FD_VF2(fcmp_ord, FD_ORD)
FD_VF2(fcmp_uno, FD_UNO)
FD_VF2(fcmp_ueq, FD_UEQ)
FD_VF2(fcmp_ugt, FD_UGT)
FD_VF2(fcmp_uge, FD_UGE)
FD_VF2(fcmp_ult, FD_ULT)
FD_VF2(fcmp_ule, FD_ULE)
FD_VF2(fcmp_une, FD_UNE)


/* Lane conversions: `v_<op><from>to<to>x<lanes>` (operand lanes of `from` bits, result lanes of
 * `to` bits), returning the result's exact type; float lane conversions on 32/64-bit lanes. */
#define FD_VCONV(NAME, FROM, TO, N, RT, BODY)                                                      \
    FD_INLINE RT v_##NAME##FROM##to##TO##x##N(uint128_t a_) {                                    \
        const unsigned from_ = FROM, to_ = TO;                                                   \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < N; i_++) {                                                    \
            uint128_t a = FD_LANE(a_, i_, FROM);                                                 \
            r_ |= ((uint128_t)(BODY) & fdp_mask(TO)) << (TO * i_);                               \
        }                                                                                        \
        (void)from_;                                                                             \
        (void)to_;                                                                               \
        return (RT)r_;                                                                           \
    }
#define FD_VWIDEN(NAME, BODY)                                                                      \
    FD_VCONV(NAME, 8, 16, 8, uint128_t, BODY) FD_VCONV(NAME, 8, 32, 4, uint128_t, BODY)          \
    FD_VCONV(NAME, 8, 64, 2, uint128_t, BODY) FD_VCONV(NAME, 16, 32, 4, uint128_t, BODY)         \
    FD_VCONV(NAME, 16, 64, 2, uint128_t, BODY) FD_VCONV(NAME, 32, 64, 2, uint128_t, BODY)
#define FD_VNARROW(NAME, BODY)                                                                     \
    FD_VCONV(NAME, 16, 8, 8, uint64_t, BODY) FD_VCONV(NAME, 32, 8, 4, uint32_t, BODY)            \
    FD_VCONV(NAME, 64, 8, 2, uint16_t, BODY) FD_VCONV(NAME, 32, 16, 4, uint64_t, BODY)           \
    FD_VCONV(NAME, 64, 16, 2, uint32_t, BODY) FD_VCONV(NAME, 64, 32, 2, uint64_t, BODY)
FD_VWIDEN(zext, a)
FD_VWIDEN(sext, (uint128_t)sext(a, from_))
FD_VNARROW(trunc, a)
FD_VNARROW(truncsatu, truncsat_u_w(a, to_))
FD_VNARROW(truncsats, truncsat_s_w(sext(a, from_), to_))
FD_VNARROW(truncsatsu, truncsat_su_w(sext(a, from_), to_))

#define FD_VF_CONV(NAME, BODY32, BODY64)                                                          \
    FD_INLINE uint128_t v_##NAME##32x4(uint128_t a_) {                                           \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 4; i_++) {                                                    \
            uint32_t a = (uint32_t)FD_LANE(a_, i_, 32);                                          \
            r_ |= (uint128_t)(uint32_t)(BODY32) << (32 * i_);                                    \
        }                                                                                        \
        return r_;                                                                               \
    }                                                                                            \
    FD_INLINE uint128_t v_##NAME##64x2(uint128_t a_) {                                           \
        uint128_t r_ = 0;                                                                        \
        for (unsigned i_ = 0; i_ < 2; i_++) {                                                    \
            uint64_t a = (uint64_t)FD_LANE(a_, i_, 64);                                          \
            r_ |= (uint128_t)(uint64_t)(BODY64) << (64 * i_);                                    \
        }                                                                                        \
        return r_;                                                                               \
    }
FD_VF_CONV(sitof, as_u32((float)(int32_t)a), as_u64((double)(int64_t)a))
FD_VF_CONV(uitof, as_u32((float)a), as_u64((double)a))
FD_VF_CONV(ftosi_rtz, f32_to_i32_trunc(as_f32(a)), f64_to_i64_trunc(as_f64(a)))
FD_VF_CONV(ftosi_rne, f32_to_i32_nearest(as_f32(a)), f64_to_i64_nearest(as_f64(a)))
FD_VF_CONV(ftoui_rtz, f32_to_u32_trunc(as_f32(a)), f64_to_u64_trunc(as_f64(a)))
FD_VF_CONV(ftoui_rne, f32_to_u32_nearest(as_f32(a)), f64_to_u64_nearest(as_f64(a)))
/* binary32 lanes to binary64 lanes, and back (the result is the low 64 bits). */
FD_INLINE uint128_t v_fconvert32to64x2(uint64_t a_) {
    return (uint128_t)as_u64((double)as_f32((uint32_t)a_)) | (uint128_t)as_u64((double)as_f32((uint32_t)(a_ >> 32))) << 64;
}
FD_INLINE uint64_t v_fconvert64to32x2(uint128_t a_) {
    return (uint64_t)as_u32((float)as_f64((uint64_t)a_)) | (uint64_t)as_u32((float)as_f64((uint64_t)(a_ >> 64))) << 32;
}

/* ---- Exact 128-bit / 256-bit SIMD intrinsic engine (matches fear_prelude.blood) ---- */

FD_INLINE v256_t fd_v_zero(void) { v256_t r = { { 0, 0, 0, 0 } }; return r; }
FD_INLINE v256_t fd_v_u64(uint64_t x) { v256_t r = { { x, 0, 0, 0 } }; return r; }
FD_INLINE v256_t fd_v_u128(uint128_t x) { v256_t r = { { (uint64_t)x, (uint64_t)(x >> 64), 0, 0 } }; return r; }
FD_INLINE v256_t fd_v_u256(v256_t x) { return x; }
FD_INLINE uint128_t fd_v_to_u128(v256_t x) { return (uint128_t)x.limb[0] | ((uint128_t)x.limb[1] << 64); }
FD_INLINE uint64_t fd_v_ec_bits(unsigned ec) { return ec == 1 ? 8 : ec == 2 ? 16 : ec == 3 ? 32 : 64; }
FD_INLINE uint64_t fd_v_mask(unsigned bits) { return bits >= 64 ? ~0ULL : (1ULL << bits) - 1ULL; }
FD_INLINE int64_t fd_v_sext(uint64_t v, unsigned bits) {
    if (bits >= 64) return (int64_t)v;
    unsigned sh = 64 - bits;
    return ((int64_t)(v << sh)) >> sh;
}
FD_INLINE uint64_t fd_v_get(v256_t v, unsigned idx, unsigned ec) {
    unsigned eb = (unsigned)fd_v_ec_bits(ec);
    unsigned per = 64 / eb;
    unsigned wi = idx / per, li = idx % per;
    if (wi >= 4) return 0;
    return (v.limb[wi] >> (li * eb)) & fd_v_mask(eb);
}
FD_INLINE v256_t fd_v_set(v256_t v, unsigned idx, unsigned ec, uint64_t val) {
    unsigned eb = (unsigned)fd_v_ec_bits(ec);
    unsigned per = 64 / eb;
    unsigned wi = idx / per, li = idx % per;
    if (wi >= 4) return v;
    unsigned sh = li * eb;
    uint64_t m = fd_v_mask(eb);
    v.limb[wi] = (v.limb[wi] & ~(m << sh)) | ((val & m) << sh);
    return v;
}
FD_INLINE uint64_t fd_v_clamp_u(int64_t x, int64_t hi) { return x < 0 ? 0ULL : x > hi ? (uint64_t)hi : (uint64_t)x; }
FD_INLINE uint64_t fd_v_clamp_s(int64_t x, int64_t lo, int64_t hi) { return (uint64_t)(x < lo ? lo : x > hi ? hi : x); }
FD_INLINE bool fd_v_fpred(unsigned imm, double a, double b) {
    bool uno = (a != a) || (b != b);
    unsigned p = imm & 31u;
    if (p < 8u) {
        switch (p) {
            case 0: return !uno && a == b;
            case 1: return !uno && a < b;
            case 2: return !uno && a <= b;
            case 3: return uno;
            case 4: return uno || a != b;
            case 5: return uno || !(a < b);
            case 6: return uno || !(a <= b);
            default: return !uno;
        }
    }
    switch (p) {
        case 8: case 24: return uno || a == b;
        case 9: case 21: return uno || !(a < b);
        case 10: case 22: return uno || !(a <= b);
        case 11: case 23: return !uno;
        case 12: case 20: return uno || a != b;
        case 13: return !uno && !(a < b);
        case 14: return !uno && !(a <= b);
        case 16: return !uno && a == b;
        case 17: return !uno && a < b;
        case 18: return !uno && a <= b;
        case 19: return uno;
        case 25: return !uno && !(a >= b);
        case 26: return !uno && !(a > b);
        case 27: return false;
        case 28: return !uno && a != b;
        case 29: return !uno && a >= b;
        case 30: return !uno && a > b;
        default: return true;
    }
}
FD_INLINE v256_t fd_v_bin(unsigned intr, unsigned sub, unsigned bits, v256_t a, v256_t b) {
    v256_t out = fd_v_zero();
    unsigned nw = bits >= 256 ? 4 : 2;
    if (intr == 16) { for (unsigned i = 0; i < nw; i++) out.limb[i] = a.limb[i] & b.limb[i]; return out; }
    if (intr == 17) { for (unsigned i = 0; i < nw; i++) out.limb[i] = a.limb[i] | b.limb[i]; return out; }
    if (intr == 18) { for (unsigned i = 0; i < nw; i++) out.limb[i] = a.limb[i] ^ b.limb[i]; return out; }
    if (intr == 19) { for (unsigned i = 0; i < nw; i++) out.limb[i] = (~a.limb[i]) & b.limb[i]; return out; }
    unsigned ec = sub == 0 ? 3 : sub;
    unsigned eb = (unsigned)fd_v_ec_bits(ec);
    unsigned ne = bits / eb;
    if (intr <= 6 || intr == 8) {
        for (unsigned i = 0; i < ne; i++) {
            uint64_t av = fd_v_get(a, i, ec), bv = fd_v_get(b, i, ec), r;
            if (eb == 32) {
                float fa = as_f32((uint32_t)av), fb = as_f32((uint32_t)bv);
                float rf = intr == 1 ? fa + fb : intr == 2 ? fa - fb : intr == 3 ? fa * fb
                    : intr == 4 ? fa / fb : intr == 5 ? (fa < fb ? fa : fb)
                    : intr == 6 ? (fa > fb ? fa : fb) : ((i & 1) == 0 ? fa - fb : fa + fb);
                r = as_u32(rf);
            } else {
                double fa = as_f64(av), fb = as_f64(bv);
                double rf = intr == 1 ? fa + fb : intr == 2 ? fa - fb : intr == 3 ? fa * fb
                    : intr == 4 ? fa / fb : intr == 5 ? (fa < fb ? fa : fb)
                    : intr == 6 ? (fa > fb ? fa : fb) : ((i & 1) == 0 ? fa - fb : fa + fb);
                r = as_u64(rf);
            }
            out = fd_v_set(out, i, ec, r);
        }
        return out;
    }
    if (intr == 9 || intr == 10) {
        unsigned per = 128 / eb, half = per / 2, n128 = bits >= 256 ? 2 : 1;
        for (unsigned l = 0; l < n128; l++) {
            unsigned base = l * per;
            for (unsigned k = 0; k < half; k++) {
                uint64_t x = fd_v_get(a, base + k * 2, ec), y = fd_v_get(a, base + k * 2 + 1, ec);
                uint64_t r = eb == 32 ? as_u32(intr == 9 ? as_f32((uint32_t)x) + as_f32((uint32_t)y) : as_f32((uint32_t)x) - as_f32((uint32_t)y))
                                      : as_u64(intr == 9 ? as_f64(x) + as_f64(y) : as_f64(x) - as_f64(y));
                out = fd_v_set(out, base + k, ec, r);
                uint64_t x2 = fd_v_get(b, base + k * 2, ec), y2 = fd_v_get(b, base + k * 2 + 1, ec);
                uint64_t r2 = eb == 32 ? as_u32(intr == 9 ? as_f32((uint32_t)x2) + as_f32((uint32_t)y2) : as_f32((uint32_t)x2) - as_f32((uint32_t)y2))
                                       : as_u64(intr == 9 ? as_f64(x2) + as_f64(y2) : as_f64(x2) - as_f64(y2));
                out = fd_v_set(out, base + half + k, ec, r2);
            }
        }
        return out;
    }
    if ((intr >= 24 && intr <= 34) || (intr >= 37 && intr <= 43)) {
        int64_t max_u = eb == 8 ? 255 : eb == 16 ? 65535 : 0;
        int64_t max_s = eb == 8 ? 127 : eb == 16 ? 32767 : 0;
        int64_t min_s = eb == 8 ? -128 : eb == 16 ? -32768 : 0;
        for (unsigned i = 0; i < ne; i++) {
            uint64_t au = fd_v_get(a, i, ec), bu = fd_v_get(b, i, ec), r = 0;
            int64_t as = fd_v_sext(au, eb), bs = fd_v_sext(bu, eb);
            switch (intr) {
                case 24: r = au + bu; break;
                case 25: r = au - bu; break;
                case 26: r = fd_v_clamp_u((int64_t)au + (int64_t)bu, max_u); break;
                case 27: r = au > bu ? au - bu : 0; break;
                case 28: r = fd_v_clamp_s(as + bs, min_s, max_s); break;
                case 29: r = fd_v_clamp_s(as - bs, min_s, max_s); break;
                case 30: r = au * bu; break;
                case 31: r = (uint64_t)((fd_v_sext(au, 16) * fd_v_sext(bu, 16)) >> 16); break;
                case 32: r = (au * bu) >> 16; break;
                case 33: r = fd_v_get(a, i * 2, 3) * fd_v_get(b, i * 2, 3); break;
                case 34: r = (uint64_t)(fd_v_sext(fd_v_get(a, i * 2, 3), 32) * fd_v_sext(fd_v_get(b, i * 2, 3), 32)); break;
                case 37: r = au < bu ? au : bu; break;
                case 38: r = au > bu ? au : bu; break;
                case 39: r = (uint64_t)(as < bs ? as : bs); break;
                case 40: r = (uint64_t)(as > bs ? as : bs); break;
                case 41: r = (au + bu + 1) >> 1; break;
                case 42: r = au == bu ? fd_v_mask(eb) : 0; break;
                default: r = as > bs ? fd_v_mask(eb) : 0; break;
            }
            out = fd_v_set(out, i, ec, r);
        }
        return out;
    }
    if (intr == 35) {
        for (unsigned i = 0; i < bits / 32; i++) {
            int64_t s = fd_v_sext(fd_v_get(a, i * 2, 2), 16) * fd_v_sext(fd_v_get(b, i * 2, 2), 16)
                      + fd_v_sext(fd_v_get(a, i * 2 + 1, 2), 16) * fd_v_sext(fd_v_get(b, i * 2 + 1, 2), 16);
            out = fd_v_set(out, i, 3, (uint64_t)s);
        }
        return out;
    }
    if (intr == 36) {
        for (unsigned i = 0; i < bits / 16; i++) {
            int64_t s = (int64_t)fd_v_get(a, i * 2, 1) * fd_v_sext(fd_v_get(b, i * 2, 1), 8)
                      + (int64_t)fd_v_get(a, i * 2 + 1, 1) * fd_v_sext(fd_v_get(b, i * 2 + 1, 1), 8);
            out = fd_v_set(out, i, 2, fd_v_clamp_s(s, -32768, 32767));
        }
        return out;
    }
    if (intr == 48 || intr == 49 || intr == 50) {
        uint64_t cnt = b.limb[0];
        for (unsigned i = 0; i < ne; i++) {
            uint64_t av = fd_v_get(a, i, ec), r;
            if (cnt >= eb) r = intr == 50 ? (uint64_t)(fd_v_sext(av, eb) >> (eb - 1)) : 0;
            else if (intr == 48) r = av << cnt;
            else if (intr == 49) r = av >> cnt;
            else r = (uint64_t)(fd_v_sext(av, eb) >> cnt);
            out = fd_v_set(out, i, ec, r);
        }
        return out;
    }
    if (intr == 61) {
        unsigned n128 = bits >= 256 ? 2 : 1;
        for (unsigned l = 0; l < n128; l++) {
            for (unsigned k = 0; k < 16; k++) {
                uint64_t ctrl = fd_v_get(b, l * 16 + k, 1);
                out = fd_v_set(out, l * 16 + k, 1, (ctrl & 0x80) ? 0 : fd_v_get(a, l * 16 + (unsigned)(ctrl & 15), 1));
            }
        }
        return out;
    }
    if (intr == 62 || intr == 63) {
        unsigned per = 128 / eb, half = per / 2, off = intr == 63 ? half : 0, n128 = bits >= 256 ? 2 : 1;
        for (unsigned l = 0; l < n128; l++) {
            unsigned base = l * per;
            for (unsigned k = 0; k < half; k++) {
                out = fd_v_set(out, base + k * 2, ec, fd_v_get(a, base + off + k, ec));
                out = fd_v_set(out, base + k * 2 + 1, ec, fd_v_get(b, base + off + k, ec));
            }
        }
        return out;
    }
    if (intr == 67) { v256_t r = { { a.limb[0], b.limb[0], a.limb[2], b.limb[2] } }; return r; }
    if (intr == 68) { v256_t r = { { b.limb[1], a.limb[1], b.limb[3], a.limb[3] } }; return r; }
    if (intr == 69) { v256_t r = { { b.limb[0], a.limb[1], 0, 0 } }; return r; }
    if (intr == 70) { v256_t r = { { a.limb[0], b.limb[0], 0, 0 } }; return r; }
    if (intr == 74 || intr == 75) {
        unsigned sec = ec + 1, seb = (unsigned)fd_v_ec_bits(sec), per = 128 / seb, n128 = bits >= 256 ? 2 : 1;
        int64_t lo_s = ec == 1 ? -128 : -32768, hi_s = ec == 1 ? 127 : 32767, hi_u = ec == 1 ? 255 : 65535;
        for (unsigned l = 0; l < n128; l++) {
            unsigned sb = l * per, db = l * per * 2;
            for (unsigned k = 0; k < per; k++) {
                int64_t sa = fd_v_sext(fd_v_get(a, sb + k, sec), seb);
                int64_t sbm = fd_v_sext(fd_v_get(b, sb + k, sec), seb);
                out = fd_v_set(out, db + k, ec, intr == 74 ? fd_v_clamp_s(sa, lo_s, hi_s) : fd_v_clamp_u(sa, hi_u));
                out = fd_v_set(out, db + per + k, ec, intr == 74 ? fd_v_clamp_s(sbm, lo_s, hi_s) : fd_v_clamp_u(sbm, hi_u));
            }
        }
        return out;
    }
    if (intr == 89) {
        for (unsigned i = 0; i < ne; i++) {
            int64_t av = fd_v_sext(fd_v_get(a, i, ec), eb), bv = fd_v_sext(fd_v_get(b, i, ec), eb);
            out = fd_v_set(out, i, ec, (uint64_t)(bv < 0 ? -av : bv == 0 ? 0 : av));
        }
        return out;
    }
    if (intr == 90) {
        for (unsigned q = 0; q < bits / 64; q++) {
            uint64_t sum = 0;
            for (unsigned k = 0; k < 8; k++) {
                uint64_t av = fd_v_get(a, q * 8 + k, 1), bv = fd_v_get(b, q * 8 + k, 1);
                sum += av > bv ? av - bv : bv - av;
            }
            out.limb[q] = sum;
        }
        return out;
    }
    return out;
}
FD_INLINE v256_t fd_v_bin_imm(unsigned intr, unsigned sub, unsigned bits, v256_t a, v256_t b, uint64_t imm) {
    v256_t out = fd_v_zero();
    unsigned n128 = bits >= 256 ? 2 : 1;
    if (intr == 56) {
        for (unsigned l = 0; l < n128; l++) {
            unsigned base = l * 4;
            out = fd_v_set(out, base + 0, 3, fd_v_get(a, base + (unsigned)(imm & 3), 3));
            out = fd_v_set(out, base + 1, 3, fd_v_get(a, base + (unsigned)((imm >> 2) & 3), 3));
            out = fd_v_set(out, base + 2, 3, fd_v_get(b, base + (unsigned)((imm >> 4) & 3), 3));
            out = fd_v_set(out, base + 3, 3, fd_v_get(b, base + (unsigned)((imm >> 6) & 3), 3));
        }
        return out;
    }
    if (intr == 57) {
        for (unsigned l = 0; l < n128; l++) {
            unsigned base = l * 2;
            out.limb[base] = a.limb[base + ((imm >> (l * 2)) & 1)];
            out.limb[base + 1] = b.limb[base + ((imm >> (l * 2 + 1)) & 1)];
        }
        return out;
    }
    if (intr == 71) {
        unsigned lo = (unsigned)(imm & 15), hi = (unsigned)((imm >> 4) & 15);
        v256_t r = fd_v_zero();
        if (!(lo & 8)) { r.limb[0] = (lo & 2) ? b.limb[(lo & 1) * 2] : a.limb[(lo & 1) * 2]; r.limb[1] = (lo & 2) ? b.limb[(lo & 1) * 2 + 1] : a.limb[(lo & 1) * 2 + 1]; }
        if (!(hi & 8)) { r.limb[2] = (hi & 2) ? b.limb[(hi & 1) * 2] : a.limb[(hi & 1) * 2]; r.limb[3] = (hi & 2) ? b.limb[(hi & 1) * 2 + 1] : a.limb[(hi & 1) * 2 + 1]; }
        return r;
    }
    if (intr == 73) {
        if ((imm & 1) == 0) { v256_t r = { { b.limb[0], b.limb[1], a.limb[2], a.limb[3] } }; return r; }
        { v256_t r = { { a.limb[0], a.limb[1], b.limb[0], b.limb[1] } }; return r; }
    }
    if (intr == 13 || intr == 88) {
        unsigned ec = sub == 0 ? 3 : sub, eb = (unsigned)fd_v_ec_bits(ec), ne = intr == 88 ? 1 : bits / eb;
        if (intr == 88) out = a;
        for (unsigned i = 0; i < ne; i++) {
            uint64_t av = fd_v_get(a, i, ec), bv = fd_v_get(b, i, ec);
            double fa = eb == 32 ? (double)as_f32((uint32_t)av) : as_f64(av);
            double fb = eb == 32 ? (double)as_f32((uint32_t)bv) : as_f64(bv);
            out = fd_v_set(out, i, ec, fd_v_fpred((unsigned)imm, fa, fb) ? fd_v_mask(eb) : 0);
        }
        return out;
    }
    if (intr == 84) {
        unsigned ec = sub == 0 ? 3 : sub, eb = (unsigned)fd_v_ec_bits(ec), per = 128 / eb, ne = bits / eb;
        for (unsigned i = 0; i < ne; i++) {
            unsigned bit = ec == 2 ? i % per : i;
            out = fd_v_set(out, i, ec, ((imm >> bit) & 1) ? fd_v_get(b, i, ec) : fd_v_get(a, i, ec));
        }
        return out;
    }
    if (intr == 86) {
        unsigned ec = sub == 0 ? 3 : sub, nl = 128 / (unsigned)fd_v_ec_bits(ec);
        return fd_v_set(a, (unsigned)imm & (nl - 1), ec, b.limb[0]);
    }
    return a;
}
FD_INLINE v256_t fd_v_un(unsigned intr, unsigned sub, unsigned bits, v256_t a) {
    v256_t out = fd_v_zero();
    unsigned ec = sub == 0 ? 3 : sub, eb = (unsigned)fd_v_ec_bits(ec), ne = bits / eb;
    if (intr == 7) {
        for (unsigned i = 0; i < ne; i++) {
            uint64_t av = fd_v_get(a, i, ec);
            out = fd_v_set(out, i, ec, eb == 32 ? as_u32(f32_sqrt(as_f32((uint32_t)av))) : as_u64(f64_sqrt(as_f64(av))));
        }
        return out;
    }
    if (intr == 44) {
        for (unsigned i = 0; i < ne; i++) {
            int64_t s = fd_v_sext(fd_v_get(a, i, ec), eb);
            out = fd_v_set(out, i, ec, (uint64_t)(s < 0 ? -s : s));
        }
        return out;
    }
    if (intr == 64) {
        uint64_t v = fd_v_get(a, 0, ec);
        for (unsigned i = 0; i < ne; i++) out = fd_v_set(out, i, ec, v);
        return out;
    }
    if (intr == 65 || intr == 66) {
        unsigned off = intr == 65 ? 1 : 0;
        for (unsigned i = 0; i + 1 < bits / 32; i += 2) {
            uint64_t v = fd_v_get(a, i + off, 3);
            out = fd_v_set(out, i, 3, v);
            out = fd_v_set(out, i + 1, 3, v);
        }
        return out;
    }
    if (intr == 76 || intr == 77) {
        unsigned sec = sub & 7, dec = (sub >> 3) & 7, seb = (unsigned)fd_v_ec_bits(sec), deb = (unsigned)fd_v_ec_bits(dec);
        for (unsigned i = 0; i < bits / deb; i++) {
            uint64_t sv = fd_v_get(a, i, sec);
            out = fd_v_set(out, i, dec, intr == 77 ? (uint64_t)fd_v_sext(sv, seb) : (sv & fd_v_mask(seb)));
        }
        return out;
    }
    if (intr == 78) {
        for (unsigned i = 0; i < bits / 32; i++) out = fd_v_set(out, i, 3, as_u32((float)(int32_t)fd_v_get(a, i, 3)));
        return out;
    }
    if (intr == 79 || intr == 80) {
        for (unsigned i = 0; i < bits / 32; i++) {
            float fv = as_f32((uint32_t)fd_v_get(a, i, 3));
            out = fd_v_set(out, i, 3, (uint64_t)(intr == 80 ? f32_to_i32_nearest(fv) : f32_to_i32_trunc(fv)));
        }
        return out;
    }
    if (intr == 81) {
        for (unsigned i = 0; i < bits / 64; i++) out.limb[i] = as_u64((double)(int32_t)fd_v_get(a, i, 3));
        return out;
    }
    if (intr == 82) {
        for (unsigned i = 0; i < bits / 64; i++) out = fd_v_set(out, i, 3, (uint64_t)f64_to_i32_trunc(as_f64(a.limb[i])));
        return out;
    }
    return out;
}
FD_INLINE v256_t fd_v_un_imm(unsigned intr, unsigned sub, unsigned bits, v256_t a, uint64_t imm) {
    (void)sub;
    v256_t out = fd_v_zero();
    unsigned n128 = bits >= 256 ? 2 : 1;
    if (intr == 58) {
        for (unsigned l = 0; l < n128; l++)
            for (unsigned k = 0; k < 4; k++)
                out = fd_v_set(out, l * 4 + k, 3, fd_v_get(a, l * 4 + (unsigned)((imm >> (k * 2)) & 3), 3));
        return out;
    }
    if (intr == 59) {
        for (unsigned l = 0; l < n128; l++) {
            for (unsigned k = 0; k < 4; k++) out = fd_v_set(out, l * 8 + k, 2, fd_v_get(a, l * 8 + (unsigned)((imm >> (k * 2)) & 3), 2));
            for (unsigned k = 4; k < 8; k++) out = fd_v_set(out, l * 8 + k, 2, fd_v_get(a, l * 8 + k, 2));
        }
        return out;
    }
    if (intr == 60) {
        for (unsigned l = 0; l < n128; l++) {
            for (unsigned k = 0; k < 4; k++) out = fd_v_set(out, l * 8 + k, 2, fd_v_get(a, l * 8 + k, 2));
            for (unsigned k = 0; k < 4; k++) out = fd_v_set(out, l * 8 + 4 + k, 2, fd_v_get(a, l * 8 + 4 + (unsigned)((imm >> (k * 2)) & 3), 2));
        }
        return out;
    }
    if (intr == 51 || intr == 52) {
        unsigned sh = (unsigned)(imm & 255);
        if (sh >= 16) return out;
        for (unsigned l = 0; l < n128; l++)
            for (unsigned k = 0; k < 16; k++)
                if (intr == 51 && k >= sh) out = fd_v_set(out, l * 16 + k, 1, fd_v_get(a, l * 16 + k - sh, 1));
                else if (intr == 52 && k + sh < 16) out = fd_v_set(out, l * 16 + k, 1, fd_v_get(a, l * 16 + k + sh, 1));
        return out;
    }
    if (intr == 72) {
        if ((imm & 1) == 0) { v256_t r = { { a.limb[0], a.limb[1], 0, 0 } }; return r; }
        { v256_t r = { { a.limb[2], a.limb[3], 0, 0 } }; return r; }
    }
    if (intr == 91) {
        v256_t r = { { a.limb[imm & 3], a.limb[(imm >> 2) & 3], a.limb[(imm >> 4) & 3], a.limb[(imm >> 6) & 3] } };
        return r;
    }
    return a;
}
FD_INLINE v256_t fd_v_tern(unsigned intr, unsigned sub, unsigned bits, v256_t a, v256_t b, v256_t c) {
    v256_t out = fd_v_zero();
    if (intr == 11 || intr == 12) {
        bool is64 = (sub & 1) != 0, nm = (sub & 2) != 0, na = (sub & 4) != 0, ias = (sub & 8) != 0, isa = (sub & 16) != 0;
        unsigned ec = is64 ? 4 : 3, eb = is64 ? 64 : 32;
        for (unsigned i = 0; i < bits / eb; i++) {
            uint64_t av = fd_v_get(a, i, ec), bv = fd_v_get(b, i, ec), cv = fd_v_get(c, i, ec);
            bool nc = ias ? ((i & 1) == 0) : isa ? ((i & 1) != 0) : na;
            if (is64) {
                double fa = nm ? -as_f64(av) : as_f64(av), fb = as_f64(bv), fc = nc ? -as_f64(cv) : as_f64(cv);
                out = fd_v_set(out, i, ec, as_u64(fa * fb + fc));
            } else {
                float fa = nm ? -as_f32((uint32_t)av) : as_f32((uint32_t)av), fb = as_f32((uint32_t)bv), fc = nc ? -as_f32((uint32_t)cv) : as_f32((uint32_t)cv);
                out = fd_v_set(out, i, ec, as_u32(fa * fb + fc));
            }
        }
        return out;
    }
    if (intr == 85) {
        unsigned ec = sub == 0 ? 3 : sub, eb = (unsigned)fd_v_ec_bits(ec);
        uint64_t sbit = 1ULL << (eb - 1);
        for (unsigned i = 0; i < bits / eb; i++)
            out = fd_v_set(out, i, ec, (fd_v_get(c, i, ec) & sbit) ? fd_v_get(b, i, ec) : fd_v_get(a, i, ec));
        return out;
    }
    return out;
}
FD_INLINE uint32_t fd_v_movmsk(unsigned sub, unsigned bits, v256_t a) {
    unsigned ec = sub == 0 ? 1 : sub, eb = (unsigned)fd_v_ec_bits(ec);
    uint64_t sbit = 1ULL << (eb - 1);
    uint32_t r = 0;
    for (unsigned i = 0; i < bits / eb; i++)
        if (fd_v_get(a, i, ec) & sbit) r |= (1u << i);
    return r;
}
FD_INLINE uint64_t fd_v_pextr(unsigned sub, v256_t a, uint64_t imm) {
    unsigned ec = sub == 0 ? 3 : sub, nl = 128 / (unsigned)fd_v_ec_bits(ec);
    return fd_v_get(a, (unsigned)imm & (nl - 1), ec);
}

/* ---- Cross-OS syscall runtime (Linux x64/i386, Darwin, Windows NT, FreeBSD) ---- */
/* Define FD_HOST_SYSCALLS on Linux x86-64 to execute raw host syscalls directly. */
/* Default mode is deterministic sandboxed emulation matching fear_prelude.blood. */

#define FD_OS_LINUX_X64   0u
#define FD_OS_LINUX_I386  1u
#define FD_OS_DARWIN_X64  2u
#define FD_OS_WINDOWS_NT  3u
#define FD_OS_FREEBSD_X64 4u

typedef struct {
    unsigned os_kind;
    bool halted;
    uint64_t exit_code;
    uint64_t last_syscall;
    uint64_t fs_base;
    uint64_t gs_base;
    uint64_t brk_ptr;
    uint64_t rng_state;
    uint64_t clock_ns;
    uint64_t pid;
    uint64_t uid;
    uint64_t gid;
    uint64_t umask_val;
    uint8_t fd_valid[64];
    uint64_t fd_pos[64];
    uint64_t fd_size[64];
    uint8_t stdout_buf[65536];
    size_t stdout_len;
    uint8_t stderr_buf[65536];
    size_t stderr_len;
} fd_sys_state_t;

FD_INLINE fd_sys_state_t *fd_sys_state(void) {
    static fd_sys_state_t st;
    static bool inited = false;
    if (!inited) {
        st.os_kind = FD_OS_LINUX_X64;
        st.rng_state = 0x9e3779b97f4a7c15ULL;
        st.clock_ns = 1700000000000000000ULL;
        st.pid = 1000; st.uid = 1000; st.gid = 1000;
        st.umask_val = 022;
        st.fd_valid[0] = st.fd_valid[1] = st.fd_valid[2] = 1;
        inited = true;
    }
    return &st;
}

FD_INLINE uint64_t fd_sys_rand(fd_sys_state_t *st) {
    uint64_t x = st->rng_state;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    st->rng_state = x;
    return x * 0x2545f4914f6cdd1dULL;
}

FD_INLINE uint64_t fd_sys_write_fd(fd_sys_state_t *st, uint64_t fd, uint64_t buf, uint64_t len) {
    if (fd >= 64 || !st->fd_valid[fd]) return (uint64_t)(-9LL); /* -EBADF */
    if (fd == 1) {
        for (uint64_t i = 0; i < len && st->stdout_len < sizeof(st->stdout_buf); i++)
            st->stdout_buf[st->stdout_len++] = *(const uint8_t *)(uintptr_t)(buf + i);
        return len;
    }
    if (fd == 2) {
        for (uint64_t i = 0; i < len && st->stderr_len < sizeof(st->stderr_buf); i++)
            st->stderr_buf[st->stderr_len++] = *(const uint8_t *)(uintptr_t)(buf + i);
        return len;
    }
    st->fd_pos[fd] += len;
    if (st->fd_pos[fd] > st->fd_size[fd]) st->fd_size[fd] = st->fd_pos[fd];
    return len;
}

FD_INLINE uint64_t fd_sys_open_fd(fd_sys_state_t *st) {
    for (uint64_t fd = 3; fd < 64; fd++) {
        if (!st->fd_valid[fd]) {
            st->fd_valid[fd] = 1; st->fd_pos[fd] = 0; st->fd_size[fd] = 0;
            return fd;
        }
    }
    return (uint64_t)(-24LL); /* -EMFILE */
}

FD_INLINE uint64_t fd_sys_close_fd(fd_sys_state_t *st, uint64_t fd) {
    if (fd >= 64 || !st->fd_valid[fd]) return (uint64_t)(-9LL);
    st->fd_valid[fd] = 0; st->fd_pos[fd] = 0; st->fd_size[fd] = 0;
    return 0;
}

FD_INLINE uint64_t fd_sys_uname(uint64_t buf, const char *sysname) {
    if (!buf) return (uint64_t)(-22LL);
    __builtin_memset((void *)(uintptr_t)buf, 0, 390);
    __builtin_memcpy((void *)(uintptr_t)buf, sysname, __builtin_strlen(sysname));
    __builtin_memcpy((void *)(uintptr_t)(buf + 65), "flex", 4);
    __builtin_memcpy((void *)(uintptr_t)(buf + 130), "6.0.0", 5);
    __builtin_memcpy((void *)(uintptr_t)(buf + 195), "#1 flex-emu", 11);
    __builtin_memcpy((void *)(uintptr_t)(buf + 260), "x86_64", 6);
    return 0;
}

FD_INLINE uint64_t fd_syscall(uint64_t nr, uint64_t a0, uint64_t a1, uint64_t a2,
                              uint64_t a3, uint64_t a4, uint64_t a5) {
#if defined(FD_HOST_SYSCALLS) && defined(__linux__) && defined(__x86_64__)
    register uint64_t r10 __asm__("r10") = a3;
    register uint64_t r8 __asm__("r8") = a4;
    register uint64_t r9 __asm__("r9") = a5;
    uint64_t ret;
    __asm__ volatile("syscall"
        : "=a"(ret)
        : "0"(nr), "D"(a0), "S"(a1), "d"(a2), "r"(r10), "r"(r8), "r"(r9)
        : "rcx", "r11", "memory");
    return ret;
#else
    (void)a4; (void)a5;
    fd_sys_state_t *st = fd_sys_state();
    st->last_syscall = nr;
    if (st->os_kind == FD_OS_WINDOWS_NT) {
        switch (nr) {
            case 0x06: case 0x0f: case 0x1e: case 0x23: case 0x34: case 0x36: case 0x46: case 0x50:
                if (nr == 0x0f) fd_sys_close_fd(st, a0);
                return 0;
            case 0x2c: st->halted = true; st->exit_code = a1 & 0xffffffffULL; return 0;
            default: return 0xc0000002ULL; /* STATUS_NOT_IMPLEMENTED */
        }
    }
    if (st->os_kind == FD_OS_DARWIN_X64) {
        if ((nr & 0xff000000ULL) == 0x01000000ULL) {
            uint64_t trap = nr & 0x00ffffffULL;
            if (trap == 3) { uint64_t ns = st->clock_ns; st->clock_ns += 1000; return ns; }
            if (trap == 27) return st->pid;
            if (trap == 28) return 1;
            return (uint64_t)(-38LL);
        }
        nr &= 0x00ffffffULL;
        switch (nr) {
            case 1: st->halted = true; st->exit_code = a0 & 0xffULL; return 0;
            case 3: return 0;
            case 4: return fd_sys_write_fd(st, a0, a1, a2);
            case 5: case 463: return fd_sys_open_fd(st);
            case 6: return fd_sys_close_fd(st, a0);
            case 20: case 286: return st->pid;
            case 24: case 25: return st->uid;
            case 39: return 1;
            case 43: case 47: return st->gid;
            case 500: for (uint64_t i = 0; i < a1; i++) *(uint8_t *)(uintptr_t)(a0 + i) = (uint8_t)fd_sys_rand(st); return 0;
            default: return (uint64_t)(-38LL);
        }
    }
    if (st->os_kind == FD_OS_FREEBSD_X64) {
        switch (nr) {
            case 1: st->halted = true; st->exit_code = a0 & 0xffULL; return 0;
            case 3: return 0;
            case 4: return fd_sys_write_fd(st, a0, a1, a2);
            case 5: case 499: return fd_sys_open_fd(st);
            case 6: return fd_sys_close_fd(st, a0);
            case 20: return st->pid;
            case 24: case 25: return st->uid;
            case 39: return 1;
            case 43: case 47: return st->gid;
            case 571: for (uint64_t i = 0; i < a1; i++) *(uint8_t *)(uintptr_t)(a0 + i) = (uint8_t)fd_sys_rand(st); return a1;
            default: return (uint64_t)(-38LL);
        }
    }
    /* Linux x86-64 */
    switch (nr) {
        case 0: return 0; /* read (EOF) */
        case 1: return fd_sys_write_fd(st, a0, a1, a2); /* write */
        case 2: case 257: return fd_sys_open_fd(st); /* open / openat */
        case 3: return fd_sys_close_fd(st, a0); /* close */
        case 8: { /* lseek */
            if (a0 >= 64 || !st->fd_valid[a0]) return (uint64_t)(-9LL);
            uint64_t base = a2 == 0 ? 0 : a2 == 1 ? st->fd_pos[a0] : a2 == 2 ? st->fd_size[a0] : 0;
            if (a2 > 2) return (uint64_t)(-22LL);
            st->fd_pos[a0] = base + a1;
            return st->fd_pos[a0];
        }
        case 10: case 11: case 13: case 14: case 24: case 28: case 35: case 72: case 74: case 75: case 157: case 273:
            return 0;
        case 12: if (a0) st->brk_ptr = a0; return st->brk_ptr; /* brk */
        case 20: { /* writev */
            uint64_t tot = 0;
            for (uint64_t i = 0; i < a2 && i < 1024; i++) {
                uint64_t b = *(uint64_u *)(uintptr_t)(a1 + i * 16);
                uint64_t l = *(uint64_u *)(uintptr_t)(a1 + i * 16 + 8);
                uint64_t r = fd_sys_write_fd(st, a0, b, l);
                if (r >= 0xfffffffffffff000ULL) return r;
                tot += r;
            }
            return tot;
        }
        case 39: case 186: case 218: return st->pid; /* getpid / gettid / set_tid_address */
        case 60: case 231: st->halted = true; st->exit_code = a0 & 0xffULL; return 0; /* exit / exit_group */
        case 63: return fd_sys_uname(a0, "Linux"); /* uname */
        case 79: if (a0 && a1 >= 2) { __builtin_memcpy((void *)(uintptr_t)a0, "/", 2); return a0; } return (uint64_t)(-22LL);
        case 95: { uint64_t p = st->umask_val; st->umask_val = a0 & 0777ULL; return p; }
        case 96: if (a0) { uint64_t ns = st->clock_ns; st->clock_ns += 1000; *(uint64_u *)(uintptr_t)a0 = ns / 1000000000ULL; *(uint64_u *)(uintptr_t)(a0 + 8) = (ns % 1000000000ULL) / 1000ULL; } return 0;
        case 102: case 107: return st->uid;
        case 104: case 108: return st->gid;
        case 105: st->uid = a0; return 0;
        case 106: st->gid = a0; return 0;
        case 110: return 1;
        case 158: /* arch_prctl */
            if (a0 == 0x1002) { st->fs_base = a1; return 0; }
            if (a0 == 0x1003) { *(uint64_u *)(uintptr_t)a1 = st->fs_base; return 0; }
            if (a0 == 0x1001) { st->gs_base = a1; return 0; }
            if (a0 == 0x1004) { *(uint64_u *)(uintptr_t)a1 = st->gs_base; return 0; }
            return (uint64_t)(-22LL);
        case 201: { uint64_t s = st->clock_ns / 1000000000ULL; if (a0) *(uint64_u *)(uintptr_t)a0 = s; return s; }
        case 202: { if ((a1 & 0x7fULL) == 0 && *(uint32_u *)(uintptr_t)a0 != (uint32_t)a2) return (uint64_t)(-11LL); return 0; }
        case 228: if (a1) { uint64_t ns = st->clock_ns; st->clock_ns += 1000; *(uint64_u *)(uintptr_t)a1 = ns / 1000000000ULL; *(uint64_u *)(uintptr_t)(a1 + 8) = ns % 1000000000ULL; } return 0;
        case 318: for (uint64_t i = 0; i < a1 && i < 65536; i++) *(uint8_t *)(uintptr_t)(a0 + i) = (uint8_t)fd_sys_rand(st); return a1 > 65536 ? 65536 : a1;
        default: return (uint64_t)(-38LL); /* -ENOSYS */
    }
#endif
}

/* ---- De-lowering, rotate, bulk-memory, BMI2, crypto, atomic, and system intrinsic helpers ---- */

FD_INLINE uint8_t fd_rol8(uint8_t a, uint128_t n) { return rol8(a, n); }
FD_INLINE uint16_t fd_rol16(uint16_t a, uint128_t n) { return rol16(a, n); }
FD_INLINE uint32_t fd_rol32(uint32_t a, uint128_t n) { return rol32(a, n); }
FD_INLINE uint64_t fd_rol64(uint64_t a, uint128_t n) { return rol64(a, n); }
FD_INLINE uint8_t fd_ror8(uint8_t a, uint128_t n) { return ror8(a, n); }
FD_INLINE uint16_t fd_ror16(uint16_t a, uint128_t n) { return ror16(a, n); }
FD_INLINE uint32_t fd_ror32(uint32_t a, uint128_t n) { return ror32(a, n); }
FD_INLINE uint64_t fd_ror64(uint64_t a, uint128_t n) { return ror64(a, n); }
FD_INLINE uint64_t fd_rol(uint64_t a, uint64_t n, unsigned bits) { return (uint64_t)rol_w(a, n, bits); }
FD_INLINE uint64_t fd_ror(uint64_t a, uint64_t n, unsigned bits) { return (uint64_t)ror_w(a, n, bits); }

FD_INLINE void *fd_memset(void *dst, int val, size_t n) { return __builtin_memset(dst, val, n); }
FD_INLINE void *fd_memcpy(void *dst, const void *src, size_t n) { return __builtin_memcpy(dst, src, n); }

FD_INLINE uint32_t fd_crc32(uint32_t acc, uint64_t val, unsigned bytes) {
    uint32_t crc = acc;
    for (unsigned i = 0; i < bytes; i++) {
        crc ^= (uint32_t)((val >> (8 * i)) & 0xffu);
        for (unsigned b = 0; b < 8; b++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0x82f63b78u) : (crc >> 1);
    }
    return crc;
}

FD_INLINE uint64_t fd_pdep(uint64_t src, uint64_t mask) {
    uint64_t res = 0;
    for (uint64_t bb = 1; mask; bb <<= 1) {
        if (src & bb) res |= mask & (~mask + 1);
        mask &= mask - 1;
    }
    return res;
}

FD_INLINE uint64_t fd_pext(uint64_t src, uint64_t mask) {
    uint64_t res = 0;
    for (uint64_t bb = 1; mask; bb <<= 1) {
        if (src & (mask & (~mask + 1))) res |= bb;
        mask &= mask - 1;
    }
    return res;
}

FD_INLINE uint64_t fd_bzhi(uint64_t src, uint64_t idx) {
    unsigned n = (unsigned)(idx & 0xffu);
    return n >= 64 ? src : (src & (((uint64_t)1 << n) - 1));
}

FD_INLINE uint64_t fd_bextr(uint64_t src, uint64_t ctrl) {
    unsigned start = (unsigned)(ctrl & 0xffu);
    unsigned len = (unsigned)((ctrl >> 8) & 0xffu);
    if (start >= 64 || len == 0) return 0;
    uint64_t v = src >> start;
    return len >= 64 ? v : (v & (((uint64_t)1 << len) - 1));
}

FD_INLINE uint64_t fd_atomic_cmpxchg(void *addr, uint64_t expected, uint64_t desired, unsigned width) {
    if (width == 1) {
        uint8_t e = (uint8_t)expected;
        __atomic_compare_exchange_n((uint8_t *)addr, &e, (uint8_t)desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return e;
    } else if (width == 2) {
        uint16_t e = (uint16_t)expected;
        __atomic_compare_exchange_n((uint16_t *)addr, &e, (uint16_t)desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return e;
    } else if (width == 4) {
        uint32_t e = (uint32_t)expected;
        __atomic_compare_exchange_n((uint32_t *)addr, &e, (uint32_t)desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return e;
    } else {
        uint64_t e = expected;
        __atomic_compare_exchange_n((uint64_t *)addr, &e, desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return e;
    }
}

FD_INLINE uint64_t fd_atomic_xadd(void *addr, uint64_t val, unsigned width) {
    if (width == 1) return __atomic_fetch_add((uint8_t *)addr, (uint8_t)val, __ATOMIC_SEQ_CST);
    if (width == 2) return __atomic_fetch_add((uint16_t *)addr, (uint16_t)val, __ATOMIC_SEQ_CST);
    if (width == 4) return __atomic_fetch_add((uint32_t *)addr, (uint32_t)val, __ATOMIC_SEQ_CST);
    return __atomic_fetch_add((uint64_t *)addr, val, __ATOMIC_SEQ_CST);
}

FD_INLINE uint64_t fd_atomic_xchg(void *addr, uint64_t val, unsigned width) {
    if (width == 1) return __atomic_exchange_n((uint8_t *)addr, (uint8_t)val, __ATOMIC_SEQ_CST);
    if (width == 2) return __atomic_exchange_n((uint16_t *)addr, (uint16_t)val, __ATOMIC_SEQ_CST);
    if (width == 4) return __atomic_exchange_n((uint32_t *)addr, (uint32_t)val, __ATOMIC_SEQ_CST);
    return __atomic_exchange_n((uint64_t *)addr, val, __ATOMIC_SEQ_CST);
}

FD_INLINE uint64_t fd_atomic_rmw(unsigned op, void *addr, uint64_t val, unsigned width) {
    if (width == 1) {
        uint8_t *p = (uint8_t *)addr; uint8_t v = (uint8_t)val;
        if (op == 0) return __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST);
        if (op == 1) return __atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST);
        if (op == 2) return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST);
        if (op == 3) return __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST);
        return __atomic_fetch_xor(p, v, __ATOMIC_SEQ_CST);
    } else if (width == 2) {
        uint16_t *p = (uint16_t *)addr; uint16_t v = (uint16_t)val;
        if (op == 0) return __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST);
        if (op == 1) return __atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST);
        if (op == 2) return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST);
        if (op == 3) return __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST);
        return __atomic_fetch_xor(p, v, __ATOMIC_SEQ_CST);
    } else if (width == 4) {
        uint32_t *p = (uint32_t *)addr; uint32_t v = (uint32_t)val;
        if (op == 0) return __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST);
        if (op == 1) return __atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST);
        if (op == 2) return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST);
        if (op == 3) return __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST);
        return __atomic_fetch_xor(p, v, __ATOMIC_SEQ_CST);
    } else {
        uint64_t *p = (uint64_t *)addr;
        if (op == 0) return __atomic_fetch_add(p, val, __ATOMIC_SEQ_CST);
        if (op == 1) return __atomic_fetch_sub(p, val, __ATOMIC_SEQ_CST);
        if (op == 2) return __atomic_fetch_and(p, val, __ATOMIC_SEQ_CST);
        if (op == 3) return __atomic_fetch_or(p, val, __ATOMIC_SEQ_CST);
        return __atomic_fetch_xor(p, val, __ATOMIC_SEQ_CST);
    }
}

FD_INLINE uint64_t fd_atomic_bt(unsigned op, void *addr, uint64_t bit, unsigned width) {
    unsigned bits = width * 8;
    uint64_t mask = (uint64_t)1 << (bit & (bits - 1));
    uint64_t old = (op == 0) ? fd_atomic_rmw(3, addr, mask, width)
                 : (op == 1) ? fd_atomic_rmw(2, addr, ~mask, width)
                             : fd_atomic_rmw(4, addr, mask, width);
    return (old & mask) != 0 ? 1 : 0;
}

FD_INLINE void fd_atomic_mfence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }

FD_INLINE bool fd_atomic_cmpxchg16b(void *addr, uint64_t exp_lo, uint64_t exp_hi, uint64_t des_lo, uint64_t des_hi) {
    uint128_t exp = u128(exp_hi, exp_lo);
    uint128_t des = u128(des_hi, des_lo);
    return __atomic_compare_exchange_n((uint128_t *)addr, &exp, des, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}
FD_INLINE uint64_t fd_atomic_cmpxchg16b_lo(void) { return 0; }
FD_INLINE uint64_t fd_atomic_cmpxchg16b_hi(void) { return 0; }

FD_INLINE uint64_t fd_rdtsc(void) { fd_sys_state_t *st = fd_sys_state(); st->clock_ns += 100; return st->clock_ns; }
FD_INLINE uint64_t fd_rdtscp(void) { return fd_rdtsc(); }
FD_INLINE uint64_t fd_rdmsr(uint64_t msr) { (void)msr; return 0; }
FD_INLINE void fd_wrmsr(uint64_t msr, uint64_t val) { (void)msr; (void)val; }
FD_INLINE uint64_t fd_cpuid(uint64_t leaf, uint64_t subleaf) { (void)leaf; (void)subleaf; return 0; }
FD_INLINE uint64_t fd_xgetbv(uint64_t idx) { (void)idx; return 0x7ULL; }
FD_INLINE uint64_t fd_port_in(uint64_t port, unsigned width) { (void)port; (void)width; return 0; }
FD_INLINE void fd_port_out(uint64_t port, uint64_t val, unsigned width) { (void)port; (void)val; (void)width; }
FD_INLINE uint64_t fd_rdflags(void) { return 0x202ULL; }
FD_INLINE void fd_wrflags_if(uint64_t fl) { (void)fl; }
FD_INLINE uint64_t fd_rdrand(void) { return fd_sys_rand(fd_sys_state()); }
FD_INLINE uint64_t fd_rdfsbase(void) { return fd_sys_state()->fs_base; }
FD_INLINE uint64_t fd_rdgsbase(void) { return fd_sys_state()->gs_base; }
FD_INLINE void fd_wrfsbase(uint64_t v) { fd_sys_state()->fs_base = v; }
FD_INLINE void fd_wrgsbase(uint64_t v) { fd_sys_state()->gs_base = v; }
FD_INLINE uint64_t fd_rdcr(unsigned cr) { (void)cr; return 0; }
FD_INLINE void fd_wrcr(unsigned cr, uint64_t v) { (void)cr; (void)v; }
FD_INLINE uint64_t fd_sys_op(unsigned intr, unsigned sub, ...) { (void)intr; (void)sub; return 0; }

#endif
