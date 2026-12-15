/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * For whatever reason, AI models haven't figured out that code 
 * comments are meant for the entire project, not just the task
 * they were told to do.
 */

#include "mini_openssl.h"
#include "bn_kernels.h"
#include "cpu_features.h"

#include <stdlib.h>
#include <string.h>

typedef void (*umskt_mont_mul_fn)(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw);
typedef void (*umskt_bn_mul_limbs_fn)(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn);

static umskt_mont_mul_fn g_mont_mul = umskt_mont_mul_scalar;
#if UMSKT_NATIVE_MUL128
static umskt_bn_mul_limbs_fn g_bn_mul_limbs = umskt_bn_mul_limbs_mul64;
#else
static umskt_bn_mul_limbs_fn g_bn_mul_limbs = umskt_bn_mul_limbs_scalar;
#endif
static int g_bn_dispatch_ready = 0;

/**
 * Select the fastest Montgomery and limb kernels for this processor.
 *
 * The order of preference is AVX2, then SSE2, then portable C. On 64-bit
 * processors (UMSKT_NATIVE_MUL128) the limb multiplication always uses the
 * 64-bit kernel: umskt_bench shows that it is about 2 times faster than
 * the AVX2 and scalar kernels, which have the same speed.
 * The function does nothing on the second and later calls.
 */
void umskt_bn_dispatch_init(void) {
    if (g_bn_dispatch_ready) {
        return;
    }
    umskt_cpu_init();
#if defined(UMSKT_HAVE_AVX2_KERNELS)
    if (umskt_cpu_has_avx2()) {
        g_mont_mul = umskt_mont_mul_avx2;
#if !UMSKT_NATIVE_MUL128
        g_bn_mul_limbs = umskt_bn_mul_limbs_avx2;
#endif
    } else
#endif
#if defined(UMSKT_HAVE_SSE2_KERNELS)
    if (umskt_cpu_has_sse2()) {
        g_mont_mul = umskt_mont_mul_sse2;
        g_bn_mul_limbs = umskt_bn_mul_limbs_sse2;
    } else
#endif
    {
        (void)0;
    }
    g_bn_dispatch_ready = 1;
}

/** Make sure that the kernel pointers are set before the first use. */
static void bn_dispatch_ensure(void) {
    if (!g_bn_dispatch_ready) {
        umskt_bn_dispatch_init();
    }
}

struct bignum_st {
    uint32_t *d;
    int top;
    int dmax;
    int neg;
};

struct bn_ctx_st {
    int unused;
};

/**
 * Make the limb buffer of a number large enough for a given limb count.
 *
 * The buffer size doubles until it is large enough. New limbs are set to 0.
 * The value of the number does not change.
 *
 * @param a The number.
 * @param words The minimum number of 32-bit limbs.
 * @return 1 on success, 0 if memory allocation fails.
 */
static int bn_wexpand(BIGNUM *a, int words) {
    int next;
    uint32_t *grown;
    if (words <= a->dmax) {
        return 1;
    }
    next = a->dmax > 0 ? a->dmax : 4;
    while (next < words) {
        next *= 2;
    }
    grown = (uint32_t *)realloc(a->d, (size_t)next * sizeof(uint32_t));
    if (!grown) {
        return 0;
    }
    memset(grown + a->dmax, 0, (size_t)(next - a->dmax) * sizeof(uint32_t));
    a->d = grown;
    a->dmax = next;
    return 1;
}

/**
 * Remove the zero limbs at the top of a number.
 *
 * If the value becomes 0, the sign is set to positive.
 *
 * @param a The number to normalize.
 */
static void bn_fix_top(BIGNUM *a) {
    while (a->top > 0 && a->d[a->top - 1] == 0) {
        a->top--;
    }
    if (a->top == 0) {
        a->neg = 0;
    }
}

BIGNUM *BN_new(void) {
    BIGNUM *a = (BIGNUM *)malloc(sizeof(BIGNUM));
    if (!a) {
        return NULL;
    }
    a->d = (uint32_t *)calloc(4, sizeof(uint32_t));
    if (!a->d) {
        free(a);
        return NULL;
    }
    a->dmax = 4;
    a->top = 0;
    a->neg = 0;
    return a;
}

void BN_free(BIGNUM *a) {
    if (!a) {
        return;
    }
    free(a->d);
    free(a);
}

BIGNUM *BN_dup(const BIGNUM *a) {
    BIGNUM *r = BN_new();
    if (!r) {
        return NULL;
    }
    if (!BN_copy(r, a)) {
        BN_free(r);
        return NULL;
    }
    return r;
}

int BN_zero(BIGNUM *a) {
    a->top = 0;
    a->neg = 0;
    return 1;
}

int BN_is_zero(const BIGNUM *a) {
    return a->top == 0;
}

int BN_set_word(BIGNUM *a, BN_ULONG w) {
    if (w == 0) {
        return BN_zero(a);
    }
    if (!bn_wexpand(a, 1)) {
        return 0;
    }
    a->d[0] = w;
    a->top = 1;
    a->neg = 0;
    return 1;
}

int BN_copy(BIGNUM *to, const BIGNUM *from) {
    int i;
    if (to == from) {
        return 1;
    }
    if (!bn_wexpand(to, from->top > 0 ? from->top : 1)) {
        return 0;
    }
    for (i = 0; i < from->top; i++) {
        to->d[i] = from->d[i];
    }
    to->top = from->top;
    to->neg = from->neg;
    return 1;
}

int BN_ucmp(const BIGNUM *a, const BIGNUM *b) {
    int i;
    if (a->top != b->top) {
        return a->top > b->top ? 1 : -1;
    }
    for (i = a->top - 1; i >= 0; i--) {
        if (a->d[i] != b->d[i]) {
            return a->d[i] > b->d[i] ? 1 : -1;
        }
    }
    return 0;
}

int BN_is_odd(const BIGNUM *a) {
    return a->top > 0 && (a->d[0] & 1u);
}

int BN_num_bits(const BIGNUM *a) {
    uint32_t word;
    int bits;
    if (a->top == 0) {
        return 0;
    }
    word = a->d[a->top - 1];
    bits = (a->top - 1) * 32;
    while (word) {
        bits++;
        word >>= 1;
    }
    return bits;
}

int BN_num_bytes(const BIGNUM *a) {
    return (BN_num_bits(a) + 7) / 8;
}

int BN_set_bit(BIGNUM *a, int n) {
    int word = n / 32;
    int bit = n % 32;
    int i;
    if (n < 0) {
        return 0;
    }
    if (!bn_wexpand(a, word + 1)) {
        return 0;
    }
    for (i = a->top; i <= word; i++) {
        a->d[i] = 0;
    }
    if (a->top <= word) {
        a->top = word + 1;
    }
    a->d[word] |= 1u << bit;
    return 1;
}

int BN_is_bit_set(const BIGNUM *a, int n) {
    int word = n / 32;
    if (n < 0 || word >= a->top) {
        return 0;
    }
    return (a->d[word] >> (n % 32)) & 1;
}

int BN_mask_bits(BIGNUM *a, int n) {
    int words;
    int bits;
    if (n < 0) {
        return 0;
    }
    if (n == 0) {
        return BN_zero(a);
    }
    words = n / 32;
    bits = n % 32;
    if (words >= a->top) {
        return 1;
    }
    if (bits == 0) {
        a->top = words;
    } else {
        a->d[words] &= (1u << bits) - 1u;
        a->top = words + 1;
    }
    bn_fix_top(a);
    return 1;
}

/**
 * Shift the magnitude of a number to the left: r = a << n.
 *
 * @param r Receives the result. r can be a.
 * @param a The number to shift.
 * @param n The number of bits. It must be 0 or more.
 * @return 1 on success, 0 if memory allocation fails.
 */
static int bn_lshift_raw(BIGNUM *r, const BIGNUM *a, int n) {
    int words;
    int bits;
    int i;
    uint32_t carry;
    if (a->top == 0 || n == 0) {
        return BN_copy(r, a);
    }
    words = n / 32;
    bits = n % 32;
    if (!bn_wexpand(r, a->top + words + 1)) {
        return 0;
    }
    for (i = 0; i < a->top + words + 1; i++) {
        r->d[i] = 0;
    }
    if (bits == 0) {
        for (i = 0; i < a->top; i++) {
            r->d[i + words] = a->d[i];
        }
        r->top = a->top + words;
    } else {
        carry = 0;
        for (i = 0; i < a->top; i++) {
            uint32_t value = a->d[i];
            r->d[i + words] = (value << bits) | carry;
            carry = value >> (32 - bits);
        }
        r->d[a->top + words] = carry;
        r->top = a->top + words + (carry ? 1 : 0);
    }
    r->neg = a->neg;
    bn_fix_top(r);
    return 1;
}

int BN_lshift(BIGNUM *r, const BIGNUM *a, int n) {
    BIGNUM *tmp;
    int ok;
    if (n < 0) {
        return 0;
    }
    if (r != a) {
        return bn_lshift_raw(r, a, n);
    }
    tmp = BN_dup(a);
    if (!tmp) {
        return 0;
    }
    ok = bn_lshift_raw(r, tmp, n);
    BN_free(tmp);
    return ok;
}

int BN_rshift1(BIGNUM *r, const BIGNUM *a) {
    int i;
    uint32_t carry = 0;
    if (r != a && !BN_copy(r, a)) {
        return 0;
    }
    for (i = r->top - 1; i >= 0; i--) {
        uint32_t next = r->d[i] & 1u;
        r->d[i] = (r->d[i] >> 1) | (carry << 31);
        carry = next;
    }
    bn_fix_top(r);
    return 1;
}

/**
 * Add the magnitudes of two numbers: r = |a| + |b|.
 *
 * The sign of the result is positive.
 *
 * @param r Receives the sum. r can be a or b.
 * @param a The first number.
 * @param b The second number.
 * @return 1 on success, 0 if memory allocation fails.
 */
static int bn_uadd(BIGNUM *r, const BIGNUM *a, const BIGNUM *b) {
    const BIGNUM *longer = a;
    const BIGNUM *shorter = b;
    int i;
    uint32_t carry = 0;
    if (longer->top < shorter->top) {
        longer = b;
        shorter = a;
    }
    if (!bn_wexpand(r, longer->top + 1)) {
        return 0;
    }
    for (i = 0; i < shorter->top; i++) {
        uint64_t sum = (uint64_t)longer->d[i] + shorter->d[i] + carry;
        r->d[i] = (uint32_t)sum;
        carry = (uint32_t)(sum >> 32);
    }
    for (; i < longer->top; i++) {
        uint64_t sum = (uint64_t)longer->d[i] + carry;
        r->d[i] = (uint32_t)sum;
        carry = (uint32_t)(sum >> 32);
    }
    r->d[i] = carry;
    r->top = longer->top + (carry ? 1 : 0);
    r->neg = 0;
    bn_fix_top(r);
    return 1;
}

/**
 * Subtract the magnitudes of two numbers: r = |a| - |b|.
 *
 * |a| must be equal to or greater than |b|. The sign of the result is positive.
 * r can be a or b: limb i of the result is written after limb i of a and b
 * is read, so no temporary number is necessary.
 *
 * @param r Receives the difference.
 * @param a The larger number.
 * @param b The smaller number.
 * @return 1 on success, 0 on failure.
 */
static int bn_usub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b) {
    int i;
    int top = a->top;
    uint32_t borrow = 0;
    if (!bn_wexpand(r, a->top > 0 ? a->top : 1)) {
        return 0;
    }
    for (i = 0; i < b->top; i++) {
        uint32_t av = a->d[i];
        uint32_t diff = av - b->d[i];
        uint32_t borrow1 = av < b->d[i];
        uint32_t diff2 = diff - borrow;
        uint32_t borrow2 = diff < borrow;
        r->d[i] = diff2;
        borrow = borrow1 | borrow2;
    }
    for (; i < top; i++) {
        uint32_t av = a->d[i];
        r->d[i] = av - borrow;
        borrow = av < borrow;
    }
    r->top = top;
    r->neg = 0;
    bn_fix_top(r);
    return 1;
}

int BN_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b) {
    BIGNUM *left;
    BIGNUM *right;
    int ok;
    if (r == a || r == b) {
        left = BN_dup(a);
        right = BN_dup(b);
        ok = left && right && BN_add(r, left, right);
        BN_free(left);
        BN_free(right);
        return ok;
    }
    if (a->neg == b->neg) {
        ok = bn_uadd(r, a, b);
        r->neg = a->neg && r->top != 0;
        return ok;
    }
    if (BN_ucmp(a, b) >= 0) {
        ok = bn_usub(r, a, b);
        r->neg = a->neg && r->top != 0;
    } else {
        ok = bn_usub(r, b, a);
        r->neg = b->neg && r->top != 0;
    }
    return ok;
}

int BN_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b) {
    BIGNUM *flipped;
    int ok;
    if (r == a || r == b) {
        BIGNUM *left = BN_dup(a);
        BIGNUM *right = BN_dup(b);
        ok = left && right && BN_sub(r, left, right);
        BN_free(left);
        BN_free(right);
        return ok;
    }
    flipped = BN_dup(b);
    if (!flipped) {
        return 0;
    }
    flipped->neg = b->top != 0 ? !b->neg : 0;
    ok = BN_add(r, a, flipped);
    BN_free(flipped);
    return ok;
}

int BN_mul_word(BIGNUM *a, BN_ULONG w) {
    int i;
    uint32_t carry = 0;
    if (w == 0 || a->top == 0) {
        return BN_zero(a);
    }
    for (i = 0; i < a->top; i++) {
        uint64_t prod = (uint64_t)a->d[i] * w + carry;
        a->d[i] = (uint32_t)prod;
        carry = (uint32_t)(prod >> 32);
    }
    if (carry) {
        if (!bn_wexpand(a, a->top + 1)) {
            return 0;
        }
        a->d[a->top++] = carry;
    }
    return 1;
}

int BN_add_word(BIGNUM *a, BN_ULONG w) {
    int i;
    uint32_t carry;
    if (w == 0) {
        return 1;
    }
    if (a->neg) {
        BIGNUM *word = BN_new();
        int ok;
        if (!word) {
            return 0;
        }
        BN_set_word(word, w);
        ok = BN_sub(a, a, word);
        BN_free(word);
        return ok;
    }
    if (a->top == 0) {
        return BN_set_word(a, w);
    }
    carry = w;
    for (i = 0; i < a->top && carry; i++) {
        uint64_t sum = (uint64_t)a->d[i] + carry;
        a->d[i] = (uint32_t)sum;
        carry = (uint32_t)(sum >> 32);
    }
    if (carry) {
        if (!bn_wexpand(a, a->top + 1)) {
            return 0;
        }
        a->d[a->top++] = carry;
    }
    return 1;
}

int BN_sub_word(BIGNUM *a, BN_ULONG w) {
    int i;
    uint32_t borrow;
    if (w == 0) {
        return 1;
    }
    if (a->top == 0 || a->neg) {
        BIGNUM *word = BN_new();
        int ok;
        if (!word) {
            return 0;
        }
        BN_set_word(word, w);
        ok = BN_sub(a, a, word);
        BN_free(word);
        return ok;
    }
    if (a->top == 1 && a->d[0] < w) {
        a->d[0] = w - a->d[0];
        a->neg = 1;
        return 1;
    }
    borrow = w;
    for (i = 0; i < a->top && borrow; i++) {
        uint32_t value = a->d[i];
        a->d[i] = value - borrow;
        borrow = value < borrow;
    }
    bn_fix_top(a);
    return 1;
}

BN_ULONG BN_div_word(BIGNUM *a, BN_ULONG w) {
    int i;
    uint32_t rem = 0;
    if (w == 0) {
        return (BN_ULONG)-1;
    }
    for (i = a->top - 1; i >= 0; i--) {
        uint64_t cur = ((uint64_t)rem << 32) | a->d[i];
        a->d[i] = (uint32_t)(cur / w);
        rem = (uint32_t)(cur % w);
    }
    bn_fix_top(a);
    return rem;
}

/**
 * Multiply two numbers: r = a * b.
 *
 * The function uses the limb kernel that bn_dispatch_ensure selected.
 *
 * @param r Receives the product. r must not be a or b.
 * @param a The first factor.
 * @param b The second factor.
 * @return 1 on success, 0 if memory allocation fails.
 */
static int bn_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b) {
    int top = a->top + b->top;
    if (a->top == 0 || b->top == 0) {
        return BN_zero(r);
    }
    if (!bn_wexpand(r, top + 1)) {
        return 0;
    }
    bn_dispatch_ensure();
    g_bn_mul_limbs(r->d, a->d, a->top, b->d, b->top);
    r->top = top;
    r->neg = (a->neg ^ b->neg) != 0;
    bn_fix_top(r);
    return 1;
}

/**
 * Count the leading zero bits of a nonzero 32-bit limb.
 *
 * @param x The limb. It must not be 0.
 * @return The number of zero bits above the highest set bit (0 to 31).
 */
static int bn_clz32(uint32_t x) {
    int n = 0;
    if ((x & 0xFFFF0000u) == 0) { n += 16; x <<= 16; }
    if ((x & 0xFF000000u) == 0) { n += 8; x <<= 8; }
    if ((x & 0xF0000000u) == 0) { n += 4; x <<= 4; }
    if ((x & 0xC0000000u) == 0) { n += 2; x <<= 2; }
    if ((x & 0x80000000u) == 0) { n += 1; }
    return n;
}

/** The limb count that bn_mod keeps on the stack. Larger values use malloc. */
#define BN_MOD_STACK_LIMBS 72

/**
 * Compare two magnitudes given as limb arrays.
 *
 * @param a The first number, an limbs, with no zero limbs at the top.
 * @param an The number of limbs in a.
 * @param b The second number, bn limbs, with no zero limbs at the top.
 * @param bn The number of limbs in b.
 * @return -1 if a < b, 0 if a == b, 1 if a > b.
 */
static int bn_cmp_limbs(const uint32_t *a, int an, const uint32_t *b, int bn) {
    int i;
    if (an != bn) {
        return an < bn ? -1 : 1;
    }
    for (i = an - 1; i >= 0; i--) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
    }
    return 0;
}

/**
 * Find the remainder of a magnitude given as limbs: r = a mod m.
 *
 * The function uses long division with one 32-bit limb of the quotient for
 * each step (Knuth, TAOCP vol. 2, 4.3.1, algorithm D). The quotient is not
 * kept. The result is positive. The function does not allocate memory for
 * numbers of up to BN_MOD_STACK_LIMBS limbs.
 *
 * Profile note: the EC field operations call this function for each
 * multiplication. The earlier shift-and-subtract division did one
 * subtraction for each bit and used more than 90% of the run time.
 *
 * @param r Receives the remainder.
 * @param a The dividend limbs, least significant first. a can be the limb
 *          buffer of r.
 * @param len The number of limbs in a.
 * @param m The divisor. It must not be 0.
 * @return 1 on success, 0 if memory allocation fails.
 */
static int bn_mod_limbs(BIGNUM *r, const uint32_t *a, int len, const BIGNUM *m) {
    uint32_t stack_buf[2 * BN_MOD_STACK_LIMBS + 1];
    uint32_t *heap_buf = NULL;
    uint32_t *un;
    uint32_t *vn;
    int n = m->top;
    int s;
    int i;
    int j;
    while (len > 0 && a[len - 1] == 0) {
        len--;
    }

    // a < m: the remainder is a.
    if (bn_cmp_limbs(a, len, m->d, n) < 0) {
        if (a != r->d) {
            if (!bn_wexpand(r, len > 0 ? len : 1)) {
                return 0;
            }
            for (i = 0; i < len; i++) {
                r->d[i] = a[i];
            }
        }
        r->top = len;
        r->neg = 0;
        bn_fix_top(r);
        return 1;
    }

    // The remainder has at most n limbs, and n <= len. If a is the limb
    // buffer of r, the buffer already has len limbs, so it does not move.
    if (a != r->d && !bn_wexpand(r, n)) {
        return 0;
    }
    r->neg = 0;

    // One-limb divisor: a simple 64 by 32 bit division per limb.
    if (n == 1) {
        uint64_t rem = 0;
        uint32_t v = m->d[0];
        for (i = len - 1; i >= 0; i--) {
            rem = ((rem << 32) | a[i]) % v;
        }
        r->d[0] = (uint32_t)rem;
        r->top = 1;
        bn_fix_top(r);
        return 1;
    }

#if UMSKT_NATIVE_MUL128
    // 64-bit processors: the same division with 64-bit limbs.
    if (len <= BN_MOD_STACK_LIMBS) {
        umskt_bn_mod_limbs_mul64(r->d, a, len, m->d, n);
        r->top = n;
        bn_fix_top(r);
        return 1;
    }
#endif

    if (len + 1 + n <= 2 * BN_MOD_STACK_LIMBS + 1) {
        un = stack_buf;
    } else {
        heap_buf = (uint32_t *)malloc((size_t)(len + 1 + n) * sizeof(uint32_t));
        if (!heap_buf) {
            return 0;
        }
        un = heap_buf;
    }
    vn = un + len + 1;

    // D1: normalize, so that the top bit of the divisor is set.
    s = bn_clz32(m->d[n - 1]);
    if (s == 0) {
        for (i = 0; i < n; i++) {
            vn[i] = m->d[i];
        }
        for (i = 0; i < len; i++) {
            un[i] = a[i];
        }
        un[len] = 0;
    } else {
        for (i = n - 1; i > 0; i--) {
            vn[i] = (m->d[i] << s) | (m->d[i - 1] >> (32 - s));
        }
        vn[0] = m->d[0] << s;
        un[len] = a[len - 1] >> (32 - s);
        for (i = len - 1; i > 0; i--) {
            un[i] = (a[i] << s) | (a[i - 1] >> (32 - s));
        }
        un[0] = a[0] << s;
    }

    // D2 to D7: one quotient limb for each step.
    for (j = len - n; j >= 0; j--) {
        const uint64_t base = 0x100000000ull;
        uint64_t num = ((uint64_t)un[j + n] << 32) | un[j + n - 1];
        uint64_t qhat = num / vn[n - 1];
        uint64_t rhat = num % vn[n - 1];
        int64_t k;
        int64_t t;

        // D3: correct the estimate. It is at most 2 too large.
        while (qhat >= base || qhat * vn[n - 2] > ((rhat << 32) | un[j + n - 2])) {
            qhat--;
            rhat += vn[n - 1];
            if (rhat >= base) {
                break;
            }
        }

        // D4: multiply and subtract.
        k = 0;
        for (i = 0; i < n; i++) {
            uint64_t p = qhat * vn[i];
            t = (int64_t)un[i + j] - k - (int64_t)(p & 0xFFFFFFFFull);
            un[i + j] = (uint32_t)t;
            k = (int64_t)(p >> 32) - (t >> 32);
        }
        t = (int64_t)un[j + n] - k;
        un[j + n] = (uint32_t)t;

        // D6: add back if the estimate was 1 too large (rare).
        if (t < 0) {
            uint64_t c = 0;
            for (i = 0; i < n; i++) {
                uint64_t sum = (uint64_t)un[i + j] + vn[i] + c;
                un[i + j] = (uint32_t)sum;
                c = sum >> 32;
            }
            un[j + n] += (uint32_t)c;
        }
    }

    // D8: the remainder is un[0..n-1], shifted back.
    if (s == 0) {
        for (i = 0; i < n; i++) {
            r->d[i] = un[i];
        }
    } else {
        for (i = 0; i < n; i++) {
            r->d[i] = (un[i] >> s) | (un[i + 1] << (32 - s));
        }
    }
    r->top = n;
    bn_fix_top(r);
    free(heap_buf);
    return 1;
}

/**
 * Find the remainder of the magnitude: r = |a| mod m. The result is positive.
 *
 * @param r Receives the remainder. r can be a.
 * @param a The dividend.
 * @param m The divisor. It must not be 0.
 * @return 1 on success, 0 if m is 0 or memory allocation fails.
 */
static int bn_mod(BIGNUM *r, const BIGNUM *a, const BIGNUM *m) {
    if (BN_is_zero(m)) {
        return 0;
    }
    if (r != a && !BN_copy(r, a)) {
        return 0;
    }
    return bn_mod_limbs(r, r->d, r->top, m);
}

/**
 * Find the non-negative remainder: r = a mod m, with 0 <= r < m.
 *
 * If a is negative, the result is m - (|a| mod m), or 0.
 *
 * @param r Receives the remainder.
 * @param a The dividend. It can be negative.
 * @param m The divisor. It must be positive and not 0.
 * @return 1 on success, 0 on failure.
 */
static int bn_mod_abs(BIGNUM *r, const BIGNUM *a, const BIGNUM *m) {
    BIGNUM *tmp;
    int ok;
    if (!a->neg) {
        return bn_mod(r, a, m);
    }
    tmp = BN_dup(a);
    if (!tmp) {
        return 0;
    }
    tmp->neg = 0;
    ok = bn_mod(tmp, tmp, m);
    if (ok && !BN_is_zero(tmp)) {
        ok = bn_usub(r, m, tmp);
    } else if (ok) {
        ok = BN_zero(r);
    }
    BN_free(tmp);
    return ok;
}

/**
 * Find if a number is a reduced field element: 0 <= a < m, and small
 * enough for the stack paths of the modular functions.
 *
 * @param a The number.
 * @param m The modulus.
 * @return 1 if a is reduced, else 0.
 */
static int bn_is_reduced(const BIGNUM *a, const BIGNUM *m) {
    return !a->neg && m->top < BN_MOD_STACK_LIMBS && BN_ucmp(a, m) < 0;
}

/**
 * Write limbs into a number and set its size.
 *
 * @param r Receives the value. Its buffer must hold n limbs.
 * @param limbs The limbs, least significant first.
 * @param n The number of limbs.
 */
static void bn_set_limbs(BIGNUM *r, const uint32_t *limbs, int n) {
    int i;
    for (i = 0; i < n; i++) {
        r->d[i] = limbs[i];
    }
    r->top = n;
    r->neg = 0;
    bn_fix_top(r);
}

/**
 * Add or subtract the limbs of a reduced number: acc = acc + sign * b,
 * over n limbs.
 *
 * @param acc The accumulator, n limbs.
 * @param b The number. It has at most n limbs.
 * @param n The number of limbs.
 * @param subtract 1 to subtract, 0 to add.
 * @return The carry (add) or the borrow (subtract) out of the top limb.
 */
static uint32_t bn_addsub_limbs(uint32_t *acc, const BIGNUM *b, int n, int subtract) {
    uint32_t c = 0;
    int i;
    for (i = 0; i < n; i++) {
        uint32_t bv = i < b->top ? b->d[i] : 0;
        if (subtract) {
            uint64_t t = (uint64_t)acc[i] - bv - c;
            acc[i] = (uint32_t)t;
            c = (uint32_t)(t >> 63);
        } else {
            uint64_t t = (uint64_t)acc[i] + bv + c;
            acc[i] = (uint32_t)t;
            c = (uint32_t)(t >> 32);
        }
    }
    return c;
}

/**
 * Load a reduced number into n limbs, with zero limbs at the top.
 *
 * @param acc Receives n limbs.
 * @param a The number. It has at most n limbs.
 * @param n The number of limbs.
 */
static void bn_load_limbs(uint32_t *acc, const BIGNUM *a, int n) {
    int i;
    for (i = 0; i < n; i++) {
        acc[i] = i < a->top ? a->d[i] : 0;
    }
}

int BN_mod_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx) {
    BIGNUM *sum;
    int ok;
    (void)ctx;
    // Fast path for reduced inputs: one addition and at most one
    // subtraction of m, on the stack.
    if (!BN_is_zero(m) && bn_is_reduced(a, m) && bn_is_reduced(b, m)) {
        uint32_t acc[BN_MOD_STACK_LIMBS];
        uint32_t trial[BN_MOD_STACK_LIMBS];
        int n = m->top;
        bn_load_limbs(acc, a, n);
        uint32_t carry = bn_addsub_limbs(acc, b, n, 0);
        for (int i = 0; i < n; i++) {
            trial[i] = acc[i];
        }
        uint32_t borrow = bn_addsub_limbs(trial, m, n, 1);
        // a + b >= m when the addition carried or the subtraction did not borrow.
        if (!bn_wexpand(r, n)) {
            return 0;
        }
        bn_set_limbs(r, (carry || !borrow) ? trial : acc, n);
        return 1;
    }
    sum = BN_new();
    if (!sum) {
        return 0;
    }
    ok = BN_add(sum, a, b) && bn_mod_abs(r, sum, m);
    BN_free(sum);
    return ok;
}

int BN_mod_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx) {
    BIGNUM *diff;
    int ok;
    (void)ctx;
    // Fast path for reduced inputs: one subtraction and, if it borrows,
    // one addition of m, on the stack.
    if (!BN_is_zero(m) && bn_is_reduced(a, m) && bn_is_reduced(b, m)) {
        uint32_t acc[BN_MOD_STACK_LIMBS];
        int n = m->top;
        bn_load_limbs(acc, a, n);
        if (bn_addsub_limbs(acc, b, n, 1)) {
            bn_addsub_limbs(acc, m, n, 0);
        }
        if (!bn_wexpand(r, n)) {
            return 0;
        }
        bn_set_limbs(r, acc, n);
        return 1;
    }
    diff = BN_new();
    if (!diff) {
        return 0;
    }
    ok = BN_sub(diff, a, b) && bn_mod_abs(r, diff, m);
    BN_free(diff);
    return ok;
}

int BN_mod_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx) {
    BIGNUM *prod;
    int ok;
    (void)ctx;
    if (BN_is_zero(m)) {
        return 0;
    }
    // Fast path: the product is on the stack, so there is no allocation.
    // The EC field operations use this path for each multiplication.
    if (a->top + b->top + 1 <= BN_MOD_STACK_LIMBS) {
        uint32_t limbs[BN_MOD_STACK_LIMBS];
        int neg = (a->neg ^ b->neg) != 0;
        if (a->top == 0 || b->top == 0) {
            return BN_zero(r);
        }
        bn_dispatch_ensure();
        g_bn_mul_limbs(limbs, a->d, a->top, b->d, b->top);
        if (!bn_mod_limbs(r, limbs, a->top + b->top, m)) {
            return 0;
        }
        // A negative product: the result is m - (|a * b| mod m), or 0.
        if (neg && !BN_is_zero(r)) {
            return bn_usub(r, m, r);
        }
        return 1;
    }
    prod = BN_new();
    if (!prod) {
        return 0;
    }
    ok = bn_mul(prod, a, b) && bn_mod_abs(r, prod, m);
    BN_free(prod);
    return ok;
}

int BN_mod_sqr(BIGNUM *r, const BIGNUM *a, const BIGNUM *m, BN_CTX *ctx) {
    return BN_mod_mul(r, a, a, m, ctx);
}

int BN_mod_mul_word(BIGNUM *r, const BIGNUM *a, BN_ULONG w, const BIGNUM *m) {
    uint32_t limbs[BN_MOD_STACK_LIMBS];
    uint64_t carry = 0;
    int i;
    int ok;
    if (BN_is_zero(m)) {
        return 0;
    }
    if (a->top + 1 > BN_MOD_STACK_LIMBS) {
        BIGNUM *tmp = BN_dup(a);
        BIGNUM *zero = BN_new();
        ok = tmp && zero && BN_mul_word(tmp, w) && BN_mod_add(r, tmp, zero, m, NULL);
        BN_free(tmp);
        BN_free(zero);
        return ok;
    }
    for (i = 0; i < a->top; i++) {
        carry += (uint64_t)a->d[i] * w;
        limbs[i] = (uint32_t)carry;
        carry >>= 32;
    }
    limbs[a->top] = (uint32_t)carry;
    if (!bn_mod_limbs(r, limbs, a->top + 1, m)) {
        return 0;
    }
    // A negative a: the result is m - (|a * w| mod m), or 0.
    if (a->neg && !BN_is_zero(r)) {
        return bn_usub(r, m, r);
    }
    return 1;
}

int BN_mod_inverse(BIGNUM *r, const BIGNUM *a, const BIGNUM *m) {
    BIGNUM *u;
    BIGNUM *v;
    BIGNUM *x;
    BIGNUM *y;
    BIGNUM *tmp;
    int ok;
    int guard;
    if (!r || !a || !m || BN_is_zero(m) || (m->d[0] & 1u) == 0) {
        return 0;
    }
    u = BN_new();
    v = BN_dup(m);
    x = BN_new();
    y = BN_new();
    tmp = BN_new();
    ok = u && v && x && y && tmp && BN_set_word(x, 1) && BN_zero(y) && bn_mod_abs(u, a, m);
    if (ok && BN_is_zero(u)) {
        ok = 0;
    }
    guard = BN_num_bits(m) * 4 + 8;
    while (ok && !BN_is_zero(u) && guard-- > 0) {
        while (ok && !BN_is_zero(u) && !BN_is_odd(u)) {
            ok = BN_rshift1(u, u);
            if (ok && BN_is_odd(x)) {
                ok = bn_uadd(tmp, x, m) && BN_rshift1(x, tmp);
            } else if (ok) {
                ok = BN_rshift1(x, x);
            }
        }
        while (ok && !BN_is_odd(v)) {
            ok = BN_rshift1(v, v);
            if (ok && BN_is_odd(y)) {
                ok = bn_uadd(tmp, y, m) && BN_rshift1(y, tmp);
            } else if (ok) {
                ok = BN_rshift1(y, y);
            }
        }
        if (!ok || BN_is_zero(u)) {
            break;
        }
        if (BN_ucmp(u, v) >= 0) {
            ok = bn_usub(tmp, u, v) && BN_copy(u, tmp);
            if (ok && BN_ucmp(x, y) >= 0) {
                ok = bn_usub(tmp, x, y) && BN_copy(x, tmp);
            } else if (ok) {
                ok = bn_usub(tmp, y, x) && bn_usub(x, m, tmp);
            }
        } else {
            ok = bn_usub(tmp, v, u) && BN_copy(v, tmp);
            if (ok && BN_ucmp(y, x) >= 0) {
                ok = bn_usub(tmp, y, x) && BN_copy(y, tmp);
            } else if (ok) {
                ok = bn_usub(tmp, x, y) && bn_usub(y, m, tmp);
            }
        }
    }
    if (ok && (BN_is_zero(u) == 0 || v->top != 1 || v->d[0] != 1)) {
        ok = 0;
    }
    if (ok) {
        ok = BN_copy(r, y);
    }
    BN_free(u);
    BN_free(v);
    BN_free(x);
    BN_free(y);
    BN_free(tmp);
    return ok;
}

/**
 * Calculate the Montgomery constant -n^-1 mod 2^32.
 *
 * The function uses five Newton steps. Each step doubles the number of correct bits.
 *
 * @param n0 The lowest limb of the modulus. It must be odd.
 * @return The value -n0^-1 mod 2^32.
 */
static uint32_t mont_n0(uint32_t n0) {
    uint32_t inv = n0;
    inv *= 2u - n0 * inv;
    inv *= 2u - n0 * inv;
    inv *= 2u - n0 * inv;
    inv *= 2u - n0 * inv;
    inv *= 2u - n0 * inv;
    return 0u - inv;
}

/**
 * Copy a number into a fixed-size limb array and fill the remaining limbs with 0.
 *
 * @param dst Receives nw limbs.
 * @param src The number. If it is NULL, all limbs are set to 0.
 * @param nw The number of limbs to write.
 */
static void mont_load(uint32_t *dst, const BIGNUM *src, int nw) {
    int i;
    for (i = 0; i < nw; i++) {
        dst[i] = (src && i < src->top) ? src->d[i] : 0;
    }
}

/**
 * Montgomery multiplication: r = a * b * R^-1 mod n, with the selected kernel.
 *
 * See umskt_mont_mul_scalar for the parameters.
 */
static void mont_mul(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw) {
    bn_dispatch_ensure();
    g_mont_mul(r, a, b, n, n0, nw);
}

/**
 * Calculate the Montgomery conversion constant rr = R^2 mod m, where R = 2^(32 * nw).
 *
 * @param rr Receives the constant.
 * @param m The modulus.
 * @param nw The number of 32-bit limbs in m.
 * @return 1 on success, 0 on failure.
 */
static int bn_to_mont_rr(BIGNUM *rr, const BIGNUM *m, int nw) {
    return BN_set_word(rr, 1) && BN_lshift(rr, rr, nw * 64) && bn_mod(rr, rr, m);
}

/**
 * Calculate a modular power: r = base^exp mod m.
 *
 * The function uses left-to-right square-and-multiply in Montgomery form.
 *
 * @param r Receives the result.
 * @param base The base. It can be negative or larger than m.
 * @param exp The exponent. It must not be negative.
 * @param m The modulus. It must be odd and have 32 limbs (1024 bits) or fewer.
 * @return 1 on success, 0 if m is not valid or memory allocation fails.
 */
static int bn_mod_exp(BIGNUM *r, const BIGNUM *base, const BIGNUM *exp, const BIGNUM *m) {
    BIGNUM *reduced;
    BIGNUM *rr;
    uint32_t n[32];
    uint32_t base_m[32];
    uint32_t acc[32];
    uint32_t cur[32];
    uint32_t rr_w[32];
    uint32_t n0;
    int nw;
    int bits;
    int i;
    int ok;
    if (!m || m->top == 0 || m->top > 32 || (m->d[0] & 1u) == 0) {
        return 0;
    }
    if (BN_is_zero(exp)) {
        return BN_set_word(r, 1);
    }
    nw = m->top;
    reduced = BN_new();
    rr = BN_new();
    ok = reduced && rr && bn_mod(reduced, base, m) && bn_to_mont_rr(rr, m, nw);
    if (!ok) {
        BN_free(reduced);
        BN_free(rr);
        return 0;
    }
    mont_load(n, m, nw);
    mont_load(rr_w, rr, nw);
    mont_load(base_m, reduced, nw);
    n0 = mont_n0(n[0]);
    mont_mul(base_m, base_m, rr_w, n, n0, nw);
    mont_mul(acc, rr_w, rr_w, n, n0, nw);
    /* acc was R^2 * R^2 * R^{-1} = R^3. Montgomery form of 1 is R, from 1 * R^2 * R^{-1}. */
    {
        uint32_t one[32];
        for (i = 0; i < nw; i++) {
            one[i] = 0;
        }
        one[0] = 1;
        mont_mul(acc, one, rr_w, n, n0, nw);
    }
    bits = BN_num_bits(exp);
    for (i = bits - 1; i >= 0; i--) {
        mont_mul(cur, acc, acc, n, n0, nw);
        if (BN_is_bit_set(exp, i)) {
            mont_mul(acc, cur, base_m, n, n0, nw);
        } else {
            for (int w = 0; w < nw; w++) {
                acc[w] = cur[w];
            }
        }
    }
    {
        uint32_t one[32];
        for (i = 0; i < nw; i++) {
            one[i] = i == 0 ? 1u : 0u;
        }
        mont_mul(cur, acc, one, n, n0, nw);
    }
    if (!bn_wexpand(r, nw)) {
        BN_free(reduced);
        BN_free(rr);
        return 0;
    }
    for (i = 0; i < nw; i++) {
        r->d[i] = cur[i];
    }
    r->top = nw;
    r->neg = 0;
    bn_fix_top(r);
    BN_free(reduced);
    BN_free(rr);
    return 1;
}

/**
 * Calculate the Legendre symbol of a modulo an odd prime p (Euler's criterion).
 *
 * The function calculates a^((p - 1) / 2) mod p.
 *
 * @param a The number to test.
 * @param p The odd prime modulus.
 * @return 1 if a is a non-zero square mod p, 0 if a mod p is 0,
 *         -1 if a is not a square or if a failure occurs.
 */
static int bn_legendre_is_one(const BIGNUM *a, const BIGNUM *p) {
    BIGNUM *exp = BN_dup(p);
    BIGNUM *result = BN_new();
    int status = -1;
    if (!exp || !result || !BN_sub_word(exp, 1) || !BN_rshift1(exp, exp)) {
        BN_free(exp);
        BN_free(result);
        return -1;
    }
    if (!bn_mod_exp(result, a, exp, p)) {
        BN_free(exp);
        BN_free(result);
        return -1;
    }
    if (BN_is_zero(result)) {
        status = 0;
    } else if (result->top == 1 && result->d[0] == 1 && !result->neg) {
        status = 1;
    } else {
        status = -1;
    }
    BN_free(exp);
    BN_free(result);
    return status;
}

BIGNUM *BN_mod_sqrt(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, BN_CTX *ctx) {
    BIGNUM *aa;
    BIGNUM *out;
    int legendre;
    (void)ctx;
    if (!r) {
        r = BN_new();
        if (!r) {
            return NULL;
        }
    }
    aa = BN_new();
    out = BN_new();
    if (!aa || !out || !bn_mod(aa, a, p)) {
        BN_free(aa);
        BN_free(out);
        return NULL;
    }
    if (BN_is_zero(aa)) {
        BN_zero(r);
        BN_free(aa);
        BN_free(out);
        return r;
    }
    legendre = bn_legendre_is_one(aa, p);
    if (legendre != 1) {
        BN_free(aa);
        BN_free(out);
        return NULL;
    }
    if ((p->d[0] & 3u) == 3u) {
        BIGNUM *exp = BN_dup(p);
        int ok = exp && BN_add_word(exp, 1) && BN_rshift1(exp, exp) && BN_rshift1(exp, exp) && bn_mod_exp(out, aa, exp, p);
        BN_free(exp);
        if (!ok) {
            BN_free(aa);
            BN_free(out);
            return NULL;
        }
    } else {
        /* Tonelli-Shanks. p - 1 = q * 2^s, q odd. */
        BIGNUM *q = BN_dup(p);
        BIGNUM *z = BN_new();
        BIGNUM *c = BN_new();
        BIGNUM *t = BN_new();
        BIGNUM *root = BN_new();
        BIGNUM *b = BN_new();
        BIGNUM *one = BN_new();
        int s = 0;
        int m;
        int ok = q && z && c && t && root && b && one;
        if (!ok) {
            BN_free(aa);
            BN_free(out);
            BN_free(q);
            BN_free(z);
            BN_free(c);
            BN_free(t);
            BN_free(root);
            BN_free(b);
            BN_free(one);
            return NULL;
        }
        BN_sub_word(q, 1);
        while (!BN_is_odd(q)) {
            BN_rshift1(q, q);
            s++;
        }
        BN_set_word(one, 1);
        BN_set_word(z, 2);
        while (bn_legendre_is_one(z, p) != -1) {
            BN_add_word(z, 1);
        }
        m = s;
        ok = bn_mod_exp(c, z, q, p);
        if (ok) {
            BIGNUM *half = BN_dup(q);
            ok = half && BN_add_word(half, 1) && BN_rshift1(half, half) && bn_mod_exp(root, aa, half, p) && bn_mod_exp(t, aa, q, p);
            BN_free(half);
        }
        while (ok) {
            int i = 0;
            BIGNUM *ti = BN_dup(t);
            if (!ti) {
                ok = 0;
                break;
            }
            while (ok && BN_ucmp(ti, one) != 0 && i < m) {
                ok = BN_mod_sqr(ti, ti, p, NULL);
                i++;
            }
            BN_free(ti);
            if (!ok || i == m) {
                ok = 0;
                break;
            }
            if (i == 0) {
                BN_copy(out, root);
                break;
            }
            {
                BIGNUM *shift = BN_new();
                if (!shift) {
                    ok = 0;
                    break;
                }
                BN_set_word(shift, 1);
                if (m - i - 1 > 0) {
                    ok = BN_lshift(shift, shift, m - i - 1);
                }
                /* b = c^(2^(m-i-1)) */
                if (ok) {
                    ok = bn_mod_exp(b, c, shift, p);
                }
                BN_free(shift);
            }
            if (!ok) {
                break;
            }
            ok = BN_mod_mul(root, root, b, p, NULL) && BN_mod_sqr(b, b, p, NULL) && BN_mod_mul(t, t, b, p, NULL);
            BN_copy(c, b);
            m = i;
        }
        BN_free(q);
        BN_free(z);
        BN_free(c);
        BN_free(t);
        BN_free(root);
        BN_free(b);
        BN_free(one);
        if (!ok || BN_is_zero(out)) {
            BN_free(aa);
            BN_free(out);
            return NULL;
        }
    }
    {
        BIGNUM *check = BN_new();
        int ok = check && BN_mod_sqr(check, out, p, NULL) && BN_ucmp(check, aa) == 0;
        BN_free(check);
        BN_free(aa);
        if (!ok) {
            BN_free(out);
            return NULL;
        }
    }
    BN_copy(r, out);
    BN_free(out);
    return r;
}

int BN_dec2bn(BIGNUM **a, const char *str) {
    int digits = 0;
    if (!a) {
        return 0;
    }
    if (!*a) {
        *a = BN_new();
        if (!*a) {
            return 0;
        }
    }
    BN_zero(*a);
    if (!str) {
        return 0;
    }
    if (*str == '+') {
        str++;
    }
    while (*str == '0') {
        str++;
        digits++;
    }
    if (*str < '0' || *str > '9') {
        return digits;
    }
    while (*str >= '0' && *str <= '9') {
        if (!BN_mul_word(*a, 10) || !BN_add_word(*a, (BN_ULONG)(*str - '0'))) {
            return 0;
        }
        str++;
        digits++;
    }
    return digits;
}

char *BN_bn2dec(const BIGNUM *a) {
    BIGNUM *tmp;
    int cap;
    int count = 0;
    int neg;
    int i;
    char *buf;
    if (BN_is_zero(a)) {
        buf = (char *)malloc(2);
        if (buf) {
            buf[0] = '0';
            buf[1] = 0;
        }
        return buf;
    }
    tmp = BN_dup(a);
    if (!tmp) {
        return NULL;
    }
    neg = tmp->neg;
    tmp->neg = 0;
    cap = BN_num_bits(tmp) / 3 + 4 + neg;
    buf = (char *)malloc((size_t)cap);
    if (!buf) {
        BN_free(tmp);
        return NULL;
    }
    while (!BN_is_zero(tmp)) {
        BN_ULONG rem = BN_div_word(tmp, 10);
        buf[count++] = (char)('0' + rem);
    }
    if (neg) {
        buf[count++] = '-';
    }
    for (i = 0; i < count / 2; i++) {
        char swap = buf[i];
        buf[i] = buf[count - 1 - i];
        buf[count - 1 - i] = swap;
    }
    buf[count] = 0;
    BN_free(tmp);
    return buf;
}

int BN_bn2bin(const BIGNUM *a, unsigned char *to) {
    int n = BN_num_bytes(a);
    int i;
    int b;
    memset(to, 0, (size_t)n);
    for (i = 0; i < a->top; i++) {
        uint32_t value = a->d[i];
        for (b = 0; b < 4; b++) {
            int index = n - 1 - (i * 4 + b);
            if (index >= 0 && index < n) {
                to[index] = (unsigned char)((value >> (8 * b)) & 0xFF);
            }
        }
    }
    return n;
}

BIGNUM *BN_bin2bn(const unsigned char *s, int len, BIGNUM *ret) {
    int words;
    int i;
    if (!ret) {
        ret = BN_new();
        if (!ret) {
            return NULL;
        }
    }
    BN_zero(ret);
    if (!s || len <= 0) {
        return ret;
    }
    words = (len + 3) / 4;
    if (!bn_wexpand(ret, words)) {
        return NULL;
    }
    for (i = 0; i < words; i++) {
        ret->d[i] = 0;
    }
    ret->top = words;
    for (i = 0; i < len; i++) {
        int from_right = len - 1 - i;
        ret->d[from_right / 4] |= ((uint32_t)s[i]) << ((from_right % 4) * 8);
    }
    bn_fix_top(ret);
    return ret;
}

BIGNUM *BN_lebin2bn(const unsigned char *s, int len, BIGNUM *ret) {
    int words;
    int i;
    if (!ret) {
        ret = BN_new();
        if (!ret) {
            return NULL;
        }
    }
    BN_zero(ret);
    if (!s || len <= 0) {
        return ret;
    }
    words = (len + 3) / 4;
    if (!bn_wexpand(ret, words)) {
        return NULL;
    }
    for (i = 0; i < words; i++) {
        ret->d[i] = 0;
    }
    ret->top = words;
    for (i = 0; i < len; i++) {
        ret->d[i / 4] |= ((uint32_t)s[i]) << ((i % 4) * 8);
    }
    bn_fix_top(ret);
    return ret;
}

int BN_bn2lebinpad(const BIGNUM *a, unsigned char *to, int tolen) {
    int i;
    int b;
    if (tolen < 0 || BN_num_bytes(a) > tolen) {
        return -1;
    }
    memset(to, 0, (size_t)tolen);
    for (i = 0; i < a->top; i++) {
        uint32_t value = a->d[i];
        for (b = 0; b < 4; b++) {
            int index = i * 4 + b;
            if (index < tolen) {
                to[index] = (unsigned char)((value >> (8 * b)) & 0xFF);
            }
        }
    }
    return tolen;
}

int BN_rand(BIGNUM *rnd, int bits, int top, int bottom) {
    int bytes;
    int excess;
    unsigned char *buf;
    if (!rnd || bits < 0 || (bits == 1 && top > 0)) {
        return 0;
    }
    if (bits == 0) {
        return BN_zero(rnd);
    }
    bytes = (bits + 7) / 8;
    excess = bytes * 8 - bits;
    buf = (unsigned char *)malloc((size_t)bytes);
    if (!buf) {
        return 0;
    }
    if (RAND_bytes(buf, bytes) != 1) {
        free(buf);
        return 0;
    }
    buf[0] = (unsigned char)(buf[0] & (0xFFu >> excess));
    if (top == BN_RAND_TOP_ONE || top == BN_RAND_TOP_TWO) {
        int bit = (bits - 1) % 8;
        buf[0] = (unsigned char)(buf[0] | (1u << bit));
        if (top == BN_RAND_TOP_TWO && bits > 1) {
            if (bit == 0) {
                buf[1] = (unsigned char)(buf[1] | 0x80);
            } else {
                buf[0] = (unsigned char)(buf[0] | (1u << (bit - 1)));
            }
        }
    }
    if (bottom == BN_RAND_BOTTOM_ODD) {
        buf[bytes - 1] = (unsigned char)(buf[bytes - 1] | 1u);
    }
    if (!BN_bin2bn(buf, bytes, rnd)) {
        free(buf);
        return 0;
    }
    free(buf);
    return 1;
}

BN_CTX *BN_CTX_new(void) {
    BN_CTX *ctx = (BN_CTX *)malloc(sizeof(BN_CTX));
    if (ctx) {
        ctx->unused = 0;
    }
    return ctx;
}

void BN_CTX_free(BN_CTX *ctx) {
    free(ctx);
}
