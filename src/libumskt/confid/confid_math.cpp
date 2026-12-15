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
static bool parseDecimal128(const char *text, QWORD *lo, QWORD *hi) {
    QWORD l = 0;
    QWORD h = 0;
    if (!text || !*text) {
        return false;
    }
    for (; *text; text++) {
        if (*text < '0' || *text > '9') {
            return false;
        }
        // (h:l) = (h:l) * 10 + digit
        QWORD carry;
        QWORD nl = mul128(l, 10, &carry);
        QWORD hh;
        QWORD nh = mul128(h, 10, &hh);
        if (hh) {
            return false;
        }
        nh += carry;
        if (nh < carry) {
            return false;
        }
        QWORD digit = (QWORD)(*text - '0');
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
static bool parseDecimal64(const char *text, QWORD *out) {
    QWORD hi;
    return parseDecimal128(text, out, &hi) && hi == 0;
}

/**
 * Make the constants of a product family from the decimal strings of keys.json.
 */
bool ConfidParams::fromDecimal(const char *p, const char *const f[6], const char *priv, const char *iidKey,
                               ConfidParams &out) {
    ConfidParams r{};
    QWORD key;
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
    r.iidKey[0] = (BYTE)(key >> 24);
    r.iidKey[1] = (BYTE)(key >> 16);
    r.iidKey[2] = (BYTE)(key >> 8);
    r.iidKey[3] = (BYTE)key;

    // recip = ceil(2^170 / p). 2^170 = 2^42 * 2^128, and 2^42 < p, so the
    // quotient has two 64-bit limbs.
    QWORD rem;
    QWORD qHi = umskt::div128(1ull << 42, 0, r.mod, &rem);
    QWORD qLo = umskt::div128(rem, 0, r.mod, &rem);
    if (rem != 0 && ++qLo == 0) {
        qHi++;
    }
    r.recipLo = qLo;
    r.recipHi = qHi;

    // The smallest non-residue: n^((p - 1) / 2) = p - 1 (Euler's criterion).
    const Field F(r);
    QWORD n = 2;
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
QWORD Field::add(QWORD x, QWORD y) const {
    QWORD z = x + y;
    if (z >= p_.mod) {
        z -= p_.mod;
    }
    return z;
}

/** Calculate (x - y) mod p. */
QWORD Field::sub(QWORD x, QWORD y) const {
    QWORD z = x - y;
    if (x < y) {
        z += p_.mod;
    }
    return z;
}

/**
 * Calculate floor((hi:lo) / p): hi:lo * ceil(2^170 / p) >> 170.
 */
QWORD Field::quotient(QWORD lo, QWORD hi) const {
    QWORD prod1;
    mul128(lo, p_.recipLo, &prod1);
    QWORD part1hi;
    QWORD part1lo = mul128(lo, p_.recipHi, &part1hi);
    QWORD part2hi;
    QWORD part2lo = mul128(hi, p_.recipLo, &part2hi);
    QWORD sum1 = part1lo + part2lo;
    unsigned sum1carry = (sum1 < part1lo);
    sum1 += prod1;
    sum1carry += (sum1 < prod1);
    QWORD prod2 = part1hi + part2hi + sum1carry;
    QWORD prod3hi;
    QWORD prod3lo = mul128(hi, p_.recipHi, &prod3hi);
    prod3lo += prod2;
    prod3hi += (prod3lo < prod2);
    return (prod3lo >> 42) | (prod3hi << 22);
}

/** Calculate (x * y) mod p. */
QWORD Field::mul(QWORD x, QWORD y) const {
    QWORD hi;
    QWORD lo = mul128(x, y, &hi);
    return lo - quotient(lo, hi) * p_.mod;
}

/** Calculate x^y mod p with square-and-multiply. */
QWORD Field::pow(QWORD x, QWORD y) const {
    if (y == 0) {
        return 1;
    }
    QWORD cur = x;
    while (!(y & 1)) {
        cur = mul(cur, cur);
        y >>= 1;
    }
    QWORD res = cur;
    while ((y >>= 1) != 0) {
        cur = mul(cur, cur);
        if (y & 1) {
            res = mul(res, cur);
        }
    }
    return res;
}

/** Calculate x^-1 mod p with the extended Euclidean algorithm. */
QWORD Field::inv(QWORD x) const {
    QWORD u = x, v = p_.mod;
    int64_t xu = 1, xv = 0;
    while (u > 1) {
        QWORD d = v / u;
        QWORD remainder = v % u;
        int64_t tmp = (int64_t)u;
        u = remainder;
        v = (QWORD)tmp;
        tmp = xu;
        xu = xv - (int64_t)d * xu;
        xv = tmp;
    }
    xu += (xu < 0 ? (int64_t)p_.mod : 0);
    return (QWORD)xu;
}

/** Find a square root mod p with the Tonelli-Shanks algorithm. */
QWORD Field::sqrt(QWORD what) const {
    if (!what) {
        return 0;
    }
    QWORD g = p_.nonResidue, z, y, r, x, b, t;
    QWORD e = 0, q = p_.mod - 1;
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
        QWORD m = 0, b2 = b;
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
int Polynomials::mul(int adeg, const QWORD a[], int bdeg, const QWORD b[], int resultprevdeg, QWORD result[]) const {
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
int Polynomials::divMonic(int adeg, QWORD a[], int bdeg, const QWORD b[], QWORD *quotient) const {
    assert(bdeg >= 0);
    assert(b[bdeg] == 1);
    int i, j;
    for (i = adeg - bdeg; i >= 0; i--) {
        QWORD q = a[i + bdeg];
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
static void swapPoly(int &adeg, QWORD a[3], int &bdeg, QWORD b[3]) {
    int td = adeg;
    adeg = bdeg;
    bdeg = td;
    for (int i = 0; i < 3; i++) {
        QWORD t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}

/** Extended Euclidean algorithm for polynomials of degree 2 or less. */
void Polynomials::xgcd(int adeg, const QWORD a[3], int bdeg, const QWORD b[3], int *pgcddeg, QWORD gcd[3],
                       int *pmult1deg, QWORD mult1[3], int *pmult2deg, QWORD mult2[3]) const {
    int sdeg = -1;
    QWORD s[3] = {0, 0, 0};
    int mult1deg = 0;
    mult1[0] = 1;
    mult1[1] = 0;
    mult1[2] = 0;
    int tdeg = 0;
    QWORD t[3] = {1, 0, 0};
    int mult2deg = -1;
    mult2[0] = 0;
    mult2[1] = 0;
    mult2[2] = 0;
    int rdeg = bdeg;
    QWORD r[3] = {b[0], b[1], b[2]};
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
        QWORD mult = F.mul(gcd[gcddeg], F.inv(r[rdeg]));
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
    const QWORD *f = F.params().f;
    QWORD f2[6];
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
int Jacobian::toPoly(const Divisor &src, QWORD polyu[3], QWORD polyv[2]) {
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
    const QWORD *f = F.params().f;
    QWORD u1[3], u2[3], v1[2], v2[2];
    int u1deg = toPoly(src1, u1, v1);
    int u2deg = toPoly(src2, u2, v2);
    // extended gcd: d1 = gcd(u1, u2) = e1*u1 + e2*u2
    int d1deg, e1deg, e2deg;
    QWORD d1[3], e1[3], e2[3];
    P.xgcd(u1deg, u1, u2deg, u2, &d1deg, d1, &e1deg, e1, &e2deg, e2);
    assert(e1deg <= 1);
    assert(e2deg <= 1);
    // extended gcd again: d = gcd(d1, v1+v2) = c1*d1 + c2*(v1+v2)
    QWORD b[3] = {F.add(v1[0], v2[0]), F.add(v1[1], v2[1]), 0};
    int bdeg = (b[1] == 0 ? (b[0] == 0 ? -1 : 0) : 1);
    int ddeg, c1deg, c2deg;
    QWORD d[3], c1[3], c2[3];
    P.xgcd(d1deg, d1, bdeg, b, &ddeg, d, &c1deg, c1, &c2deg, c2);
    assert(c1deg <= 0);
    assert(c2deg <= 1);
    assert(ddeg >= 0);
    QWORD dmult = F.inv(d[ddeg]);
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
    QWORD u[5];
    int udeg = P.mul(u1deg, u1, u2deg, u2, -1, u);
    // u is monic
    QWORD v[7], tmp[7];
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
        QWORD udiv[5];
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
        QWORD udiv[5];
        P.divMonic(tmpdeg, tmp, udeg, u, udiv);
        udeg = tmpdeg - udeg;
        QWORD mult = F.inv(udiv[udeg]);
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
Divisor Jacobian::mul(const Divisor &src, QWORD mult_lo, QWORD mult_hi) const {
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
