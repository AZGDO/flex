#include <stdint.h>
#include <stdio.h>

#if defined(__GNUC__) || defined(__clang__)
#define QA_NOINLINE __attribute__((noinline))
#else
#define QA_NOINLINE
#endif

QA_NOINLINE static uint32_t h_rot(uint32_t x, uint32_t r) {
    r &= 31u;
    return r ? ((x << r) | (x >> (32u - r))) : x;
}

QA_NOINLINE static uint32_t h_mix(uint32_t x, uint32_t y) {
    uint32_t z = x ^ (y * 0x9E3779B9u);
    z ^= z >> 16;
    z *= 0x7FEB352Du;
    return z ^ (z >> 15);
}

QA_NOINLINE static uint32_t h_branch(uint32_t a, uint32_t b, uint32_t k) {
    return (a & k) ? (a + (b ^ k)) : ((a ^ k) - b);
}

QA_NOINLINE uint32_t dispatch_500(uint32_t op, uint32_t a, uint32_t b, volatile uint32_t *sink) {
    uint32_t res = 0u;
    switch (op) {
        case 0u:
            res = h_rot(a ^ 0x13579BDFu, 1u) + b;
            if (res & 1u) { *sink ^= res + 0u; } else { res ^= 0x46FDCE75u; }
            break;
        case 1u:
            res = h_mix(a + 1u, b ^ 0xB18F1590u);
            *sink += (res >> 2u);
            break;
        case 2u:
            res = h_branch(a, b, 0x4FC68F41u);
            if (b > 6u) { res = h_rot(res, 3u); }
            break;
        case 3u:
            res = (a * 6u) ^ (b + 0xEDFE08F2u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 3u); }
            break;
        case 4u:
            res = h_mix(h_rot(a, 5u), h_branch(b, a, 11u));
            *sink = (*sink << 1) ^ (res + 0x8C3582A3u);
            break;
        case 5u:
            res = h_rot(a ^ 0x2A6CFC54u, 6u) + b;
            if (res & 1u) { *sink ^= res + 5u; } else { res ^= 0x7FC6A9FEu; }
            break;
        case 6u:
            res = h_mix(a + 6u, b ^ 0xC8A47605u);
            *sink += (res >> 7u);
            break;
        case 7u:
            res = h_branch(a, b, 0x66DBEFB6u);
            if (b > 21u) { res = h_rot(res, 8u); }
            break;
        case 8u:
            res = (a * 11u) ^ (b + 0x05136967u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 8u); }
            break;
        case 9u:
            res = h_mix(h_rot(a, 10u), h_branch(b, a, 16u));
            *sink = (*sink << 1) ^ (res + 0xA34AE318u);
            break;
        case 10u:
            res = h_rot(a ^ 0x41825CC9u, 11u) + b;
            if (res & 1u) { *sink ^= res + 10u; } else { res ^= 0x14280963u; }
            break;
        case 11u:
            res = h_mix(a + 11u, b ^ 0xDFB9D67Au);
            *sink += (res >> 12u);
            break;
        case 12u:
            res = h_branch(a, b, 0x7DF1502Bu);
            if (b > 36u) { res = h_rot(res, 13u); }
            break;
        case 13u:
            res = (a * 16u) ^ (b + 0x1C28C9DCu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 13u); }
            break;
        case 14u:
            res = h_mix(h_rot(a, 15u), h_branch(b, a, 21u));
            *sink = (*sink << 1) ^ (res + 0xBA60438Du);
            break;
        case 15u:
            res = h_rot(a ^ 0x5897BD3Eu, 16u) + b;
            if (res & 1u) { *sink ^= res + 15u; } else { res ^= 0x0D3DE894u; }
            break;
        case 16u:
            res = h_mix(a + 16u, b ^ 0xF6CF36EFu);
            *sink += (res >> 4u);
            break;
        case 17u:
            res = h_branch(a, b, 0x9506B0A0u);
            if (b > 51u) { res = h_rot(res, 18u); }
            break;
        case 18u:
            res = (a * 4u) ^ (b + 0x333E2A51u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 18u); }
            break;
        case 19u:
            res = h_mix(h_rot(a, 20u), h_branch(b, a, 26u));
            *sink = (*sink << 1) ^ (res + 0xD175A402u);
            break;
        case 20u:
            res = h_rot(a ^ 0x6FAD1DB3u, 21u) + b;
            if (res & 1u) { *sink ^= res + 20u; } else { res ^= 0x3A074819u; }
            break;
        case 21u:
            res = h_mix(a + 21u, b ^ 0x0DE49764u);
            *sink += (res >> 9u);
            break;
        case 22u:
            res = h_branch(a, b, 0xAC1C1115u);
            if (b > 2u) { res = h_rot(res, 23u); }
            break;
        case 23u:
            res = (a * 9u) ^ (b + 0x4A538AC6u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 23u); }
            break;
        case 24u:
            res = h_mix(h_rot(a, 25u), h_branch(b, a, 31u));
            *sink = (*sink << 1) ^ (res + 0xE88B0477u);
            break;
        case 25u:
            res = h_rot(a ^ 0x86C27E28u, 26u) + b;
            if (res & 1u) { *sink ^= res + 25u; } else { res ^= 0xD3682B82u; }
            break;
        case 26u:
            res = h_mix(a + 26u, b ^ 0x24F9F7D9u);
            *sink += (res >> 1u);
            break;
        case 27u:
            res = h_branch(a, b, 0xC331718Au);
            if (b > 17u) { res = h_rot(res, 28u); }
            break;
        case 28u:
            res = (a * 14u) ^ (b + 0x6168EB3Bu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 28u); }
            break;
        case 29u:
            res = h_mix(h_rot(a, 1u), h_branch(b, a, 36u));
            *sink = (*sink << 1) ^ (res + 0xFFA064ECu);
            break;
        case 30u:
            res = h_rot(a ^ 0x9DD7DE9Du, 2u) + b;
            if (res & 1u) { *sink ^= res + 30u; } else { res ^= 0xC87D8B37u; }
            break;
        case 31u:
            res = h_mix(a + 31u, b ^ 0x3C0F584Eu);
            *sink += (res >> 6u);
            break;
        case 32u:
            res = h_branch(a, b, 0xDA46D1FFu);
            if (b > 32u) { res = h_rot(res, 4u); }
            break;
        case 33u:
            res = (a * 19u) ^ (b + 0x787E4BB0u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 33u); }
            break;
        case 34u:
            res = h_mix(h_rot(a, 6u), h_branch(b, a, 41u));
            *sink = (*sink << 1) ^ (res + 0x16B5C561u);
            break;
        case 35u:
            res = h_rot(a ^ 0xB4ED3F12u, 7u) + b;
            if (res & 1u) { *sink ^= res + 35u; } else { res ^= 0xE1476AB8u; }
            break;
        case 36u:
            res = h_mix(a + 36u, b ^ 0x5324B8C3u);
            *sink += (res >> 11u);
            break;
        case 37u:
            res = h_branch(a, b, 0xF15C3274u);
            if (b > 47u) { res = h_rot(res, 9u); }
            break;
        case 38u:
            res = (a * 7u) ^ (b + 0x8F93AC25u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 38u); }
            break;
        case 39u:
            res = h_mix(h_rot(a, 11u), h_branch(b, a, 46u));
            *sink = (*sink << 1) ^ (res + 0x2DCB25D6u);
            break;
        case 40u:
            res = h_rot(a ^ 0xCC029F87u, 12u) + b;
            if (res & 1u) { *sink ^= res + 40u; } else { res ^= 0x99A8CA2Du; }
            break;
        case 41u:
            res = h_mix(a + 41u, b ^ 0x6A3A1938u);
            *sink += (res >> 3u);
            break;
        case 42u:
            res = h_branch(a, b, 0x087192E9u);
            if (b > 62u) { res = h_rot(res, 14u); }
            break;
        case 43u:
            res = (a * 12u) ^ (b + 0xA6A90C9Au);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 43u); }
            break;
        case 44u:
            res = h_mix(h_rot(a, 16u), h_branch(b, a, 51u));
            *sink = (*sink << 1) ^ (res + 0x44E0864Bu);
            break;
        case 45u:
            res = h_rot(a ^ 0xE317FFFCu, 17u) + b;
            if (res & 1u) { *sink ^= res + 45u; } else { res ^= 0xB6BDAA56u; }
            break;
        case 46u:
            res = h_mix(a + 46u, b ^ 0x814F79ADu);
            *sink += (res >> 8u);
            break;
        case 47u:
            res = h_branch(a, b, 0x1F86F35Eu);
            if (b > 13u) { res = h_rot(res, 19u); }
            break;
        case 48u:
            res = (a * 17u) ^ (b + 0xBDBE6D0Fu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 48u); }
            break;
        case 49u:
            res = h_mix(h_rot(a, 21u), h_branch(b, a, 56u));
            *sink = (*sink << 1) ^ (res + 0x5BF5E6C0u);
            break;
        case 50u:
            res = h_rot(a ^ 0xFA2D6071u, 22u) + b;
            if (res & 1u) { *sink ^= res + 50u; } else { res ^= 0xAF8735DBu; }
            break;
        case 51u:
            res = h_mix(a + 51u, b ^ 0x9864DA22u);
            *sink += (res >> 13u);
            break;
        case 52u:
            res = h_branch(a, b, 0x369C53D3u);
            if (b > 28u) { res = h_rot(res, 24u); }
            break;
        case 53u:
            res = (a * 5u) ^ (b + 0xD4D3CD84u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 53u); }
            break;
        case 54u:
            res = h_mix(h_rot(a, 26u), h_branch(b, a, 61u));
            *sink = (*sink << 1) ^ (res + 0x730B4735u);
            break;
        case 55u:
            res = h_rot(a ^ 0x1142C0E6u, 27u) + b;
            if (res & 1u) { *sink ^= res + 55u; } else { res ^= 0x44E8954Cu; }
            break;
        case 56u:
            res = h_mix(a + 56u, b ^ 0xAF7A3A97u);
            *sink += (res >> 5u);
            break;
        case 57u:
            res = h_branch(a, b, 0x4DB1B448u);
            if (b > 43u) { res = h_rot(res, 29u); }
            break;
        case 58u:
            res = (a * 10u) ^ (b + 0xEBE92DF9u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 58u); }
            break;
        case 59u:
            res = h_mix(h_rot(a, 2u), h_branch(b, a, 66u));
            *sink = (*sink << 1) ^ (res + 0x8A20A7AAu);
            break;
        case 60u:
            res = h_rot(a ^ 0x2858215Bu, 3u) + b;
            if (res & 1u) { *sink ^= res + 60u; } else { res ^= 0x7DF274F1u; }
            break;
        case 61u:
            res = h_mix(a + 61u, b ^ 0xC68F9B0Cu);
            *sink += (res >> 10u);
            break;
        case 62u:
            res = h_branch(a, b, 0x64C714BDu);
            if (b > 58u) { res = h_rot(res, 5u); }
            break;
        case 63u:
            res = (a * 15u) ^ (b + 0x02FE8E6Eu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 63u); }
            break;
        case 64u:
            res = h_mix(h_rot(a, 7u), h_branch(b, a, 71u));
            *sink = (*sink << 1) ^ (res + 0xA136081Fu);
            break;
        case 65u:
            res = h_rot(a ^ 0x3F6D81D0u, 8u) + b;
            if (res & 1u) { *sink ^= res + 65u; } else { res ^= 0x6AC7D47Au; }
            break;
        case 66u:
            res = h_mix(a + 66u, b ^ 0xDDA4FB81u);
            *sink += (res >> 2u);
            break;
        case 67u:
            res = h_branch(a, b, 0x7BDC7532u);
            if (b > 9u) { res = h_rot(res, 10u); }
            break;
        case 68u:
            res = (a * 3u) ^ (b + 0x1A13EEE3u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 68u); }
            break;
        case 69u:
            res = h_mix(h_rot(a, 12u), h_branch(b, a, 76u));
            *sink = (*sink << 1) ^ (res + 0xB84B6894u);
            break;
        case 70u:
            res = h_rot(a ^ 0x5682E245u, 13u) + b;
            if (res & 1u) { *sink ^= res + 70u; } else { res ^= 0x0328B7EFu; }
            break;
        case 71u:
            res = h_mix(a + 71u, b ^ 0xF4BA5BF6u);
            *sink += (res >> 7u);
            break;
        case 72u:
            res = h_branch(a, b, 0x92F1D5A7u);
            if (b > 24u) { res = h_rot(res, 15u); }
            break;
        case 73u:
            res = (a * 8u) ^ (b + 0x31294F58u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 73u); }
            break;
        case 74u:
            res = h_mix(h_rot(a, 17u), h_branch(b, a, 81u));
            *sink = (*sink << 1) ^ (res + 0xCF60C909u);
            break;
        case 75u:
            res = h_rot(a ^ 0x6D9842BAu, 18u) + b;
            if (res & 1u) { *sink ^= res + 75u; } else { res ^= 0x38321710u; }
            break;
        case 76u:
            res = h_mix(a + 76u, b ^ 0x0BCFBC6Bu);
            *sink += (res >> 12u);
            break;
        case 77u:
            res = h_branch(a, b, 0xAA07361Cu);
            if (b > 39u) { res = h_rot(res, 20u); }
            break;
        case 78u:
            res = (a * 13u) ^ (b + 0x483EAFCDu);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 78u); }
            break;
        case 79u:
            res = h_mix(h_rot(a, 22u), h_branch(b, a, 86u));
            *sink = (*sink << 1) ^ (res + 0xE676297Eu);
            break;
        case 80u:
            res = h_rot(a ^ 0x84ADA32Fu, 23u) + b;
            if (res & 1u) { *sink ^= res + 80u; } else { res ^= 0xD107F685u; }
            break;
        case 81u:
            res = h_mix(a + 81u, b ^ 0x22E51CE0u);
            *sink += (res >> 4u);
            break;
        case 82u:
            res = h_branch(a, b, 0xC11C9691u);
            if (b > 54u) { res = h_rot(res, 25u); }
            break;
        case 83u:
            res = (a * 18u) ^ (b + 0x5F541042u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 83u); }
            break;
        case 84u:
            res = h_mix(h_rot(a, 27u), h_branch(b, a, 91u));
            *sink = (*sink << 1) ^ (res + 0xFD8B89F3u);
            break;
        case 85u:
            res = h_rot(a ^ 0x9BC303A4u, 28u) + b;
            if (res & 1u) { *sink ^= res + 85u; } else { res ^= 0xCE69560Eu; }
            break;
        case 86u:
            res = h_mix(a + 86u, b ^ 0x39FA7D55u);
            *sink += (res >> 9u);
            break;
        case 87u:
            res = h_branch(a, b, 0xD831F706u);
            if (b > 5u) { res = h_rot(res, 1u); }
            break;
        case 88u:
            res = (a * 6u) ^ (b + 0x766970B7u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 88u); }
            break;
        case 89u:
            res = h_mix(h_rot(a, 3u), h_branch(b, a, 96u));
            *sink = (*sink << 1) ^ (res + 0x14A0EA68u);
            break;
        case 90u:
            res = h_rot(a ^ 0xB2D86419u, 4u) + b;
            if (res & 1u) { *sink ^= res + 90u; } else { res ^= 0xE77231B3u; }
            break;
        case 91u:
            res = h_mix(a + 91u, b ^ 0x510FDDCAu);
            *sink += (res >> 1u);
            break;
        case 92u:
            res = h_branch(a, b, 0xEF47577Bu);
            if (b > 20u) { res = h_rot(res, 6u); }
            break;
        case 93u:
            res = (a * 11u) ^ (b + 0x8D7ED12Cu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 93u); }
            break;
        case 94u:
            res = h_mix(h_rot(a, 8u), h_branch(b, a, 101u));
            *sink = (*sink << 1) ^ (res + 0x2BB64ADDu);
            break;
        case 95u:
            res = h_rot(a ^ 0xC9EDC48Eu, 9u) + b;
            if (res & 1u) { *sink ^= res + 95u; } else { res ^= 0x9C479124u; }
            break;
        case 96u:
            res = h_mix(a + 96u, b ^ 0x68253E3Fu);
            *sink += (res >> 6u);
            break;
        case 97u:
            res = h_branch(a, b, 0x065CB7F0u);
            if (b > 35u) { res = h_rot(res, 11u); }
            break;
        case 98u:
            res = (a * 16u) ^ (b + 0xA49431A1u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 98u); }
            break;
        case 99u:
            res = h_mix(h_rot(a, 13u), h_branch(b, a, 106u));
            *sink = (*sink << 1) ^ (res + 0x42CBAB52u);
            break;
        case 100u:
            res = h_rot(a ^ 0xE1032503u, 14u) + b;
            if (res & 1u) { *sink ^= res + 100u; } else { res ^= 0xB4A970A9u; }
            break;
        case 101u:
            res = h_mix(a + 101u, b ^ 0x7F3A9EB4u);
            *sink += (res >> 11u);
            break;
        case 102u:
            res = h_branch(a, b, 0x1D721865u);
            if (b > 50u) { res = h_rot(res, 16u); }
            break;
        case 103u:
            res = (a * 4u) ^ (b + 0xBBA99216u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 103u); }
            break;
        case 104u:
            res = h_mix(h_rot(a, 18u), h_branch(b, a, 111u));
            *sink = (*sink << 1) ^ (res + 0x59E10BC7u);
            break;
        case 105u:
            res = h_rot(a ^ 0xF8188578u, 19u) + b;
            if (res & 1u) { *sink ^= res + 105u; } else { res ^= 0xADB2D0D2u; }
            break;
        case 106u:
            res = h_mix(a + 106u, b ^ 0x964FFF29u);
            *sink += (res >> 3u);
            break;
        case 107u:
            res = h_branch(a, b, 0x348778DAu);
            if (b > 1u) { res = h_rot(res, 21u); }
            break;
        case 108u:
            res = (a * 9u) ^ (b + 0xD2BEF28Bu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 108u); }
            break;
        case 109u:
            res = h_mix(h_rot(a, 23u), h_branch(b, a, 116u));
            *sink = (*sink << 1) ^ (res + 0x70F66C3Cu);
            break;
        case 110u:
            res = h_rot(a ^ 0x0F2DE5EDu, 24u) + b;
            if (res & 1u) { *sink ^= res + 110u; } else { res ^= 0x5A87B047u; }
            break;
        case 111u:
            res = h_mix(a + 111u, b ^ 0xAD655F9Eu);
            *sink += (res >> 8u);
            break;
        case 112u:
            res = h_branch(a, b, 0x4B9CD94Fu);
            if (b > 16u) { res = h_rot(res, 26u); }
            break;
        case 113u:
            res = (a * 14u) ^ (b + 0xE9D45300u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 113u); }
            break;
        case 114u:
            res = h_mix(h_rot(a, 28u), h_branch(b, a, 121u));
            *sink = (*sink << 1) ^ (res + 0x880BCCB1u);
            break;
        case 115u:
            res = h_rot(a ^ 0x26434662u, 29u) + b;
            if (res & 1u) { *sink ^= res + 115u; } else { res ^= 0x73E913C8u; }
            break;
        case 116u:
            res = h_mix(a + 116u, b ^ 0xC47AC013u);
            *sink += (res >> 13u);
            break;
        case 117u:
            res = h_branch(a, b, 0x62B239C4u);
            if (b > 31u) { res = h_rot(res, 2u); }
            break;
        case 118u:
            res = (a * 19u) ^ (b + 0x00E9B375u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 118u); }
            break;
        case 119u:
            res = h_mix(h_rot(a, 4u), h_branch(b, a, 126u));
            *sink = (*sink << 1) ^ (res + 0x9F212D26u);
            break;
        case 120u:
            res = h_rot(a ^ 0x3D58A6D7u, 5u) + b;
            if (res & 1u) { *sink ^= res + 120u; } else { res ^= 0x68F2F37Du; }
            break;
        case 121u:
            res = h_mix(a + 121u, b ^ 0xDB902088u);
            *sink += (res >> 5u);
            break;
        case 122u:
            res = h_branch(a, b, 0x79C79A39u);
            if (b > 46u) { res = h_rot(res, 7u); }
            break;
        case 123u:
            res = (a * 7u) ^ (b + 0x17FF13EAu);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 123u); }
            break;
        case 124u:
            res = h_mix(h_rot(a, 9u), h_branch(b, a, 131u));
            *sink = (*sink << 1) ^ (res + 0xB6368D9Bu);
            break;
        case 125u:
            res = h_rot(a ^ 0x546E074Cu, 10u) + b;
            if (res & 1u) { *sink ^= res + 125u; } else { res ^= 0x01C452E6u; }
            break;
        case 126u:
            res = h_mix(a + 126u, b ^ 0xF2A580FDu);
            *sink += (res >> 10u);
            break;
        case 127u:
            res = h_branch(a, b, 0x90DCFAAEu);
            if (b > 61u) { res = h_rot(res, 12u); }
            break;
        case 128u:
            res = (a * 12u) ^ (b + 0x2F14745Fu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 128u); }
            break;
        case 129u:
            res = h_mix(h_rot(a, 14u), h_branch(b, a, 136u));
            *sink = (*sink << 1) ^ (res + 0xCD4BEE10u);
            break;
        case 130u:
            res = h_rot(a ^ 0x6B8367C1u, 15u) + b;
            if (res & 1u) { *sink ^= res + 130u; } else { res ^= 0x3E29326Bu; }
            break;
        case 131u:
            res = h_mix(a + 131u, b ^ 0x09BAE172u);
            *sink += (res >> 2u);
            break;
        case 132u:
            res = h_branch(a, b, 0xA7F25B23u);
            if (b > 12u) { res = h_rot(res, 17u); }
            break;
        case 133u:
            res = (a * 17u) ^ (b + 0x4629D4D4u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 133u); }
            break;
        case 134u:
            res = h_mix(h_rot(a, 19u), h_branch(b, a, 141u));
            *sink = (*sink << 1) ^ (res + 0xE4614E85u);
            break;
        case 135u:
            res = h_rot(a ^ 0x8298C836u, 20u) + b;
            if (res & 1u) { *sink ^= res + 135u; } else { res ^= 0xD7329D9Cu; }
            break;
        case 136u:
            res = h_mix(a + 136u, b ^ 0x20D041E7u);
            *sink += (res >> 7u);
            break;
        case 137u:
            res = h_branch(a, b, 0xBF07BB98u);
            if (b > 27u) { res = h_rot(res, 22u); }
            break;
        case 138u:
            res = (a * 5u) ^ (b + 0x5D3F3549u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 138u); }
            break;
        case 139u:
            res = h_mix(h_rot(a, 24u), h_branch(b, a, 146u));
            *sink = (*sink << 1) ^ (res + 0xFB76AEFAu);
            break;
        case 140u:
            res = h_rot(a ^ 0x99AE28ABu, 25u) + b;
            if (res & 1u) { *sink ^= res + 140u; } else { res ^= 0xCC047D01u; }
            break;
        case 141u:
            res = h_mix(a + 141u, b ^ 0x37E5A25Cu);
            *sink += (res >> 12u);
            break;
        case 142u:
            res = h_branch(a, b, 0xD61D1C0Du);
            if (b > 42u) { res = h_rot(res, 27u); }
            break;
        case 143u:
            res = (a * 10u) ^ (b + 0x745495BEu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 143u); }
            break;
        case 144u:
            res = h_mix(h_rot(a, 29u), h_branch(b, a, 151u));
            *sink = (*sink << 1) ^ (res + 0x128C0F6Fu);
            break;
        case 145u:
            res = h_rot(a ^ 0xB0C38920u, 1u) + b;
            if (res & 1u) { *sink ^= res + 145u; } else { res ^= 0xE569DC8Au; }
            break;
        case 146u:
            res = h_mix(a + 146u, b ^ 0x4EFB02D1u);
            *sink += (res >> 4u);
            break;
        case 147u:
            res = h_branch(a, b, 0xED327C82u);
            if (b > 57u) { res = h_rot(res, 3u); }
            break;
        case 148u:
            res = (a * 15u) ^ (b + 0x8B69F633u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 148u); }
            break;
        case 149u:
            res = h_mix(h_rot(a, 5u), h_branch(b, a, 156u));
            *sink = (*sink << 1) ^ (res + 0x29A16FE4u);
            break;
        case 150u:
            res = h_rot(a ^ 0xC7D8E995u, 6u) + b;
            if (res & 1u) { *sink ^= res + 150u; } else { res ^= 0x9272BC3Fu; }
            break;
        case 151u:
            res = h_mix(a + 151u, b ^ 0x66106346u);
            *sink += (res >> 9u);
            break;
        case 152u:
            res = h_branch(a, b, 0x0447DCF7u);
            if (b > 8u) { res = h_rot(res, 8u); }
            break;
        case 153u:
            res = (a * 3u) ^ (b + 0xA27F56A8u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 153u); }
            break;
        case 154u:
            res = h_mix(h_rot(a, 10u), h_branch(b, a, 161u));
            *sink = (*sink << 1) ^ (res + 0x40B6D059u);
            break;
        case 155u:
            res = h_rot(a ^ 0xDEEE4A0Au, 11u) + b;
            if (res & 1u) { *sink ^= res + 155u; } else { res ^= 0x8B441FA0u; }
            break;
        case 156u:
            res = h_mix(a + 156u, b ^ 0x7D25C3BBu);
            *sink += (res >> 1u);
            break;
        case 157u:
            res = h_branch(a, b, 0x1B5D3D6Cu);
            if (b > 23u) { res = h_rot(res, 13u); }
            break;
        case 158u:
            res = (a * 8u) ^ (b + 0xB994B71Du);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 158u); }
            break;
        case 159u:
            res = h_mix(h_rot(a, 15u), h_branch(b, a, 166u));
            *sink = (*sink << 1) ^ (res + 0x57CC30CEu);
            break;
        case 160u:
            res = h_rot(a ^ 0xF603AA7Fu, 16u) + b;
            if (res & 1u) { *sink ^= res + 160u; } else { res ^= 0xA3A9FFD5u; }
            break;
        case 161u:
            res = h_mix(a + 161u, b ^ 0x943B2430u);
            *sink += (res >> 6u);
            break;
        case 162u:
            res = h_branch(a, b, 0x32729DE1u);
            if (b > 38u) { res = h_rot(res, 18u); }
            break;
        case 163u:
            res = (a * 13u) ^ (b + 0xD0AA1792u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 163u); }
            break;
        case 164u:
            res = h_mix(h_rot(a, 20u), h_branch(b, a, 171u));
            *sink = (*sink << 1) ^ (res + 0x6EE19143u);
            break;
        case 165u:
            res = h_rot(a ^ 0x0D190AF4u, 21u) + b;
            if (res & 1u) { *sink ^= res + 165u; } else { res ^= 0x58B35F5Eu; }
            break;
        case 166u:
            res = h_mix(a + 166u, b ^ 0xAB5084A5u);
            *sink += (res >> 11u);
            break;
        case 167u:
            res = h_branch(a, b, 0x4987FE56u);
            if (b > 53u) { res = h_rot(res, 23u); }
            break;
        case 168u:
            res = (a * 18u) ^ (b + 0xE7BF7807u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 168u); }
            break;
        case 169u:
            res = h_mix(h_rot(a, 25u), h_branch(b, a, 176u));
            *sink = (*sink << 1) ^ (res + 0x85F6F1B8u);
            break;
        case 170u:
            res = h_rot(a ^ 0x242E6B69u, 26u) + b;
            if (res & 1u) { *sink ^= res + 170u; } else { res ^= 0x71843EC3u; }
            break;
        case 171u:
            res = h_mix(a + 171u, b ^ 0xC265E51Au);
            *sink += (res >> 3u);
            break;
        case 172u:
            res = h_branch(a, b, 0x609D5ECBu);
            if (b > 4u) { res = h_rot(res, 28u); }
            break;
        case 173u:
            res = (a * 6u) ^ (b + 0xFED4D87Cu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 173u); }
            break;
        case 174u:
            res = h_mix(h_rot(a, 1u), h_branch(b, a, 181u));
            *sink = (*sink << 1) ^ (res + 0x9D0C522Du);
            break;
        case 175u:
            res = h_rot(a ^ 0x3B43CBDEu, 2u) + b;
            if (res & 1u) { *sink ^= res + 175u; } else { res ^= 0x6EE99E74u; }
            break;
        case 176u:
            res = h_mix(a + 176u, b ^ 0xD97B458Fu);
            *sink += (res >> 8u);
            break;
        case 177u:
            res = h_branch(a, b, 0x77B2BF40u);
            if (b > 19u) { res = h_rot(res, 4u); }
            break;
        case 178u:
            res = (a * 11u) ^ (b + 0x15EA38F1u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 178u); }
            break;
        case 179u:
            res = h_mix(h_rot(a, 6u), h_branch(b, a, 186u));
            *sink = (*sink << 1) ^ (res + 0xB421B2A2u);
            break;
        case 180u:
            res = h_rot(a ^ 0x52592C53u, 7u) + b;
            if (res & 1u) { *sink ^= res + 180u; } else { res ^= 0x07F379F9u; }
            break;
        case 181u:
            res = h_mix(a + 181u, b ^ 0xF090A604u);
            *sink += (res >> 13u);
            break;
        case 182u:
            res = h_branch(a, b, 0x8EC81FB5u);
            if (b > 34u) { res = h_rot(res, 9u); }
            break;
        case 183u:
            res = (a * 16u) ^ (b + 0x2CFF9966u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 183u); }
            break;
        case 184u:
            res = h_mix(h_rot(a, 11u), h_branch(b, a, 191u));
            *sink = (*sink << 1) ^ (res + 0xCB371317u);
            break;
        case 185u:
            res = h_rot(a ^ 0x696E8CC8u, 12u) + b;
            if (res & 1u) { *sink ^= res + 185u; } else { res ^= 0x3CC4D962u; }
            break;
        case 186u:
            res = h_mix(a + 186u, b ^ 0x07A60679u);
            *sink += (res >> 5u);
            break;
        case 187u:
            res = h_branch(a, b, 0xA5DD802Au);
            if (b > 49u) { res = h_rot(res, 14u); }
            break;
        case 188u:
            res = (a * 4u) ^ (b + 0x4414F9DBu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 188u); }
            break;
        case 189u:
            res = h_mix(h_rot(a, 16u), h_branch(b, a, 196u));
            *sink = (*sink << 1) ^ (res + 0xE24C738Cu);
            break;
        case 190u:
            res = h_rot(a ^ 0x8083ED3Du, 17u) + b;
            if (res & 1u) { *sink ^= res + 190u; } else { res ^= 0xD529B897u; }
            break;
        case 191u:
            res = h_mix(a + 191u, b ^ 0x1EBB66EEu);
            *sink += (res >> 10u);
            break;
        case 192u:
            res = h_branch(a, b, 0xBCF2E09Fu);
            if (b > 0u) { res = h_rot(res, 19u); }
            break;
        case 193u:
            res = (a * 9u) ^ (b + 0x5B2A5A50u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 193u); }
            break;
        case 194u:
            res = h_mix(h_rot(a, 21u), h_branch(b, a, 201u));
            *sink = (*sink << 1) ^ (res + 0xF961D401u);
            break;
        case 195u:
            res = h_rot(a ^ 0x97994DB2u, 22u) + b;
            if (res & 1u) { *sink ^= res + 195u; } else { res ^= 0xC2331818u; }
            break;
        case 196u:
            res = h_mix(a + 196u, b ^ 0x35D0C763u);
            *sink += (res >> 2u);
            break;
        case 197u:
            res = h_branch(a, b, 0xD4084114u);
            if (b > 15u) { res = h_rot(res, 24u); }
            break;
        case 198u:
            res = (a * 14u) ^ (b + 0x723FBAC5u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 198u); }
            break;
        case 199u:
            res = h_mix(h_rot(a, 26u), h_branch(b, a, 206u));
            *sink = (*sink << 1) ^ (res + 0x10773476u);
            break;
        case 200u:
            res = h_rot(a ^ 0xAEAEAE27u, 27u) + b;
            if (res & 1u) { *sink ^= res + 200u; } else { res ^= 0xFB04FB8Du; }
            break;
        case 201u:
            res = h_mix(a + 201u, b ^ 0x4CE627D8u);
            *sink += (res >> 7u);
            break;
        case 202u:
            res = h_branch(a, b, 0xEB1DA189u);
            if (b > 30u) { res = h_rot(res, 29u); }
            break;
        case 203u:
            res = (a * 19u) ^ (b + 0x89551B3Au);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 203u); }
            break;
        case 204u:
            res = h_mix(h_rot(a, 2u), h_branch(b, a, 211u));
            *sink = (*sink << 1) ^ (res + 0x278C94EBu);
            break;
        case 205u:
            res = h_rot(a ^ 0xC5C40E9Cu, 3u) + b;
            if (res & 1u) { *sink ^= res + 205u; } else { res ^= 0x906E5B36u; }
            break;
        case 206u:
            res = h_mix(a + 206u, b ^ 0x63FB884Du);
            *sink += (res >> 12u);
            break;
        case 207u:
            res = h_branch(a, b, 0x023301FEu);
            if (b > 45u) { res = h_rot(res, 5u); }
            break;
        case 208u:
            res = (a * 7u) ^ (b + 0xA06A7BAFu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 208u); }
            break;
        case 209u:
            res = h_mix(h_rot(a, 7u), h_branch(b, a, 216u));
            *sink = (*sink << 1) ^ (res + 0x3EA1F560u);
            break;
        case 210u:
            res = h_rot(a ^ 0xDCD96F11u, 8u) + b;
            if (res & 1u) { *sink ^= res + 210u; } else { res ^= 0x89733ABBu; }
            break;
        case 211u:
            res = h_mix(a + 211u, b ^ 0x7B10E8C2u);
            *sink += (res >> 4u);
            break;
        case 212u:
            res = h_branch(a, b, 0x19486273u);
            if (b > 60u) { res = h_rot(res, 10u); }
            break;
        case 213u:
            res = (a * 12u) ^ (b + 0xB77FDC24u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 213u); }
            break;
        case 214u:
            res = h_mix(h_rot(a, 12u), h_branch(b, a, 221u));
            *sink = (*sink << 1) ^ (res + 0x55B755D5u);
            break;
        case 215u:
            res = h_rot(a ^ 0xF3EECF86u, 13u) + b;
            if (res & 1u) { *sink ^= res + 215u; } else { res ^= 0xA6449A2Cu; }
            break;
        case 216u:
            res = h_mix(a + 216u, b ^ 0x92264937u);
            *sink += (res >> 9u);
            break;
        case 217u:
            res = h_branch(a, b, 0x305DC2E8u);
            if (b > 11u) { res = h_rot(res, 15u); }
            break;
        case 218u:
            res = (a * 17u) ^ (b + 0xCE953C99u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 218u); }
            break;
        case 219u:
            res = h_mix(h_rot(a, 17u), h_branch(b, a, 226u));
            *sink = (*sink << 1) ^ (res + 0x6CCCB64Au);
            break;
        case 220u:
            res = h_rot(a ^ 0x0B042FFBu, 18u) + b;
            if (res & 1u) { *sink ^= res + 220u; } else { res ^= 0x5EAE7A51u; }
            break;
        case 221u:
            res = h_mix(a + 221u, b ^ 0xA93BA9ACu);
            *sink += (res >> 1u);
            break;
        case 222u:
            res = h_branch(a, b, 0x4773235Du);
            if (b > 26u) { res = h_rot(res, 20u); }
            break;
        case 223u:
            res = (a * 5u) ^ (b + 0xE5AA9D0Eu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 223u); }
            break;
        case 224u:
            res = h_mix(h_rot(a, 22u), h_branch(b, a, 231u));
            *sink = (*sink << 1) ^ (res + 0x83E216BFu);
            break;
        case 225u:
            res = h_rot(a ^ 0x22199070u, 23u) + b;
            if (res & 1u) { *sink ^= res + 225u; } else { res ^= 0x77B3C5DAu; }
            break;
        case 226u:
            res = h_mix(a + 226u, b ^ 0xC0510A21u);
            *sink += (res >> 6u);
            break;
        case 227u:
            res = h_branch(a, b, 0x5E8883D2u);
            if (b > 41u) { res = h_rot(res, 25u); }
            break;
        case 228u:
            res = (a * 10u) ^ (b + 0xFCBFFD83u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 228u); }
            break;
        case 229u:
            res = h_mix(h_rot(a, 27u), h_branch(b, a, 236u));
            *sink = (*sink << 1) ^ (res + 0x9AF77734u);
            break;
        case 230u:
            res = h_rot(a ^ 0x392EF0E5u, 28u) + b;
            if (res & 1u) { *sink ^= res + 230u; } else { res ^= 0x6C84A54Fu; }
            break;
        case 231u:
            res = h_mix(a + 231u, b ^ 0xD7666A96u);
            *sink += (res >> 11u);
            break;
        case 232u:
            res = h_branch(a, b, 0x759DE447u);
            if (b > 56u) { res = h_rot(res, 1u); }
            break;
        case 233u:
            res = (a * 15u) ^ (b + 0x13D55DF8u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 233u); }
            break;
        case 234u:
            res = h_mix(h_rot(a, 3u), h_branch(b, a, 241u));
            *sink = (*sink << 1) ^ (res + 0xB20CD7A9u);
            break;
        case 235u:
            res = h_rot(a ^ 0x5044515Au, 4u) + b;
            if (res & 1u) { *sink ^= res + 235u; } else { res ^= 0x05EE04F0u; }
            break;
        case 236u:
            res = h_mix(a + 236u, b ^ 0xEE7BCB0Bu);
            *sink += (res >> 3u);
            break;
        case 237u:
            res = h_branch(a, b, 0x8CB344BCu);
            if (b > 7u) { res = h_rot(res, 6u); }
            break;
        case 238u:
            res = (a * 3u) ^ (b + 0x2AEABE6Du);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 238u); }
            break;
        case 239u:
            res = h_mix(h_rot(a, 8u), h_branch(b, a, 246u));
            *sink = (*sink << 1) ^ (res + 0xC922381Eu);
            break;
        case 240u:
            res = h_rot(a ^ 0x6759B1CFu, 9u) + b;
            if (res & 1u) { *sink ^= res + 240u; } else { res ^= 0x32F3E465u; }
            break;
        case 241u:
            res = h_mix(a + 241u, b ^ 0x05912B80u);
            *sink += (res >> 8u);
            break;
        case 242u:
            res = h_branch(a, b, 0xA3C8A531u);
            if (b > 22u) { res = h_rot(res, 11u); }
            break;
        case 243u:
            res = (a * 8u) ^ (b + 0x42001EE2u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 243u); }
            break;
        case 244u:
            res = h_mix(h_rot(a, 13u), h_branch(b, a, 251u));
            *sink = (*sink << 1) ^ (res + 0xE0379893u);
            break;
        case 245u:
            res = h_rot(a ^ 0x7E6F1244u, 14u) + b;
            if (res & 1u) { *sink ^= res + 245u; } else { res ^= 0x2BC547EEu; }
            break;
        case 246u:
            res = h_mix(a + 246u, b ^ 0x1CA68BF5u);
            *sink += (res >> 13u);
            break;
        case 247u:
            res = h_branch(a, b, 0xBADE05A6u);
            if (b > 37u) { res = h_rot(res, 16u); }
            break;
        case 248u:
            res = (a * 13u) ^ (b + 0x59157F57u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 248u); }
            break;
        case 249u:
            res = h_mix(h_rot(a, 18u), h_branch(b, a, 256u));
            *sink = (*sink << 1) ^ (res + 0xF74CF908u);
            break;
        case 250u:
            res = h_rot(a ^ 0x958472B9u, 19u) + b;
            if (res & 1u) { *sink ^= res + 250u; } else { res ^= 0xC02E2713u; }
            break;
        case 251u:
            res = h_mix(a + 251u, b ^ 0x33BBEC6Au);
            *sink += (res >> 5u);
            break;
        case 252u:
            res = h_branch(a, b, 0xD1F3661Bu);
            if (b > 52u) { res = h_rot(res, 21u); }
            break;
        case 253u:
            res = (a * 18u) ^ (b + 0x702ADFCCu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 253u); }
            break;
        case 254u:
            res = h_mix(h_rot(a, 23u), h_branch(b, a, 261u));
            *sink = (*sink << 1) ^ (res + 0x0E62597Du);
            break;
        case 255u:
            res = h_rot(a ^ 0xAC99D32Eu, 24u) + b;
            if (res & 1u) { *sink ^= res + 255u; } else { res ^= 0xF9338684u; }
            break;
        case 256u:
            res = h_mix(a + 256u, b ^ 0x4AD14CDFu);
            *sink += (res >> 10u);
            break;
        case 257u:
            res = h_branch(a, b, 0xE908C690u);
            if (b > 3u) { res = h_rot(res, 26u); }
            break;
        case 258u:
            res = (a * 6u) ^ (b + 0x87404041u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 258u); }
            break;
        case 259u:
            res = h_mix(h_rot(a, 28u), h_branch(b, a, 266u));
            *sink = (*sink << 1) ^ (res + 0x2577B9F2u);
            break;
        case 260u:
            res = h_rot(a ^ 0xC3AF33A3u, 29u) + b;
            if (res & 1u) { *sink ^= res + 260u; } else { res ^= 0x96056609u; }
            break;
        case 261u:
            res = h_mix(a + 261u, b ^ 0x61E6AD54u);
            *sink += (res >> 2u);
            break;
        case 262u:
            res = h_branch(a, b, 0x001E2705u);
            if (b > 18u) { res = h_rot(res, 2u); }
            break;
        case 263u:
            res = (a * 11u) ^ (b + 0x9E55A0B6u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 263u); }
            break;
        case 264u:
            res = h_mix(h_rot(a, 4u), h_branch(b, a, 271u));
            *sink = (*sink << 1) ^ (res + 0x3C8D1A67u);
            break;
        case 265u:
            res = h_rot(a ^ 0xDAC49418u, 5u) + b;
            if (res & 1u) { *sink ^= res + 265u; } else { res ^= 0x8F6EC1B2u; }
            break;
        case 266u:
            res = h_mix(a + 266u, b ^ 0x78FC0DC9u);
            *sink += (res >> 7u);
            break;
        case 267u:
            res = h_branch(a, b, 0x1733877Au);
            if (b > 33u) { res = h_rot(res, 7u); }
            break;
        case 268u:
            res = (a * 16u) ^ (b + 0xB56B012Bu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 268u); }
            break;
        case 269u:
            res = h_mix(h_rot(a, 9u), h_branch(b, a, 276u));
            *sink = (*sink << 1) ^ (res + 0x53A27ADCu);
            break;
        case 270u:
            res = h_rot(a ^ 0xF1D9F48Du, 10u) + b;
            if (res & 1u) { *sink ^= res + 270u; } else { res ^= 0xA473A127u; }
            break;
        case 271u:
            res = h_mix(a + 271u, b ^ 0x90116E3Eu);
            *sink += (res >> 12u);
            break;
        case 272u:
            res = h_branch(a, b, 0x2E48E7EFu);
            if (b > 48u) { res = h_rot(res, 12u); }
            break;
        case 273u:
            res = (a * 4u) ^ (b + 0xCC8061A0u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 273u); }
            break;
        case 274u:
            res = h_mix(h_rot(a, 14u), h_branch(b, a, 281u));
            *sink = (*sink << 1) ^ (res + 0x6AB7DB51u);
            break;
        case 275u:
            res = h_rot(a ^ 0x08EF5502u, 15u) + b;
            if (res & 1u) { *sink ^= res + 275u; } else { res ^= 0x5D4500A8u; }
            break;
        case 276u:
            res = h_mix(a + 276u, b ^ 0xA726CEB3u);
            *sink += (res >> 4u);
            break;
        case 277u:
            res = h_branch(a, b, 0x455E4864u);
            if (b > 63u) { res = h_rot(res, 17u); }
            break;
        case 278u:
            res = (a * 9u) ^ (b + 0xE395C215u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 278u); }
            break;
        case 279u:
            res = h_mix(h_rot(a, 19u), h_branch(b, a, 286u));
            *sink = (*sink << 1) ^ (res + 0x81CD3BC6u);
            break;
        case 280u:
            res = h_rot(a ^ 0x2004B577u, 20u) + b;
            if (res & 1u) { *sink ^= res + 280u; } else { res ^= 0x75AEE0DDu; }
            break;
        case 281u:
            res = h_mix(a + 281u, b ^ 0xBE3C2F28u);
            *sink += (res >> 9u);
            break;
        case 282u:
            res = h_branch(a, b, 0x5C73A8D9u);
            if (b > 14u) { res = h_rot(res, 22u); }
            break;
        case 283u:
            res = (a * 14u) ^ (b + 0xFAAB228Au);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 283u); }
            break;
        case 284u:
            res = h_mix(h_rot(a, 24u), h_branch(b, a, 291u));
            *sink = (*sink << 1) ^ (res + 0x98E29C3Bu);
            break;
        case 285u:
            res = h_rot(a ^ 0x371A15ECu, 25u) + b;
            if (res & 1u) { *sink ^= res + 285u; } else { res ^= 0x62B04046u; }
            break;
        case 286u:
            res = h_mix(a + 286u, b ^ 0xD5518F9Du);
            *sink += (res >> 1u);
            break;
        case 287u:
            res = h_branch(a, b, 0x7389094Eu);
            if (b > 29u) { res = h_rot(res, 27u); }
            break;
        case 288u:
            res = (a * 19u) ^ (b + 0x11C082FFu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 288u); }
            break;
        case 289u:
            res = h_mix(h_rot(a, 29u), h_branch(b, a, 296u));
            *sink = (*sink << 1) ^ (res + 0xAFF7FCB0u);
            break;
        case 290u:
            res = h_rot(a ^ 0x4E2F7661u, 1u) + b;
            if (res & 1u) { *sink ^= res + 290u; } else { res ^= 0x1B8523CBu; }
            break;
        case 291u:
            res = h_mix(a + 291u, b ^ 0xEC66F012u);
            *sink += (res >> 6u);
            break;
        case 292u:
            res = h_branch(a, b, 0x8A9E69C3u);
            if (b > 44u) { res = h_rot(res, 3u); }
            break;
        case 293u:
            res = (a * 7u) ^ (b + 0x28D5E374u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 293u); }
            break;
        case 294u:
            res = h_mix(h_rot(a, 5u), h_branch(b, a, 301u));
            *sink = (*sink << 1) ^ (res + 0xC70D5D25u);
            break;
        case 295u:
            res = h_rot(a ^ 0x6544D6D6u, 6u) + b;
            if (res & 1u) { *sink ^= res + 295u; } else { res ^= 0x30EE837Cu; }
            break;
        case 296u:
            res = h_mix(a + 296u, b ^ 0x037C5087u);
            *sink += (res >> 11u);
            break;
        case 297u:
            res = h_branch(a, b, 0xA1B3CA38u);
            if (b > 59u) { res = h_rot(res, 8u); }
            break;
        case 298u:
            res = (a * 12u) ^ (b + 0x3FEB43E9u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 298u); }
            break;
        case 299u:
            res = h_mix(h_rot(a, 10u), h_branch(b, a, 306u));
            *sink = (*sink << 1) ^ (res + 0xDE22BD9Au);
            break;
        case 300u:
            res = h_rot(a ^ 0x7C5A374Bu, 11u) + b;
            if (res & 1u) { *sink ^= res + 300u; } else { res ^= 0x29F062E1u; }
            break;
        case 301u:
            res = h_mix(a + 301u, b ^ 0x1A91B0FCu);
            *sink += (res >> 3u);
            break;
        case 302u:
            res = h_branch(a, b, 0xB8C92AADu);
            if (b > 10u) { res = h_rot(res, 13u); }
            break;
        case 303u:
            res = (a * 17u) ^ (b + 0x5700A45Eu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 303u); }
            break;
        case 304u:
            res = h_mix(h_rot(a, 15u), h_branch(b, a, 311u));
            *sink = (*sink << 1) ^ (res + 0xF5381E0Fu);
            break;
        case 305u:
            res = h_rot(a ^ 0x936F97C0u, 16u) + b;
            if (res & 1u) { *sink ^= res + 305u; } else { res ^= 0xC6C5C26Au; }
            break;
        case 306u:
            res = h_mix(a + 306u, b ^ 0x31A71171u);
            *sink += (res >> 8u);
            break;
        case 307u:
            res = h_branch(a, b, 0xCFDE8B22u);
            if (b > 25u) { res = h_rot(res, 18u); }
            break;
        case 308u:
            res = (a * 5u) ^ (b + 0x6E1604D3u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 308u); }
            break;
        case 309u:
            res = h_mix(h_rot(a, 20u), h_branch(b, a, 316u));
            *sink = (*sink << 1) ^ (res + 0x0C4D7E84u);
            break;
        case 310u:
            res = h_rot(a ^ 0xAA84F835u, 21u) + b;
            if (res & 1u) { *sink ^= res + 310u; } else { res ^= 0xFF2EAD9Fu; }
            break;
        case 311u:
            res = h_mix(a + 311u, b ^ 0x48BC71E6u);
            *sink += (res >> 13u);
            break;
        case 312u:
            res = h_branch(a, b, 0xE6F3EB97u);
            if (b > 40u) { res = h_rot(res, 23u); }
            break;
        case 313u:
            res = (a * 10u) ^ (b + 0x852B6548u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 313u); }
            break;
        case 314u:
            res = h_mix(h_rot(a, 25u), h_branch(b, a, 321u));
            *sink = (*sink << 1) ^ (res + 0x2362DEF9u);
            break;
        case 315u:
            res = h_rot(a ^ 0xC19A58AAu, 26u) + b;
            if (res & 1u) { *sink ^= res + 315u; } else { res ^= 0x94300D00u; }
            break;
        case 316u:
            res = h_mix(a + 316u, b ^ 0x5FD1D25Bu);
            *sink += (res >> 5u);
            break;
        case 317u:
            res = h_branch(a, b, 0xFE094C0Cu);
            if (b > 55u) { res = h_rot(res, 28u); }
            break;
        case 318u:
            res = (a * 15u) ^ (b + 0x9C40C5BDu);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 318u); }
            break;
        case 319u:
            res = h_mix(h_rot(a, 1u), h_branch(b, a, 326u));
            *sink = (*sink << 1) ^ (res + 0x3A783F6Eu);
            break;
        case 320u:
            res = h_rot(a ^ 0xD8AFB91Fu, 2u) + b;
            if (res & 1u) { *sink ^= res + 320u; } else { res ^= 0x8D05ECB5u; }
            break;
        case 321u:
            res = h_mix(a + 321u, b ^ 0x76E732D0u);
            *sink += (res >> 10u);
            break;
        case 322u:
            res = h_branch(a, b, 0x151EAC81u);
            if (b > 6u) { res = h_rot(res, 4u); }
            break;
        case 323u:
            res = (a * 3u) ^ (b + 0xB3562632u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 323u); }
            break;
        case 324u:
            res = h_mix(h_rot(a, 6u), h_branch(b, a, 331u));
            *sink = (*sink << 1) ^ (res + 0x518D9FE3u);
            break;
        case 325u:
            res = h_rot(a ^ 0xEFC51994u, 7u) + b;
            if (res & 1u) { *sink ^= res + 325u; } else { res ^= 0xBA6F4C3Eu; }
            break;
        case 326u:
            res = h_mix(a + 326u, b ^ 0x8DFC9345u);
            *sink += (res >> 2u);
            break;
        case 327u:
            res = h_branch(a, b, 0x2C340CF6u);
            if (b > 21u) { res = h_rot(res, 9u); }
            break;
        case 328u:
            res = (a * 8u) ^ (b + 0xCA6B86A7u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 328u); }
            break;
        case 329u:
            res = h_mix(h_rot(a, 11u), h_branch(b, a, 336u));
            *sink = (*sink << 1) ^ (res + 0x68A30058u);
            break;
        case 330u:
            res = h_rot(a ^ 0x06DA7A09u, 12u) + b;
            if (res & 1u) { *sink ^= res + 330u; } else { res ^= 0x53702FA3u; }
            break;
        case 331u:
            res = h_mix(a + 331u, b ^ 0xA511F3BAu);
            *sink += (res >> 7u);
            break;
        case 332u:
            res = h_branch(a, b, 0x43496D6Bu);
            if (b > 36u) { res = h_rot(res, 14u); }
            break;
        case 333u:
            res = (a * 13u) ^ (b + 0xE180E71Cu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 333u); }
            break;
        case 334u:
            res = h_mix(h_rot(a, 16u), h_branch(b, a, 341u));
            *sink = (*sink << 1) ^ (res + 0x7FB860CDu);
            break;
        case 335u:
            res = h_rot(a ^ 0x1DEFDA7Eu, 17u) + b;
            if (res & 1u) { *sink ^= res + 335u; } else { res ^= 0x48458FD4u; }
            break;
        case 336u:
            res = h_mix(a + 336u, b ^ 0xBC27542Fu);
            *sink += (res >> 12u);
            break;
        case 337u:
            res = h_branch(a, b, 0x5A5ECDE0u);
            if (b > 51u) { res = h_rot(res, 19u); }
            break;
        case 338u:
            res = (a * 18u) ^ (b + 0xF8964791u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 338u); }
            break;
        case 339u:
            res = h_mix(h_rot(a, 21u), h_branch(b, a, 346u));
            *sink = (*sink << 1) ^ (res + 0x96CDC142u);
            break;
        case 340u:
            res = h_rot(a ^ 0x35053AF3u, 22u) + b;
            if (res & 1u) { *sink ^= res + 340u; } else { res ^= 0x60AF6F59u; }
            break;
        case 341u:
            res = h_mix(a + 341u, b ^ 0xD33CB4A4u);
            *sink += (res >> 4u);
            break;
        case 342u:
            res = h_branch(a, b, 0x71742E55u);
            if (b > 2u) { res = h_rot(res, 24u); }
            break;
        case 343u:
            res = (a * 6u) ^ (b + 0x0FABA806u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 343u); }
            break;
        case 344u:
            res = h_mix(h_rot(a, 26u), h_branch(b, a, 351u));
            *sink = (*sink << 1) ^ (res + 0xADE321B7u);
            break;
        case 345u:
            res = h_rot(a ^ 0x4C1A9B68u, 27u) + b;
            if (res & 1u) { *sink ^= res + 345u; } else { res ^= 0x19B0CEC2u; }
            break;
        case 346u:
            res = h_mix(a + 346u, b ^ 0xEA521519u);
            *sink += (res >> 9u);
            break;
        case 347u:
            res = h_branch(a, b, 0x88898ECAu);
            if (b > 17u) { res = h_rot(res, 29u); }
            break;
        case 348u:
            res = (a * 11u) ^ (b + 0x26C1087Bu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 348u); }
            break;
        case 349u:
            res = h_mix(h_rot(a, 2u), h_branch(b, a, 356u));
            *sink = (*sink << 1) ^ (res + 0xC4F8822Cu);
            break;
        case 350u:
            res = h_rot(a ^ 0x632FFBDDu, 3u) + b;
            if (res & 1u) { *sink ^= res + 350u; } else { res ^= 0x3685AE77u; }
            break;
        case 351u:
            res = h_mix(a + 351u, b ^ 0x0167758Eu);
            *sink += (res >> 1u);
            break;
        case 352u:
            res = h_branch(a, b, 0x9F9EEF3Fu);
            if (b > 32u) { res = h_rot(res, 5u); }
            break;
        case 353u:
            res = (a * 16u) ^ (b + 0x3DD668F0u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 353u); }
            break;
        case 354u:
            res = h_mix(h_rot(a, 7u), h_branch(b, a, 361u));
            *sink = (*sink << 1) ^ (res + 0xDC0DE2A1u);
            break;
        case 355u:
            res = h_rot(a ^ 0x7A455C52u, 8u) + b;
            if (res & 1u) { *sink ^= res + 355u; } else { res ^= 0x2FEF09F8u; }
            break;
        case 356u:
            res = h_mix(a + 356u, b ^ 0x187CD603u);
            *sink += (res >> 6u);
            break;
        case 357u:
            res = h_branch(a, b, 0xB6B44FB4u);
            if (b > 47u) { res = h_rot(res, 10u); }
            break;
        case 358u:
            res = (a * 4u) ^ (b + 0x54EBC965u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 358u); }
            break;
        case 359u:
            res = h_mix(h_rot(a, 12u), h_branch(b, a, 366u));
            *sink = (*sink << 1) ^ (res + 0xF3234316u);
            break;
        case 360u:
            res = h_rot(a ^ 0x915ABCC7u, 13u) + b;
            if (res & 1u) { *sink ^= res + 360u; } else { res ^= 0xC4F0E96Du; }
            break;
        case 361u:
            res = h_mix(a + 361u, b ^ 0x2F923678u);
            *sink += (res >> 11u);
            break;
        case 362u:
            res = h_branch(a, b, 0xCDC9B029u);
            if (b > 62u) { res = h_rot(res, 15u); }
            break;
        case 363u:
            res = (a * 9u) ^ (b + 0x6C0129DAu);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 363u); }
            break;
        case 364u:
            res = h_mix(h_rot(a, 17u), h_branch(b, a, 371u));
            *sink = (*sink << 1) ^ (res + 0x0A38A38Bu);
            break;
        case 365u:
            res = h_rot(a ^ 0xA8701D3Cu, 18u) + b;
            if (res & 1u) { *sink ^= res + 365u; } else { res ^= 0xFDDA4896u; }
            break;
        case 366u:
            res = h_mix(a + 366u, b ^ 0x46A796EDu);
            *sink += (res >> 3u);
            break;
        case 367u:
            res = h_branch(a, b, 0xE4DF109Eu);
            if (b > 13u) { res = h_rot(res, 20u); }
            break;
        case 368u:
            res = (a * 14u) ^ (b + 0x83168A4Fu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 368u); }
            break;
        case 369u:
            res = h_mix(h_rot(a, 22u), h_branch(b, a, 376u));
            *sink = (*sink << 1) ^ (res + 0x214E0400u);
            break;
        case 370u:
            res = h_rot(a ^ 0xBF857DB1u, 23u) + b;
            if (res & 1u) { *sink ^= res + 370u; } else { res ^= 0xEA2F281Bu; }
            break;
        case 371u:
            res = h_mix(a + 371u, b ^ 0x5DBCF762u);
            *sink += (res >> 8u);
            break;
        case 372u:
            res = h_branch(a, b, 0xFBF47113u);
            if (b > 28u) { res = h_rot(res, 25u); }
            break;
        case 373u:
            res = (a * 19u) ^ (b + 0x9A2BEAC4u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 373u); }
            break;
        case 374u:
            res = h_mix(h_rot(a, 27u), h_branch(b, a, 381u));
            *sink = (*sink << 1) ^ (res + 0x38636475u);
            break;
        case 375u:
            res = h_rot(a ^ 0xD69ADE26u, 28u) + b;
            if (res & 1u) { *sink ^= res + 375u; } else { res ^= 0x83308B8Cu; }
            break;
        case 376u:
            res = h_mix(a + 376u, b ^ 0x74D257D7u);
            *sink += (res >> 13u);
            break;
        case 377u:
            res = h_branch(a, b, 0x1309D188u);
            if (b > 43u) { res = h_rot(res, 1u); }
            break;
        case 378u:
            res = (a * 7u) ^ (b + 0xB1414B39u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 378u); }
            break;
        case 379u:
            res = h_mix(h_rot(a, 3u), h_branch(b, a, 386u));
            *sink = (*sink << 1) ^ (res + 0x4F78C4EAu);
            break;
        case 380u:
            res = h_rot(a ^ 0xEDB03E9Bu, 4u) + b;
            if (res & 1u) { *sink ^= res + 380u; } else { res ^= 0xB81A6B31u; }
            break;
        case 381u:
            res = h_mix(a + 381u, b ^ 0x8BE7B84Cu);
            *sink += (res >> 5u);
            break;
        case 382u:
            res = h_branch(a, b, 0x2A1F31FDu);
            if (b > 58u) { res = h_rot(res, 6u); }
            break;
        case 383u:
            res = (a * 12u) ^ (b + 0xC856ABAEu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 383u); }
            break;
        case 384u:
            res = h_mix(h_rot(a, 8u), h_branch(b, a, 391u));
            *sink = (*sink << 1) ^ (res + 0x668E255Fu);
            break;
        case 385u:
            res = h_rot(a ^ 0x04C59F10u, 9u) + b;
            if (res & 1u) { *sink ^= res + 385u; } else { res ^= 0x516FCABAu; }
            break;
        case 386u:
            res = h_mix(a + 386u, b ^ 0xA2FD18C1u);
            *sink += (res >> 10u);
            break;
        case 387u:
            res = h_branch(a, b, 0x41349272u);
            if (b > 9u) { res = h_rot(res, 11u); }
            break;
        case 388u:
            res = (a * 17u) ^ (b + 0xDF6C0C23u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 388u); }
            break;
        case 389u:
            res = h_mix(h_rot(a, 13u), h_branch(b, a, 396u));
            *sink = (*sink << 1) ^ (res + 0x7DA385D4u);
            break;
        case 390u:
            res = h_rot(a ^ 0x1BDAFF85u, 14u) + b;
            if (res & 1u) { *sink ^= res + 390u; } else { res ^= 0x4E70AA2Fu; }
            break;
        case 391u:
            res = h_mix(a + 391u, b ^ 0xBA127936u);
            *sink += (res >> 2u);
            break;
        case 392u:
            res = h_branch(a, b, 0x5849F2E7u);
            if (b > 24u) { res = h_rot(res, 16u); }
            break;
        case 393u:
            res = (a * 5u) ^ (b + 0xF6816C98u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 393u); }
            break;
        case 394u:
            res = h_mix(h_rot(a, 18u), h_branch(b, a, 401u));
            *sink = (*sink << 1) ^ (res + 0x94B8E649u);
            break;
        case 395u:
            res = h_rot(a ^ 0x32F05FFAu, 19u) + b;
            if (res & 1u) { *sink ^= res + 395u; } else { res ^= 0x675A0A50u; }
            break;
        case 396u:
            res = h_mix(a + 396u, b ^ 0xD127D9ABu);
            *sink += (res >> 7u);
            break;
        case 397u:
            res = h_branch(a, b, 0x6F5F535Cu);
            if (b > 39u) { res = h_rot(res, 21u); }
            break;
        case 398u:
            res = (a * 10u) ^ (b + 0x0D96CD0Du);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 398u); }
            break;
        case 399u:
            res = h_mix(h_rot(a, 23u), h_branch(b, a, 406u));
            *sink = (*sink << 1) ^ (res + 0xABCE46BEu);
            break;
        case 400u:
            res = h_rot(a ^ 0x4A05C06Fu, 24u) + b;
            if (res & 1u) { *sink ^= res + 400u; } else { res ^= 0x1FAF95C5u; }
            break;
        case 401u:
            res = h_mix(a + 401u, b ^ 0xE83D3A20u);
            *sink += (res >> 12u);
            break;
        case 402u:
            res = h_branch(a, b, 0x8674B3D1u);
            if (b > 54u) { res = h_rot(res, 26u); }
            break;
        case 403u:
            res = (a * 15u) ^ (b + 0x24AC2D82u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 403u); }
            break;
        case 404u:
            res = h_mix(h_rot(a, 28u), h_branch(b, a, 411u));
            *sink = (*sink << 1) ^ (res + 0xC2E3A733u);
            break;
        case 405u:
            res = h_rot(a ^ 0x611B20E4u, 29u) + b;
            if (res & 1u) { *sink ^= res + 405u; } else { res ^= 0x34B1754Eu; }
            break;
        case 406u:
            res = h_mix(a + 406u, b ^ 0xFF529A95u);
            *sink += (res >> 4u);
            break;
        case 407u:
            res = h_branch(a, b, 0x9D8A1446u);
            if (b > 5u) { res = h_rot(res, 2u); }
            break;
        case 408u:
            res = (a * 3u) ^ (b + 0x3BC18DF7u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 408u); }
            break;
        case 409u:
            res = h_mix(h_rot(a, 4u), h_branch(b, a, 416u));
            *sink = (*sink << 1) ^ (res + 0xD9F907A8u);
            break;
        case 410u:
            res = h_rot(a ^ 0x78308159u, 5u) + b;
            if (res & 1u) { *sink ^= res + 410u; } else { res ^= 0x2D9AD4F3u; }
            break;
        case 411u:
            res = h_mix(a + 411u, b ^ 0x1667FB0Au);
            *sink += (res >> 9u);
            break;
        case 412u:
            res = h_branch(a, b, 0xB49F74BBu);
            if (b > 20u) { res = h_rot(res, 7u); }
            break;
        case 413u:
            res = (a * 8u) ^ (b + 0x52D6EE6Cu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 413u); }
            break;
        case 414u:
            res = h_mix(h_rot(a, 9u), h_branch(b, a, 421u));
            *sink = (*sink << 1) ^ (res + 0xF10E681Du);
            break;
        case 415u:
            res = h_rot(a ^ 0x8F45E1CEu, 10u) + b;
            if (res & 1u) { *sink ^= res + 415u; } else { res ^= 0xDAEFB464u; }
            break;
        case 416u:
            res = h_mix(a + 416u, b ^ 0x2D7D5B7Fu);
            *sink += (res >> 1u);
            break;
        case 417u:
            res = h_branch(a, b, 0xCBB4D530u);
            if (b > 35u) { res = h_rot(res, 12u); }
            break;
        case 418u:
            res = (a * 13u) ^ (b + 0x69EC4EE1u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 418u); }
            break;
        case 419u:
            res = h_mix(h_rot(a, 14u), h_branch(b, a, 426u));
            *sink = (*sink << 1) ^ (res + 0x0823C892u);
            break;
        case 420u:
            res = h_rot(a ^ 0xA65B4243u, 15u) + b;
            if (res & 1u) { *sink ^= res + 420u; } else { res ^= 0xF3F117E9u; }
            break;
        case 421u:
            res = h_mix(a + 421u, b ^ 0x4492BBF4u);
            *sink += (res >> 6u);
            break;
        case 422u:
            res = h_branch(a, b, 0xE2CA35A5u);
            if (b > 50u) { res = h_rot(res, 17u); }
            break;
        case 423u:
            res = (a * 18u) ^ (b + 0x8101AF56u);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 423u); }
            break;
        case 424u:
            res = h_mix(h_rot(a, 19u), h_branch(b, a, 431u));
            *sink = (*sink << 1) ^ (res + 0x1F392907u);
            break;
        case 425u:
            res = h_rot(a ^ 0xBD70A2B8u, 20u) + b;
            if (res & 1u) { *sink ^= res + 425u; } else { res ^= 0xE8DAF712u; }
            break;
        case 426u:
            res = h_mix(a + 426u, b ^ 0x5BA81C69u);
            *sink += (res >> 11u);
            break;
        case 427u:
            res = h_branch(a, b, 0xF9DF961Au);
            if (b > 1u) { res = h_rot(res, 22u); }
            break;
        case 428u:
            res = (a * 6u) ^ (b + 0x98170FCBu);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 428u); }
            break;
        case 429u:
            res = h_mix(h_rot(a, 24u), h_branch(b, a, 436u));
            *sink = (*sink << 1) ^ (res + 0x364E897Cu);
            break;
        case 430u:
            res = h_rot(a ^ 0xD486032Du, 25u) + b;
            if (res & 1u) { *sink ^= res + 430u; } else { res ^= 0x812C5687u; }
            break;
        case 431u:
            res = h_mix(a + 431u, b ^ 0x72BD7CDEu);
            *sink += (res >> 3u);
            break;
        case 432u:
            res = h_branch(a, b, 0x10F4F68Fu);
            if (b > 16u) { res = h_rot(res, 27u); }
            break;
        case 433u:
            res = (a * 11u) ^ (b + 0xAF2C7040u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 433u); }
            break;
        case 434u:
            res = h_mix(h_rot(a, 29u), h_branch(b, a, 441u));
            *sink = (*sink << 1) ^ (res + 0x4D63E9F1u);
            break;
        case 435u:
            res = h_rot(a ^ 0xEB9B63A2u, 1u) + b;
            if (res & 1u) { *sink ^= res + 435u; } else { res ^= 0xBE313608u; }
            break;
        case 436u:
            res = h_mix(a + 436u, b ^ 0x89D2DD53u);
            *sink += (res >> 8u);
            break;
        case 437u:
            res = h_branch(a, b, 0x280A5704u);
            if (b > 31u) { res = h_rot(res, 3u); }
            break;
        case 438u:
            res = (a * 16u) ^ (b + 0xC641D0B5u);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 438u); }
            break;
        case 439u:
            res = h_mix(h_rot(a, 5u), h_branch(b, a, 446u));
            *sink = (*sink << 1) ^ (res + 0x64794A66u);
            break;
        case 440u:
            res = h_rot(a ^ 0x02B0C417u, 6u) + b;
            if (res & 1u) { *sink ^= res + 440u; } else { res ^= 0x571A91BDu; }
            break;
        case 441u:
            res = h_mix(a + 441u, b ^ 0xA0E83DC8u);
            *sink += (res >> 13u);
            break;
        case 442u:
            res = h_branch(a, b, 0x3F1FB779u);
            if (b > 46u) { res = h_rot(res, 8u); }
            break;
        case 443u:
            res = (a * 4u) ^ (b + 0xDD57312Au);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 443u); }
            break;
        case 444u:
            res = h_mix(h_rot(a, 10u), h_branch(b, a, 451u));
            *sink = (*sink << 1) ^ (res + 0x7B8EAADBu);
            break;
        case 445u:
            res = h_rot(a ^ 0x19C6248Cu, 11u) + b;
            if (res & 1u) { *sink ^= res + 445u; } else { res ^= 0x4C6C7126u; }
            break;
        case 446u:
            res = h_mix(a + 446u, b ^ 0xB7FD9E3Du);
            *sink += (res >> 5u);
            break;
        case 447u:
            res = h_branch(a, b, 0x563517EEu);
            if (b > 61u) { res = h_rot(res, 13u); }
            break;
        case 448u:
            res = (a * 9u) ^ (b + 0xF46C919Fu);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 448u); }
            break;
        case 449u:
            res = h_mix(h_rot(a, 15u), h_branch(b, a, 456u));
            *sink = (*sink << 1) ^ (res + 0x92A40B50u);
            break;
        case 450u:
            res = h_rot(a ^ 0x30DB8501u, 16u) + b;
            if (res & 1u) { *sink ^= res + 450u; } else { res ^= 0x6571D0ABu; }
            break;
        case 451u:
            res = h_mix(a + 451u, b ^ 0xCF12FEB2u);
            *sink += (res >> 10u);
            break;
        case 452u:
            res = h_branch(a, b, 0x6D4A7863u);
            if (b > 12u) { res = h_rot(res, 18u); }
            break;
        case 453u:
            res = (a * 14u) ^ (b + 0x0B81F214u);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 453u); }
            break;
        case 454u:
            res = h_mix(h_rot(a, 20u), h_branch(b, a, 461u));
            *sink = (*sink << 1) ^ (res + 0xA9B96BC5u);
            break;
        case 455u:
            res = h_rot(a ^ 0x47F0E576u, 21u) + b;
            if (res & 1u) { *sink ^= res + 455u; } else { res ^= 0x125AB0DCu; }
            break;
        case 456u:
            res = h_mix(a + 456u, b ^ 0xE6285F27u);
            *sink += (res >> 2u);
            break;
        case 457u:
            res = h_branch(a, b, 0x845FD8D8u);
            if (b > 27u) { res = h_rot(res, 23u); }
            break;
        case 458u:
            res = (a * 19u) ^ (b + 0x22975289u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 458u); }
            break;
        case 459u:
            res = h_mix(h_rot(a, 25u), h_branch(b, a, 466u));
            *sink = (*sink << 1) ^ (res + 0xC0CECC3Au);
            break;
        case 460u:
            res = h_rot(a ^ 0x5F0645EBu, 26u) + b;
            if (res & 1u) { *sink ^= res + 460u; } else { res ^= 0x0AAC1041u; }
            break;
        case 461u:
            res = h_mix(a + 461u, b ^ 0xFD3DBF9Cu);
            *sink += (res >> 7u);
            break;
        case 462u:
            res = h_branch(a, b, 0x9B75394Du);
            if (b > 42u) { res = h_rot(res, 28u); }
            break;
        case 463u:
            res = (a * 7u) ^ (b + 0x39ACB2FEu);
            if ((a ^ b) & 128u) { *sink ^= h_mix(res, 463u); }
            break;
        case 464u:
            res = h_mix(h_rot(a, 1u), h_branch(b, a, 471u));
            *sink = (*sink << 1) ^ (res + 0xD7E42CAFu);
            break;
        case 465u:
            res = h_rot(a ^ 0x761BA660u, 2u) + b;
            if (res & 1u) { *sink ^= res + 465u; } else { res ^= 0x23B1F3CAu; }
            break;
        case 466u:
            res = h_mix(a + 466u, b ^ 0x14532011u);
            *sink += (res >> 12u);
            break;
        case 467u:
            res = h_branch(a, b, 0xB28A99C2u);
            if (b > 57u) { res = h_rot(res, 4u); }
            break;
        case 468u:
            res = (a * 12u) ^ (b + 0x50C21373u);
            if ((a ^ b) & 16u) { *sink ^= h_mix(res, 468u); }
            break;
        case 469u:
            res = h_mix(h_rot(a, 6u), h_branch(b, a, 476u));
            *sink = (*sink << 1) ^ (res + 0xEEF98D24u);
            break;
        case 470u:
            res = h_rot(a ^ 0x8D3106D5u, 7u) + b;
            if (res & 1u) { *sink ^= res + 470u; } else { res ^= 0xD89B537Fu; }
            break;
        case 471u:
            res = h_mix(a + 471u, b ^ 0x2B688086u);
            *sink += (res >> 4u);
            break;
        case 472u:
            res = h_branch(a, b, 0xC99FFA37u);
            if (b > 8u) { res = h_rot(res, 9u); }
            break;
        case 473u:
            res = (a * 17u) ^ (b + 0x67D773E8u);
            if ((a ^ b) & 2u) { *sink ^= h_mix(res, 473u); }
            break;
        case 474u:
            res = h_mix(h_rot(a, 11u), h_branch(b, a, 481u));
            *sink = (*sink << 1) ^ (res + 0x060EED99u);
            break;
        case 475u:
            res = h_rot(a ^ 0xA446674Au, 12u) + b;
            if (res & 1u) { *sink ^= res + 475u; } else { res ^= 0xF1EC32E0u; }
            break;
        case 476u:
            res = h_mix(a + 476u, b ^ 0x427DE0FBu);
            *sink += (res >> 9u);
            break;
        case 477u:
            res = h_branch(a, b, 0xE0B55AACu);
            if (b > 23u) { res = h_rot(res, 14u); }
            break;
        case 478u:
            res = (a * 5u) ^ (b + 0x7EECD45Du);
            if ((a ^ b) & 64u) { *sink ^= h_mix(res, 478u); }
            break;
        case 479u:
            res = h_mix(h_rot(a, 16u), h_branch(b, a, 486u));
            *sink = (*sink << 1) ^ (res + 0x1D244E0Eu);
            break;
        case 480u:
            res = h_rot(a ^ 0xBB5BC7BFu, 17u) + b;
            if (res & 1u) { *sink ^= res + 480u; } else { res ^= 0xEEF19215u; }
            break;
        case 481u:
            res = h_mix(a + 481u, b ^ 0x59934170u);
            *sink += (res >> 1u);
            break;
        case 482u:
            res = h_branch(a, b, 0xF7CABB21u);
            if (b > 38u) { res = h_rot(res, 19u); }
            break;
        case 483u:
            res = (a * 10u) ^ (b + 0x960234D2u);
            if ((a ^ b) & 8u) { *sink ^= h_mix(res, 483u); }
            break;
        case 484u:
            res = h_mix(h_rot(a, 21u), h_branch(b, a, 491u));
            *sink = (*sink << 1) ^ (res + 0x3439AE83u);
            break;
        case 485u:
            res = h_rot(a ^ 0xD2712834u, 22u) + b;
            if (res & 1u) { *sink ^= res + 485u; } else { res ^= 0x87DB7D9Eu; }
            break;
        case 486u:
            res = h_mix(a + 486u, b ^ 0x70A8A1E5u);
            *sink += (res >> 6u);
            break;
        case 487u:
            res = h_branch(a, b, 0x0EE01B96u);
            if (b > 53u) { res = h_rot(res, 24u); }
            break;
        case 488u:
            res = (a * 15u) ^ (b + 0xAD179547u);
            if ((a ^ b) & 1u) { *sink ^= h_mix(res, 488u); }
            break;
        case 489u:
            res = h_mix(h_rot(a, 26u), h_branch(b, a, 496u));
            *sink = (*sink << 1) ^ (res + 0x4B4F0EF8u);
            break;
        case 490u:
            res = h_rot(a ^ 0xE98688A9u, 27u) + b;
            if (res & 1u) { *sink ^= res + 490u; } else { res ^= 0xBC2CDD03u; }
            break;
        case 491u:
            res = h_mix(a + 491u, b ^ 0x87BE025Au);
            *sink += (res >> 11u);
            break;
        case 492u:
            res = h_branch(a, b, 0x25F57C0Bu);
            if (b > 4u) { res = h_rot(res, 29u); }
            break;
        case 493u:
            res = (a * 3u) ^ (b + 0xC42CF5BCu);
            if ((a ^ b) & 32u) { *sink ^= h_mix(res, 493u); }
            break;
        case 494u:
            res = h_mix(h_rot(a, 2u), h_branch(b, a, 501u));
            *sink = (*sink << 1) ^ (res + 0x62646F6Du);
            break;
        case 495u:
            res = h_rot(a ^ 0x009BE91Eu, 3u) + b;
            if (res & 1u) { *sink ^= res + 495u; } else { res ^= 0x5531BCB4u; }
            break;
        case 496u:
            res = h_mix(a + 496u, b ^ 0x9ED362CFu);
            *sink += (res >> 3u);
            break;
        case 497u:
            res = h_branch(a, b, 0x3D0ADC80u);
            if (b > 19u) { res = h_rot(res, 5u); }
            break;
        case 498u:
            res = (a * 8u) ^ (b + 0xDB425631u);
            if ((a ^ b) & 4u) { *sink ^= h_mix(res, 498u); }
            break;
        case 499u:
            res = h_mix(h_rot(a, 7u), h_branch(b, a, 506u));
            *sink = (*sink << 1) ^ (res + 0x7979CFE2u);
            break;
        default:
            *sink ^= op;
            res = h_mix(op, a ^ b);
            break;
    }
    return res;
}

int main(void) {
    volatile uint32_t sink = 0x12345678u;
    uint32_t acc = 0u;
    for (uint32_t op = 0u; op < 500u; op++) {
        acc ^= dispatch_500(op, op * 131u + 7u, op * 17u + 3u, &sink);
    }
    printf("flex-qa switch_500: acc=0x%08x sink=0x%08x\n", acc, sink);
    return 0;
}
