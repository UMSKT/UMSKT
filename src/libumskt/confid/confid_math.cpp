/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The arithmetic of the confirmation ID. Refer to confid_math.h.
 * The algorithm was provided to the UMSKT project by diamondggg; it was
 * written in 2017/2018 with an acquaintance who knows number theory.
 */

#include "confid_math.h"

namespace umskt::confid {

/**
 * Read a decimal number of at most 128 bits.
 *
 * @param text The decimal digits. No sign and no spaces.
 * @param lo Receives the low 64 bits.
 * @param hi Receives the high 64 bits.
 * @return false if the text is NULL, empty, has a character that is not a
 *         digit, or the value is 2^128 or more.
 */
static bool parseDecimal128(const char *text, u64 *lo, u64 *hi) {
    u64 l = 0;
    u64 h = 0;
    if (!text || !*text) {
        return false;
    }
    for (; *text; text++) {
        if (*text < '0' || *text > '9') {
            return false;
        }
        // (h:l) = (h:l) * 10 + digit
        u64 carry;
        u64 nl = mul128(l, 10, &carry);
        u64 hh;
        u64 nh = mul128(h, 10, &hh);
        if (hh) {
            return false;
        }
        nh += carry;
        if (nh < carry) {
            return false;
        }
        u64 digit = (u64)(*text - '0');
        l = nl + digit;
        if (l < digit) {
            nh++;
            if (nh == 0) {
                return false;
            }
        }
        h = nh;
    }
    *lo = l;
    *hi = h;
    return true;
}

/**
 * Read a decimal number of at most 64 bits.
 *
 * @param text The decimal digits.
 * @param out Receives the value.
 * @return false if the text is not valid or the value is 2^64 or more.
 */
static bool parseDecimal64(const char *text, u64 *out) {
    u64 hi;
    return parseDecimal128(text, out, &hi) && hi == 0;
}

/**
 * Make the constants of a product family from the decimal strings of keys.json.
 */
bool ConfidParams::fromDecimal(const char *p, const char *const f[6], const char *priv, const char *iidKey,
                               ConfidParams &out) {
    ConfidParams r{};
    u64 key;
    if (!f || !parseDecimal64(p, &r.mod) || !parseDecimal128(priv, &r.mulLo, &r.mulHi) ||
        !parseDecimal64(iidKey, &key)) {
        return false;
    }
    // Field::quotient needs 2^42 < p < 2^57, and Tonelli-Shanks an odd p.
    if (!(r.mod & 1) || r.mod <= (1ull << 42) || r.mod >= (1ull << 57) || key > 0xFFFFFFFFull) {
        return false;
    }
    for (int i = 0; i < 6; i++) {
        if (!parseDecimal64(f[i], &r.f[i]) || r.f[i] >= r.mod) {
            return false;
        }
    }
    if (r.f[5] != 1) {
        return false;
    }

    // The key bytes are in big-endian order: 1791516372 = 0x6AC85ED4.
    r.iidKey[0] = (u8)(key >> 24);
    r.iidKey[1] = (u8)(key >> 16);
    r.iidKey[2] = (u8)(key >> 8);
    r.iidKey[3] = (u8)key;

    // recip = ceil(2^170 / p). 2^170 = 2^42 * 2^128, and 2^42 < p, so the
    // quotient has two 64-bit limbs.
    u64 rem;
    u64 qHi = umskt::div128(1ull << 42, 0, r.mod, &rem);
    u64 qLo = umskt::div128(rem, 0, r.mod, &rem);
    if (rem != 0 && ++qLo == 0) {
        qHi++;
    }
    r.recipLo = qLo;
    r.recipHi = qHi;

    // The smallest non-residue: n^((p - 1) / 2) = p - 1 (Euler's criterion).
    const Field F(r);
    u64 n = 2;
    while (F.pow(n, (r.mod - 1) / 2) != r.mod - 1) {
        n++;
        if (n >= r.mod) {
            return false; // p is not prime.
        }
    }
    r.nonResidue = n;
    out = r;
    return true;
}

/** Calculate (x + y) mod p. */
u64 Field::add(u64 x, u64 y) const {
    u64 z = x + y;
    if (z >= p_.mod) {
        z -= p_.mod;
    }
    return z;
}

/** Calculate (x - y) mod p. */
u64 Field::sub(u64 x, u64 y) const {
    u64 z = x - y;
    if (x < y) {
        z += p_.mod;
    }
    return z;
}

/**
 * Calculate floor((hi:lo) / p): hi:lo * ceil(2^170 / p) >> 170.
 */
u64 Field::quotient(u64 lo, u64 hi) const {
    u64 prod1;
    mul128(lo, p_.recipLo, &prod1);
    u64 part1hi;
    u64 part1lo = mul128(lo, p_.recipHi, &part1hi);
    u64 part2hi;
    u64 part2lo = mul128(hi, p_.recipLo, &part2hi);
    u64 sum1 = part1lo + part2lo;
    unsigned sum1carry = (sum1 < part1lo);
    sum1 += prod1;
    sum1carry += (sum1 < prod1);
    u64 prod2 = part1hi + part2hi + sum1carry;
    u64 prod3hi;
    u64 prod3lo = mul128(hi, p_.recipHi, &prod3hi);
    prod3lo += prod2;
    prod3hi += (prod3lo < prod2);
    return (prod3lo >> 42) | (prod3hi << 22);
}

/** Calculate (x * y) mod p. */
u64 Field::mul(u64 x, u64 y) const {
    u64 hi;
    u64 lo = mul128(x, y, &hi);
    return lo - quotient(lo, hi) * p_.mod;
}

/** Calculate x^y mod p with square-and-multiply. */
u64 Field::pow(u64 x, u64 y) const {
    if (y == 0) {
        return 1;
    }
    u64 cur = x;
    while (!(y & 1)) {
        cur = mul(cur, cur);
        y >>= 1;
    }
    u64 res = cur;
    while ((y >>= 1) != 0) {
        cur = mul(cur, cur);
        if (y & 1) {
            res = mul(res, cur);
        }
    }
    return res;
}

/**
 * Calculate x^-1 mod p with the extended Euclidean algorithm.
 *
 * 16-bit processors (UMSKT_LIMB16) use invBinary. Other processors use
 * the division form here: umskt_bench shows invBinary 2 times slower on
 * x86-64 and about 20% slower on x86.
 *
 * @param x The number to invert. If it is 0, the result is 1.
 * @return The inverse of x.
 */
u64 Field::inv(u64 x) const {
#if UMSKT_LIMB16
    return invBinary(x);
#else
    u64 u = x, v = p_.mod;
    s64 xu = 1, xv = 0;
    while (u > 1) {
        u64 d = v / u;
        u64 remainder = v % u;
        s64 tmp = (s64)u;
        u = remainder;
        v = (u64)tmp;
        tmp = xu;
        xu = xv - (s64)d * xu;
        xv = tmp;
    }
    xu += (xu < 0 ? (s64)p_.mod : 0);
    return (u64)xu;
#endif
}

/**
 * Calculate x^-1 mod p with the binary extended Euclidean algorithm.
 *
 * The function uses shifts and subtractions only. The division form in
 * inv() calls the 64-bit division of the compiler (__udivdi3) for each
 * step on 16-bit processors, and on the 8086 that division used about
 * half of the run time of a confirmation ID.
 *
 * @param x The number to invert. If it is 0, the result is 1.
 * @return The inverse of x.
 */
u64 Field::invBinary(u64 x) const {
    const u64 p = p_.mod;
    if (x == 0) {
        return 1;
    }
    u64 u = x, v = p;
    u64 x1 = 1, x2 = 0;
    // Invariants: x1 * x = u and x2 * x = v (mod p). p is less than 2^63,
    // so the sums do not overflow.
    while (u != 1 && v != 1) {
        while (!(u & 1)) {
            u >>= 1;
            x1 = (x1 & 1) ? (x1 + p) >> 1 : x1 >> 1;
        }
        while (!(v & 1)) {
            v >>= 1;
            x2 = (x2 & 1) ? (x2 + p) >> 1 : x2 >> 1;
        }
        if (u >= v) {
            u -= v;
            x1 = sub(x1, x2);
        } else {
            v -= u;
            x2 = sub(x2, x1);
        }
    }
    return u == 1 ? x1 : x2;
}

/** Find a square root mod p with the Tonelli-Shanks algorithm. */
u64 Field::sqrt(u64 what) const {
    if (!what) {
        return 0;
    }
    u64 g = p_.nonResidue, z, y, r, x, b, t;
    u64 e = 0, q = p_.mod - 1;
    while (!(q & 1)) {
        e++;
        q >>= 1;
    }
    z = pow(g, q);
    y = z;
    r = e;
    x = pow(what, (q - 1) / 2);
    b = mul(mul(what, x), x);
    x = mul(what, x);
    while (b != 1) {
        u64 m = 0, b2 = b;
        do {
            m++;
            b2 = mul(b2, b2);
        } while (b2 != 1);
        if (m == r) {
            return BAD;
        }
        t = pow(y, 1ull << (r - m - 1));
        y = mul(t, t);
        r = m;
        x = mul(x, t);
        b = mul(b, y);
    }
    if (mul(x, x) != what) {
        return BAD;
    }
    return x;
}

/** Multiply two polynomials and add the product to result. */
int Polynomials::mul(int adeg, const u64 a[], int bdeg, const u64 b[], int resultprevdeg, u64 result[]) const {
    if (adeg < 0 || bdeg < 0) {
        return resultprevdeg;
    }
    int i, j;
    for (i = resultprevdeg + 1; i <= adeg + bdeg; i++) {
        result[i] = 0;
    }
    resultprevdeg = i - 1;
    for (i = 0; i <= adeg; i++) {
        for (j = 0; j <= bdeg; j++) {
            result[i + j] = F.add(result[i + j], F.mul(a[i], b[j]));
        }
    }
    while (resultprevdeg >= 0 && result[resultprevdeg] == 0) {
        --resultprevdeg;
    }
    return resultprevdeg;
}

/** Divide a polynomial by a monic polynomial. */
int Polynomials::divMonic(int adeg, u64 a[], int bdeg, const u64 b[], u64 *quotient) const {
    assert(bdeg >= 0);
    assert(b[bdeg] == 1);
    int i, j;
    for (i = adeg - bdeg; i >= 0; i--) {
        u64 q = a[i + bdeg];
        if (quotient) {
            quotient[i] = q;
        }
        for (j = 0; j < bdeg; j++) {
            a[i + j] = F.sub(a[i + j], F.mul(q, b[j]));
        }
        a[i + j] = 0;
    }
    i += bdeg;
    while (i >= 0 && a[i] == 0) {
        i--;
    }
    return i;
}

/**
 * Swap two polynomials of 3 coefficients and their degrees.
 */
static void swapPoly(int &adeg, u64 a[3], int &bdeg, u64 b[3]) {
    int td = adeg;
    adeg = bdeg;
    bdeg = td;
    for (int i = 0; i < 3; i++) {
        u64 t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}

/** Extended Euclidean algorithm for polynomials of degree 2 or less. */
void Polynomials::xgcd(int adeg, const u64 a[3], int bdeg, const u64 b[3], int *pgcddeg, u64 gcd[3],
                       int *pmult1deg, u64 mult1[3], int *pmult2deg, u64 mult2[3]) const {
    int sdeg = -1;
    u64 s[3] = {0, 0, 0};
    int mult1deg = 0;
    mult1[0] = 1;
    mult1[1] = 0;
    mult1[2] = 0;
    int tdeg = 0;
    u64 t[3] = {1, 0, 0};
    int mult2deg = -1;
    mult2[0] = 0;
    mult2[1] = 0;
    mult2[2] = 0;
    int rdeg = bdeg;
    u64 r[3] = {b[0], b[1], b[2]};
    int gcddeg = adeg;
    gcd[0] = a[0];
    gcd[1] = a[1];
    gcd[2] = a[2];
    // s*u1 + t*u2 = r
    // mult1*u1 + mult2*u2 = gcd
    while (rdeg >= 0) {
        if (rdeg > gcddeg) {
            swapPoly(rdeg, r, gcddeg, gcd);
            swapPoly(sdeg, s, mult1deg, mult1);
            swapPoly(tdeg, t, mult2deg, mult2);
            continue;
        }
        int delta = gcddeg - rdeg;
        u64 mult = F.mul(gcd[gcddeg], F.inv(r[rdeg]));
        // quotient = mult * x**delta
        assert(rdeg + delta < 3);
        for (int i = 0; i <= rdeg; i++) {
            gcd[i + delta] = F.sub(gcd[i + delta], F.mul(mult, r[i]));
        }
        while (gcddeg >= 0 && gcd[gcddeg] == 0) {
            gcddeg--;
        }
        assert(sdeg + delta < 3);
        for (int i = 0; i <= sdeg; i++) {
            mult1[i + delta] = F.sub(mult1[i + delta], F.mul(mult, s[i]));
        }
        if (mult1deg < sdeg + delta) {
            mult1deg = sdeg + delta;
        }
        while (mult1deg >= 0 && mult1[mult1deg] == 0) {
            mult1deg--;
        }
        assert(tdeg + delta < 3);
        for (int i = 0; i <= tdeg; i++) {
            mult2[i + delta] = F.sub(mult2[i + delta], F.mul(mult, t[i]));
        }
        if (mult2deg < tdeg + delta) {
            mult2deg = tdeg + delta;
        }
        while (mult2deg >= 0 && mult2[mult2deg] == 0) {
            mult2deg--;
        }
    }
    // d1 = gcd, e1 = mult1, e2 = mult2
    *pgcddeg = gcddeg;
    *pmult1deg = mult1deg;
    *pmult2deg = mult2deg;
}

/**
 * Calculate v from u, so that u divides v^2 - f.
 *
 * With u = x^2 + u1 x + u0 and f mod u = f0 + f1 x, the function solves
 * v1^2 from (u1^2 - 4 u0) v1^4 + 2 (f1 u1 - 2 f0) v1^2 + f1^2 = 0,
 * then v0 = (f1 + u1 v1^2) / (2 v1).
 */
bool Jacobian::findV(Divisor &d) const {
    const u64 *f = F.params().f;
    u64 f2[6];
    for (int i = 0; i < 6; i++) {
        f2[i] = f[i];
    }
    const Residue u0(F, d.u[0]);
    const Residue u1(F, d.u[1]);
    for (int j = 4; j--;) {
        f2[j] = F.sub(f2[j], F.mul(u0.value(), f2[j + 2]));
        f2[j + 1] = F.sub(f2[j + 1], F.mul(u1.value(), f2[j + 2]));
        f2[j + 2] = 0;
    }
    const Residue f0(F, f2[0]);
    const Residue f1(F, f2[1]);
    const Residue u0double = u0 + u0;
    const Residue coeff2 = u1 * u1 - (u0double + u0double);
    const Residue coeff1 = (f0 + f0) - f1 * u1;
    Residue v1(F, 0);
    if (coeff2.value() == 0) {
        if (coeff1.value() == 0) {
            return false;
        }
        Residue sqr = f1 * f1 * (coeff1 + coeff1).inverse();
        if (!sqr.sqrt(v1)) {
            return false;
        }
    } else {
        Residue disc = f0 * f0 + f1 * (f1 * u0 - f0 * u1);
        Residue root(F, 0);
        if (!disc.sqrt(root)) {
            return false;
        }
        root = root + root;
        Residue inv = coeff2.inverse();
        if (!((coeff1 + root) * inv).sqrt(v1) && !((coeff1 - root) * inv).sqrt(v1)) {
            return false;
        }
    }
    Residue v0 = (f1 + u1 * (v1 * v1)) * (v1 + v1).inverse();
    d.v[0] = v0.value();
    d.v[1] = v1.value();
    return true;
}

/** Convert a divisor to the polynomials u and v. */
int Jacobian::toPoly(const Divisor &src, u64 polyu[3], u64 polyv[2]) {
    if (src.u[1] != BAD) {
        polyu[0] = src.u[0];
        polyu[1] = src.u[1];
        polyu[2] = 1;
        polyv[0] = src.v[0];
        polyv[1] = src.v[1];
        return 2;
    }
    if (src.u[0] != BAD) {
        polyu[0] = src.u[0];
        polyu[1] = 1;
        polyv[0] = src.v[0];
        polyv[1] = 0;
        return 1;
    }
    polyu[0] = 1;
    polyv[0] = 0;
    polyv[1] = 0;
    return 0;
}

/** Add two divisors (Cantor's algorithm, then reduction). */
Divisor Jacobian::add(const Divisor &src1, const Divisor &src2) const {
    const u64 *f = F.params().f;
    u64 u1[3], u2[3], v1[2], v2[2];
    int u1deg = toPoly(src1, u1, v1);
    int u2deg = toPoly(src2, u2, v2);
    // extended gcd: d1 = gcd(u1, u2) = e1*u1 + e2*u2
    int d1deg, e1deg, e2deg;
    u64 d1[3], e1[3], e2[3];
    P.xgcd(u1deg, u1, u2deg, u2, &d1deg, d1, &e1deg, e1, &e2deg, e2);
    assert(e1deg <= 1);
    assert(e2deg <= 1);
    // extended gcd again: d = gcd(d1, v1+v2) = c1*d1 + c2*(v1+v2)
    u64 b[3] = {F.add(v1[0], v2[0]), F.add(v1[1], v2[1]), 0};
    int bdeg = (b[1] == 0 ? (b[0] == 0 ? -1 : 0) : 1);
    int ddeg, c1deg, c2deg;
    u64 d[3], c1[3], c2[3];
    P.xgcd(d1deg, d1, bdeg, b, &ddeg, d, &c1deg, c1, &c2deg, c2);
    assert(c1deg <= 0);
    assert(c2deg <= 1);
    assert(ddeg >= 0);
    u64 dmult = F.inv(d[ddeg]);
    int i;
    for (i = 0; i < ddeg; i++) {
        d[i] = F.mul(d[i], dmult);
    }
    d[i] = 1;
    for (i = 0; i <= c1deg; i++) {
        c1[i] = F.mul(c1[i], dmult);
    }
    for (i = 0; i <= c2deg; i++) {
        c2[i] = F.mul(c2[i], dmult);
    }
    u64 u[5];
    int udeg = P.mul(u1deg, u1, u2deg, u2, -1, u);
    // u is monic
    u64 v[7], tmp[7];
    int vdeg, tmpdeg;
    // c1*(e1*u1*v2 + e2*u2*v1) + c2*(v1*v2 + f)
    // c1*(e1*u1*(v2-v1) + d1*v1) + c2*(v1*v2 + f)
    v[0] = F.sub(v2[0], v1[0]);
    v[1] = F.sub(v2[1], v1[1]);
    tmpdeg = P.mul(e1deg, e1, 1, v, -1, tmp);
    vdeg = P.mul(u1deg, u1, tmpdeg, tmp, -1, v);
    vdeg = P.mul(d1deg, d1, 1, v1, vdeg, v);
    for (i = 0; i <= vdeg; i++) {
        v[i] = F.mul(v[i], c1[0]);
    }
    for (i = 0; i < 6; i++) {
        tmp[i] = f[i];
    }
    tmpdeg = 5;
    tmpdeg = P.mul(1, v1, 1, v2, tmpdeg, tmp);
    vdeg = P.mul(c2deg, c2, tmpdeg, tmp, vdeg, v);
    if (ddeg > 0) {
        assert(udeg >= 2 * ddeg);
        u64 udiv[5];
        P.divMonic(udeg, u, ddeg, d, udiv);
        udeg -= ddeg;
        P.divMonic(udeg, udiv, ddeg, d, u);
        udeg -= ddeg;
        if (vdeg >= 0) {
            assert(vdeg >= ddeg);
            P.divMonic(vdeg, v, ddeg, d, udiv);
            vdeg -= ddeg;
            for (i = 0; i <= vdeg; i++) {
                v[i] = udiv[i];
            }
        }
    }
    vdeg = P.divMonic(vdeg, v, udeg, u, NULL);
    while (udeg > 2) {
        assert(udeg <= 4);
        assert(vdeg <= 3);
        // u' = monic((f-v^2)/u), v'=-v mod u'
        tmpdeg = P.mul(vdeg, v, vdeg, v, -1, tmp);
        for (i = 0; i <= tmpdeg && i <= 5; i++) {
            tmp[i] = F.sub(f[i], tmp[i]);
        }
        for (; i <= tmpdeg; i++) {
            tmp[i] = F.sub(0, tmp[i]);
        }
        for (; i <= 5; i++) {
            tmp[i] = f[i];
        }
        tmpdeg = i - 1;
        u64 udiv[5];
        P.divMonic(tmpdeg, tmp, udeg, u, udiv);
        udeg = tmpdeg - udeg;
        u64 mult = F.inv(udiv[udeg]);
        for (i = 0; i < udeg; i++) {
            u[i] = F.mul(udiv[i], mult);
        }
        u[i] = 1;
        for (i = 0; i <= vdeg; i++) {
            v[i] = F.sub(0, v[i]);
        }
        vdeg = P.divMonic(vdeg, v, udeg, u, NULL);
    }
    Divisor dst;
    if (udeg == 2) {
        dst.u[0] = u[0];
        dst.u[1] = u[1];
        dst.v[0] = (vdeg >= 0 ? v[0] : 0);
        dst.v[1] = (vdeg >= 1 ? v[1] : 0);
    } else if (udeg == 1) {
        dst.u[0] = u[0];
        dst.u[1] = BAD;
        dst.v[0] = (vdeg >= 0 ? v[0] : 0);
        dst.v[1] = BAD;
    } else {
        assert(udeg == 0);
        dst = Divisor::zero();
    }
    return dst;
}

/** Multiply a divisor by a 128-bit scalar with double-and-add. */
Divisor Jacobian::mul(const Divisor &src, u64 mult_lo, u64 mult_hi) const {
    if (mult_lo == 0 && mult_hi == 0) {
        return Divisor::zero();
    }
    Divisor cur = src;
    while (!(mult_lo & 1)) {
        cur = add(cur, cur);
        mult_lo >>= 1;
        if (mult_hi & 1) {
            mult_lo |= (1ULL << 63);
        }
        mult_hi >>= 1;
    }
    Divisor dst = cur;
    for (;;) {
        mult_lo >>= 1;
        if (mult_hi & 1) {
            mult_lo |= (1ULL << 63);
        }
        mult_hi >>= 1;
        if (mult_lo == 0 && mult_hi == 0) {
            break;
        }
        cur = add(cur, cur);
        if (mult_lo & 1) {
            dst = add(dst, cur);
        }
    }
    return dst;
}

} // namespace umskt::confid
