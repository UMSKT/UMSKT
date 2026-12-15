/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-15
 * @Maintainer Neo
 *
 * The common steps of the PIDGEN3 key schemes (BINK1998 and BINK2002):
 * Base24, the point equation of the validation, and the search loop of the
 * generation. A scheme derives from PIDGEN3::Scheme<Itself> (CRTP) and gives
 * only its key layout and its hash steps. The KeyLayout concept tells which
 * members a scheme must have.
 */

#ifndef UMSKT_PIDGEN3_SCHEME_H
#define UMSKT_PIDGEN3_SCHEME_H

#include "PIDGEN3.h"

namespace umskt {

/** True if A and B are the same type. */
template <class A, class B>
inline constexpr bool kIsSame = false;

/** The specialization for A == B. */
template <class A>
inline constexpr bool kIsSame<A, A> = true;

/**
 * A is the same type as B (C++20 concept). The library has no <concepts>
 * header in the freestanding build, so this replaces std::same_as.
 */
template <class A, class B>
concept SameAs = kIsSame<A, B> && kIsSame<B, A>;

/**
 * The contract of a PIDGEN3 key scheme L (C++20 concept).
 *
 * L must have:
 *  - Fields: the decoded fields of a key.
 *  - kFieldBits: the size in bits of the curve field.
 *  - kSquareSignature: true if the validation point is s(sG + eK), false if it is sG + eK.
 *  - Pack(raw, fields) and Unpack(raw, fields): the bit layout of the key.
 *  - verifyScalars(fields, e, s): the scalars e and s of the validation.
 *  - checkPoint(fields, x, y): the hash check of the point P(x, y). It can
 *    set derived fields, for example the serial of BINK2002.
 *  - describe(fields): write the fields to the debug output.
 */
template <class L>
concept KeyLayout = requires(PIDGEN3::RawKey &raw, const PIDGEN3::RawKey &craw,
                             typename L::Fields &f, const typename L::Fields &cf,
                             BigNum &e, BigNum &s, const BigNum &x) {
    L::kFieldBits + 0;
    static_cast<bool>(L::kSquareSignature);
    L::Pack(raw, cf);
    L::Unpack(craw, f);
    static_cast<bool>(L::verifyScalars(cf, e, s));
    static_cast<bool>(L::checkPoint(f, x, x));
    L::describe(cf);
};

} // namespace umskt

/**
 * The common validation and generation of a PIDGEN3 key scheme (CRTP base).
 *
 * @tparam D The scheme: BINK1998 or BINK2002. It must satisfy umskt::KeyLayout.
 */
template <class D>
class PIDGEN3::Scheme {
public:
    /** The number of signature attempts before Generate stops. */
    static constexpr int kMaxTries = 4096;

    /** The result of one signature attempt in search(). */
    enum class Attempt {
        Accept, /**< The fields make a valid key. Stop. */
        Retry,  /**< The fields are packed but not valid. Try the next candidate. */
        Skip,   /**< No fields for this candidate. Try the next candidate. */
        Fail    /**< An operation failed. Stop. */
    };

    /**
     * Validate a product key.
     *
     * Steps: Base24 to raw bits, Unpack, P = sG + eK (and P = sP if
     * D::kSquareSignature), then D::checkPoint on P.
     *
     * @param curve Curve of the BINK.
     * @param pKey Product key, 25 characters with no dashes.
     * @param out Receives the fields of the key, if not NULL.
     * @return true if the key is valid for the curve.
     *
     * @tparam Self Always D. A template parameter delays the use of
     *         D::Fields until D is complete.
     */
    template <class Self = D>
    static bool Verify(const PIDGEN3::Curve &curve,
                       const char (&pKey)[PK_LENGTH + NULL_TERMINATOR],
                       typename Self::Fields *out = nullptr) {
        static_assert(umskt::KeyLayout<D>, "a PIDGEN3 scheme must satisfy umskt::KeyLayout");

        PIDGEN3::RawKey raw{};
        typename D::Fields f{};
        PIDGEN3::unbase24(raw, pKey);
        D::Unpack(raw, f);

        umskt::BigNum e, s, x, y;
        if (!D::verifyScalars(f, e, s)) {
            return false;
        }

        umskt::EcPoint p(curve.curve), t(curve.curve);

        // t = sG
        UMSKT::setProgressLabel("s*G");
        UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
        bool ok = t.multiply(curve.generator, s);

        // P = eK + t
        UMSKT::setProgressLabel("e*K");
        ok = ok && p.multiply(curve.publicKey, e) && p.add(t, p);

        // P = sP
        if (D::kSquareSignature) {
            UMSKT::setProgressLabel("s*P");
            ok = ok && p.multiply(p, s);
        }
        UMSKT::setProgressLabel(NULL);

        if (!ok || !p.getAffine(x, y)) {
            return false;
        }

        bool valid = D::checkPoint(f, x, y);

        UMSKT::debugf("Validation results:\n");
        D::describe(f);
        UMSKT::debugf("\n");

        if (out != nullptr) {
            *out = f;
        }
        return valid;
    }

protected:
    /**
     * Search for a key: R = cG for a random c, then candidates R, R + G,
     * R + 2G, ... with c, c + 1, c + 2, ... One addition per candidate
     * costs much less than one multiplication.
     *
     * For each candidate, attempt(c, x, y, fields) sets the fields from
     * R(x, y). After Accept or Retry, this function packs the fields.
     *
     * @param curve Curve of the BINK, with the order and the private key.
     * @param f The fields. The caller sets the fixed fields; attempt sets the others.
     * @param pKey Receives the key of the last packed fields.
     * @param attempt The signature step of the scheme.
     * @return true if attempt gave Accept before kMaxTries candidates.
     *
     * @tparam Fields Always D::Fields, deduced from f.
     * @tparam Attempter A callable: Attempt(c, x, y, fields).
     */
    template <class Fields, class Attempter>
        requires requires(Attempter a, const umskt::BigNum &n, Fields &f) {
            { a(n, n, n, f) } -> umskt::SameAs<Attempt>;
        }
    static bool search(const PIDGEN3::Curve &curve, Fields &f,
                       char (&pKey)[PK_LENGTH + NULL_TERMINATOR], Attempter &&attempt) {
        if (!curve.canGenerate()) {
            return false;
        }

        umskt::BigNum c = umskt::BigNum::random(D::kFieldBits), x, y;
        umskt::EcPoint r(curve.curve);
        unsigned mulBits = (unsigned)c.numBits();
        if (mulBits == 0) {
            mulBits = 1;
        }

        // R = cG
        UMSKT::setProgressLabel("R=c*G");
        UMSKT::setEcProgressPhase(UMSKT_PROGRESS_MUL);
        UMSKT::reportProgress(UMSKT_PROGRESS_MUL, 0, mulBits);
        UMSKT::setMulProgress(1);
        bool ok = r.multiply(curve.generator, c);
        UMSKT::setMulProgress(0);
        UMSKT::setProgressLabel(NULL);
        if (!ok) {
            return false;
        }
        UMSKT::reportProgress(UMSKT_PROGRESS_GEN, 0, (unsigned)kMaxTries);

        PIDGEN3::RawKey raw{};
        Attempt result = Attempt::Skip;
        for (int tries = 0; tries < kMaxTries;) {
            UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries + 1u, (unsigned)kMaxTries);
            if (!r.getAffine(x, y)) {
                return false;
            }

            result = attempt(c, x, y, f);
            if (result == Attempt::Fail) {
                return false;
            }
            tries++;
            UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries, (unsigned)kMaxTries);

            if (result != Attempt::Skip) {
                D::Pack(raw, f);
            }
            if (result == Attempt::Accept) {
                break;
            }
            if (tries < kMaxTries && (!r.add(r, curve.generator) || !c.addWord(1))) {
                return false;
            }
        }

        if (result != Attempt::Skip) {
            UMSKT::debugf("Generation results:\n");
            D::describe(f);
            UMSKT::debugf("\n");
        }

        PIDGEN3::base24(pKey, raw);
        return result == Attempt::Accept;
    }
};

#endif // UMSKT_PIDGEN3_SCHEME_H
