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
 * @FileCreated by Neo on 6/6/2023
 * @Maintainer Neo
 */

#ifndef UMSKT_CONFID_H
#define UMSKT_CONFID_H

#include "../libumskt.h"

// Confirmation ID generator results. The values are the same as the
// UMSKT_CONFID_ values of the C interface.
#define SUCCESS 0
#define ERR_TOO_SHORT 1
#define ERR_TOO_LARGE 2
#define ERR_INVALID_CHARACTER 3
#define ERR_INVALID_CHECK_DIGIT 4
#define ERR_UNKNOWN_VERSION 5
#define ERR_UNLUCKY 6

/**
 * The product family of a confirmation ID. The values are the same as the
 * UMSKT_CONFID_MODE_ values of the C interface.
 */
enum class ConfidMode : int {
    Windows = 0,   /**< Windows XP and Server 2003. */
    OfficeXP = 1,  /**< Office XP. */
    Office2K3 = 2, /**< Office 2003. Needs a product ID. */
    Office2K7 = 3, /**< Office 2007. Needs a product ID. */
    PlusDME = 4,   /**< Plus! Digital Media Edition. */
    OfficeAcc = 5  /**< Office Access. */
};

namespace umskt::confid {
struct ConfidParams;
}

class ConfirmationID {
public:
    /**
     * Find if an integer is a valid ConfidMode value.
     *
     * @param mode The integer.
     * @return true for 0 to 5, false for other values.
     */
    static bool isValidMode(int mode);

    /**
     * Get the name of the "Activation" entry of keys.json that has the
     * constants of a mode.
     *
     * @param mode The mode.
     * @return The entry name. Do not free it.
     */
    static const char *activationName(ConfidMode mode);

    /**
     * Calculate the confirmation ID for an installation ID.
     *
     * The function has no shared state, so threads can call it at the same time.
     *
     * @param params The constants of the product family of the mode, from the
     *               "Activation" section of keys.json (ConfidParams::fromDecimal).
     *               Windows uses "Windows XP"; Office XP, 2003 and 2007 use
     *               "Office XP / Office 2003"; Plus! DME and Office Access use
     *               "Windows XP Plus! Digital Media Edition".
     * @param installation_id_str The installation ID. Spaces and hyphens are ignored.
     * @param confirmation_id Receives the confirmation ID text (48 characters and a NUL).
     * @param mode The product family.
     * @param productid The product ID. Office 2003 and Office 2007 need it. Else NULL.
     * @param overrideVersion true to accept an installation ID with an unknown version.
     * @return SUCCESS (0), or one of the ERR_* values.
     */
    static int Generate(const umskt::confid::ConfidParams &params, const char *installation_id_str,
                        char confirmation_id[49], ConfidMode mode, const char *productid,
                        bool overrideVersion);
};

#endif //UMSKT_CONFID_H
