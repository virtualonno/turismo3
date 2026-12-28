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
    int r = build_tool_common_dispatch(argc, argv);
    if (r >= 0) return r;
    fprintf(stderr, "error: unknown subcommand: %s\n", argv[1]);
    return 2;
}
