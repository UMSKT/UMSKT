/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2023 UMSKT Contributors (et.al.)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.

 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * @FileCreated by Andrew on 01/06/2023
 * @Maintainer Andrew
 */

#include "PIDGEN3.h"

/**
 * Reverse the byte order of a buffer.
 *
 * @param data The buffer.
 * @param length Number of bytes.
 */
void PIDGEN3::endian(BYTE *data, int length) {
    for (int i = 0; i < length / 2; i++) {
        BYTE temp = data[i];
        data[i] = data[length - i - 1];
        data[length - i - 1] = temp;
    }
}

/**
 * Load the curve parameters of a BINK from decimal strings.
 */
bool PIDGEN3::Curve::load(const char *p, const char *a, const char *b,
                          const char *gx, const char *gy,
                          const char *kx, const char *ky,
                          const char *n, const char *k) {
    // The curve is y^2 = x^3 + ax + b over GF(p).
    if (!curve.init(umskt::BigNum::fromDecimal(p), umskt::BigNum::fromDecimal(a),
                    umskt::BigNum::fromDecimal(b))) {
        return false;
    }

    // G is the generator and K = kG the public key. Both must be on the curve.
    if (!generator.init(curve) || !publicKey.init(curve) ||
        !generator.setAffine(umskt::BigNum::fromDecimal(gx), umskt::BigNum::fromDecimal(gy)) ||
        !publicKey.setAffine(umskt::BigNum::fromDecimal(kx), umskt::BigNum::fromDecimal(ky)) ||
        !generator.isOnCurve() || !publicKey.isOnCurve()) {
        return false;
    }

    // The order and the private key are necessary only to generate keys.
    order = (n && *n) ? umskt::BigNum::fromDecimal(n) : umskt::BigNum();
    privateKey = (k && *k) ? umskt::BigNum::fromDecimal(k) : umskt::BigNum();
    return order.ok() && privateKey.ok();
}

/**
 * Tell if the curve can generate keys.
 */
bool PIDGEN3::Curve::canGenerate() const {
    return order.ok() && privateKey.ok() && !order.isZero() && !privateKey.isZero();
}
