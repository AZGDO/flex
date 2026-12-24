#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define QA_NOINLINE __attribute__((noinline))
#else
#define QA_NOINLINE
#endif

#define PKT_MAGIC    0x464C5831u /* "FLX1" */
#define PKT_MAX_DATA 64u
#define RING_CAP     16u

typedef enum PacketKind {
    PKT_PING  = 0,
    PKT_DATA  = 1,
    PKT_ACK   = 2,
    PKT_CFG   = 3,
    PKT_RESET = 4,
    PKT_ERR   = 5
} PacketKind;

typedef enum ParseStatus {
    ST_OK           = 0,
    ST_BAD_MAGIC    = 1,
    ST_BAD_CRC      = 2,
    ST_TRUNCATED    = 3,
    ST_OVERFLOW     = 4,
    ST_UNKNOWN_KIND = 5
} ParseStatus;

typedef struct Packet {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    uint32_t seq;
    uint32_t len;
    uint32_t crc32;
    uint8_t  kind;
    uint8_t  reserved[3];
    uint8_t  payload[PKT_MAX_DATA];
} Packet;

typedef struct RingBuf {
    Packet   slots[RING_CAP];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint32_t dropped;
    uint32_t checksum_acc;
} RingBuf;

typedef struct ExprCursor {
    const uint8_t *buf;
    size_t         len;
    size_t         pos;
    int32_t        err;
} ExprCursor;

static const char *const kStatusNames[] = {
    "ok",
    "bad-magic",
    "bad-crc",
    "truncated",
    "overflow",
    "unknown-kind",
};

static const char *const kKindNames[] = {
    "PING",
    "DATA",
    "ACK",
    "CFG",
    "RESET",
    "ERR",
};

/* ---------- Bit-twiddling helpers ---------- */

QA_NOINLINE static uint32_t rotl32(uint32_t x, uint32_t r) {
    r &= 31u;
    return r ? ((x << r) | (x >> (32u - r))) : x;
}

QA_NOINLINE static uint32_t rotr32(uint32_t x, uint32_t r) {
    r &= 31u;
    return r ? ((x >> r) | (x << (32u - r))) : x;
}

QA_NOINLINE static uint32_t mix_bits32(uint32_t h) {
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}

QA_NOINLINE static uint32_t popcount32(uint32_t x) {
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;
    return (x * 0x01010101u) >> 24;
}

QA_NOINLINE static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t n) {
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint32_t)data[i];
        for (uint32_t bit = 0; bit < 8u; bit++) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return crc;
}

QA_NOINLINE static uint32_t packet_crc(const Packet *p) {
    uint32_t crc = 0xFFFFFFFFu;
    uint32_t hdr[3] = { p->magic, ((uint32_t)p->version << 16) | p->flags, p->seq };
    crc = crc32_update(crc, (const uint8_t *)hdr, sizeof(hdr));
    crc = crc32_update(crc, &p->kind, 1u);
    crc = crc32_update(crc, p->payload, (size_t)(p->len <= PKT_MAX_DATA ? p->len : PKT_MAX_DATA));
    return ~crc;
}

/* ---------- Ring buffer ---------- */

QA_NOINLINE static void rb_init(RingBuf *rb) {
    memset(rb, 0, sizeof(*rb));
}

QA_NOINLINE static ParseStatus rb_push(RingBuf *rb, const Packet *p) {
    if (p->magic != PKT_MAGIC) {
        return ST_BAD_MAGIC;
    }
    if (p->len > PKT_MAX_DATA) {
        return ST_TRUNCATED;
    }
    if (rb->count >= RING_CAP) {
        rb->dropped++;
        return ST_OVERFLOW;
    }
    rb->slots[rb->tail] = *p;
    rb->tail = (rb->tail + 1u) & (RING_CAP - 1u);
    rb->count++;
    rb->checksum_acc = rotl32(rb->checksum_acc ^ p->crc32, 5u) + p->seq;
    return ST_OK;
}

QA_NOINLINE static int rb_pop(RingBuf *rb, Packet *out) {
    if (rb->count == 0u) {
        return 0;
    }
    *out = rb->slots[rb->head];
    rb->head = (rb->head + 1u) & (RING_CAP - 1u);
    rb->count--;
    return 1;
}

/* ---------- Mutually recursive SCC wave #1 (2-node cycle) ---------- */

QA_NOINLINE static uint32_t scc_odd_fold(uint32_t x, uint32_t depth);

QA_NOINLINE static uint32_t scc_even_fold(uint32_t x, uint32_t depth) {
    if (depth == 0u) {
        return mix_bits32(x);
    }
    uint32_t y = rotl32(x ^ 0xA5A55A5Au, depth) + popcount32(x);
    return (y & 1u) ? scc_odd_fold(y, depth - 1u) : scc_even_fold(y >> 1, depth - 1u);
}

QA_NOINLINE static uint32_t scc_odd_fold(uint32_t x, uint32_t depth) {
    if (depth == 0u) {
        return rotr32(x, 7u) ^ 0x3C6EF372u;
    }
    uint32_t y = (x * 3u + 1u) ^ (depth << 3);
    return scc_even_fold(y, depth - 1u);
}

/* ---------- Mutually recursive SCC wave #2 (3-node cycle) ---------- */

QA_NOINLINE static int32_t expr_eval(ExprCursor *c);
QA_NOINLINE static int32_t expr_term(ExprCursor *c);
QA_NOINLINE static int32_t expr_factor(ExprCursor *c);

QA_NOINLINE static int32_t expr_factor(ExprCursor *c) {
    if (c->pos >= c->len) {
        c->err = 1;
        return 0;
    }
    uint8_t ch = c->buf[c->pos++];
    if (ch >= '0' && ch <= '9') {
        return (int32_t)(ch - '0');
    }
    if (ch == '(') {
        int32_t v = expr_eval(c);
        if (c->pos < c->len && c->buf[c->pos] == ')') {
            c->pos++;
        } else {
            c->err = 2;
        }
        return v;
    }
    c->err = 3;
    return 0;
}

QA_NOINLINE static int32_t expr_term(ExprCursor *c) {
    int32_t acc = expr_factor(c);
    while (c->pos < c->len && !c->err) {
        uint8_t op = c->buf[c->pos];
        if (op == '*') {
            c->pos++;
            acc *= expr_factor(c);
        } else if (op == '^') {
            c->pos++;
            acc ^= expr_factor(c);
        } else {
            break;
        }
    }
    return acc;
}

QA_NOINLINE static int32_t expr_eval(ExprCursor *c) {
    int32_t acc = expr_term(c);
    while (c->pos < c->len && !c->err) {
        uint8_t op = c->buf[c->pos];
        if (op == '+') {
            c->pos++;
            acc += expr_term(c);
        } else if (op == '-') {
            c->pos++;
            acc -= expr_term(c);
        } else {
            break;
        }
    }
    return acc;
}

/* ---------- Packet dispatch & formatting ---------- */

QA_NOINLINE static const char *status_name(ParseStatus st) {
    size_t idx = (size_t)st;
    return (idx < sizeof(kStatusNames) / sizeof(kStatusNames[0])) ? kStatusNames[idx] : "invalid";
}

QA_NOINLINE static const char *kind_name(uint8_t kind) {
    return (kind < 6u) ? kKindNames[kind] : "UNKNOWN";
}

QA_NOINLINE static ParseStatus dispatch_packet(const Packet *p, uint32_t *out_metric) {
    if (p->magic != PKT_MAGIC) {
        return ST_BAD_MAGIC;
    }
    if (p->len > PKT_MAX_DATA) {
        return ST_TRUNCATED;
    }
    if (packet_crc(p) != p->crc32) {
        return ST_BAD_CRC;
    }
    uint32_t val = p->seq;
    switch ((PacketKind)p->kind) {
        case PKT_PING:
            val = rotl32(val ^ 0x11223344u, 3u);
            break;
        case PKT_DATA:
            for (uint32_t i = 0; i < p->len; i++) {
                val = mix_bits32(val + p->payload[i]);
            }
            break;
        case PKT_ACK:
            val = popcount32(val ^ p->flags) + (uint32_t)p->version;
            break;
        case PKT_CFG:
            val = scc_even_fold(val ^ (uint32_t)p->flags, 6u);
            break;
        case PKT_RESET:
            val = rotr32(val, 11u) ^ 0xDEADBEEFu;
            break;
        case PKT_ERR:
            val = ~val;
            break;
        default:
            return ST_UNKNOWN_KIND;
    }
    *out_metric = val;
    return ST_OK;
}

QA_NOINLINE static void build_sample_packet(Packet *p, uint8_t kind, uint32_t seq, const char *msg) {
    memset(p, 0, sizeof(*p));
    p->magic = PKT_MAGIC;
    p->version = 2u;
    p->flags = (uint16_t)(0x0010u | (seq & 0x0Fu));
    p->seq = seq;
    p->kind = kind;
    size_t n = strlen(msg);
    if (n > PKT_MAX_DATA) {
        n = PKT_MAX_DATA;
    }
    p->len = (uint32_t)n;
    memcpy(p->payload, msg, n);
    p->crc32 = packet_crc(p);
}

int main(void) {
    static const char *const kExpr = "(3+4)*(5+2)-6^1";
    RingBuf rb;
    rb_init(&rb);

    static const char *const kMsgs[6] = {
        "ping:tempered-steel",
        "data:ssa-wave-payload",
        "ack:frame-committed",
        "cfg:layout=default",
        "reset:clean-state",
        "err:explicit-unknown",
    };

    for (uint32_t i = 0; i < 6u; i++) {
        Packet pkt;
        build_sample_packet(&pkt, (uint8_t)i, 100u + i * 7u, kMsgs[i]);
        ParseStatus st = rb_push(&rb, &pkt);
        if (st != ST_OK) {
            fprintf(stderr, "push failed: %s\n", status_name(st));
            return 1;
        }
    }

    uint32_t total = 0u;
    Packet out;
    while (rb_pop(&rb, &out)) {
        uint32_t metric = 0u;
        ParseStatus st = dispatch_packet(&out, &metric);
        if (st != ST_OK) {
            fprintf(stderr, "dispatch(%s) failed: %s\n", kind_name(out.kind), status_name(st));
            return 2;
        }
        total ^= rotl32(metric, out.kind + 1u);
    }

    ExprCursor ec = { (const uint8_t *)kExpr, strlen(kExpr), 0u, 0 };
    int32_t expr_val = expr_eval(&ec);
    if (ec.err != 0) {
        fprintf(stderr, "expr parse error: %d\n", ec.err);
        return 3;
    }

    uint32_t scc_val = scc_odd_fold(total ^ (uint32_t)expr_val, 5u);
    printf("flex-qa sample_target: expr=%d total=0x%08x acc=0x%08x scc=0x%08x\n",
           expr_val, total, rb.checksum_acc, scc_val);
    return 0;
}
