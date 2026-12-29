/* Standalone PlayStation 2 build helper (strict ISO C99, zero external deps). */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die(const char *msg) {
    fprintf(stderr, "error: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *ptr, size_t n) {
    void *p = realloc(ptr, n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static inline uint16_t rd_u16le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t rd_u32le(const uint8_t *p) {
    return (uint32_t)p[0]
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);
}

static inline uint16_t rd_u16be(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static inline uint32_t rd_u32be(const uint8_t *p) {
    return ((uint32_t)p[0] << 24)
        | ((uint32_t)p[1] << 16)
        | ((uint32_t)p[2] << 8)
        | (uint32_t)p[3];
}

static inline void wr_u16le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
}

static inline void wr_u32le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
}

static inline void wr_u32be(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xffu);
    p[1] = (uint8_t)((v >> 16) & 0xffu);
    p[2] = (uint8_t)((v >> 8) & 0xffu);
    p[3] = (uint8_t)(v & 0xffu);
}

static uint8_t *read_file_all(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for reading\n", path);
        exit(1);
    }
    size_t cap = 4096, len = 0;
    uint8_t *buf = (uint8_t *)xmalloc(cap + 1);
    for (;;) {
        if (len == cap) {
            cap *= 2;
            buf = (uint8_t *)xrealloc(buf, cap + 1);
        }
        size_t got = fread(buf + len, 1, cap - len, f);
        len += got;
        if (got == 0) {
            if (ferror(f)) {
                fclose(f);
                free(buf);
                fprintf(stderr, "error: read failed on %s\n", path);
                exit(1);
            }
            break;
        }
    }
    fclose(f);
    buf[len] = 0;
    *out_len = len;
    return buf;
}

static void write_file_all(const char *path, const void *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for writing\n", path);
        exit(1);
    }
    if (len > 0 && fwrite(data, 1, len, f) != len) {
        fclose(f);
        fprintf(stderr, "error: write failed on %s\n", path);
        exit(1);
    }
    if (fclose(f) != 0) {
        fprintf(stderr, "error: close failed on %s\n", path);
        exit(1);
    }
}

static uint64_t parse_u64(const char *s) {
    if (!s) die("empty integer argument");
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) die("empty integer argument");
    char *end = NULL;
    int base = 10;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) base = 16;
    unsigned long long v = strtoull(s, &end, base);
    if (!end) die("invalid integer");
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
    if (*end != '\0') {
        fprintf(stderr, "error: invalid integer: %s\n", s);
        exit(1);
    }
    return (uint64_t)v;
}

/* FIPS 180-4 SHA-256 */
typedef struct {
    uint32_t h[8];
    uint64_t bits;
    uint8_t buf[64];
    size_t len;
} Sha256Ctx;

static const uint32_t SHA256_K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static inline uint32_t rotr32(uint32_t x, unsigned n) {
    return (x >> n) | (x << (32u - n));
}

static void sha256_init(Sha256Ctx *c) {
    c->h[0] = 0x6a09e667u; c->h[1] = 0xbb67ae85u;
    c->h[2] = 0x3c6ef372u; c->h[3] = 0xa54ff53au;
    c->h[4] = 0x510e527fu; c->h[5] = 0x9b05688cu;
    c->h[6] = 0x1f83d9abu; c->h[7] = 0x5be0cd19u;
    c->bits = 0;
    c->len = 0;
}

static void sha256_block(Sha256Ctx *c, const uint8_t b[64]) {
    uint32_t w[64];
    int i;
    for (i = 0; i < 16; i++) w[i] = rd_u32be(b + i * 4);
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = c->h[0], bb = c->h[1], cc = c->h[2], d = c->h[3];
    uint32_t e = c->h[4], f = c->h[5], g = c->h[6], h = c->h[7];
    for (i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + SHA256_K[i] + w[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & bb) ^ (a & cc) ^ (bb & cc);
        uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = cc; cc = bb; bb = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += bb; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void sha256_update(Sha256Ctx *c, const uint8_t *data, size_t len) {
    c->bits += (uint64_t)len * 8u;
    while (len > 0) {
        size_t take = 64 - c->len;
        if (take > len) take = len;
        memcpy(c->buf + c->len, data, take);
        c->len += take;
        data += take;
        len -= take;
        if (c->len == 64) {
            sha256_block(c, c->buf);
            c->len = 0;
        }
    }
}

static void sha256_final_hex(Sha256Ctx *c, char out[65]) {
    static const char HEX[17] = "0123456789abcdef";
    uint64_t bits = c->bits;
    uint8_t pad = 0x80u;
    sha256_update(c, &pad, 1);
    uint8_t zero = 0;
    while (c->len != 56) sha256_update(c, &zero, 1);
    uint8_t len_be[8];
    wr_u32be(len_be, (uint32_t)(bits >> 32));
    wr_u32be(len_be + 4, (uint32_t)(bits & 0xffffffffu));
    sha256_update(c, len_be, 8);
    for (int i = 0; i < 8; i++) {
        uint32_t v = c->h[i];
        for (int j = 7; j >= 0; j--) {
            out[i * 8 + (7 - j)] = HEX[(v >> (j * 4)) & 0xfu];
        }
    }
    out[64] = '\0';
}

static void sha256_bytes(const uint8_t *data, size_t len, char out[65]) {
    Sha256Ctx c;
    sha256_init(&c);
    sha256_update(&c, data, len);
    sha256_final_hex(&c, out);
}

static void sha256_file(const char *path, char out[65]) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for sha256\n", path);
        exit(1);
    }
    Sha256Ctx c;
    sha256_init(&c);
    uint8_t buf[16384];
    for (;;) {
        size_t got = fread(buf, 1, sizeof(buf), f);
        if (got > 0) sha256_update(&c, buf, got);
        if (got < sizeof(buf)) {
            if (ferror(f)) {
                fclose(f);
                fprintf(stderr, "error: read failed on %s\n", path);
                exit(1);
            }
            break;
        }
    }
    fclose(f);
    sha256_final_hex(&c, out);
}

static int hex_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static void format_elem(char *dst, size_t cap, uint32_t v, int w, int is_signed, int lang, int upper_hex) {
    if (lang == 2) {
        if (w == 1) snprintf(dst, cap, "$%02X", v & 0xffu);
        else if (w == 2) snprintf(dst, cap, "$%04X", v & 0xffffu);
        else snprintf(dst, cap, "$%08X", v);
        return;
    }
    if (is_signed) {
        if (w == 1) {
            int32_t sv = (v >= 128u) ? (int32_t)v - 256 : (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        } else if (w == 2) {
            int32_t sv = (v >= 32768u) ? (int32_t)v - 65536 : (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        } else if (v == 0x80000000u) {
            snprintf(dst, cap, "%s", lang == 0 ? "(-2147483647 - 1)" : "-2147483648");
        } else {
            int32_t sv = (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        }
        return;
    }
    if (w == 1) snprintf(dst, cap, upper_hex ? "0x%02X" : "0x%02x", v & 0xffu);
    else if (w == 2) snprintf(dst, cap, upper_hex ? "0x%04X" : "0x%04x", v & 0xffffu);
    else snprintf(dst, cap, upper_hex ? "0x%08X" : "0x%08x", v);
}

/* Emit a raw binary buffer as a C or assembly initializer include file.
 * style: "gnu"     (lowercase hex, 16 cols, trailing commas, signed i8/i16/i32) or
 *        "compact" (uppercase hex, width-scaled cols 16/8/4, separator commas only). */
static void emit_data_array(const uint8_t *buf, size_t n, const char *layout, const char *style, const char *out_path) {
    char base[256];
    size_t rows = 0;
    const char *rp = strstr(layout, ", rows of ");
    if (rp) {
        size_t blen = (size_t)(rp - layout);
        if (blen >= sizeof(base)) blen = sizeof(base) - 1;
        memcpy(base, layout, blen);
        base[blen] = '\0';
        rows = (size_t)parse_u64(rp + 10);
    } else {
        snprintf(base, sizeof(base), "%s", layout);
    }

    int compact = (style && strcmp(style, "compact") == 0);
    int lang = 0; /* 0=c, 1=gnu-asm, 2=dollar-asm */
    const char *p = base;
    if (strncmp(p, "asm_dollar ", 11) == 0) {
        lang = 2;
        p += 11;
    } else if (strncmp(p, "asm ", 4) == 0) {
        lang = 1;
        p += 4;
    } else if (strncmp(p, "c ", 2) == 0) {
        lang = 0;
        p += 2;
    } else if (strncmp(p, "u8", 2) == 0 || strncmp(p, "i8", 2) == 0 || strncmp(p, "s8", 2) == 0
            || strncmp(p, "u16", 3) == 0 || strncmp(p, "i16", 3) == 0 || strncmp(p, "s16", 3) == 0
            || strncmp(p, "u32", 3) == 0 || strncmp(p, "i32", 3) == 0 || strncmp(p, "s32", 3) == 0) {
        lang = 0;
    } else {
        lang = 1;
    }

    int w = 1, is_signed = 0, big_endian = (strstr(base, "big-endian") != NULL);
    if (strstr(p, "u16") || strstr(p, "i16") || strstr(p, "s16")) w = 2;
    else if (strstr(p, "u32") || strstr(p, "i32") || strstr(p, "s32")) w = 4;
    if (!compact && (strstr(p, "i8") || strstr(p, "i16") || strstr(p, "i32"))) is_signed = 1;

    size_t cnt = n / (size_t)w;
    size_t cols = compact ? (w == 1 ? 16u : (w == 2 ? 8u : 4u)) : 16u;
    FILE *out = fopen(out_path, "wb");
    if (!out) {
        fprintf(stderr, "error: cannot open %s for writing\n", out_path);
        exit(1);
    }

    char tok[32];
    if (lang == 0 && rows > 0) {
        for (size_t r = 0; r < cnt; r += rows) {
            fputs("    { ", out);
            for (size_t j = 0; j < rows && r + j < cnt; j++) {
                size_t off = (r + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                fprintf(out, "%s%s", j ? ", " : "", tok);
            }
            if (compact) fprintf(out, " }%s\n", (r + rows < cnt) ? "," : "");
            else fputs(" },\n", out);
        }
    } else if (lang == 0) {
        for (size_t i = 0; i < cnt; i += cols) {
            fputs("    ", out);
            for (size_t j = 0; j < cols && i + j < cnt; j++) {
                size_t off = (i + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                if (compact) fprintf(out, "%s%s", j ? ", " : "", tok);
                else fprintf(out, "%s%s,", j ? " " : "", tok);
            }
            if (compact) fprintf(out, "%s\n", (i + cols < cnt) ? "," : "");
            else fputc('\n', out);
        }
    } else {
        const char *dir = (lang == 2)
            ? (w == 1 ? "db" : (w == 2 ? "dh" : "dw"))
            : (w == 1 ? ".byte" : (w == 2 ? ".half" : ".word"));
        for (size_t i = 0; i < cnt; i += cols) {
            fprintf(out, "\t%s\t", dir);
            for (size_t j = 0; j < cols && i + j < cnt; j++) {
                size_t off = (i + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                fprintf(out, "%s%s", j ? ", " : "", tok);
            }
            fputc('\n', out);
        }
    }
    if (fclose(out) != 0) die("close output failed");
}

static int build_tool_common_dispatch(int argc, char **argv) {
    if (argc < 2) return -1;
    if (strcmp(argv[1], "sha256") == 0) {
        if (argc != 3) die("usage: build_tool sha256 <file>");
        char hex[65];
        sha256_file(argv[2], hex);
        printf("%s\n", hex);
        return 0;
    }
    if (strcmp(argv[1], "verify-sha256") == 0) {
        if (argc != 4) die("usage: build_tool verify-sha256 <expected> <file>");
        char hex[65];
        sha256_file(argv[3], hex);
        if (!hex_eq_ci(hex, argv[2])) {
            fprintf(stderr, "error: %s sha256 %s != %s\n", argv[3], hex, argv[2]);
            return 1;
        }
        return 0;
    }
    if (strcmp(argv[1], "slice") == 0) {
        if (argc != 6 && argc != 7) {
            die("usage: build_tool slice <in> <offset> <length> <out> [expected_sha256]");
        }
        size_t in_len = 0;
        uint8_t *in_buf = read_file_all(argv[2], &in_len);
        uint64_t off = parse_u64(argv[3]);
        uint64_t sz = parse_u64(argv[4]);
        if (off > (uint64_t)in_len || sz > (uint64_t)in_len - off) {
            free(in_buf);
            fprintf(stderr, "error: slice [%llu..+%llu] out of bounds (%zu)\n",
                (unsigned long long)off, (unsigned long long)sz, in_len);
            return 1;
        }
        if (argc == 7) {
            char hex[65];
            sha256_bytes(in_buf + (size_t)off, (size_t)sz, hex);
            if (!hex_eq_ci(hex, argv[6])) {
                free(in_buf);
                fprintf(stderr, "error: slice sha256 %s != %s\n", hex, argv[6]);
                return 1;
            }
        }
        write_file_all(argv[5], in_buf + (size_t)off, (size_t)sz);
        free(in_buf);
        return 0;
    }
    if (strcmp(argv[1], "emit-array") == 0) {
        if (argc != 5 && argc != 6) {
            die("usage: build_tool emit-array <raw> <out> <layout> [gnu|compact]");
        }
        size_t len = 0;
        uint8_t *buf = read_file_all(argv[2], &len);
        emit_data_array(buf, len, argv[4], argc == 6 ? argv[5] : "gnu", argv[3]);
        free(buf);
        return 0;
    }
    return -1;
}

static char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)xmalloc(n);
    memcpy(p, s, n);
    return p;
}

static char *xstrndup(const char *s, size_t n) {
    char *p = (char *)xmalloc(n + 1);
    if (n > 0) memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

static void sb_init(StrBuf *sb) {
    sb->cap = 256;
    sb->len = 0;
    sb->data = (char *)xmalloc(sb->cap);
    sb->data[0] = '\0';
}

static void sb_reserve(StrBuf *sb, size_t add) {
    if (sb->len + add + 1 <= sb->cap) return;
    size_t ncap = sb->cap ? sb->cap : 256;
    while (ncap < sb->len + add + 1) ncap *= 2;
    sb->data = (char *)xrealloc(sb->data, ncap);
    sb->cap = ncap;
}

static void sb_push_n(StrBuf *sb, const char *s, size_t n) {
    if (n == 0) return;
    sb_reserve(sb, n);
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

static void sb_push(StrBuf *sb, const char *s) {
    sb_push_n(sb, s, strlen(s));
}

static void sb_push_c(StrBuf *sb, char c) {
    sb_reserve(sb, 1);
    sb->data[sb->len++] = c;
    sb->data[sb->len] = '\0';
}

static int is_elf32_le_i386_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint8_t hdr[20];
    size_t got = fread(hdr, 1, sizeof(hdr), f);
    fclose(f);
    return got >= 20
        && hdr[0] == 0x7fu && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F'
        && hdr[4] == 1u && hdr[5] == 1u
        && rd_u16le(hdr + 18) == 3u;
}

static int cmd_is_linux_i386(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 1;
    uint8_t hdr[20];
    size_t got = fread(hdr, 1, sizeof(hdr), f);
    fclose(f);
    if (got >= 20
        && hdr[0] == 0x7fu && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F'
        && hdr[4] == 1u && hdr[5] == 1u
        && rd_u16le(hdr + 18) == 3u) {
        return 0;
    }
    if (got >= 2 && hdr[0] == '#' && hdr[1] == '!') {
        size_t plen = strlen(path);
        char *comp = (char *)xmalloc(plen + 5);
        memcpy(comp, path, plen);
        memcpy(comp + plen, ".bin", 5);
        int ok = is_elf32_le_i386_file(comp);
        free(comp);
        return ok ? 0 : 1;
    }
    return 1;
}

static int locate_asset_offset(const uint8_t *buf, size_t len, uint64_t flat_base,
                               uint64_t vaddr, uint64_t size, uint64_t *out_off) {
    if (len >= 52 && buf[0] == 0x7fu && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F'
        && buf[4] == 1u && buf[5] == 1u) {
        uint32_t phoff = rd_u32le(buf + 28);
        uint16_t phent = rd_u16le(buf + 42);
        uint16_t phnum = rd_u16le(buf + 44);
        if (phent < 32u) return 0;
        for (uint16_t i = 0; i < phnum; i++) {
            uint64_t p = (uint64_t)phoff + (uint64_t)i * (uint64_t)phent;
            if (p + 32u > (uint64_t)len) break;
            if (rd_u32le(buf + p) == 1u) {
                uint64_t off = rd_u32le(buf + p + 4);
                uint64_t va = rd_u32le(buf + p + 8);
                uint64_t filesz = rd_u32le(buf + p + 16);
                uint64_t end = va + filesz;
                if (vaddr >= va && (size == 0u ? vaddr <= end : vaddr < end) && size <= end - vaddr) {
                    *out_off = off + (vaddr - va);
                    return 1;
                }
            }
        }
        return 0;
    }
    if (vaddr < flat_base) return 0;
    *out_off = vaddr - flat_base;
    return 1;
}

static int cmd_asset_offset(int argc, char **argv) {
    if (argc != 6) die("usage: build_tool asset-offset <exe> <flat_base> <vaddr> <size>");
    size_t len = 0;
    uint8_t *buf = read_file_all(argv[2], &len);
    uint64_t flat_base = parse_u64(argv[3]);
    uint64_t vaddr = parse_u64(argv[4]);
    uint64_t size = parse_u64(argv[5]);
    uint64_t off = 0;
    if (!locate_asset_offset(buf, len, flat_base, vaddr, size, &off)
        || off > (uint64_t)len || size > (uint64_t)len - off) {
        free(buf);
        fprintf(stderr, "error: asset-offset cannot locate 0x%llx (+%llu) in %s\n",
                (unsigned long long)vaddr, (unsigned long long)size, argv[2]);
        return 1;
    }
    free(buf);
    printf("%llu\n", (unsigned long long)off);
    return 0;
}

static int cmd_extract_asset(int argc, char **argv) {
    if (argc != 10) {
        die("usage: build_tool extract-asset <exe> <flat_base> <vaddr> <size> <sha256> <layout> <raw_out> <inc_out>");
    }
    size_t len = 0;
    uint8_t *buf = read_file_all(argv[2], &len);
    uint64_t flat_base = parse_u64(argv[3]);
    uint64_t vaddr = parse_u64(argv[4]);
    uint64_t size = parse_u64(argv[5]);
    uint64_t off = 0;
    if (!locate_asset_offset(buf, len, flat_base, vaddr, size, &off)
        || off > (uint64_t)len || size > (uint64_t)len - off) {
        free(buf);
        fprintf(stderr, "error: extract-asset cannot locate 0x%llx (+%llu) in %s\n",
                (unsigned long long)vaddr, (unsigned long long)size, argv[2]);
        return 1;
    }
    char hex[65];
    sha256_bytes(buf + (size_t)off, (size_t)size, hex);
    if (!hex_eq_ci(hex, argv[6])) {
        free(buf);
        fprintf(stderr, "error: asset %s SHA-256 %s != %s\n", argv[9], hex, argv[6]);
        return 1;
    }
    write_file_all(argv[8], buf + (size_t)off, (size_t)size);
    emit_data_array(buf + (size_t)off, (size_t)size, argv[7], "gnu", argv[9]);
    free(buf);
    return 0;
}

static const char *elf_cstr(const uint8_t *tab, size_t tab_len, uint32_t off) {
    if (off >= tab_len) return NULL;
    for (size_t i = off; i < tab_len; i++) {
        if (tab[i] == 0) return (const char *)(tab + off);
    }
    return NULL;
}

typedef struct {
    uint32_t r_offset;
    uint32_t r_info;
    uint32_t r_addend;
} ElfRel32;

static int has_reloc_at(const ElfRel32 *rels, size_t rn, uint32_t off) {
    for (size_t i = 0; i < rn; i++) {
        if (rels[i].r_offset == off) return 1;
    }
    return 0;
}

static int resolve_eh_word(const ElfRel32 *rels, size_t rn, int is_rela,
                           const uint8_t *symtab, size_t sym_count,
                           const uint8_t *eh_bytes, uint32_t word_off,
                           uint16_t expected_shndx, uint32_t *out_val) {
    for (size_t k = 0; k < rn; k++) {
        if (rels[k].r_offset != word_off) continue;
        if ((rels[k].r_info & 0xffu) != 2u) return 0;
        uint32_t sym_i = rels[k].r_info >> 8;
        if (sym_i >= sym_count) die("omit-eh: symbol index out of bounds");
        size_t so = (size_t)sym_i * 16u;
        if (rd_u16le(symtab + so + 14) != expected_shndx) return 0;
        uint32_t st_val = rd_u32le(symtab + so + 4);
        uint32_t addend = is_rela ? rels[k].r_addend : rd_u32le(eh_bytes + word_off);
        *out_val = st_val + addend;
        return 1;
    }
    return 0;
}

static int cmp_size_t(const void *a, const void *b) {
    size_t sa = *(const size_t *)a;
    size_t sb = *(const size_t *)b;
    return (sa > sb) - (sa < sb);
}

static int cmd_omit_eh(int argc, char **argv) {
    if (argc < 3) die("usage: build_tool omit-eh <obj> <sym> <start> <end> <handler> [...]");
    if (argc == 3) return 0;
    if (((argc - 3) % 4) != 0) die("omit-eh: expected 4 arguments per entry");
    const char *obj_path = argv[2];
    size_t qn = (size_t)(argc - 3) / 4u;
    size_t obj_len = 0;
    uint8_t *buf = read_file_all(obj_path, &obj_len);
    if (obj_len < 52 || memcmp(buf, "\x7f" "ELF", 4) != 0 || buf[4] != 1u || buf[5] != 1u) {
        free(buf);
        fprintf(stderr, "error: omit-eh: %s is not a little-endian ELF32 object\n", obj_path);
        return 1;
    }
    uint32_t shoff = rd_u32le(buf + 32);
    uint16_t shent = rd_u16le(buf + 46);
    uint16_t shnum = rd_u16le(buf + 48);
    uint16_t shstrndx = rd_u16le(buf + 50);
    if (shent != 40u || shstrndx >= shnum
        || (uint64_t)shoff + (uint64_t)shnum * 40u > (uint64_t)obj_len) {
        free(buf);
        die("omit-eh: invalid ELF32 section header table");
    }
    size_t shstr_hdr = (size_t)shoff + (size_t)shstrndx * 40u;
    uint32_t shstr_off = rd_u32le(buf + shstr_hdr + 16);
    uint32_t shstr_sz = rd_u32le(buf + shstr_hdr + 20);
    if ((uint64_t)shstr_off + (uint64_t)shstr_sz > (uint64_t)obj_len) die("omit-eh: invalid .shstrtab");
    const uint8_t *shstr = buf + shstr_off;

    int eh_idx = -1, sym_idx = -1, rel_idx = -1;
    for (uint16_t i = 0; i < shnum; i++) {
        size_t ho = (size_t)shoff + (size_t)i * 40u;
        const char *nm = elf_cstr(shstr, shstr_sz, rd_u32le(buf + ho));
        uint32_t tp = rd_u32le(buf + ho + 4);
        if (nm && strcmp(nm, ".gcc_except_table") == 0) {
            if (eh_idx >= 0) die("omit-eh: duplicate .gcc_except_table");
            eh_idx = (int)i;
        }
        if (tp == 2u) sym_idx = (int)i;
    }
    if (eh_idx < 0) die("omit-eh: missing .gcc_except_table");
    if (sym_idx < 0) die("omit-eh: missing .symtab");
    for (uint16_t i = 0; i < shnum; i++) {
        size_t ho = (size_t)shoff + (size_t)i * 40u;
        uint32_t tp = rd_u32le(buf + ho + 4);
        uint32_t inf = rd_u32le(buf + ho + 28);
        if ((tp == 9u || tp == 4u) && inf == (uint32_t)eh_idx) {
            if (rel_idx >= 0) die("omit-eh: multiple relocation sections for .gcc_except_table");
            rel_idx = (int)i;
        }
    }
    if (rel_idx < 0) die("omit-eh: missing relocation section for .gcc_except_table");

    size_t eh_hdr = (size_t)shoff + (size_t)eh_idx * 40u;
    size_t sym_hdr = (size_t)shoff + (size_t)sym_idx * 40u;
    size_t rel_hdr = (size_t)shoff + (size_t)rel_idx * 40u;
    uint32_t str_idx = rd_u32le(buf + sym_hdr + 24);
    if (str_idx >= shnum) die("omit-eh: invalid .symtab string table link");
    size_t str_hdr = (size_t)shoff + (size_t)str_idx * 40u;

    uint32_t eh_off = rd_u32le(buf + eh_hdr + 16), eh_sz = rd_u32le(buf + eh_hdr + 20);
    uint32_t sym_off = rd_u32le(buf + sym_hdr + 16), sym_sz = rd_u32le(buf + sym_hdr + 20);
    uint32_t sym_ent = rd_u32le(buf + sym_hdr + 36);
    uint32_t str_off = rd_u32le(buf + str_hdr + 16), str_sz = rd_u32le(buf + str_hdr + 20);
    uint32_t rel_tp = rd_u32le(buf + rel_hdr + 4);
    uint32_t rel_off = rd_u32le(buf + rel_hdr + 16), rel_sz = rd_u32le(buf + rel_hdr + 20);
    uint32_t rel_ent = rd_u32le(buf + rel_hdr + 36);

    int is_rela = (rel_tp == 4u) ? 1 : 0;
    uint32_t want_rel_ent = is_rela ? 12u : 8u;
    if ((uint64_t)eh_off + (uint64_t)eh_sz > (uint64_t)obj_len
        || (uint64_t)sym_off + (uint64_t)sym_sz > (uint64_t)obj_len
        || (uint64_t)str_off + (uint64_t)str_sz > (uint64_t)obj_len
        || (uint64_t)rel_off + (uint64_t)rel_sz > (uint64_t)obj_len
        || sym_ent != 16u || (sym_sz % 16u) != 0u
        || rel_ent != want_rel_ent || (rel_sz % want_rel_ent) != 0u) {
        die("omit-eh: malformed ELF32 section bounds");
    }

    size_t sym_count = (size_t)(sym_sz / 16u);
    size_t rn = (size_t)(rel_sz / want_rel_ent);
    size_t eh_len = (size_t)eh_sz;
    uint8_t *eh_bytes = (uint8_t *)xmalloc(eh_len ? eh_len : 1);
    if (eh_len > 0) memcpy(eh_bytes, buf + eh_off, eh_len);
    ElfRel32 *rels = (ElfRel32 *)xmalloc((rn ? rn : 1) * sizeof(ElfRel32));
    for (size_t k = 0; k < rn; k++) {
        size_t o = (size_t)rel_off + k * (size_t)want_rel_ent;
        rels[k].r_offset = rd_u32le(buf + o);
        rels[k].r_info = rd_u32le(buf + o + 4);
        rels[k].r_addend = is_rela ? rd_u32le(buf + o + 8) : 0u;
    }

    const uint8_t *symtab = buf + sym_off;
    const uint8_t *strtab = buf + str_off;
    size_t table_start = (eh_len >= 4u && !has_reloc_at(rels, rn, 0u) && rd_u32le(eh_bytes) == 0u) ? 4u : 0u;
    size_t *matched = (size_t *)xmalloc(qn * sizeof(size_t));

    for (size_t q = 0; q < qn; q++) {
        const char *req_sym = argv[3 + q * 4];
        uint32_t req_s = (uint32_t)parse_u64(argv[4 + q * 4]);
        uint32_t req_e = (uint32_t)parse_u64(argv[5 + q * 4]);
        uint32_t req_h = (uint32_t)parse_u64(argv[6 + q * 4]);
        int fc = 0;
        uint16_t fn_shndx = 0;
        uint32_t fn_val = 0;
        for (size_t si = 0; si < sym_count; si++) {
            size_t so = si * 16u;
            uint16_t shx = rd_u16le(symtab + so + 14);
            if (shx == 0u) continue;
            const char *nm = elf_cstr(strtab, str_sz, rd_u32le(symtab + so));
            if (nm && strcmp(nm, req_sym) == 0) {
                fc++;
                fn_shndx = shx;
                fn_val = rd_u32le(symtab + so + 4);
            }
        }
        if (fc != 1) {
            fprintf(stderr, "error: omit-eh: %s: symbol %s matched %d definitions\n", obj_path, req_sym, fc);
            exit(1);
        }
        size_t hits = 0, hit_off = 0;
        size_t off = table_start;
        while (off + 8u <= eh_len) {
            uint32_t w0 = rd_u32le(eh_bytes + off);
            uint32_t w1 = rd_u32le(eh_bytes + off + 4);
            if (!has_reloc_at(rels, rn, (uint32_t)off)
                && !has_reloc_at(rels, rn, (uint32_t)(off + 4))
                && w0 == 0xffffffffu && w1 == 0xffffffffu) {
                break;
            }
            if (off + 12u > eh_len) break;
            uint32_t t0 = 0, t1 = 0, t2 = 0;
            if (resolve_eh_word(rels, rn, is_rela, symtab, sym_count, eh_bytes, (uint32_t)off, fn_shndx, &t0)
                && resolve_eh_word(rels, rn, is_rela, symtab, sym_count, eh_bytes, (uint32_t)(off + 4), fn_shndx, &t1)
                && resolve_eh_word(rels, rn, is_rela, symtab, sym_count, eh_bytes, (uint32_t)(off + 8), fn_shndx, &t2)) {
                if (t0 >= fn_val && t1 >= fn_val && t2 >= fn_val
                    && (t0 - fn_val) == req_s && (t1 - fn_val) == req_e && (t2 - fn_val) == req_h) {
                    hits++;
                    hit_off = off;
                }
            }
            off += 12u;
        }
        if (hits != 1u) {
            fprintf(stderr, "error: omit-eh: %s: expected 1 tuple for %s, found %llu\n",
                    obj_path, req_sym, (unsigned long long)hits);
            exit(1);
        }
        matched[q] = hit_off;
    }

    qsort(matched, qn, sizeof(size_t), cmp_size_t);
    for (size_t i = 1; i < qn; i++) {
        if (matched[i - 1] == matched[i]) die("omit-eh: duplicate tuple match");
    }
    for (size_t q = qn; q > 0; q--) {
        size_t rm = matched[q - 1];
        memmove(eh_bytes + rm, eh_bytes + rm + 12u, eh_len - (rm + 12u));
        eh_len -= 12u;
        size_t nrn = 0, dropped = 0;
        for (size_t k = 0; k < rn; k++) {
            if (rels[k].r_offset >= rm && rels[k].r_offset < rm + 12u) {
                dropped++;
                continue;
            }
            ElfRel32 r = rels[k];
            if (r.r_offset >= rm + 12u) r.r_offset -= 12u;
            rels[nrn++] = r;
        }
        if (dropped != 3u) die("omit-eh: expected 3 relocations in omitted EH tuple");
        rn = nrn;
        for (size_t si = 0; si < sym_count; si++) {
            size_t so = (size_t)sym_off + si * 16u;
            if (rd_u16le(buf + so + 14) == (uint16_t)eh_idx) {
                uint32_t sv = rd_u32le(buf + so + 4);
                if ((uint64_t)sv > (uint64_t)rm) wr_u32le(buf + so + 4, sv - 12u);
            }
        }
    }

    if (eh_len > 0) memcpy(buf + eh_off, eh_bytes, eh_len);
    wr_u32le(buf + eh_hdr + 20, (uint32_t)eh_len);
    for (size_t k = 0; k < rn; k++) {
        size_t o = (size_t)rel_off + k * (size_t)want_rel_ent;
        wr_u32le(buf + o, rels[k].r_offset);
        wr_u32le(buf + o + 4, rels[k].r_info);
        if (is_rela) wr_u32le(buf + o + 8, rels[k].r_addend);
    }
    wr_u32le(buf + rel_hdr + 20, (uint32_t)(rn * want_rel_ent));
    write_file_all(obj_path, buf, obj_len);
    free(matched);
    free(rels);
    free(eh_bytes);
    free(buf);
    return 0;
}

typedef struct {
    char *name;
    uint32_t sz;
    uint32_t al;
    int is_sbss;
    int is_common;
    int is_def;
} SymRec;

typedef struct {
    SymRec *slots;
    size_t cap;
    size_t count;
} SymMap;

static uint32_t fnv1a_str(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) {
        h ^= (uint8_t)*s++;
        h *= 16777619u;
    }
    return h;
}

static void sm_init(SymMap *m, size_t cap) {
    m->cap = cap;
    m->count = 0;
    m->slots = (SymRec *)xmalloc(cap * sizeof(SymRec));
    memset(m->slots, 0, cap * sizeof(SymRec));
}

static void sm_grow(SymMap *m) {
    size_t ncap = m->cap * 2u;
    SymRec *ns = (SymRec *)xmalloc(ncap * sizeof(SymRec));
    memset(ns, 0, ncap * sizeof(SymRec));
    for (size_t i = 0; i < m->cap; i++) {
        if (!m->slots[i].name) continue;
        size_t idx = (size_t)(fnv1a_str(m->slots[i].name) & (uint32_t)(ncap - 1u));
        while (ns[idx].name) idx = (idx + 1u) & (ncap - 1u);
        ns[idx] = m->slots[i];
    }
    free(m->slots);
    m->slots = ns;
    m->cap = ncap;
}

static SymRec *sm_upsert(SymMap *m, const char *name) {
    if (m->count * 10u >= m->cap * 6u) sm_grow(m);
    size_t idx = (size_t)(fnv1a_str(name) & (uint32_t)(m->cap - 1u));
    while (m->slots[idx].name) {
        if (strcmp(m->slots[idx].name, name) == 0) return &m->slots[idx];
        idx = (idx + 1u) & (m->cap - 1u);
    }
    m->slots[idx].name = xstrdup(name);
    m->count++;
    return &m->slots[idx];
}

static SymRec *sm_find(SymMap *m, const char *name) {
    size_t idx = (size_t)(fnv1a_str(name) & (uint32_t)(m->cap - 1u));
    while (m->slots[idx].name) {
        if (strcmp(m->slots[idx].name, name) == 0) return &m->slots[idx];
        idx = (idx + 1u) & (m->cap - 1u);
    }
    return NULL;
}

static void sm_free(SymMap *m) {
    for (size_t i = 0; i < m->cap; i++) free(m->slots[i].name);
    free(m->slots);
}

static uint32_t p2le_u32(uint32_t x) {
    uint32_t p = 1u;
    if (x < 1u) return 1u;
    while (p <= x / 2u) p *= 2u;
    return p;
}

static void scan_elf_commons(const uint8_t *buf, size_t len, SymMap *map,
                             char ***disc, size_t *disc_n, size_t *disc_cap,
                             int clamp, uint32_t small) {
    if (len < 52u || memcmp(buf, "\x7f" "ELF", 4) != 0 || buf[4] != 1u || buf[5] != 1u) return;
    uint32_t shoff = rd_u32le(buf + 32);
    uint16_t shent = rd_u16le(buf + 46);
    uint16_t shnum = rd_u16le(buf + 48);
    if (shent != 40u || (uint64_t)shoff + (uint64_t)shnum * 40u > (uint64_t)len) return;
    for (uint16_t si = 0; si < shnum; si++) {
        size_t ho = (size_t)shoff + (size_t)si * 40u;
        if (rd_u32le(buf + ho + 4) != 2u) continue;
        uint32_t sym_off = rd_u32le(buf + ho + 16);
        uint32_t sym_sz = rd_u32le(buf + ho + 20);
        uint32_t str_idx = rd_u32le(buf + ho + 24);
        if (str_idx >= shnum) continue;
        size_t sho = (size_t)shoff + (size_t)str_idx * 40u;
        uint32_t str_off = rd_u32le(buf + sho + 16);
        uint32_t str_sz = rd_u32le(buf + sho + 20);
        if ((uint64_t)sym_off + (uint64_t)sym_sz > (uint64_t)len
            || (uint64_t)str_off + (uint64_t)str_sz > (uint64_t)len) continue;
        const uint8_t *sym = buf + sym_off;
        const uint8_t *str = buf + str_off;
        for (uint32_t o = 0; o + 16u <= sym_sz; o += 16u) {
            const char *nm = elf_cstr(str, str_sz, rd_u32le(sym + o));
            if (!nm || !nm[0]) continue;
            uint16_t shndx = rd_u16le(sym + o + 14);
            uint8_t bind = (uint8_t)(sym[o + 12] >> 4);
            if (shndx == 0xfff2u || shndx == 0xff03u) {
                int sc = (shndx == 0xff03u) ? 1 : 0;
                uint32_t sz = rd_u32le(sym + o + 8);
                uint32_t al = rd_u32le(sym + o + 4);
                if (clamp && !sc) {
                    uint32_t p = p2le_u32(sz);
                    if (al > p) al = p;
                }
                int is_sbss = (sc || (small > 0u && sz <= small)) ? 1 : 0;
                SymRec *r = sm_upsert(map, nm);
                if (!r->is_common) {
                    r->is_common = 1;
                    r->sz = sz;
                    r->al = al;
                    r->is_sbss = is_sbss;
                    if (*disc_n == *disc_cap) {
                        *disc_cap = *disc_cap ? (*disc_cap * 2u) : 256u;
                        *disc = (char **)xrealloc(*disc, *disc_cap * sizeof(char *));
                    }
                    (*disc)[(*disc_n)++] = xstrdup(nm);
                } else {
                    if (sz > r->sz) r->sz = sz;
                    if (al > r->al) r->al = al;
                    if (!is_sbss) r->is_sbss = 0;
                }
            } else if (bind == 1u && shndx != 0u) {
                SymRec *r = sm_upsert(map, nm);
                r->is_def = 1;
            }
        }
    }
}

static int cmp_cstr(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

static int cmd_emit_commons_asm(int argc, char **argv) {
    if (argc < 7) {
        die("usage: build_tool emit-commons-asm <mode> <order_list> <clamp> <small_limit> <out.s> <obj_or_a>...");
    }
    const char *mode = argv[2];
    const char *order_path = argv[3];
    int clamp = (parse_u64(argv[4]) != 0u) ? 1 : 0;
    uint32_t small = (uint32_t)parse_u64(argv[5]);
    const char *out_path = argv[6];

    SymMap map;
    sm_init(&map, 1024u);
    char **disc = NULL;
    size_t disc_n = 0, disc_cap = 0;

    for (int i = 7; i < argc; i++) {
        size_t len = 0;
        uint8_t *buf = read_file_all(argv[i], &len);
        if (len >= 8u && memcmp(buf, "!<arch>\n", 8) == 0) {
            size_t pos = 8u;
            while (pos + 60u <= len) {
                if (buf[pos + 58] != '`' || buf[pos + 59] != '\n') break;
                char szbuf[11];
                memcpy(szbuf, buf + pos + 48, 10);
                szbuf[10] = '\0';
                size_t msz = (size_t)strtoull(szbuf, NULL, 10);
                size_t data_off = pos + 60u;
                if (msz > len - data_off) break;
                if (!(buf[pos] == '/' && !isdigit((unsigned char)buf[pos + 1]))) {
                    scan_elf_commons(buf + data_off, msz, &map, &disc, &disc_n, &disc_cap, clamp, small);
                }
                pos = data_off + msz + (msz & 1u);
            }
        } else {
            scan_elf_commons(buf, len, &map, &disc, &disc_n, &disc_cap, clamp, small);
        }
        free(buf);
    }

    char **order = NULL;
    size_t order_n = 0, order_cap = 0;
    int free_order_items = 0;
    if (strcmp(mode, "explicit") == 0) {
        size_t olen = 0;
        uint8_t *obuf = read_file_all(order_path, &olen);
        free_order_items = 1;
        size_t p = 0;
        while (p < olen) {
            size_t ls = p;
            while (p < olen && obuf[p] != '\n') p++;
            size_t le = p;
            if (le > ls && obuf[le - 1] == '\r') le--;
            if (p < olen) p++;
            if (le > ls) {
                if (order_n == order_cap) {
                    order_cap = order_cap ? (order_cap * 2u) : 128u;
                    order = (char **)xrealloc(order, order_cap * sizeof(char *));
                }
                order[order_n++] = xstrndup((const char *)(obuf + ls), le - ls);
            }
        }
        free(obuf);
    } else {
        order = disc;
        order_n = disc_n;
        if (strcmp(mode, "sorted") == 0 && order_n > 1u) {
            qsort(order, order_n, sizeof(char *), cmp_cstr);
        }
    }

    FILE *out = fopen(out_path, "wb");
    if (!out) {
        fprintf(stderr, "error: cannot open %s for writing\n", out_path);
        exit(1);
    }
    uint32_t idx = 0;
    for (size_t i = 0; i < order_n; i++) {
        const char *nm = order[i];
        SymRec *r = sm_find(&map, nm);
        if (!r || !r->is_common || r->is_def) continue;
        uint32_t al = r->al < 1u ? 1u : r->al;
        const char *sec = r->is_sbss ? ".sbss.commons" : ".bss.commons";
        idx++;
        fprintf(out,
                ".section %s.%04u,\"aw\",@nobits\n"
                ".balign %u\n"
                ".globl %s\n"
                ".type %s,@object\n"
                "%s:\n"
                " .space %u\n"
                ".size %s,%u\n",
                sec, (unsigned)idx, (unsigned)al, nm, nm, nm, (unsigned)r->sz, nm, (unsigned)r->sz);
    }
    if (fclose(out) != 0) die("close commons asm failed");
    if (free_order_items) {
        for (size_t i = 0; i < order_n; i++) free(order[i]);
        free(order);
    }
    for (size_t i = 0; i < disc_n; i++) free(disc[i]);
    free(disc);
    sm_free(&map);
    return 0;
}

static int cmd_prep_cxx_ii(const char *path) {
    size_t len = 0;
    uint8_t *raw = read_file_all(path, &len);
    const char *buf = (const char *)raw;
    if (len < 5u || memcmp(buf, "# 1 \"", 5) != 0) {
        free(raw);
        return 0;
    }
    size_t p1 = 0;
    while (p1 < len && buf[p1] != '\n') p1++;
    size_t line1_end = (p1 < len) ? (p1 + 1u) : len;
    size_t pos = line1_end;
    while (pos < len) {
        size_t ls = pos;
        while (pos < len && (buf[pos] == ' ' || buf[pos] == '\t' || buf[pos] == '\r')) pos++;
        if (pos < len && buf[pos] == '\n') {
            pos++;
            continue;
        }
        pos = ls;
        break;
    }
    size_t blanks_end = pos;
    size_t p = blanks_end;
    while (p < len && (buf[p] == ' ' || buf[p] == '\t')) p++;
    int match = 0;
    if (p < len && buf[p] == '#') {
        p++;
        while (p < len && (buf[p] == ' ' || buf[p] == '\t')) p++;
        if (p + 6u <= len && memcmp(buf + p, "pragma", 6) == 0) {
            p += 6u;
            size_t ws1 = p;
            while (p < len && (buf[p] == ' ' || buf[p] == '\t')) p++;
            if (p > ws1 && p + 14u <= len && memcmp(buf + p, "implementation", 14) == 0) {
                p += 14u;
                size_t ws2 = p;
                while (p < len && (buf[p] == ' ' || buf[p] == '\t')) p++;
                if (p > ws2 && p < len && buf[p] == '"') match = 1;
            }
        }
    }
    if (!match) {
        free(raw);
        return 0;
    }
    size_t pe = blanks_end;
    while (pe < len && buf[pe] != '\n') pe++;
    size_t pragma_end = (pe < len) ? (pe + 1u) : len;

    StrBuf out;
    sb_init(&out);
    sb_push_n(&out, buf + blanks_end, pragma_end - blanks_end);
    if (pe == len) sb_push_c(&out, '\n');
    sb_push_n(&out, "# 2 ", 4);
    sb_push_n(&out, buf + 4, line1_end - 4u);
    if (p1 == len) sb_push_c(&out, '\n');
    sb_push_n(&out, buf + line1_end, blanks_end - line1_end);
    sb_push_n(&out, buf + pragma_end, len - pragma_end);
    write_file_all(path, out.data, out.len);
    free(out.data);
    free(raw);
    return 0;
}

static const char *lookup_ee_reg(const char *s, size_t n, int n32) {
    if (n == 4 && memcmp(s, "zero", 4) == 0) return "0";
    if (n != 2) return NULL;
    if (s[0] == 'a') {
        if (s[1] == 't') return "1";
        if (s[1] == '0') return "4";
        if (s[1] == '1') return "5";
        if (s[1] == '2') return "6";
        if (s[1] == '3') return "7";
        if (n32) {
            if (s[1] == '4') return "8";
            if (s[1] == '5') return "9";
            if (s[1] == '6') return "10";
            if (s[1] == '7') return "11";
        }
    } else if (s[0] == 'v') {
        if (s[1] == '0') return "2";
        if (s[1] == '1') return "3";
    } else if (s[0] == 't') {
        if (n32) {
            if (s[1] == '0') return "12";
            if (s[1] == '1') return "13";
            if (s[1] == '2') return "14";
            if (s[1] == '3') return "15";
        } else {
            if (s[1] == '0') return "8";
            if (s[1] == '1') return "9";
            if (s[1] == '2') return "10";
            if (s[1] == '3') return "11";
            if (s[1] == '4') return "12";
            if (s[1] == '5') return "13";
            if (s[1] == '6') return "14";
            if (s[1] == '7') return "15";
        }
        if (s[1] == '8') return "24";
        if (s[1] == '9') return "25";
    } else if (s[0] == 's') {
        if (s[1] >= '0' && s[1] <= '7') {
            static const char *const S[8] = {"16", "17", "18", "19", "20", "21", "22", "23"};
            return S[s[1] - '0'];
        }
        if (s[1] == 'p') return "29";
        if (s[1] == '8') return "30";
    } else if (s[0] == 'k') {
        if (s[1] == '0') return "26";
        if (s[1] == '1') return "27";
    } else if (s[0] == 'g' && s[1] == 'p') {
        return "28";
    } else if (s[0] == 'f' && s[1] == 'p') {
        return "30";
    } else if (s[0] == 'r' && s[1] == 'a') {
        return "31";
    }
    return NULL;
}

static int is_mips_branch(const char *s, size_t n) {
    static const char *const BR[] = {
        "b", "bal", "beq", "beql", "bne", "bnel", "beqz", "beqzl",
        "bnez", "bnezl", "blez", "blezl", "bgtz", "bgtzl", "bltz", "bltzl",
        "bgez", "bgezl", "bltzal", "bltzall", "bgezal", "bgezall",
        "bc0f", "bc0fl", "bc0t", "bc0tl", "bc1f", "bc1fl", "bc1t", "bc1tl",
        "bc2f", "bc2fl", "bc2t", "bc2tl"
    };
    if (n == 0u || n >= 12u) return 0;
    char lo[12];
    for (size_t i = 0; i < n; i++) lo[i] = (char)tolower((unsigned char)s[i]);
    lo[n] = '\0';
    for (size_t i = 0; i < sizeof(BR) / sizeof(BR[0]); i++) {
        if (strcmp(lo, BR[i]) == 0) return 1;
    }
    return 0;
}

static int is_reg_prev(unsigned char c) {
    return isalnum(c) || c == '_' || c == '.' || c == '$';
}

static int is_reg_body(unsigned char c) {
    return isalnum(c) || c == '_' || c == '$';
}

static int is_lbl_start(unsigned char c) {
    return isalpha(c) || c == '_' || c == '.' || c == '$';
}

static int is_lbl_body(unsigned char c) {
    return isalnum(c) || c == '_' || c == '.' || c == '$';
}

static int cmd_prep_ee_asm(int argc, char **argv) {
    if (argc != 6) die("usage: build_tool prep-ee-asm <n32> <nr_fix> <in.s> <out.s>");
    int n32 = (parse_u64(argv[2]) != 0u) ? 1 : 0;
    int nr_fix = (parse_u64(argv[3]) != 0u) ? 1 : 0;
    size_t len = 0;
    uint8_t *raw = read_file_all(argv[4], &len);
    const char *buf = (const char *)raw;

    SymMap seen_lbl;
    SymMap alias_map;
    sm_init(&seen_lbl, 256u);
    sm_init(&alias_map, 64u);
    char **alias_names = NULL;
    char **alias_tgts = NULL;
    size_t alias_n = 0, alias_cap = 0;
    int nr = 0;

    StrBuf out, code;
    sb_init(&out);
    sb_init(&code);

    size_t p = 0;
    while (p < len) {
        size_t ls = p;
        while (p < len && buf[p] != '\n') p++;
        size_t le = p;
        if (le > ls && buf[le - 1] == '\r') le--;
        if (p < len) p++;

        const char *line = buf + ls;
        size_t llen = le - ls;
        code.len = 0;
        code.data[0] = '\0';
        const char *cmt = "";
        size_t cmt_len = 0;
        int inq = 0;
        for (size_t i = 0; i < llen; ) {
            char c = line[i];
            if (inq) {
                sb_push_c(&code, c);
                if (c == '\\' && i + 1u < llen) {
                    i++;
                    sb_push_c(&code, line[i]);
                } else if (c == '"') {
                    inq = 0;
                }
                i++;
                continue;
            }
            if (c == '"') {
                inq = 1;
                sb_push_c(&code, c);
                i++;
                continue;
            }
            if (c == '#') {
                cmt = line + i;
                cmt_len = llen - i;
                break;
            }
            if (c == '$' && (i == 0u || !is_reg_prev((unsigned char)line[i - 1]))) {
                size_t j = i + 1u;
                while (j < llen && is_reg_body((unsigned char)line[j])) j++;
                const char *mapped = lookup_ee_reg(line + i + 1u, j - (i + 1u), n32);
                if (mapped) {
                    sb_push_c(&code, '$');
                    sb_push(&code, mapped);
                    i = j;
                    continue;
                }
            }
            sb_push_c(&code, c);
            i++;
        }

        int rewritten = 0;
        if (nr_fix) {
            const char *cd = code.data;
            size_t cl = code.len;
            size_t k = 0;
            while (k < cl && (cd[k] == ' ' || cd[k] == '\t')) k++;
            if (k + 4u <= cl && memcmp(cd + k, ".set", 4) == 0
                && k + 4u < cl && (cd[k + 4] == ' ' || cd[k + 4] == '\t')) {
                size_t a = k + 4u;
                while (a < cl && (cd[a] == ' ' || cd[a] == '\t')) a++;
                if (a + 9u <= cl && memcmp(cd + a, "noreorder", 9) == 0
                    && (a + 9u == cl || cd[a + 9] == ' ' || cd[a + 9] == '\t')) {
                    nr = 1;
                } else if (a + 7u <= cl && memcmp(cd + a, "reorder", 7) == 0
                           && (a + 7u == cl || cd[a + 7] == ' ' || cd[a + 7] == '\t')) {
                    nr = 0;
                    sm_free(&seen_lbl);
                    sm_init(&seen_lbl, 256u);
                }
            }
            size_t pos = 0;
            for (;;) {
                size_t q = pos;
                while (q < cl && (cd[q] == ' ' || cd[q] == '\t')) q++;
                size_t lb = q;
                if (q < cl && is_lbl_start((unsigned char)cd[q])) {
                    q++;
                    while (q < cl && is_lbl_body((unsigned char)cd[q])) q++;
                    if (q < cl && cd[q] == ':') {
                        if (nr) {
                            char *lbl = xstrndup(cd + lb, q - lb);
                            sm_upsert(&seen_lbl, lbl)->is_def = 1;
                            free(lbl);
                        }
                        pos = q + 1u;
                        continue;
                    }
                }
                break;
            }
            if (nr) {
                size_t r = pos;
                while (r < cl && (cd[r] == ' ' || cd[r] == '\t')) r++;
                size_t ms = r;
                while (r < cl && (isalnum((unsigned char)cd[r]) || cd[r] == '_' || cd[r] == '.')) r++;
                size_t me = r;
                while (r < cl && (cd[r] == ' ' || cd[r] == '\t')) r++;
                if (me > ms && r > me && is_mips_branch(cd + ms, me - ms)) {
                    size_t ops_s = r;
                    size_t tr_s = cl;
                    while (tr_s > ops_s && (cd[tr_s - 1] == ' ' || cd[tr_s - 1] == '\t')) tr_s--;
                    size_t tgt_s = ops_s;
                    for (size_t cpos = tr_s; cpos > ops_s; cpos--) {
                        if (cd[cpos - 1] == ',') {
                            tgt_s = cpos;
                            while (tgt_s < tr_s && (cd[tgt_s] == ' ' || cd[tgt_s] == '\t')) tgt_s++;
                            break;
                        }
                    }
                    if (tr_s > tgt_s) {
                        char *tgt = xstrndup(cd + tgt_s, tr_s - tgt_s);
                        if (sm_find(&seen_lbl, tgt)) {
                            SymRec *ar = sm_upsert(&alias_map, tgt);
                            if (ar->sz == 0u) {
                                alias_n++;
                                ar->sz = (uint32_t)alias_n;
                                if (alias_n > alias_cap) {
                                    alias_cap = alias_cap ? (alias_cap * 2u) : 64u;
                                    alias_names = (char **)xrealloc(alias_names, alias_cap * sizeof(char *));
                                    alias_tgts = (char **)xrealloc(alias_tgts, alias_cap * sizeof(char *));
                                }
                                char aname[32];
                                snprintf(aname, sizeof(aname), "$L__nr_%llu", (unsigned long long)alias_n);
                                alias_names[alias_n - 1u] = xstrdup(aname);
                                alias_tgts[alias_n - 1u] = xstrdup(tgt);
                            }
                            sb_push_n(&out, cd, tgt_s);
                            sb_push(&out, alias_names[ar->sz - 1u]);
                            sb_push_n(&out, cd + tr_s, cl - tr_s);
                            sb_push_n(&out, cmt, cmt_len);
                            sb_push_c(&out, '\n');
                            rewritten = 1;
                        }
                        free(tgt);
                    }
                }
            }
        }
        if (!rewritten) {
            sb_push_n(&out, code.data, code.len);
            sb_push_n(&out, cmt, cmt_len);
            sb_push_c(&out, '\n');
        }
    }

    for (size_t k = 0; k < alias_n; k++) {
        sb_push(&out, alias_names[k]);
        sb_push(&out, " = ");
        sb_push(&out, alias_tgts[k]);
        sb_push_c(&out, '\n');
        free(alias_names[k]);
        free(alias_tgts[k]);
    }
    free(alias_names);
    free(alias_tgts);
    sm_free(&seen_lbl);
    sm_free(&alias_map);
    write_file_all(argv[5], out.data, out.len);
    free(out.data);
    free(code.data);
    free(raw);
    return 0;
}

static int line_starts_dir_word(const char *p, size_t n, const char *w) {
    size_t wl = strlen(w);
    return n >= wl && memcmp(p, w, wl) == 0 && (n == wl || p[wl] == ' ' || p[wl] == '\t');
}

static int cmd_prep_gcc_asm(const char *path) {
    size_t len = 0;
    uint8_t *raw = read_file_all(path, &len);
    const char *buf = (const char *)raw;
    StrBuf out;
    sb_init(&out);
    int in_app = 0, in_text = 0, nr = 0;
    size_t p = 0;
    while (p < len) {
        size_t ls = p;
        while (p < len && buf[p] != '\n') p++;
        size_t le = p;
        if (le > ls && buf[le - 1] == '\r') le--;
        if (p < len) p++;
        const char *line = buf + ls;
        size_t ll = le - ls;

        if (ll >= 4u && memcmp(line, "#APP", 4) == 0) {
            in_app = 1;
            sb_push_n(&out, line, ll);
            sb_push_c(&out, '\n');
            continue;
        }
        if (ll >= 7u && memcmp(line, "#NO_APP", 7) == 0) {
            in_app = 0;
            sb_push_n(&out, line, ll);
            sb_push_c(&out, '\n');
            continue;
        }
        if (!in_app) {
            size_t k = 0;
            while (k < ll && (line[k] == ' ' || line[k] == '\t')) k++;
            const char *t = line + k;
            size_t tl = ll - k;
            if (line_starts_dir_word(t, tl, ".text")) {
                in_text = 1;
            } else if (tl > 8u && memcmp(t, ".section", 8) == 0 && (t[8] == ' ' || t[8] == '\t')) {
                size_t a = 8u;
                while (a < tl && (t[a] == ' ' || t[a] == '\t')) a++;
                if (a + 5u <= tl && memcmp(t + a, ".text", 5) == 0
                    && (a + 5u == tl || t[a + 5] == '.' || t[a + 5] == ','
                        || t[a + 5] == ' ' || t[a + 5] == '\t')) {
                    in_text = 1;
                } else {
                    in_text = 0;
                }
            } else if (line_starts_dir_word(t, tl, ".data")
                       || line_starts_dir_word(t, tl, ".rdata")
                       || line_starts_dir_word(t, tl, ".rodata")
                       || line_starts_dir_word(t, tl, ".sdata")
                       || line_starts_dir_word(t, tl, ".sbss")
                       || line_starts_dir_word(t, tl, ".bss")) {
                in_text = 0;
            } else if (tl > 4u && memcmp(t, ".set", 4) == 0 && (t[4] == ' ' || t[4] == '\t')) {
                size_t a = 4u;
                while (a < tl && (t[a] == ' ' || t[a] == '\t')) a++;
                if (a + 9u <= tl && memcmp(t + a, "noreorder", 9) == 0
                    && (a + 9u == tl || t[a + 9] == ' ' || t[a + 9] == '\t' || t[a + 9] == '#')) {
                    nr = 1;
                } else if (a + 7u <= tl && memcmp(t + a, "reorder", 7) == 0
                           && (a + 7u == tl || t[a + 7] == ' ' || t[a + 7] == '\t' || t[a + 7] == '#')) {
                    nr = 0;
                }
            }
        }
        if (in_text && !nr && !in_app && ll >= 4u && line[0] == '$' && line[1] == 'L'
            && isdigit((unsigned char)line[2])) {
            size_t k = 2u;
            while (k < ll && isdigit((unsigned char)line[k])) k++;
            if (k < ll && line[k] == ':') {
                k++;
                while (k < ll && (line[k] == ' ' || line[k] == '\t')) k++;
                if (k == ll || line[k] == '#') sb_push(&out, "\t.p2align 2\n");
            }
        }
        sb_push_n(&out, line, ll);
        sb_push_c(&out, '\n');
    }
    write_file_all(path, out.data, out.len);
    free(out.data);
    free(raw);
    return 0;
}

static void apply_vu_lcg(uint8_t *buf, size_t n, uint32_t seed, uint32_t mul, uint32_t add) {
    uint32_t s = seed;
    for (size_t i = 0; i < n; i++) {
        s = s * mul + add;
        buf[i] ^= (uint8_t)(s & 0xffu);
    }
}

static int cmd_vu_include(int argc, char **argv) {
    if (argc != 11) {
        die("usage: build_tool vu-include <in.bin> <out.inc> <fmt> <cols> <src> <lcg> <seed> <mul> <add>");
    }
    size_t n = 0;
    uint8_t *buf = read_file_all(argv[2], &n);
    if (parse_u64(argv[7]) != 0u) {
        apply_vu_lcg(buf, n, (uint32_t)parse_u64(argv[8]),
                     (uint32_t)parse_u64(argv[9]), (uint32_t)parse_u64(argv[10]));
    }
    const char *fmt = argv[4];
    size_t cols = (size_t)parse_u64(argv[5]);
    if (cols == 0u) cols = 1u;
    FILE *out = fopen(argv[3], "wb");
    if (!out) {
        free(buf);
        fprintf(stderr, "error: cannot open %s for writing\n", argv[3]);
        return 1;
    }
    fprintf(out, "/* Generated from %s -- edit the .vsm source, not this file. */\n", argv[6]);
    if (strcmp(fmt, "c_u64") == 0) {
        size_t cnt = n / 8u;
        for (size_t i = 0; i < cnt; i++) {
            uint32_t lo = rd_u32le(buf + i * 8u);
            uint32_t hi = rd_u32le(buf + i * 8u + 4u);
            fprintf(out, "%s0x%08x%08xUL,", (i % cols == 0u) ? "    " : " ",
                    (unsigned)hi, (unsigned)lo);
            if ((i + 1u) % cols == 0u || i + 1u == cnt) fputc('\n', out);
        }
    } else if (strcmp(fmt, "c_u32") == 0) {
        size_t cnt = n / 4u;
        for (size_t i = 0; i < cnt; i++) {
            uint32_t v = rd_u32le(buf + i * 4u);
            fprintf(out, "%s0x%08xU,", (i % cols == 0u) ? "    " : " ", (unsigned)v);
            if ((i + 1u) % cols == 0u || i + 1u == cnt) fputc('\n', out);
        }
    } else if (strcmp(fmt, "c_u8") == 0) {
        for (size_t i = 0; i < n; i++) {
            fprintf(out, "%s0x%02x,", (i % cols == 0u) ? "    " : " ", (unsigned)buf[i]);
            if ((i + 1u) % cols == 0u || i + 1u == n) fputc('\n', out);
        }
    } else if (strcmp(fmt, "asm_u32") == 0) {
        size_t cnt = n / 4u;
        for (size_t i = 0; i < cnt; i++) {
            uint32_t v = rd_u32le(buf + i * 4u);
            fprintf(out, "%s0x%08x", (i % cols == 0u) ? "\t.word\t" : ", ", (unsigned)v);
            if ((i + 1u) % cols == 0u || i + 1u == cnt) fputc('\n', out);
        }
    } else {
        for (size_t i = 0; i < n; i++) {
            fprintf(out, "%s0x%02x", (i % cols == 0u) ? "\t.byte\t" : ", ", (unsigned)buf[i]);
            if ((i + 1u) % cols == 0u || i + 1u == n) fputc('\n', out);
        }
    }
    if (fclose(out) != 0) die("close vu include failed");
    free(buf);
    return 0;
}

static int cmd_vu_obj_s(int argc, char **argv) {
    if (argc != 13) {
        die("usage: build_tool vu-obj-s <in.bin> <out.s> <sec> <flags> <align> <sym> <endsym> <lcg> <seed> <mul> <add>");
    }
    size_t n = 0;
    uint8_t *buf = read_file_all(argv[2], &n);
    if (parse_u64(argv[9]) != 0u) {
        apply_vu_lcg(buf, n, (uint32_t)parse_u64(argv[10]),
                     (uint32_t)parse_u64(argv[11]), (uint32_t)parse_u64(argv[12]));
    }
    FILE *out = fopen(argv[3], "wb");
    if (!out) {
        free(buf);
        fprintf(stderr, "error: cannot open %s for writing\n", argv[3]);
        return 1;
    }
    unsigned long long al = (unsigned long long)parse_u64(argv[6]);
    fprintf(out,
            "\t.section %s,\"%s\",@progbits\n"
            "\t.balign %llu\n"
            "\t.globl\t%s\n"
            "\t.type\t%s,@object\n"
            "\t.size\t%s,%llu\n"
            "%s:\n",
            argv[4], argv[5], al, argv[7], argv[7], argv[7], (unsigned long long)n, argv[7]);
    size_t wcnt = n / 4u;
    for (size_t i = 0; i < wcnt; i++) {
        uint32_t v = rd_u32le(buf + i * 4u);
        fprintf(out, "%s0x%08x", (i % 8u == 0u) ? "\t.word\t" : ", ", (unsigned)v);
        if ((i + 1u) % 8u == 0u || i + 1u == wcnt) fputc('\n', out);
    }
    if (wcnt * 4u < n) {
        fputs("\t.byte\t", out);
        for (size_t i = wcnt * 4u; i < n; i++) {
            fprintf(out, "%s0x%02x", (i == wcnt * 4u) ? "" : ", ", (unsigned)buf[i]);
        }
        fputc('\n', out);
    }
    if (argv[8][0] != '\0' && strcmp(argv[8], "-") != 0) {
        fprintf(out, "\t.globl\t%s\n%s:\n", argv[8], argv[8]);
    }
    if (fclose(out) != 0) die("close vu asm failed");
    free(buf);
    return 0;
}

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} IrxBuf;

static void ib_init(IrxBuf *b) {
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static void ib_reserve(IrxBuf *b, size_t add) {
    if (b->len + add <= b->cap) return;
    size_t ncap = b->cap ? b->cap : 256u;
    while (ncap < b->len + add) ncap *= 2u;
    b->data = (uint8_t *)xrealloc(b->data, ncap);
    b->cap = ncap;
}

static void ib_push(IrxBuf *b, const void *src, size_t n) {
    if (n == 0u) return;
    ib_reserve(b, n);
    memcpy(b->data + b->len, src, n);
    b->len += n;
}

static void ib_push_u8(IrxBuf *b, uint8_t v) {
    ib_reserve(b, 1u);
    b->data[b->len++] = v;
}

static void ib_push_u16le(IrxBuf *b, uint16_t v) {
    uint8_t tmp[2];
    wr_u16le(tmp, v);
    ib_push(b, tmp, 2u);
}

static void ib_push_u32le(IrxBuf *b, uint32_t v) {
    uint8_t tmp[4];
    wr_u32le(tmp, v);
    ib_push(b, tmp, 4u);
}

static void ib_resize_zero(IrxBuf *b, size_t nlen) {
    if (nlen > b->len) {
        ib_reserve(b, nlen - b->len);
        memset(b->data + b->len, 0, nlen - b->len);
    }
    b->len = nlen;
}

static void ib_free(IrxBuf *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static size_t irx_align_sz(size_t v, size_t a) {
    return (a <= 1u) ? v : ((v + (a - 1u)) & ~(a - 1u));
}

static uint32_t irx_align_u32(uint32_t v, uint32_t a) {
    return (a <= 1u) ? v : ((v + (a - 1u)) & ~(a - 1u));
}

static int32_t irx_sext16(uint32_t v) {
    uint32_t x = v & 0xffffu;
    return (x & 0x8000u) ? (int32_t)(x | 0xffff0000u) : (int32_t)x;
}

enum {
    IRX_B_NONE = -1,
    IRX_B_TEXT = 0,
    IRX_B_RODATA = 1,
    IRX_B_DATA = 2,
    IRX_B_SDATA = 3,
    IRX_B_SBSS = 4,
    IRX_B_BSS = 5
};

typedef struct {
    uint16_t ordinal;
    char *symbol;
} IrxStubFn;

typedef struct {
    char library[9];
    uint16_t version;
    uint16_t flags;
    IrxStubFn *fns;
    size_t fn_n;
    size_t fn_cap;
} IrxStubTable;

typedef struct {
    int sony_elf_layout;
    uint32_t sec_align;
    int separate_rodata;
    int exports_in_text;
    int sony_gp_convention;
    int preserve_empty_sbss;
    int exports_before_text;
    size_t post_import_objects;
    uint32_t small_common_limit;
    char **commons_order;
    size_t com_order_n;
    size_t com_order_cap;
    char *module_name;
    uint16_t module_version;
    char *entry_symbol;
    uint32_t load_base;
    int has_module_info_symbol;
    char *module_info_symbol;
    int has_retonly_symbol;
    char *retonly_symbol;
    IrxStubTable *exports;
    size_t exp_n;
    size_t exp_cap;
    IrxStubTable *imports;
    size_t imp_n;
    size_t imp_cap;
} IrxSpec;

static void irx_stub_add_fn(IrxStubTable *t, uint16_t ord, const char *sym) {
    if (t->fn_n == t->fn_cap) {
        t->fn_cap = t->fn_cap ? (t->fn_cap * 2u) : 16u;
        t->fns = (IrxStubFn *)xrealloc(t->fns, t->fn_cap * sizeof(IrxStubFn));
    }
    t->fns[t->fn_n].ordinal = ord;
    t->fns[t->fn_n].symbol = xstrdup(sym);
    t->fn_n++;
}

static void irx_add_common_order(IrxSpec *sp, const char *sym, size_t n) {
    while (n > 0u && (sym[0] == ' ' || sym[0] == '\t')) {
        sym++;
        n--;
    }
    while (n > 0u && (sym[n - 1u] == ' ' || sym[n - 1u] == '\t' || sym[n - 1u] == '\r')) {
        n--;
    }
    if (n == 0u) return;
    if (sp->com_order_n == sp->com_order_cap) {
        sp->com_order_cap = sp->com_order_cap ? (sp->com_order_cap * 2u) : 32u;
        sp->commons_order = (char **)xrealloc(sp->commons_order, sp->com_order_cap * sizeof(char *));
    }
    sp->commons_order[sp->com_order_n++] = xstrndup(sym, n);
}

static void irx_clear_common_order(IrxSpec *sp) {
    for (size_t i = 0; i < sp->com_order_n; i++) free(sp->commons_order[i]);
    free(sp->commons_order);
    sp->commons_order = NULL;
    sp->com_order_n = 0u;
    sp->com_order_cap = 0u;
}

static void irx_add_common_order_csv(IrxSpec *sp, const char *s) {
    const char *p = s;
    while (*p) {
        const char *st = p;
        while (*p && *p != ',' && *p != '\n' && *p != '\r') p++;
        irx_add_common_order(sp, st, (size_t)(p - st));
        if (*p) p++;
    }
}

static void irx_load_common_order_arg(IrxSpec *sp, const char *arg) {
    irx_clear_common_order(sp);
    if (!arg || !arg[0]) return;
    const char *fpath = (arg[0] == '@') ? (arg + 1) : arg;
    int force_file = (arg[0] == '@') ? 1 : 0;
    FILE *probe = fopen(fpath, "rb");
    if (probe) {
        fclose(probe);
        size_t flen = 0u;
        uint8_t *fbuf = read_file_all(fpath, &flen);
        const char *cb = (const char *)fbuf;
        size_t pos = 0u;
        while (pos < flen) {
            size_t ls = pos;
            while (pos < flen && cb[pos] != '\n') pos++;
            size_t le = pos;
            if (le > ls && cb[le - 1u] == '\r') le--;
            if (pos < flen) pos++;
            size_t k = ls;
            while (k < le && (cb[k] == ' ' || cb[k] == '\t')) k++;
            if (k == le || cb[k] == '#') continue;
            while (k < le) {
                size_t ts = k;
                while (k < le && cb[k] != ',') k++;
                irx_add_common_order(sp, cb + ts, k - ts);
                if (k < le) k++;
            }
        }
        free(fbuf);
    } else if (force_file) {
        fprintf(stderr, "error: link-irx: cannot open commons-order file `%s`\n", fpath);
        exit(1);
    } else {
        irx_add_common_order_csv(sp, arg);
    }
}

static void irx_parse_spec(const char *path, IrxSpec *sp) {
    memset(sp, 0, sizeof(*sp));
    sp->sony_elf_layout = 1;
    sp->sec_align = 16u;
    sp->separate_rodata = 1;
    sp->exports_in_text = 1;
    sp->sony_gp_convention = 1;
    sp->module_name = xstrdup("");
    sp->entry_symbol = xstrdup("start");
    sp->has_module_info_symbol = 1;
    sp->module_info_symbol = xstrdup("Module");
    sp->has_retonly_symbol = 1;
    sp->retonly_symbol = xstrdup("_retonly");

    size_t len = 0;
    uint8_t *raw = read_file_all(path, &len);
    const char *buf = (const char *)raw;
    size_t p = 0;
    while (p < len) {
        size_t ls = p;
        while (p < len && buf[p] != '\n') p++;
        size_t le = p;
        if (le > ls && buf[le - 1] == '\r') le--;
        if (p < len) p++;
        if (le == ls || buf[ls] == '#') continue;

        char *line = xstrndup(buf + ls, le - ls);
        char *tab1 = strchr(line, '\t');
        if (!tab1) {
            free(line);
            free(raw);
            die("link-irx: malformed spec line (missing tab)");
        }
        *tab1 = '\0';
        const char *key = line;
        char *val = tab1 + 1;

        if (strcmp(key, "layout") == 0) {
            if (strcmp(val, "compact") == 0) {
                sp->sony_elf_layout = 0;
                sp->sec_align = 4u;
                sp->separate_rodata = 0;
                sp->exports_in_text = 0;
                sp->sony_gp_convention = 0;
                sp->has_module_info_symbol = 0;
                sp->has_retonly_symbol = 0;
            } else if (strcmp(val, "sony_iopfixup") == 0) {
                sp->sony_elf_layout = 1;
                sp->sec_align = 16u;
                sp->separate_rodata = 1;
                sp->exports_in_text = 1;
                sp->sony_gp_convention = 1;
                sp->has_module_info_symbol = 1;
                sp->has_retonly_symbol = 1;
            } else {
                die("link-irx: unknown layout in spec");
            }
        } else if (strcmp(key, "module_name") == 0) {
            free(sp->module_name);
            sp->module_name = xstrdup(val);
        } else if (strcmp(key, "module_version") == 0) {
            sp->module_version = (uint16_t)parse_u64(val);
        } else if (strcmp(key, "entry") == 0) {
            free(sp->entry_symbol);
            sp->entry_symbol = xstrdup(val);
        } else if (strcmp(key, "load_base") == 0) {
            sp->load_base = (uint32_t)parse_u64(val);
        } else if (strcmp(key, "module_info_symbol") == 0) {
            free(sp->module_info_symbol);
            if (val[0] == '\0') {
                sp->has_module_info_symbol = 0;
                sp->module_info_symbol = xstrdup("");
            } else {
                sp->has_module_info_symbol = 1;
                sp->module_info_symbol = xstrdup(val);
            }
        } else if (strcmp(key, "retonly_symbol") == 0) {
            free(sp->retonly_symbol);
            if (val[0] == '\0') {
                sp->has_retonly_symbol = 0;
                sp->retonly_symbol = xstrdup("");
            } else {
                sp->has_retonly_symbol = 1;
                sp->retonly_symbol = xstrdup(val);
            }
        } else if (strcmp(key, "preserve_empty_sbss") == 0) {
            sp->preserve_empty_sbss = (parse_u64(val) != 0u) ? 1 : 0;
        } else if (strcmp(key, "exports_before_text") == 0) {
            sp->exports_before_text = (parse_u64(val) != 0u) ? 1 : 0;
        } else if (strcmp(key, "post_import_objects") == 0) {
            sp->post_import_objects = (size_t)parse_u64(val);
        } else if (strcmp(key, "small_common_limit") == 0) {
            sp->small_common_limit = (uint32_t)parse_u64(val);
        } else if (strcmp(key, "common_order") == 0) {
            irx_add_common_order(sp, val, strlen(val));
        } else if (strcmp(key, "commons_order") == 0) {
            irx_add_common_order_csv(sp, val);
        } else if (strcmp(key, "export_table") == 0 || strcmp(key, "import_table") == 0) {
            char *t2 = strchr(val, '\t');
            char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
            if (!t2 || !t3) die("link-irx: malformed stub table row");
            *t2 = '\0';
            *t3 = '\0';
            size_t nlen = strlen(val);
            if (nlen == 0u || nlen > 8u) die("link-irx: stub library name must be 1..8 bytes");
            int is_exp = (key[0] == 'e');
            IrxStubTable **arr = is_exp ? &sp->exports : &sp->imports;
            size_t *cnt = is_exp ? &sp->exp_n : &sp->imp_n;
            size_t *cap = is_exp ? &sp->exp_cap : &sp->imp_cap;
            if (*cnt == *cap) {
                *cap = *cap ? (*cap * 2u) : 8u;
                *arr = (IrxStubTable *)xrealloc(*arr, *cap * sizeof(IrxStubTable));
            }
            IrxStubTable *st = &(*arr)[(*cnt)++];
            memset(st, 0, sizeof(*st));
            memcpy(st->library, val, nlen);
            st->library[nlen] = '\0';
            st->version = (uint16_t)parse_u64(t2 + 1);
            st->flags = (uint16_t)parse_u64(t3 + 1);
        } else if (strcmp(key, "export_fn") == 0) {
            if (sp->exp_n == 0u) die("link-irx: export_fn before export_table");
            char *t2 = strchr(val, '\t');
            if (!t2) die("link-irx: malformed export_fn row");
            *t2 = '\0';
            irx_stub_add_fn(&sp->exports[sp->exp_n - 1u], (uint16_t)parse_u64(val), t2 + 1);
        } else if (strcmp(key, "import_fn") == 0) {
            if (sp->imp_n == 0u) die("link-irx: import_fn before import_table");
            char *t2 = strchr(val, '\t');
            if (!t2) die("link-irx: malformed import_fn row");
            *t2 = '\0';
            irx_stub_add_fn(&sp->imports[sp->imp_n - 1u], (uint16_t)parse_u64(val), t2 + 1);
        } else {
            fprintf(stderr, "error: link-irx: unknown spec key %s\n", key);
            exit(1);
        }
        free(line);
    }
    free(raw);
}

static void irx_free_spec(IrxSpec *sp) {
    irx_clear_common_order(sp);
    free(sp->module_name);
    free(sp->entry_symbol);
    free(sp->module_info_symbol);
    free(sp->retonly_symbol);
    for (size_t i = 0; i < sp->exp_n; i++) {
        for (size_t j = 0; j < sp->exports[i].fn_n; j++) free(sp->exports[i].fns[j].symbol);
        free(sp->exports[i].fns);
    }
    free(sp->exports);
    for (size_t i = 0; i < sp->imp_n; i++) {
        for (size_t j = 0; j < sp->imports[i].fn_n; j++) free(sp->imports[i].fns[j].symbol);
        free(sp->imports[i].fns);
    }
    free(sp->imports);
}

typedef struct {
    int placed;
    int bucket;
    uint32_t off;
    uint32_t size;
} IrxPlacedSec;

typedef struct {
    uint8_t *buf;
    size_t len;
    uint32_t shoff;
    uint16_t shnum;
    uint16_t shstrndx;
    const uint8_t *shstr;
    uint32_t shstr_sz;
    int sym_shndx;
    const uint8_t *symtab;
    size_t sym_count;
    const uint8_t *strtab;
    uint32_t str_sz;
    IrxPlacedSec *secs;
} IrxObj;

static void irx_parse_obj(uint8_t *buf, size_t len, IrxObj *o) {
    memset(o, 0, sizeof(*o));
    o->buf = buf;
    o->len = len;
    o->sym_shndx = -1;
    if (len < 52u || memcmp(buf, "\x7f" "ELF", 4) != 0 || buf[4] != 1u || buf[5] != 1u) {
        die("link-irx: input is not a little-endian ELF32 object");
    }
    if (rd_u16le(buf + 16) != 1u || rd_u16le(buf + 18) != 8u || rd_u16le(buf + 44) != 0u) {
        die("link-irx: expected relocatable MIPS ELF32 object with no phdrs");
    }
    o->shoff = rd_u32le(buf + 32);
    uint16_t shent = rd_u16le(buf + 46);
    o->shnum = rd_u16le(buf + 48);
    o->shstrndx = rd_u16le(buf + 50);
    if (shent != 40u || o->shstrndx >= o->shnum
        || (uint64_t)o->shoff + (uint64_t)o->shnum * 40u > (uint64_t)len) {
        die("link-irx: invalid ELF32 section header table");
    }
    size_t shstr_ho = (size_t)o->shoff + (size_t)o->shstrndx * 40u;
    uint32_t shstr_off = rd_u32le(buf + shstr_ho + 16);
    o->shstr_sz = rd_u32le(buf + shstr_ho + 20);
    if ((uint64_t)shstr_off + (uint64_t)o->shstr_sz > (uint64_t)len) {
        die("link-irx: invalid .shstrtab");
    }
    o->shstr = buf + shstr_off;
    o->secs = (IrxPlacedSec *)xmalloc((o->shnum ? o->shnum : 1u) * sizeof(IrxPlacedSec));
    memset(o->secs, 0, (o->shnum ? o->shnum : 1u) * sizeof(IrxPlacedSec));

    for (uint16_t i = 0; i < o->shnum; i++) {
        size_t ho = (size_t)o->shoff + (size_t)i * 40u;
        if (rd_u32le(buf + ho + 4) == 2u) {
            uint32_t sym_off = rd_u32le(buf + ho + 16);
            uint32_t sym_sz = rd_u32le(buf + ho + 20);
            uint32_t str_idx = rd_u32le(buf + ho + 24);
            if (str_idx >= o->shnum || (sym_sz % 16u) != 0u
                || (uint64_t)sym_off + (uint64_t)sym_sz > (uint64_t)len) {
                die("link-irx: malformed .symtab");
            }
            size_t str_ho = (size_t)o->shoff + (size_t)str_idx * 40u;
            uint32_t str_off = rd_u32le(buf + str_ho + 16);
            uint32_t str_sz = rd_u32le(buf + str_ho + 20);
            if ((uint64_t)str_off + (uint64_t)str_sz > (uint64_t)len) {
                die("link-irx: malformed .strtab");
            }
            o->sym_shndx = (int)i;
            o->symtab = buf + sym_off;
            o->sym_count = (size_t)(sym_sz / 16u);
            o->strtab = buf + str_off;
            o->str_sz = str_sz;
            break;
        }
    }
}

static int irx_classify_sec(const char *nm, uint32_t sh_type, uint32_t sh_flags, int sep_ro) {
    if (!nm) return IRX_B_NONE;
    if (strcmp(nm, ".text") == 0 || strncmp(nm, ".text.", 6) == 0) {
        return (sh_type == 1u && (sh_flags & 4u) != 0u) ? IRX_B_TEXT : IRX_B_NONE;
    }
    if (strcmp(nm, ".rodata") == 0 || strcmp(nm, ".rdata") == 0 || strncmp(nm, ".rodata.", 8) == 0) {
        return (sh_type == 1u) ? (sep_ro ? IRX_B_RODATA : IRX_B_DATA) : IRX_B_NONE;
    }
    if (strcmp(nm, ".sdata") == 0 || strncmp(nm, ".sdata.", 7) == 0) {
        return (sh_type == 1u) ? (sep_ro ? IRX_B_SDATA : IRX_B_DATA) : IRX_B_NONE;
    }
    if (strcmp(nm, ".data") == 0 || strncmp(nm, ".data.", 6) == 0) {
        return (sh_type == 1u) ? IRX_B_DATA : IRX_B_NONE;
    }
    if (strcmp(nm, ".sbss") == 0 || strncmp(nm, ".sbss.", 6) == 0) {
        return (sh_type == 8u) ? (sep_ro ? IRX_B_SBSS : IRX_B_BSS) : IRX_B_NONE;
    }
    if (strcmp(nm, ".bss") == 0 || strncmp(nm, ".bss.", 5) == 0) {
        return (sh_type == 8u) ? IRX_B_BSS : IRX_B_NONE;
    }
    return IRX_B_NONE;
}

typedef struct {
    char *name;
    int bucket;
    uint32_t vaddr;
    uint32_t size;
    uint8_t kind;
    uint8_t bind;
} IrxGSym;

typedef struct {
    IrxGSym *slots;
    size_t cap;
    size_t count;
} IrxGMap;

static void gm_init(IrxGMap *m, size_t cap) {
    m->cap = cap;
    m->count = 0;
    m->slots = (IrxGSym *)xmalloc(cap * sizeof(IrxGSym));
    memset(m->slots, 0, cap * sizeof(IrxGSym));
}

static void gm_grow(IrxGMap *m) {
    size_t ncap = m->cap * 2u;
    IrxGSym *ns = (IrxGSym *)xmalloc(ncap * sizeof(IrxGSym));
    memset(ns, 0, ncap * sizeof(IrxGSym));
    for (size_t i = 0; i < m->cap; i++) {
        if (!m->slots[i].name) continue;
        size_t idx = (size_t)(fnv1a_str(m->slots[i].name) & (uint32_t)(ncap - 1u));
        while (ns[idx].name) idx = (idx + 1u) & (ncap - 1u);
        ns[idx] = m->slots[i];
    }
    free(m->slots);
    m->slots = ns;
    m->cap = ncap;
}

static IrxGSym *gm_find(const IrxGMap *m, const char *name) {
    size_t idx = (size_t)(fnv1a_str(name) & (uint32_t)(m->cap - 1u));
    while (m->slots[idx].name) {
        if (strcmp(m->slots[idx].name, name) == 0) return &m->slots[idx];
        idx = (idx + 1u) & (m->cap - 1u);
    }
    return NULL;
}

static void gm_insert(IrxGMap *m, const char *name, int bucket, uint32_t vaddr,
                      uint32_t size, uint8_t kind, uint8_t bind) {
    if (m->count * 10u >= m->cap * 6u) gm_grow(m);
    size_t idx = (size_t)(fnv1a_str(name) & (uint32_t)(m->cap - 1u));
    while (m->slots[idx].name) {
        if (strcmp(m->slots[idx].name, name) == 0) {
            if (m->slots[idx].bind == 1u && bind == 1u) {
                fprintf(stderr, "error: link-irx: duplicate global symbol `%s`\n", name);
                exit(1);
            }
            if (m->slots[idx].bind == 2u && bind == 1u) {
                m->slots[idx].bucket = bucket;
                m->slots[idx].vaddr = vaddr;
                m->slots[idx].size = size;
                m->slots[idx].kind = kind;
                m->slots[idx].bind = bind;
            }
            return;
        }
        idx = (idx + 1u) & (m->cap - 1u);
    }
    m->slots[idx].name = xstrdup(name);
    m->slots[idx].bucket = bucket;
    m->slots[idx].vaddr = vaddr;
    m->slots[idx].size = size;
    m->slots[idx].kind = kind;
    m->slots[idx].bind = bind;
    m->count++;
}

static void gm_free(IrxGMap *m) {
    for (size_t i = 0; i < m->cap; i++) free(m->slots[i].name);
    free(m->slots);
}

typedef struct {
    uint32_t offset;
    uint8_t kind;
} IrxRelRec;

typedef struct {
    IrxRelRec *items;
    size_t len;
    size_t cap;
} IrxRelList;

static void rl_push(IrxRelList *rl, uint32_t offset, uint8_t kind) {
    if (rl->len == rl->cap) {
        rl->cap = rl->cap ? (rl->cap * 2u) : 64u;
        rl->items = (IrxRelRec *)xrealloc(rl->items, rl->cap * sizeof(IrxRelRec));
    }
    rl->items[rl->len].offset = offset;
    rl->items[rl->len].kind = kind;
    rl->len++;
}

static int irx_cmp_gsym_ptr(const void *a, const void *b) {
    const IrxGSym *sa = *(const IrxGSym *const *)a;
    const IrxGSym *sb = *(const IrxGSym *const *)b;
    return strcmp(sa->name, sb->name);
}

typedef struct {
    char *name;
    uint32_t size;
    uint32_t align;
} IrxCommon;

static int irx_cmp_common(const void *a, const void *b) {
    const IrxCommon *ca = (const IrxCommon *)a;
    const IrxCommon *cb = (const IrxCommon *)b;
    return strcmp(ca->name, cb->name);
}

static int irx_cmp_stub_fn(const void *a, const void *b) {
    const IrxStubFn *fa = (const IrxStubFn *)a;
    const IrxStubFn *fb = (const IrxStubFn *)b;
    return (int)fa->ordinal - (int)fb->ordinal;
}

static uint32_t irx_synth_export(const IrxStubTable *req, IrxGMap *globals,
                                 int target_bucket, IrxBuf *target_buf, uint32_t target_vaddr,
                                 size_t align, const char *retonly_sym, int allow_zero,
                                 IrxRelList *out_relocs) {
    if (req->fn_n == 0u) die("link-irx: empty export table");
    IrxStubFn *sorted = (IrxStubFn *)xmalloc(req->fn_n * sizeof(IrxStubFn));
    memcpy(sorted, req->fns, req->fn_n * sizeof(IrxStubFn));
    qsort(sorted, req->fn_n, sizeof(IrxStubFn), irx_cmp_stub_fn);
    for (size_t i = 0; i < req->fn_n; i++) {
        if ((size_t)sorted[i].ordinal != i) {
            die("link-irx: export ordinals must form contiguous 0..N range");
        }
    }
    size_t table_off = irx_align_sz(target_buf->len, align);
    uint32_t table_vaddr = target_vaddr + (uint32_t)table_off;
    int needs_retonly = 0;
    if (retonly_sym && retonly_sym[0] && !gm_find(globals, retonly_sym)) {
        for (size_t i = 0; i < req->fn_n; i++) {
            if (strcmp(sorted[i].symbol, retonly_sym) == 0) {
                needs_retonly = 1;
                break;
            }
        }
    }
    uint32_t retonly_vaddr = table_vaddr + (uint32_t)(20u + (req->fn_n + 1u) * 4u);
    uint32_t *addrs = (uint32_t *)xmalloc(req->fn_n * sizeof(uint32_t));
    for (size_t i = 0; i < req->fn_n; i++) {
        IrxGSym *sym = gm_find(globals, sorted[i].symbol);
        if (sym) {
            if (sym->bucket != IRX_B_TEXT || (sym->vaddr & 3u) != 0u) {
                fprintf(stderr, "error: link-irx: export `%s` is not aligned .text\n", sorted[i].symbol);
                exit(1);
            }
            addrs[i] = sym->vaddr;
        } else if (needs_retonly && retonly_sym && strcmp(sorted[i].symbol, retonly_sym) == 0) {
            addrs[i] = retonly_vaddr;
        } else {
            fprintf(stderr, "error: link-irx: missing export target `%s` for `%s`\n",
                    sorted[i].symbol, req->library);
            exit(1);
        }
        if (!allow_zero && addrs[i] == 0u) {
            die("link-irx: zero export target in non-relocatable export table");
        }
    }

    ib_resize_zero(target_buf, table_off);
    ib_push_u32le(target_buf, 0x41c00000u);
    ib_push_u32le(target_buf, 0u);
    ib_push_u32le(target_buf, (uint32_t)req->version | ((uint32_t)req->flags << 16));
    uint8_t name8[8];
    memset(name8, 0, sizeof(name8));
    memcpy(name8, req->library, strlen(req->library));
    ib_push(target_buf, name8, 8u);
    for (size_t i = 0; i < req->fn_n; i++) {
        ib_push_u32le(target_buf, addrs[i]);
        rl_push(out_relocs, table_vaddr + 20u + (uint32_t)(i * 4u), 2u);
    }
    ib_push_u32le(target_buf, 0u);
    uint32_t table_size = (uint32_t)(20u + (req->fn_n + 1u) * 4u);
    if (needs_retonly) {
        ib_push_u32le(target_buf, 0x03e00008u);
        ib_push_u32le(target_buf, 0u);
    }
    char exp_sym[20];
    snprintf(exp_sym, sizeof(exp_sym), "_exp_%s", req->library);
    gm_insert(globals, exp_sym, target_bucket, table_vaddr, table_size, 1u, 1u);

    free(addrs);
    free(sorted);
    return table_vaddr;
}

typedef struct {
    uint32_t sym_idx;
    size_t hi_site;
    uint32_t hi_vaddr;
    int has_explicit;
    int32_t explicit_addend;
    uint32_t target_vaddr;
} IrxPendingHi16;

typedef struct {
    uint32_t name_off;
    uint32_t sh_type;
    uint32_t sh_flags;
    uint32_t sh_addr;
    uint32_t sh_offset;
    uint32_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint32_t sh_addralign;
    uint32_t sh_entsize;
} IrxShdr;

static void irx_write_shdr(IrxBuf *b, const IrxShdr *s) {
    ib_push_u32le(b, s->name_off);
    ib_push_u32le(b, s->sh_type);
    ib_push_u32le(b, s->sh_flags);
    ib_push_u32le(b, s->sh_addr);
    ib_push_u32le(b, s->sh_offset);
    ib_push_u32le(b, s->sh_size);
    ib_push_u32le(b, s->sh_link);
    ib_push_u32le(b, s->sh_info);
    ib_push_u32le(b, s->sh_addralign);
    ib_push_u32le(b, s->sh_entsize);
}

static uint32_t irx_add_str(IrxBuf *tab, const char *s) {
    uint32_t off = (uint32_t)tab->len;
    ib_push(tab, s, strlen(s) + 1u);
    return off;
}

static void irx_write_rel_sec(IrxBuf *b, const IrxRelList *rl, uint32_t *out_off, uint32_t *out_sz) {
    size_t off = irx_align_sz(b->len, 4u);
    ib_resize_zero(b, off);
    for (size_t i = 0; i < rl->len; i++) {
        ib_push_u32le(b, rl->items[i].offset);
        ib_push_u32le(b, (uint32_t)rl->items[i].kind);
    }
    *out_off = (uint32_t)off;
    *out_sz = (uint32_t)(rl->len * 8u);
}

static void irx_write_ehdr(uint8_t *buf, uint32_t entry, uint32_t phoff, uint32_t shoff,
                           uint16_t phnum, uint16_t shnum, uint16_t shstrndx) {
    memcpy(buf, "\x7f" "ELF", 4u);
    buf[4] = 1u;
    buf[5] = 1u;
    buf[6] = 1u;
    wr_u16le(buf + 16, 0xff80u);
    wr_u16le(buf + 18, 8u);
    wr_u32le(buf + 20, 1u);
    wr_u32le(buf + 24, entry);
    wr_u32le(buf + 28, phoff);
    wr_u32le(buf + 32, shoff);
    wr_u32le(buf + 36, 1u);
    wr_u16le(buf + 40, 52u);
    wr_u16le(buf + 42, 32u);
    wr_u16le(buf + 44, phnum);
    wr_u16le(buf + 46, 40u);
    wr_u16le(buf + 48, shnum);
    wr_u16le(buf + 50, shstrndx);
}

static void irx_write_phdr(uint8_t *buf, size_t at, uint32_t type, uint32_t off,
                           uint32_t vaddr, uint32_t paddr, uint32_t filesz,
                           uint32_t memsz, uint32_t flags, uint32_t align) {
    wr_u32le(buf + at, type);
    wr_u32le(buf + at + 4, off);
    wr_u32le(buf + at + 8, vaddr);
    wr_u32le(buf + at + 12, paddr);
    wr_u32le(buf + at + 16, filesz);
    wr_u32le(buf + at + 20, memsz);
    wr_u32le(buf + at + 24, flags);
    wr_u32le(buf + at + 28, align);
}

static void irx_archive_collect_members(const uint8_t *abuf, size_t alen,
                                        IrxObj **objs, size_t *obj_n, size_t *obj_cap,
                                        size_t *post_added, const IrxSpec *sp) {
    typedef struct {
        size_t off;
        size_t sz;
        int used;
    } ArMem;
    ArMem *mems = NULL;
    size_t mem_n = 0, mem_cap = 0;
    size_t pos = 8u;
    while (pos + 60u <= alen) {
        if (abuf[pos + 58] != '`' || abuf[pos + 59] != '\n') break;
        char szbuf[11];
        memcpy(szbuf, abuf + pos + 48, 10u);
        szbuf[10] = '\0';
        size_t msz = (size_t)strtoull(szbuf, NULL, 10);
        size_t data_off = pos + 60u;
        if (msz > alen - data_off) break;
        if (!(abuf[pos] == '/' && !isdigit((unsigned char)abuf[pos + 1]))
            && msz >= 52u && memcmp(abuf + data_off, "\x7f" "ELF", 4) == 0) {
            if (mem_n == mem_cap) {
                mem_cap = mem_cap ? (mem_cap * 2u) : 32u;
                mems = (ArMem *)xrealloc(mems, mem_cap * sizeof(ArMem));
            }
            mems[mem_n].off = data_off;
            mems[mem_n].sz = msz;
            mems[mem_n].used = 0;
            mem_n++;
        }
        pos = data_off + msz + (msz & 1u);
    }
    if (mem_n == 0u) {
        free(mems);
        return;
    }

    SymMap defs, undefs;
    sm_init(&defs, 512u);
    sm_init(&undefs, 512u);
    for (size_t i = 0; i < sp->imp_n; i++) {
        for (size_t j = 0; j < sp->imports[i].fn_n; j++) {
            sm_upsert(&defs, sp->imports[i].fns[j].symbol)->is_def = 1;
        }
    }
    for (size_t i = 0; i < sp->exp_n; i++) {
        char exp_sym[20];
        snprintf(exp_sym, sizeof(exp_sym), "_exp_%s", sp->exports[i].library);
        sm_upsert(&defs, exp_sym)->is_def = 1;
    }
    if (sp->has_retonly_symbol && sp->retonly_symbol[0]) {
        sm_upsert(&defs, sp->retonly_symbol)->is_def = 1;
    }
    sm_upsert(&defs, "_gp")->is_def = 1;
    for (size_t oi = 0; oi < *obj_n; oi++) {
        const IrxObj *o = &(*objs)[oi];
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            uint8_t bind = (uint8_t)(o->symtab[so + 12] >> 4);
            uint16_t shx = rd_u16le(o->symtab + so + 14);
            const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
            if (!nm || !nm[0] || bind == 0u) continue;
            if (shx != 0u) sm_upsert(&defs, nm)->is_def = 1;
            else sm_upsert(&undefs, nm)->is_def = 1;
        }
    }

    int progress = 1;
    while (progress) {
        progress = 0;
        for (size_t mi = 0; mi < mem_n; mi++) {
            if (mems[mi].used) continue;
            IrxObj tmp;
            uint8_t *copy = (uint8_t *)xmalloc(mems[mi].sz);
            memcpy(copy, abuf + mems[mi].off, mems[mi].sz);
            irx_parse_obj(copy, mems[mi].sz, &tmp);
            int needed = 0;
            for (size_t si = 1; si < tmp.sym_count; si++) {
                size_t so = si * 16u;
                uint8_t bind = (uint8_t)(tmp.symtab[so + 12] >> 4);
                uint16_t shx = rd_u16le(tmp.symtab + so + 14);
                if (bind == 0u || shx == 0u || shx == 0xfff2u) continue;
                const char *nm = elf_cstr(tmp.strtab, tmp.str_sz, rd_u32le(tmp.symtab + so));
                if (nm && nm[0] && sm_find(&undefs, nm) && !sm_find(&defs, nm)) {
                    needed = 1;
                    break;
                }
            }
            if (!needed) {
                free(tmp.secs);
                free(copy);
                continue;
            }
            mems[mi].used = 1;
            progress = 1;
            for (size_t si = 1; si < tmp.sym_count; si++) {
                size_t so = si * 16u;
                uint8_t bind = (uint8_t)(tmp.symtab[so + 12] >> 4);
                uint16_t shx = rd_u16le(tmp.symtab + so + 14);
                const char *nm = elf_cstr(tmp.strtab, tmp.str_sz, rd_u32le(tmp.symtab + so));
                if (!nm || !nm[0] || bind == 0u) continue;
                if (shx != 0u) sm_upsert(&defs, nm)->is_def = 1;
                else sm_upsert(&undefs, nm)->is_def = 1;
            }
            if (*obj_n == *obj_cap) {
                *obj_cap = *obj_cap ? (*obj_cap * 2u) : 16u;
                *objs = (IrxObj *)xrealloc(*objs, *obj_cap * sizeof(IrxObj));
            }
            (*objs)[(*obj_n)++] = tmp;
            (*post_added)++;
        }
    }
    sm_free(&defs);
    sm_free(&undefs);
    free(mems);
}

static int cmd_link_irx(int argc, char **argv) {
    int has_cli_small = 0;
    uint32_t cli_small = 0u;
    int has_cli_order = 0;
    const char *cli_order = NULL;
    char **pos_args = (char **)xmalloc((size_t)(argc > 2 ? argc - 2 : 1) * sizeof(char *));
    size_t pos_n = 0u;
    int end_opts = 0;
    for (int i = 2; i < argc; i++) {
        const char *a = argv[i];
        if (!end_opts && strcmp(a, "--") == 0) {
            end_opts = 1;
        } else if (!end_opts && strcmp(a, "--small-common-limit") == 0) {
            if (i + 1 >= argc) die("link-irx: --small-common-limit requires a value");
            has_cli_small = 1;
            cli_small = (uint32_t)parse_u64(argv[++i]);
        } else if (!end_opts && strncmp(a, "--small-common-limit=", 21) == 0) {
            has_cli_small = 1;
            cli_small = (uint32_t)parse_u64(a + 21);
        } else if (!end_opts && strcmp(a, "--commons-order") == 0) {
            if (i + 1 >= argc) die("link-irx: --commons-order requires a value");
            has_cli_order = 1;
            cli_order = argv[++i];
        } else if (!end_opts && strncmp(a, "--commons-order=", 16) == 0) {
            has_cli_order = 1;
            cli_order = a + 16;
        } else {
            pos_args[pos_n++] = argv[i];
        }
    }
    if (pos_n < 3u) {
        free(pos_args);
        die("usage: build_tool link-irx [--small-common-limit N] [--commons-order <comma-or-file>] <spec.tsv> <out.irx> <obj_or_a>...");
    }
    IrxSpec sp;
    irx_parse_spec(pos_args[0], &sp);
    if (has_cli_small) sp.small_common_limit = cli_small;
    if (has_cli_order) irx_load_common_order_arg(&sp, cli_order);
    const char *out_path = pos_args[1];
    uint32_t base = sp.load_base;
    if ((base & 3u) != 0u) die("link-irx: load_base must be 4-byte aligned");
    uint32_t sec_align = sp.sec_align;

    /* 1. Parse all direct .o inputs, then resolve any optional .a archives. */
    IrxObj *objs = NULL;
    size_t obj_n = 0, obj_cap = 0;
    uint8_t **ar_bufs = NULL;
    size_t *ar_lens = NULL;
    size_t ar_n = 0, ar_cap = 0;

    for (size_t i = 2u; i < pos_n; i++) {
        size_t len = 0;
        uint8_t *buf = read_file_all(pos_args[i], &len);
        if (len >= 8u && memcmp(buf, "!<arch>\n", 8) == 0) {
            if (ar_n == ar_cap) {
                ar_cap = ar_cap ? (ar_cap * 2u) : 4u;
                ar_bufs = (uint8_t **)xrealloc(ar_bufs, ar_cap * sizeof(uint8_t *));
                ar_lens = (size_t *)xrealloc(ar_lens, ar_cap * sizeof(size_t));
            }
            ar_bufs[ar_n] = buf;
            ar_lens[ar_n] = len;
            ar_n++;
        } else {
            if (obj_n == obj_cap) {
                obj_cap = obj_cap ? (obj_cap * 2u) : 16u;
                objs = (IrxObj *)xrealloc(objs, obj_cap * sizeof(IrxObj));
            }
            irx_parse_obj(buf, len, &objs[obj_n++]);
        }
    }
    free(pos_args);
    size_t post_added = 0;
    for (size_t ai = 0; ai < ar_n; ai++) {
        irx_archive_collect_members(ar_bufs[ai], ar_lens[ai], &objs, &obj_n, &obj_cap, &post_added, &sp);
        free(ar_bufs[ai]);
    }
    free(ar_bufs);
    free(ar_lens);
    if (obj_n == 0u) die("link-irx: at least one input object is required");
    size_t post_count = sp.post_import_objects + post_added;
    if (post_count > obj_n) die("link-irx: post_import_objects exceeds object count");
    size_t pre_count = obj_n - post_count;

    /* 2. Concatenate sections into buckets. */
    IrxBuf text_buf, rodata_buf, data_buf, sdata_buf;
    ib_init(&text_buf);
    ib_init(&rodata_buf);
    ib_init(&data_buf);
    ib_init(&sdata_buf);
    uint32_t rodata_align = sec_align, data_align = sec_align, sdata_align = sec_align;
    uint32_t sbss_size = 0u, sbss_align = 1u;
    int has_input_sbss = 0;
    uint32_t bss_size = 0u, bss_align = sec_align;

    size_t export_prefix_len = 0;
    if (sp.exports_in_text && sp.exports_before_text && sp.exp_n > 0u) {
        SymMap txt_globs;
        sm_init(&txt_globs, 256u);
        for (size_t oi = 0; oi < obj_n; oi++) {
            const IrxObj *o = &objs[oi];
            for (size_t si = 1; si < o->sym_count; si++) {
                size_t so = si * 16u;
                uint8_t bind = (uint8_t)(o->symtab[so + 12] >> 4);
                uint16_t shx = rd_u16le(o->symtab + so + 14);
                if ((bind != 1u && bind != 2u) || shx == 0u || shx >= 0xff00u || shx >= o->shnum) continue;
                const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
                if (!nm || !nm[0]) continue;
                size_t ho = (size_t)o->shoff + (size_t)shx * 40u;
                const char *snm = elf_cstr(o->shstr, o->shstr_sz, rd_u32le(o->buf + ho));
                if (irx_classify_sec(snm, rd_u32le(o->buf + ho + 4), rd_u32le(o->buf + ho + 8), sp.separate_rodata) == IRX_B_TEXT) {
                    sm_upsert(&txt_globs, nm)->is_def = 1;
                }
            }
        }
        size_t cur = 0;
        int retonly_reserved = 0;
        for (size_t ei = 0; ei < sp.exp_n; ei++) {
            cur = irx_align_sz(cur, (size_t)sec_align);
            cur += 20u + (sp.exports[ei].fn_n + 1u) * 4u;
            if (!retonly_reserved && sp.has_retonly_symbol && sp.retonly_symbol[0]
                && !sm_find(&txt_globs, sp.retonly_symbol)) {
                for (size_t fi = 0; fi < sp.exports[ei].fn_n; fi++) {
                    if (strcmp(sp.exports[ei].fns[fi].symbol, sp.retonly_symbol) == 0) {
                        cur += 8u;
                        retonly_reserved = 1;
                        break;
                    }
                }
            }
        }
        sm_free(&txt_globs);
        export_prefix_len = cur;
        ib_resize_zero(&text_buf, export_prefix_len);
    }

    SymMap common_map;
    sm_init(&common_map, 256u);
    IrxCommon *commons = NULL;
    size_t com_n = 0, com_cap = 0;

    for (size_t oi = 0; oi < obj_n; oi++) {
        IrxObj *o = &objs[oi];
        for (uint16_t si = 0; si < o->shnum; si++) {
            size_t ho = (size_t)o->shoff + (size_t)si * 40u;
            uint32_t sh_type = rd_u32le(o->buf + ho + 4);
            uint32_t sh_flags = rd_u32le(o->buf + ho + 8);
            uint32_t sh_off = rd_u32le(o->buf + ho + 16);
            uint32_t sh_sz = rd_u32le(o->buf + ho + 20);
            uint32_t sh_al = rd_u32le(o->buf + ho + 32);
            if ((sh_flags & 2u) == 0u) continue;
            const char *snm = elf_cstr(o->shstr, o->shstr_sz, rd_u32le(o->buf + ho));
            if (sh_type == 0x70000006u || (snm && strcmp(snm, ".reginfo") == 0)) continue;
            if (sh_sz == 0u) {
                if (sp.separate_rodata && sh_type == 8u && snm
                    && (strcmp(snm, ".sbss") == 0 || strncmp(snm, ".sbss.", 6) == 0)) {
                    uint32_t al = sh_al ? sh_al : 1u;
                    if (al > sbss_align) sbss_align = al;
                    has_input_sbss = 1;
                }
                continue;
            }
            int bucket = irx_classify_sec(snm, sh_type, sh_flags, sp.separate_rodata);
            if (bucket == IRX_B_NONE) {
                fprintf(stderr, "error: link-irx: unsupported allocated section `%s`\n", snm ? snm : "");
                exit(1);
            }
            uint32_t al = sh_al ? sh_al : 1u;
            if (bucket == IRX_B_TEXT && oi >= pre_count) continue;
            uint32_t off_in_b = 0;
            if (bucket == IRX_B_TEXT) {
                size_t a = (al < 4u) ? 4u : (size_t)al;
                size_t off = irx_align_sz(text_buf.len, a);
                ib_resize_zero(&text_buf, off);
                if ((uint64_t)sh_off + (uint64_t)sh_sz > (uint64_t)o->len) die("link-irx: .text out of bounds");
                ib_push(&text_buf, o->buf + sh_off, (size_t)sh_sz);
                off_in_b = (uint32_t)off;
            } else if (bucket == IRX_B_RODATA) {
                if (al > rodata_align) rodata_align = al;
                size_t off = irx_align_sz(rodata_buf.len, (size_t)al);
                ib_resize_zero(&rodata_buf, off);
                if ((uint64_t)sh_off + (uint64_t)sh_sz > (uint64_t)o->len) die("link-irx: .rodata out of bounds");
                ib_push(&rodata_buf, o->buf + sh_off, (size_t)sh_sz);
                off_in_b = (uint32_t)off;
            } else if (bucket == IRX_B_DATA) {
                if (al > data_align) data_align = al;
                size_t off = irx_align_sz(data_buf.len, (size_t)al);
                ib_resize_zero(&data_buf, off);
                if ((uint64_t)sh_off + (uint64_t)sh_sz > (uint64_t)o->len) die("link-irx: .data out of bounds");
                ib_push(&data_buf, o->buf + sh_off, (size_t)sh_sz);
                off_in_b = (uint32_t)off;
            } else if (bucket == IRX_B_SDATA) {
                if (al > sdata_align) sdata_align = al;
                size_t off = irx_align_sz(sdata_buf.len, (size_t)al);
                ib_resize_zero(&sdata_buf, off);
                if ((uint64_t)sh_off + (uint64_t)sh_sz > (uint64_t)o->len) die("link-irx: .sdata out of bounds");
                ib_push(&sdata_buf, o->buf + sh_off, (size_t)sh_sz);
                off_in_b = (uint32_t)off;
            } else if (bucket == IRX_B_SBSS) {
                if (al > sbss_align) sbss_align = al;
                off_in_b = irx_align_u32(sbss_size, al);
                sbss_size = off_in_b + sh_sz;
            } else {
                if (al > bss_align) bss_align = al;
                off_in_b = irx_align_u32(bss_size, al);
                bss_size = off_in_b + sh_sz;
            }
            o->secs[si].placed = 1;
            o->secs[si].bucket = bucket;
            o->secs[si].off = off_in_b;
            o->secs[si].size = sh_sz;
        }
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            if (rd_u16le(o->symtab + so + 14) != 0xfff2u) continue;
            const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
            if (!nm || !nm[0]) continue;
            uint32_t sz = rd_u32le(o->symtab + so + 8);
            uint32_t al = rd_u32le(o->symtab + so + 4);
            if (al == 0u) al = 1u;
            SymRec *cr = sm_upsert(&common_map, nm);
            if (!cr->is_common) {
                cr->is_common = 1;
                cr->sz = sz;
                cr->al = al;
            } else {
                if (sz > cr->sz) cr->sz = sz;
                if (al > cr->al) cr->al = al;
            }
        }
    }

    uint32_t text_vaddr = base;
    IrxGMap globals;
    gm_init(&globals, 512u);

    /* Register pre-import .text global/weak symbols. */
    for (size_t oi = 0; oi < pre_count; oi++) {
        const IrxObj *o = &objs[oi];
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            uint8_t info = o->symtab[so + 12];
            uint8_t bind = (uint8_t)(info >> 4);
            uint8_t kind = (uint8_t)(info & 0x0fu);
            uint16_t shx = rd_u16le(o->symtab + so + 14);
            if ((bind != 1u && bind != 2u) || shx == 0u || shx >= 0xff00u || shx >= o->shnum) continue;
            if (!o->secs[shx].placed || o->secs[shx].bucket != IRX_B_TEXT) continue;
            const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
            if (!nm || !nm[0]) continue;
            uint32_t va = text_vaddr + o->secs[shx].off + rd_u32le(o->symtab + so + 4);
            gm_insert(&globals, nm, IRX_B_TEXT, va, rd_u32le(o->symtab + so + 8), kind, bind);
        }
    }

    /* 3a. Synthesize export tables in .text after pre-import code when !exports_before_text. */
    IrxRelList deferred_exp_relocs = {NULL, 0, 0};
    int has_first_exp = 0;
    uint32_t first_exp_vaddr = 0;
    const char *ret_sym = (sp.has_retonly_symbol && sp.retonly_symbol[0]) ? sp.retonly_symbol : NULL;

    if (sp.exports_in_text && !sp.exports_before_text) {
        for (size_t ei = 0; ei < sp.exp_n; ei++) {
            uint32_t tva = irx_synth_export(&sp.exports[ei], &globals, IRX_B_TEXT, &text_buf,
                                            text_vaddr, (size_t)sec_align, ret_sym, 1,
                                            &deferred_exp_relocs);
            if (!has_first_exp) {
                has_first_exp = 1;
                first_exp_vaddr = tva;
            }
        }
    }

    /* 3b. Synthesize import stub tables in .text. */
    SymMap imp_syms;
    sm_init(&imp_syms, 256u);
    for (size_t ii = 0; ii < sp.imp_n; ii++) {
        const IrxStubTable *req = &sp.imports[ii];
        if (req->fn_n == 0u) die("link-irx: empty import table");
        size_t talign = (ii == 0u && (sp.sony_elf_layout || (sp.exports_in_text && sp.exp_n > 0u)))
            ? (size_t)sec_align : 4u;
        size_t toff = irx_align_sz(text_buf.len, talign);
        ib_resize_zero(&text_buf, toff);
        ib_push_u32le(&text_buf, 0x41e00000u);
        ib_push_u32le(&text_buf, 0u);
        ib_push_u32le(&text_buf, (uint32_t)req->version | ((uint32_t)req->flags << 16));
        uint8_t name8[8];
        memset(name8, 0, sizeof(name8));
        memcpy(name8, req->library, strlen(req->library));
        ib_push(&text_buf, name8, 8u);
        for (size_t fi = 0; fi < req->fn_n; fi++) {
            uint32_t stub_va = base + (uint32_t)(toff + 20u + fi * 8u);
            ib_push_u32le(&text_buf, 0x03e00008u);
            ib_push_u32le(&text_buf, 0x24000000u | (uint32_t)req->fns[fi].ordinal);
            SymRec *sr = sm_upsert(&imp_syms, req->fns[fi].symbol);
            if (sr->is_def) {
                fprintf(stderr, "error: link-irx: duplicate import symbol `%s`\n", req->fns[fi].symbol);
                exit(1);
            }
            sr->is_def = 1;
            gm_insert(&globals, req->fns[fi].symbol, IRX_B_TEXT, stub_va, 8u, 2u, 1u);
        }
        ib_push_u32le(&text_buf, 0u);
        ib_push_u32le(&text_buf, 0u);
    }

    /* 3c. Place post-import objects' .text sections after import stub tables. */
    for (size_t oi = pre_count; oi < obj_n; oi++) {
        IrxObj *o = &objs[oi];
        for (uint16_t si = 0; si < o->shnum; si++) {
            size_t ho = (size_t)o->shoff + (size_t)si * 40u;
            uint32_t sh_type = rd_u32le(o->buf + ho + 4);
            uint32_t sh_flags = rd_u32le(o->buf + ho + 8);
            uint32_t sh_off = rd_u32le(o->buf + ho + 16);
            uint32_t sh_sz = rd_u32le(o->buf + ho + 20);
            uint32_t sh_al = rd_u32le(o->buf + ho + 32);
            if ((sh_flags & 2u) == 0u || sh_sz == 0u) continue;
            const char *snm = elf_cstr(o->shstr, o->shstr_sz, rd_u32le(o->buf + ho));
            if (sh_type == 0x70000006u || (snm && strcmp(snm, ".reginfo") == 0)) continue;
            if (irx_classify_sec(snm, sh_type, sh_flags, sp.separate_rodata) != IRX_B_TEXT) continue;
            uint32_t al = sh_al ? sh_al : 1u;
            size_t a = (al < 4u) ? 4u : (size_t)al;
            size_t off = irx_align_sz(text_buf.len, a);
            ib_resize_zero(&text_buf, off);
            if ((uint64_t)sh_off + (uint64_t)sh_sz > (uint64_t)o->len) die("link-irx: post-import .text out of bounds");
            ib_push(&text_buf, o->buf + sh_off, (size_t)sh_sz);
            o->secs[si].placed = 1;
            o->secs[si].bucket = IRX_B_TEXT;
            o->secs[si].off = (uint32_t)off;
            o->secs[si].size = sh_sz;
        }
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            uint8_t info = o->symtab[so + 12];
            uint8_t bind = (uint8_t)(info >> 4);
            uint8_t kind = (uint8_t)(info & 0x0fu);
            uint16_t shx = rd_u16le(o->symtab + so + 14);
            if ((bind != 1u && bind != 2u) || shx == 0u || shx >= 0xff00u || shx >= o->shnum) continue;
            if (!o->secs[shx].placed || o->secs[shx].bucket != IRX_B_TEXT) continue;
            const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
            if (!nm || !nm[0]) continue;
            uint32_t va = text_vaddr + o->secs[shx].off + rd_u32le(o->symtab + so + 4);
            gm_insert(&globals, nm, IRX_B_TEXT, va, rd_u32le(o->symtab + so + 8), kind, bind);
        }
    }

    /* 3d. Backfill .text+0 export prefix when exports_before_text is enabled. */
    if (sp.exports_in_text && sp.exports_before_text && sp.exp_n > 0u) {
        IrxBuf prefix_buf;
        ib_init(&prefix_buf);
        for (size_t ei = 0; ei < sp.exp_n; ei++) {
            uint32_t tva = irx_synth_export(&sp.exports[ei], &globals, IRX_B_TEXT, &prefix_buf,
                                            text_vaddr, (size_t)sec_align, ret_sym, 1,
                                            &deferred_exp_relocs);
            if (!has_first_exp) {
                has_first_exp = 1;
                first_exp_vaddr = tva;
            }
        }
        if (prefix_buf.len > export_prefix_len) die("link-irx: export prefix exceeded reserved space");
        memcpy(text_buf.data, prefix_buf.data, prefix_buf.len);
        ib_free(&prefix_buf);
    }

    uint32_t text_size = irx_align_u32((uint32_t)text_buf.len, sec_align);
    ib_resize_zero(&text_buf, (size_t)text_size);

    uint32_t cursor = text_vaddr + text_size;
    uint32_t rodata_vaddr = cursor;
    if (rodata_buf.len > 0u) {
        cursor = irx_align_u32(cursor, rodata_align);
        rodata_vaddr = cursor;
        uint32_t rsz = irx_align_u32((uint32_t)rodata_buf.len, sec_align);
        ib_resize_zero(&rodata_buf, (size_t)rsz);
        cursor = rodata_vaddr + rsz;
    }

    uint32_t data_vaddr = (data_buf.len > 0u || (!sp.exports_in_text && sp.exp_n > 0u))
        ? irx_align_u32(cursor, data_align) : cursor;

    IrxRelList data_relocs = {NULL, 0, 0};
    if (!sp.exports_in_text) {
        for (size_t ei = 0; ei < sp.exp_n; ei++) {
            uint32_t tva = irx_synth_export(&sp.exports[ei], &globals, IRX_B_DATA, &data_buf,
                                            data_vaddr, 4u, ret_sym, 0, &data_relocs);
            if (!has_first_exp) {
                has_first_exp = 1;
                first_exp_vaddr = tva;
            }
        }
    }

    uint32_t data_size = 0u;
    if (data_buf.len > 0u) {
        data_size = irx_align_u32((uint32_t)data_buf.len, sec_align);
        ib_resize_zero(&data_buf, (size_t)data_size);
        cursor = data_vaddr + data_size;
    }

    uint32_t sdata_vaddr = cursor;
    if (sdata_buf.len > 0u) {
        cursor = irx_align_u32(cursor, sdata_align);
        sdata_vaddr = cursor;
        uint32_t ssz = irx_align_u32((uint32_t)sdata_buf.len, sec_align);
        ib_resize_zero(&sdata_buf, (size_t)ssz);
        cursor = sdata_vaddr + ssz;
    }

    /* Allocate SHN_COMMON symbols: explicit commons_order first, then remaining alphabetically.
       Route symbols with size <= small_common_limit into .sbss when small_common_limit > 0. */
    SymMap defined_names;
    sm_init(&defined_names, 512u);
    for (size_t oi = 0; oi < obj_n; oi++) {
        const IrxObj *o = &objs[oi];
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            uint8_t bind = (uint8_t)(o->symtab[so + 12] >> 4);
            uint16_t shx = rd_u16le(o->symtab + so + 14);
            if ((bind == 1u || bind == 2u) && shx != 0u && shx < 0xff00u) {
                const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
                if (nm && nm[0]) sm_upsert(&defined_names, nm)->is_def = 1;
            }
        }
    }
    SymMap scheduled_commons;
    sm_init(&scheduled_commons, 256u);
    for (size_t i = 0; i < sp.com_order_n; i++) {
        const char *nm = sp.commons_order[i];
        SymRec *cr = sm_find(&common_map, nm);
        if (!cr || !cr->is_common) continue;
        if (sm_find(&defined_names, nm) || sm_find(&imp_syms, nm)) continue;
        if (sm_find(&scheduled_commons, nm)) continue;
        sm_upsert(&scheduled_commons, nm)->is_def = 1;
        if (com_n == com_cap) {
            com_cap = com_cap ? (com_cap * 2u) : 32u;
            commons = (IrxCommon *)xrealloc(commons, com_cap * sizeof(IrxCommon));
        }
        commons[com_n].name = xstrdup(nm);
        commons[com_n].size = cr->sz;
        commons[com_n].align = cr->al;
        com_n++;
    }
    size_t explicit_n = com_n;
    for (size_t i = 0; i < common_map.cap; i++) {
        if (!common_map.slots[i].name || !common_map.slots[i].is_common) continue;
        const char *nm = common_map.slots[i].name;
        if (sm_find(&defined_names, nm) || sm_find(&imp_syms, nm)) continue;
        if (sm_find(&scheduled_commons, nm)) continue;
        sm_upsert(&scheduled_commons, nm)->is_def = 1;
        if (com_n == com_cap) {
            com_cap = com_cap ? (com_cap * 2u) : 32u;
            commons = (IrxCommon *)xrealloc(commons, com_cap * sizeof(IrxCommon));
        }
        commons[com_n].name = xstrdup(nm);
        commons[com_n].size = common_map.slots[i].sz;
        commons[com_n].align = common_map.slots[i].al;
        com_n++;
    }
    if (com_n > explicit_n + 1u) {
        qsort(commons + explicit_n, com_n - explicit_n, sizeof(IrxCommon), irx_cmp_common);
    }
    sm_free(&scheduled_commons);

    uint32_t *com_offs = (uint32_t *)xmalloc((com_n ? com_n : 1u) * sizeof(uint32_t));
    int *com_buckets = (int *)xmalloc((com_n ? com_n : 1u) * sizeof(int));
    for (size_t i = 0; i < com_n; i++) {
        if (sp.small_common_limit > 0u && commons[i].size <= sp.small_common_limit) {
            uint32_t sa = (commons[i].align < 4u) ? 4u : commons[i].align;
            if (sa > sbss_align) sbss_align = sa;
            uint32_t off = irx_align_u32(sbss_size, commons[i].align);
            com_offs[i] = off;
            com_buckets[i] = IRX_B_SBSS;
            sbss_size = off + commons[i].size;
        } else {
            if (commons[i].align > bss_align) bss_align = commons[i].align;
            uint32_t off = irx_align_u32(bss_size, commons[i].align);
            com_offs[i] = off;
            com_buckets[i] = IRX_B_BSS;
            bss_size = off + commons[i].size;
        }
    }
    sm_free(&defined_names);
    sm_free(&common_map);
    sm_free(&imp_syms);

    int emit_empty_sbss = sp.separate_rodata && (has_input_sbss || sp.preserve_empty_sbss);
    uint32_t sbss_vaddr = cursor;
    if (sbss_size > 0u || emit_empty_sbss) {
        cursor = irx_align_u32(cursor, sbss_align);
        sbss_vaddr = cursor;
        cursor = sbss_vaddr + sbss_size;
    }
    uint32_t bss_vaddr = (bss_size > 0u || sp.sony_elf_layout)
        ? irx_align_u32(cursor, bss_align) : cursor;

    uint32_t bucket_bases[6] = {
        text_vaddr, rodata_vaddr, data_vaddr, sdata_vaddr, sbss_vaddr, bss_vaddr
    };

    /* Register all non-.text global/weak symbols + commons. */
    for (size_t oi = 0; oi < obj_n; oi++) {
        const IrxObj *o = &objs[oi];
        for (size_t si = 1; si < o->sym_count; si++) {
            size_t so = si * 16u;
            uint8_t info = o->symtab[so + 12];
            uint8_t bind = (uint8_t)(info >> 4);
            uint8_t kind = (uint8_t)(info & 0x0fu);
            uint16_t shx = rd_u16le(o->symtab + so + 14);
            if ((bind != 1u && bind != 2u) || shx == 0u || shx >= 0xff00u || shx >= o->shnum) continue;
            if (!o->secs[shx].placed || o->secs[shx].bucket == IRX_B_TEXT) continue;
            const char *nm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));
            if (!nm || !nm[0]) continue;
            uint32_t va = bucket_bases[o->secs[shx].bucket] + o->secs[shx].off + rd_u32le(o->symtab + so + 4);
            gm_insert(&globals, nm, o->secs[shx].bucket, va, rd_u32le(o->symtab + so + 8), kind, bind);
        }
    }
    for (size_t i = 0; i < com_n; i++) {
        int bk = com_buckets[i];
        gm_insert(&globals, commons[i].name, bk, bucket_bases[bk] + com_offs[i], commons[i].size, 1u, 1u);
        free(commons[i].name);
    }
    free(commons);
    free(com_offs);
    free(com_buckets);

    IrxGSym *entry_sym = gm_find(&globals, sp.entry_symbol);
    if (!entry_sym || entry_sym->bucket != IRX_B_TEXT || (entry_sym->vaddr & 3u) != 0u) {
        fprintf(stderr, "error: link-irx: entry symbol `%s` not found in .text\n", sp.entry_symbol);
        exit(1);
    }
    uint32_t entry_vaddr = entry_sym->vaddr;

    IrxGSym *gp_sym = gm_find(&globals, "_gp");
    uint32_t gp_vaddr;
    int gp_bucket;
    if (gp_sym) {
        gp_vaddr = gp_sym->vaddr;
        gp_bucket = gp_sym->bucket;
    } else if (sp.sony_gp_convention) {
        uint32_t anchor;
        if (sdata_buf.len > 0u) {
            anchor = sdata_vaddr;
            gp_bucket = IRX_B_SDATA;
        } else if (sbss_size > 0u) {
            anchor = sbss_vaddr;
            gp_bucket = IRX_B_SBSS;
        } else {
            anchor = bss_vaddr;
            gp_bucket = IRX_B_BSS;
        }
        gp_vaddr = anchor + 0x7ff0u;
    } else if (data_size > 0u || rodata_buf.len > 0u || sbss_size > 0u || bss_size > 0u) {
        gp_vaddr = data_vaddr + 0x7ff0u;
        gp_bucket = IRX_B_DATA;
    } else {
        gp_vaddr = text_vaddr + text_size;
        gp_bucket = IRX_B_TEXT;
    }
    if (!gp_sym) {
        gm_insert(&globals, "_gp", gp_bucket, gp_vaddr, 0u, 0u, 1u);
    }

    /* 5. Resolve and patch all input object relocations. */
    IrxRelList text_relocs = {NULL, 0, 0};
    IrxRelList rodata_relocs = {NULL, 0, 0};
    IrxRelList sdata_relocs = {NULL, 0, 0};

    for (size_t oi = 0; oi < obj_n; oi++) {
        const IrxObj *o = &objs[oi];
        for (uint16_t tgt_sec = 0; tgt_sec < o->shnum; tgt_sec++) {
            if (!o->secs[tgt_sec].placed) continue;
            int bucket = o->secs[tgt_sec].bucket;
            IrxBuf *bbuf = (bucket == IRX_B_TEXT) ? &text_buf
                : (bucket == IRX_B_RODATA) ? &rodata_buf
                : (bucket == IRX_B_DATA) ? &data_buf
                : (bucket == IRX_B_SDATA) ? &sdata_buf : NULL;
            IrxRelList *orel = (bucket == IRX_B_TEXT) ? &text_relocs
                : (bucket == IRX_B_RODATA) ? &rodata_relocs
                : (bucket == IRX_B_DATA) ? &data_relocs
                : (bucket == IRX_B_SDATA) ? &sdata_relocs : NULL;
            uint32_t bvaddr = bucket_bases[bucket];

            IrxPendingHi16 *pend = NULL;
            size_t pend_n = 0, pend_cap = 0;

            for (uint16_t rsec = 0; rsec < o->shnum; rsec++) {
                size_t rho = (size_t)o->shoff + (size_t)rsec * 40u;
                uint32_t rtype = rd_u32le(o->buf + rho + 4);
                uint32_t rinfo_sec = rd_u32le(o->buf + rho + 28);
                if ((rtype != 9u && rtype != 4u) || rinfo_sec != (uint32_t)tgt_sec) continue;
                if (!bbuf || !orel) die("link-irx: relocation targets NOBITS section");
                int is_rela = (rtype == 4u);
                uint32_t ent_sz = is_rela ? 12u : 8u;
                uint32_t roff = rd_u32le(o->buf + rho + 16);
                uint32_t rsz = rd_u32le(o->buf + rho + 20);
                if ((uint64_t)roff + (uint64_t)rsz > (uint64_t)o->len || (rsz % ent_sz) != 0u) {
                    die("link-irx: malformed relocation section");
                }
                for (uint32_t ro = 0; ro < rsz; ro += ent_sz) {
                    uint32_t r_offset = rd_u32le(o->buf + roff + ro);
                    uint32_t r_info = rd_u32le(o->buf + roff + ro + 4);
                    int32_t r_addend = is_rela ? (int32_t)rd_u32le(o->buf + roff + ro + 8) : 0;
                    uint8_t rk = (uint8_t)(r_info & 0xffu);
                    uint32_t rsym = r_info >> 8;
                    if (rk == 0u) continue;
                    if (r_offset >= o->secs[tgt_sec].size || (r_offset & 3u) != 0u
                        || (uint64_t)r_offset + 4u > (uint64_t)o->secs[tgt_sec].size) {
                        die("link-irx: relocation site out of bounds or unaligned");
                    }
                    if (rsym >= o->sym_count) die("link-irx: relocation symbol index out of range");

                    size_t site_in_b = (size_t)(o->secs[tgt_sec].off + r_offset);
                    uint32_t site_vaddr = bvaddr + (uint32_t)site_in_b;
                    size_t so = (size_t)rsym * 16u;
                    uint8_t sbind = (uint8_t)(o->symtab[so + 12] >> 4);
                    uint16_t sshx = rd_u16le(o->symtab + so + 14);
                    uint32_t sval = rd_u32le(o->symtab + so + 4);
                    const char *snm = elf_cstr(o->strtab, o->str_sz, rd_u32le(o->symtab + so));

                    uint32_t target_vaddr = 0;
                    if (sbind == 0u && sshx != 0u && sshx < 0xff00u) {
                        if (sshx >= o->shnum || !o->secs[sshx].placed) {
                            die("link-irx: local relocation targets unplaced section");
                        }
                        target_vaddr = bucket_bases[o->secs[sshx].bucket] + o->secs[sshx].off + sval;
                    } else {
                        IrxGSym *gs = snm ? gm_find(&globals, snm) : NULL;
                        if (!gs) {
                            fprintf(stderr, "error: link-irx: undefined symbol `%s` at 0x%x\n",
                                    snm ? snm : "", (unsigned)site_vaddr);
                            exit(1);
                        }
                        target_vaddr = gs->vaddr;
                    }

                    uint32_t old = rd_u32le(bbuf->data + site_in_b);
                    if (rk == 2u) {
                        int32_t addend = is_rela ? r_addend : (int32_t)old;
                        uint32_t val = target_vaddr + (uint32_t)addend;
                        wr_u32le(bbuf->data + site_in_b, val);
                        rl_push(orel, site_vaddr, 2u);
                    } else if (rk == 4u) {
                        int32_t addend = is_rela ? r_addend : (int32_t)((old & 0x03ffffffu) << 2);
                        uint32_t target = target_vaddr + (uint32_t)addend;
                        uint32_t major = old >> 26;
                        if (major != 2u && major != 3u) die("link-irx: R_MIPS_26 on non-jump word");
                        uint32_t delay_pc = site_vaddr + 4u;
                        if ((target & 3u) != 0u || (target & 0xf0000000u) != (delay_pc & 0xf0000000u)) {
                            die("link-irx: R_MIPS_26 target out of 256MB jump region");
                        }
                        wr_u32le(bbuf->data + site_in_b, (old & 0xfc000000u) | ((target >> 2) & 0x03ffffffu));
                        rl_push(orel, site_vaddr, 4u);
                    } else if (rk == 5u) {
                        if ((old >> 26) != 0x0fu) die("link-irx: R_MIPS_HI16 on non-lui instruction");
                        if (pend_n == pend_cap) {
                            pend_cap = pend_cap ? (pend_cap * 2u) : 16u;
                            pend = (IrxPendingHi16 *)xrealloc(pend, pend_cap * sizeof(IrxPendingHi16));
                        }
                        pend[pend_n].sym_idx = rsym;
                        pend[pend_n].hi_site = site_in_b;
                        pend[pend_n].hi_vaddr = site_vaddr;
                        pend[pend_n].has_explicit = is_rela;
                        pend[pend_n].explicit_addend = r_addend;
                        pend[pend_n].target_vaddr = target_vaddr;
                        pend_n++;
                    } else if (rk == 6u) {
                        int32_t lo_imm = irx_sext16(old);
                        size_t kept = 0;
                        int matched_any = 0;
                        uint32_t last_val = 0;
                        for (size_t pi = 0; pi < pend_n; pi++) {
                            if (pend[pi].sym_idx != rsym) {
                                pend[kept++] = pend[pi];
                                continue;
                            }
                            matched_any = 1;
                            uint32_t hi_old = rd_u32le(bbuf->data + pend[pi].hi_site);
                            int32_t addend;
                            if (pend[pi].has_explicit) addend = pend[pi].explicit_addend;
                            else if (is_rela) addend = r_addend;
                            else addend = (int32_t)((hi_old & 0xffffu) << 16) + lo_imm;
                            uint32_t val = pend[pi].target_vaddr + (uint32_t)addend;
                            uint16_t hi = (uint16_t)((val + 0x8000u) >> 16);
                            uint16_t lo = (uint16_t)(val & 0xffffu);
                            wr_u32le(bbuf->data + pend[pi].hi_site, (hi_old & 0xffff0000u) | (uint32_t)hi);
                            wr_u32le(bbuf->data + site_in_b, (old & 0xffff0000u) | (uint32_t)lo);
                            rl_push(orel, pend[pi].hi_vaddr, 5u);
                            last_val = val;
                        }
                        pend_n = kept;
                        if (!matched_any) die("link-irx: unpaired R_MIPS_LO16");
                        (void)last_val;
                        rl_push(orel, site_vaddr, 6u);
                    } else if (rk == 7u) {
                        int32_t addend = is_rela ? r_addend : irx_sext16(old);
                        int64_t disp = (int64_t)target_vaddr + (int64_t)addend - (int64_t)gp_vaddr;
                        if (disp < -32768 || disp > 32767) die("link-irx: R_MIPS_GPREL16 overflow");
                        uint16_t imm = (uint16_t)(int16_t)disp;
                        wr_u32le(bbuf->data + site_in_b, (old & 0xffff0000u) | (uint32_t)imm);
                        rl_push(orel, site_vaddr, 7u);
                    } else {
                        fprintf(stderr, "error: link-irx: unsupported relocation type %u\n", (unsigned)rk);
                        exit(1);
                    }
                }
            }
            if (pend_n != 0u) die("link-irx: unpaired R_MIPS_HI16");
            free(pend);
        }
    }

    /* Merge deferred .text export table relocations in exact VMA order. */
    if (deferred_exp_relocs.len > 0u) {
        size_t total = text_relocs.len + deferred_exp_relocs.len;
        IrxRelRec *merged = (IrxRelRec *)xmalloc(total * sizeof(IrxRelRec));
        if (sp.exports_before_text) {
            memcpy(merged, deferred_exp_relocs.items, deferred_exp_relocs.len * sizeof(IrxRelRec));
            if (text_relocs.len > 0u) {
                memcpy(merged + deferred_exp_relocs.len, text_relocs.items, text_relocs.len * sizeof(IrxRelRec));
            }
        } else if (post_count > 0u) {
            uint32_t split_va = deferred_exp_relocs.items[0].offset;
            size_t pos = text_relocs.len;
            for (size_t i = 0; i < text_relocs.len; i++) {
                if (text_relocs.items[i].offset >= split_va) {
                    pos = i;
                    break;
                }
            }
            if (pos > 0u) memcpy(merged, text_relocs.items, pos * sizeof(IrxRelRec));
            memcpy(merged + pos, deferred_exp_relocs.items, deferred_exp_relocs.len * sizeof(IrxRelRec));
            if (pos < text_relocs.len) {
                memcpy(merged + pos + deferred_exp_relocs.len, text_relocs.items + pos,
                       (text_relocs.len - pos) * sizeof(IrxRelRec));
            }
        } else {
            if (text_relocs.len > 0u) memcpy(merged, text_relocs.items, text_relocs.len * sizeof(IrxRelRec));
            memcpy(merged + text_relocs.len, deferred_exp_relocs.items, deferred_exp_relocs.len * sizeof(IrxRelRec));
        }
        free(text_relocs.items);
        text_relocs.items = merged;
        text_relocs.len = total;
        text_relocs.cap = total;
    }
    free(deferred_exp_relocs.items);

    /* 6. Encode .iopmod. */
    uint32_t moduleinfo_vaddr;
    if (sp.has_module_info_symbol && sp.module_info_symbol[0]) {
        IrxGSym *ms = gm_find(&globals, sp.module_info_symbol);
        if (ms) moduleinfo_vaddr = ms->vaddr;
        else moduleinfo_vaddr = sp.sony_elf_layout ? 0xffffffffu : (has_first_exp ? first_exp_vaddr : 0u);
    } else if (sp.sony_elf_layout) {
        moduleinfo_vaddr = 0xffffffffu;
    } else {
        moduleinfo_vaddr = has_first_exp ? first_exp_vaddr : 0u;
    }

    uint32_t iopmod_data_size;
    if (sp.separate_rodata) {
        uint32_t init_end = (sdata_buf.len > 0u) ? (sdata_vaddr + (uint32_t)sdata_buf.len)
            : (data_size > 0u) ? (data_vaddr + data_size)
            : (rodata_buf.len > 0u) ? (rodata_vaddr + (uint32_t)rodata_buf.len)
            : (text_vaddr + text_size);
        uint32_t text_end = text_vaddr + text_size;
        iopmod_data_size = (init_end >= text_end) ? (init_end - text_end) : 0u;
    } else {
        iopmod_data_size = data_size;
    }
    uint32_t iopmod_bss_size;
    if (sbss_size == 0u && bss_size == 0u) {
        iopmod_bss_size = 0u;
    } else {
        uint32_t nobits_start = (sbss_size > 0u) ? sbss_vaddr : bss_vaddr;
        uint32_t nobits_end = (bss_size > 0u) ? (bss_vaddr + bss_size) : (sbss_vaddr + sbss_size);
        iopmod_bss_size = nobits_end - nobits_start;
    }

    IrxBuf iopmod;
    ib_init(&iopmod);
    ib_push_u32le(&iopmod, moduleinfo_vaddr);
    ib_push_u32le(&iopmod, entry_vaddr);
    ib_push_u32le(&iopmod, gp_vaddr);
    ib_push_u32le(&iopmod, text_size);
    ib_push_u32le(&iopmod, iopmod_data_size);
    ib_push_u32le(&iopmod, iopmod_bss_size);
    ib_push_u16le(&iopmod, sp.module_version);
    ib_push(&iopmod, sp.module_name, strlen(sp.module_name) + 1u);
    if (!sp.sony_elf_layout) {
        ib_resize_zero(&iopmod, irx_align_sz(iopmod.len, 4u));
    }

    /* 7. Emit ET_MIPS_IOP ELF32 container. */
    IrxBuf out;
    ib_init(&out);
    ib_resize_zero(&out, 52u + 64u);

    uint32_t iopmod_off;
    if (sp.sony_elf_layout) {
        iopmod_off = (uint32_t)out.len;
    } else {
        iopmod_off = (uint32_t)irx_align_sz(out.len, 4u);
        ib_resize_zero(&out, (size_t)iopmod_off);
    }
    ib_push(&out, iopmod.data, iopmod.len);

    uint32_t load_off = (uint32_t)irx_align_sz(out.len, (size_t)sec_align);
    ib_resize_zero(&out, (size_t)load_off);
    ib_push(&out, text_buf.data, text_buf.len);

    uint32_t rodata_off = load_off + (rodata_vaddr - text_vaddr);
    if (rodata_buf.len > 0u) {
        ib_resize_zero(&out, (size_t)rodata_off);
        ib_push(&out, rodata_buf.data, rodata_buf.len);
    }
    uint32_t data_off = load_off + (data_vaddr - text_vaddr);
    if (data_buf.len > 0u) {
        ib_resize_zero(&out, (size_t)data_off);
        ib_push(&out, data_buf.data, data_buf.len);
    }
    uint32_t sdata_off = load_off + (sdata_vaddr - text_vaddr);
    if (sdata_buf.len > 0u) {
        ib_resize_zero(&out, (size_t)sdata_off);
        ib_push(&out, sdata_buf.data, sdata_buf.len);
    }

    uint32_t load_filesz = (uint32_t)out.len - load_off;
    uint32_t nobits_off = load_off + load_filesz;
    uint32_t bss_end = bss_vaddr + bss_size;
    uint32_t load_memsz = bss_end - text_vaddr;
    if (load_memsz < load_filesz) load_memsz = load_filesz;

    int has_rel_text = (text_relocs.len > 0u);
    int has_rodata = (rodata_buf.len > 0u);
    int has_rel_rodata = (has_rodata && rodata_relocs.len > 0u);
    int has_data = (data_buf.len > 0u);
    int has_rel_data = (has_data && data_relocs.len > 0u);
    int has_sdata = (sdata_buf.len > 0u);
    int has_rel_sdata = (has_sdata && sdata_relocs.len > 0u);
    int has_sbss = (sbss_size > 0u || emit_empty_sbss);
    int has_bss = sp.sony_elf_layout ? 1 : (bss_size > 0u);

    IrxShdr shdrs[20];
    size_t shnum = 0;
    uint16_t shstrtab_shndx = 0;
    uint32_t shoff = 0;

    if (sp.sony_elf_layout) {
        uint32_t next_idx = 3u;
        uint32_t text_shndx = 2u;
        uint32_t rodata_shndx = 0u, data_shndx = 0u, sdata_shndx = 0u;
        if (has_rel_text) next_idx++;
        if (has_rodata) rodata_shndx = next_idx++;
        if (has_rel_rodata) next_idx++;
        if (has_data) data_shndx = next_idx++;
        if (has_rel_data) next_idx++;
        if (has_sdata) sdata_shndx = next_idx++;
        if (has_rel_sdata) next_idx++;
        if (has_sbss) next_idx++;
        next_idx++; /* .bss */
        shstrtab_shndx = (uint16_t)next_idx;
        uint32_t symtab_shndx = (uint32_t)shstrtab_shndx + 1u;
        uint32_t strtab_shndx = symtab_shndx + 1u;
        size_t want_shnum = (size_t)strtab_shndx + 1u;

        IrxBuf shstr;
        ib_init(&shstr);
        ib_push_u8(&shstr, 0u);
        uint32_t nm_iopmod = irx_add_str(&shstr, ".iopmod");
        uint32_t nm_text = irx_add_str(&shstr, ".text");
        uint32_t nm_rtext = has_rel_text ? irx_add_str(&shstr, ".rel.text") : 0u;
        uint32_t nm_rodata = has_rodata ? irx_add_str(&shstr, ".rodata") : 0u;
        uint32_t nm_rrodata = has_rel_rodata ? irx_add_str(&shstr, ".rel.rodata") : 0u;
        uint32_t nm_data = has_data ? irx_add_str(&shstr, ".data") : 0u;
        uint32_t nm_rdata = has_rel_data ? irx_add_str(&shstr, ".rel.data") : 0u;
        uint32_t nm_sdata = has_sdata ? irx_add_str(&shstr, ".sdata") : 0u;
        uint32_t nm_rsdata = has_rel_sdata ? irx_add_str(&shstr, ".rel.sdata") : 0u;
        uint32_t nm_sbss = has_sbss ? irx_add_str(&shstr, ".sbss") : 0u;
        uint32_t nm_bss = irx_add_str(&shstr, ".bss");
        uint32_t nm_shstr = irx_add_str(&shstr, ".shstrtab");
        uint32_t nm_symtab = irx_add_str(&shstr, ".symtab");
        uint32_t nm_strtab = irx_add_str(&shstr, ".strtab");

        uint32_t shstr_off = (uint32_t)out.len;
        ib_push(&out, shstr.data, shstr.len);
        shoff = (uint32_t)irx_align_sz(out.len, 4u);
        ib_resize_zero(&out, (size_t)shoff + want_shnum * 40u);

        uint32_t rt_off = 0, rt_sz = 0, rr_off = 0, rr_sz = 0, rd_off = 0, rd_sz = 0, rs_off = 0, rs_sz = 0;
        if (has_rel_text) irx_write_rel_sec(&out, &text_relocs, &rt_off, &rt_sz);
        if (has_rel_rodata) irx_write_rel_sec(&out, &rodata_relocs, &rr_off, &rr_sz);
        if (has_rel_data) irx_write_rel_sec(&out, &data_relocs, &rd_off, &rd_sz);
        if (has_rel_sdata) irx_write_rel_sec(&out, &sdata_relocs, &rs_off, &rs_sz);

        uint32_t symtab_off = (uint32_t)irx_align_sz(out.len, 4u);
        ib_resize_zero(&out, (size_t)symtab_off + 16u);
        uint32_t strtab_off = (uint32_t)out.len;
        ib_push_u8(&out, 0u);

        shdrs[shnum++] = (IrxShdr){0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        shdrs[shnum++] = (IrxShdr){nm_iopmod, 0x70000080u, 0u, 0u, iopmod_off, (uint32_t)iopmod.len, 0u, 0u, 4u, 0u};
        shdrs[shnum++] = (IrxShdr){nm_text, 1u, 6u, text_vaddr, load_off, (uint32_t)text_buf.len, 0u, 0u, sec_align, 0u};
        if (has_rel_text) shdrs[shnum++] = (IrxShdr){nm_rtext, 9u, 0u, 0u, rt_off, rt_sz, symtab_shndx, text_shndx, 4u, 8u};
        if (has_rodata) shdrs[shnum++] = (IrxShdr){nm_rodata, 1u, 2u, rodata_vaddr, rodata_off, (uint32_t)rodata_buf.len, 0u, 0u, rodata_align, 0u};
        if (has_rel_rodata) shdrs[shnum++] = (IrxShdr){nm_rrodata, 9u, 0u, 0u, rr_off, rr_sz, symtab_shndx, rodata_shndx, 4u, 8u};
        if (has_data) shdrs[shnum++] = (IrxShdr){nm_data, 1u, 3u, data_vaddr, data_off, (uint32_t)data_buf.len, 0u, 0u, data_align, 0u};
        if (has_rel_data) shdrs[shnum++] = (IrxShdr){nm_rdata, 9u, 0u, 0u, rd_off, rd_sz, symtab_shndx, data_shndx, 4u, 8u};
        if (has_sdata) shdrs[shnum++] = (IrxShdr){nm_sdata, 1u, 0x10000003u, sdata_vaddr, sdata_off, (uint32_t)sdata_buf.len, 0u, 0u, sdata_align, 0u};
        if (has_rel_sdata) shdrs[shnum++] = (IrxShdr){nm_rsdata, 9u, 0u, 0u, rs_off, rs_sz, symtab_shndx, sdata_shndx, 4u, 8u};
        if (has_sbss) shdrs[shnum++] = (IrxShdr){nm_sbss, 8u, 0x10000003u, sbss_vaddr, nobits_off, sbss_size, 0u, 0u, sbss_align, 0u};
        shdrs[shnum++] = (IrxShdr){nm_bss, 8u, 3u, bss_vaddr, nobits_off, bss_size, 0u, 0u, bss_align, 0u};
        shdrs[shnum++] = (IrxShdr){nm_shstr, 3u, 0u, 0u, shstr_off, (uint32_t)shstr.len, 0u, 0u, 1u, 0u};
        shdrs[shnum++] = (IrxShdr){nm_symtab, 2u, 0u, 0u, symtab_off, 16u, strtab_shndx, 1u, 4u, 16u};
        shdrs[shnum++] = (IrxShdr){nm_strtab, 3u, 0u, 0u, strtab_off, 1u, 0u, 0u, 1u, 0u};

        IrxBuf shb;
        ib_init(&shb);
        for (size_t i = 0; i < shnum; i++) irx_write_shdr(&shb, &shdrs[i]);
        memcpy(out.data + shoff, shb.data, shb.len);
        ib_free(&shb);
        ib_free(&shstr);

        irx_write_ehdr(out.data, entry_vaddr, 52u, shoff, 2u, (uint16_t)shnum, shstrtab_shndx);
        uint32_t iopmod_pfilesz = ((uint32_t)iopmod.len < 28u) ? 28u : (uint32_t)iopmod.len;
        irx_write_phdr(out.data, 52u, 0x70000080u, iopmod_off, 0u, 0u, iopmod_pfilesz, 0u, 4u, 4u);
        irx_write_phdr(out.data, 84u, 1u, load_off, text_vaddr, text_vaddr, load_filesz, load_memsz, 7u, sec_align);
    } else {
        uint32_t text_shndx = 2u, next_idx = 3u;
        uint32_t rodata_shndx = has_rodata ? next_idx++ : 0u;
        uint32_t data_shndx = has_data ? next_idx++ : 0u;
        uint32_t sdata_shndx = has_sdata ? next_idx++ : 0u;
        uint32_t sbss_shndx = has_sbss ? next_idx++ : 0u;
        uint32_t bss_shndx = has_bss ? next_idx++ : 0u;
        if (has_rel_text) next_idx++;
        if (has_rel_rodata) next_idx++;
        if (has_rel_data) next_idx++;
        if (has_rel_sdata) next_idx++;
        uint32_t symtab_shndx = next_idx;
        uint32_t strtab_shndx = symtab_shndx + 1u;
        shstrtab_shndx = (uint16_t)(strtab_shndx + 1u);

        uint32_t rt_off = 0, rt_sz = 0, rr_off = 0, rr_sz = 0, rd_off = 0, rd_sz = 0, rs_off = 0, rs_sz = 0;
        if (has_rel_text) irx_write_rel_sec(&out, &text_relocs, &rt_off, &rt_sz);
        if (has_rel_rodata) irx_write_rel_sec(&out, &rodata_relocs, &rr_off, &rr_sz);
        if (has_rel_data) irx_write_rel_sec(&out, &data_relocs, &rd_off, &rd_sz);
        if (has_rel_sdata) irx_write_rel_sec(&out, &sdata_relocs, &rs_off, &rs_sz);

        const IrxGSym **gs_sorted = (const IrxGSym **)xmalloc((globals.count ? globals.count : 1u) * sizeof(IrxGSym *));
        size_t gsn = 0;
        for (size_t i = 0; i < globals.cap; i++) {
            if (globals.slots[i].name) gs_sorted[gsn++] = &globals.slots[i];
        }
        if (gsn > 1u) qsort(gs_sorted, gsn, sizeof(IrxGSym *), irx_cmp_gsym_ptr);

        IrxBuf strtab, symtab;
        ib_init(&strtab);
        ib_init(&symtab);
        ib_push_u8(&strtab, 0u);
        ib_resize_zero(&symtab, 16u);
        for (size_t i = 0; i < gsn; i++) {
            const IrxGSym *gs = gs_sorted[i];
            uint32_t st_name = irx_add_str(&strtab, gs->name);
            uint16_t st_shndx = (uint16_t)text_shndx;
            if (gs->bucket == IRX_B_RODATA && rodata_shndx) st_shndx = (uint16_t)rodata_shndx;
            else if (gs->bucket == IRX_B_DATA && data_shndx) st_shndx = (uint16_t)data_shndx;
            else if (gs->bucket == IRX_B_SDATA && sdata_shndx) st_shndx = (uint16_t)sdata_shndx;
            else if (gs->bucket == IRX_B_SBSS && sbss_shndx) st_shndx = (uint16_t)sbss_shndx;
            else if (gs->bucket == IRX_B_BSS && bss_shndx) st_shndx = (uint16_t)bss_shndx;
            ib_push_u32le(&symtab, st_name);
            ib_push_u32le(&symtab, gs->vaddr);
            ib_push_u32le(&symtab, gs->size);
            ib_push_u8(&symtab, (uint8_t)((gs->bind << 4) | (gs->kind & 0x0fu)));
            ib_push_u8(&symtab, 0u);
            ib_push_u16le(&symtab, st_shndx);
        }
        free(gs_sorted);

        uint32_t symtab_off = (uint32_t)irx_align_sz(out.len, 4u);
        ib_resize_zero(&out, (size_t)symtab_off);
        ib_push(&out, symtab.data, symtab.len);
        uint32_t strtab_off = (uint32_t)out.len;
        ib_push(&out, strtab.data, strtab.len);

        IrxBuf shstr;
        ib_init(&shstr);
        ib_push_u8(&shstr, 0u);
        shdrs[shnum++] = (IrxShdr){0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".iopmod"), 0x70000080u, 0u, 0u, iopmod_off, (uint32_t)iopmod.len, 0u, 0u, 4u, 0u};
        shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".text"), 1u, 6u, text_vaddr, load_off, (uint32_t)text_buf.len, 0u, 0u, sec_align, 0u};
        if (has_rodata) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".rodata"), 1u, 2u, rodata_vaddr, rodata_off, (uint32_t)rodata_buf.len, 0u, 0u, rodata_align, 0u};
        if (has_data) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".data"), 1u, 3u, data_vaddr, data_off, (uint32_t)data_buf.len, 0u, 0u, data_align, 0u};
        if (has_sdata) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".sdata"), 1u, 0x10000003u, sdata_vaddr, sdata_off, (uint32_t)sdata_buf.len, 0u, 0u, sdata_align, 0u};
        if (has_sbss) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".sbss"), 8u, 0x10000003u, sbss_vaddr, nobits_off, sbss_size, 0u, 0u, sbss_align, 0u};
        if (has_bss) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".bss"), 8u, 3u, bss_vaddr, nobits_off, bss_size, 0u, 0u, bss_align, 0u};
        if (has_rel_text) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".rel.text"), 9u, 0u, 0u, rt_off, rt_sz, symtab_shndx, text_shndx, 4u, 8u};
        if (has_rel_rodata) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".rel.rodata"), 9u, 0u, 0u, rr_off, rr_sz, symtab_shndx, rodata_shndx, 4u, 8u};
        if (has_rel_data) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".rel.data"), 9u, 0u, 0u, rd_off, rd_sz, symtab_shndx, data_shndx, 4u, 8u};
        if (has_rel_sdata) shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".rel.sdata"), 9u, 0u, 0u, rs_off, rs_sz, symtab_shndx, sdata_shndx, 4u, 8u};
        shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".symtab"), 2u, 0u, 0u, symtab_off, (uint32_t)symtab.len, strtab_shndx, 1u, 4u, 16u};
        shdrs[shnum++] = (IrxShdr){irx_add_str(&shstr, ".strtab"), 3u, 0u, 0u, strtab_off, (uint32_t)strtab.len, 0u, 0u, 1u, 0u};
        uint32_t nm_shstr = irx_add_str(&shstr, ".shstrtab");
        uint32_t shstr_off = (uint32_t)out.len;
        ib_push(&out, shstr.data, shstr.len);
        shdrs[shnum++] = (IrxShdr){nm_shstr, 3u, 0u, 0u, shstr_off, (uint32_t)shstr.len, 0u, 0u, 1u, 0u};

        shoff = (uint32_t)irx_align_sz(out.len, 4u);
        ib_resize_zero(&out, (size_t)shoff);
        for (size_t i = 0; i < shnum; i++) irx_write_shdr(&out, &shdrs[i]);

        irx_write_ehdr(out.data, entry_vaddr, 52u, shoff, 2u, (uint16_t)shnum, shstrtab_shndx);
        irx_write_phdr(out.data, 52u, 0x70000080u, iopmod_off, 0u, 0u, (uint32_t)iopmod.len, (uint32_t)iopmod.len, 4u, 4u);
        irx_write_phdr(out.data, 84u, 1u, load_off, text_vaddr, text_vaddr, load_filesz, load_memsz, 7u, sec_align);
        ib_free(&symtab);
        ib_free(&strtab);
        ib_free(&shstr);
    }

    write_file_all(out_path, out.data, out.len);

    ib_free(&out);
    ib_free(&iopmod);
    ib_free(&text_buf);
    ib_free(&rodata_buf);
    ib_free(&data_buf);
    ib_free(&sdata_buf);
    free(text_relocs.items);
    free(rodata_relocs.items);
    free(data_relocs.items);
    free(sdata_relocs.items);
    gm_free(&globals);
    for (size_t oi = 0; oi < obj_n; oi++) {
        free(objs[oi].secs);
        free(objs[oi].buf);
    }
    free(objs);
    irx_free_spec(&sp);
    return 0;
}

int main(int argc, char **argv) {
    (void)wr_u16le;
    if (argc < 2) die("usage: build_tool <subcommand> [args...]");
    if (strcmp(argv[1], "is-linux-i386") == 0) {
        if (argc != 3) die("usage: build_tool is-linux-i386 <path>");
        return cmd_is_linux_i386(argv[2]);
    }
    if (strcmp(argv[1], "asset-offset") == 0) return cmd_asset_offset(argc, argv);
    if (strcmp(argv[1], "extract-asset") == 0) return cmd_extract_asset(argc, argv);
    if (strcmp(argv[1], "omit-eh") == 0) return cmd_omit_eh(argc, argv);
    if (strcmp(argv[1], "emit-commons-asm") == 0) return cmd_emit_commons_asm(argc, argv);
    if (strcmp(argv[1], "prep-cxx-ii") == 0) {
        if (argc != 3) die("usage: build_tool prep-cxx-ii <file>");
        return cmd_prep_cxx_ii(argv[2]);
    }
    if (strcmp(argv[1], "prep-ee-asm") == 0) return cmd_prep_ee_asm(argc, argv);
    if (strcmp(argv[1], "prep-gcc-asm") == 0) {
        if (argc != 3) die("usage: build_tool prep-gcc-asm <file>");
        return cmd_prep_gcc_asm(argv[2]);
    }
    if (strcmp(argv[1], "vu-include") == 0) return cmd_vu_include(argc, argv);
    if (strcmp(argv[1], "vu-obj-s") == 0) return cmd_vu_obj_s(argc, argv);
    if (strcmp(argv[1], "link-irx") == 0) return cmd_link_irx(argc, argv);
    int r = build_tool_common_dispatch(argc, argv);
    if (r >= 0) return r;
    fprintf(stderr, "error: unknown subcommand: %s\n", argv[1]);
    return 2;
}
