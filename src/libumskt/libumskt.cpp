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
 * @FileCreated by Neo on 6/25/2023
 * @Maintainer Neo
 */

#include "libumskt.h"
#include "confid/confid.h"
#include "confid/confid_math.h"
#include "pidgen3/PIDGEN3.h"
#include "pidgen3/BINK1998.h"
#include "pidgen3/BINK2002.h"
#include "pidgen2/PIDGEN2.h"

#include "../../include/umskt/umskt.h"

#if __has_include(<new>)
#include <new>
#else
/**
 * Placement new, for a target without the C++ standard library headers
 * (clang-retro FreeBSD). It constructs an object in memory that the caller gives.
 *
 * @param size Size of the object. Not used.
 * @param where The memory for the object.
 * @return where.
 */
inline void *operator new(size_t size, void *where) noexcept {
    (void)size;
    return where;
}
#endif
#include <stdlib.h>

/*
 * The C interface of include/umskt/umskt.h. Only these functions are
 * exported from the shared library. The C++ classes stay internal.
 */

/** The opaque curve type of the C interface. */
struct PIDGEN3_Curve {
    PIDGEN3::Curve curve;
};

/* The values of the public header must agree with the internal values. */
static_assert(UMSKT_PK_LENGTH == PK_LENGTH, "UMSKT_PK_LENGTH");
static_assert(UMSKT_PIDGEN2_RETAIL == PIDGEN2::KEY_RETAIL && UMSKT_PIDGEN2_OFFICE == PIDGEN2::KEY_OFFICE &&
                  UMSKT_PIDGEN2_OEM == PIDGEN2::KEY_OEM && UMSKT_PIDGEN2_INVALID == PIDGEN2::KEY_INVALID,
              "UMSKT_PIDGEN2 types");
static_assert(UMSKT_PIDGEN2_BUFFER_SIZE == PIDGEN2::KEY_BUFFER_SIZE, "UMSKT_PIDGEN2_BUFFER_SIZE");
static_assert(UMSKT_CONFID_SUCCESS == SUCCESS && UMSKT_CONFID_ERR_UNLUCKY == ERR_UNLUCKY, "UMSKT_CONFID_ERR");

/**
 * Copy a product key into the fixed-size buffer of the PIDGEN3 functions.
 *
 * @param dst Destination buffer.
 * @param src Product key with 25 characters and no dashes, or NULL.
 */
static void copyKey(char (&dst)[PK_LENGTH + NULL_TERMINATOR], const char *src) {
    memset(dst, 0, sizeof(dst));
    if (src) {
        strncpy(dst, src, PK_LENGTH);
    }
}

/**
 * Get the version of the C interface of the library.
 */
int UMSKT_GetApiVersion(void) {
    return UMSKT_API_VERSION;
}

/**
 * Get the version string of the library.
 */
const char *UMSKT_GetVersionString(void) {
    return UMSKT_VERSION_STRING;
}

/**
 * Load the curve of a BINK from decimal strings.
 */
PIDGEN3_Curve *PIDGEN3_Curve_new(const char *p, const char *a, const char *b, const char *gx, const char *gy,
                                 const char *kx, const char *ky, const char *n, const char *k) {
    // malloc and placement new: the global operator new of some C++
    // libraries pulls in their exception code, which UMSKT does not use.
    void *memory = malloc(sizeof(PIDGEN3_Curve));
    if (!memory) {
        return NULL;
    }
    PIDGEN3_Curve *handle = new (memory) PIDGEN3_Curve();
    if (!handle->curve.load(p, a, b, gx, gy, kx, ky, n, k)) {
        PIDGEN3_Curve_free(handle);
        return NULL;
    }
    return handle;
}

/**
 * Free a curve from PIDGEN3_Curve_new().
 */
void PIDGEN3_Curve_free(PIDGEN3_Curve *curve) {
    if (curve) {
        curve->~PIDGEN3_Curve();
        free(curve);
    }
}

/**
 * Tell if a curve can generate keys.
 */
int PIDGEN3_Curve_canGenerate(const PIDGEN3_Curve *curve) {
    return curve && curve->curve.canGenerate() ? 1 : 0;
}

/**
 * Validate a BINK1998 product key.
 */
int PIDGEN3_BINK1998_Verify(const PIDGEN3_Curve *curve, const char *key) {
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    if (!curve || !key) {
        return 0;
    }
    copyKey(pKey, key);
    return PIDGEN3::BINK1998::Verify(curve->curve, pKey) ? 1 : 0;
}

/**
 * Generate a BINK1998 product key.
 */
int PIDGEN3_BINK1998_Generate(const PIDGEN3_Curve *curve, uint32_t serial, int upgrade,
                              char keyOut[UMSKT_PK_BUFFER_SIZE]) {
    char pKey[PK_LENGTH + NULL_TERMINATOR] = {0};
    if (!curve || !keyOut) {
        return 0;
    }
    if (!PIDGEN3::BINK1998::Generate(curve->curve, serial, upgrade != 0, pKey)) {
        return 0;
    }
    memcpy(keyOut, pKey, sizeof(pKey));
    return 1;
}

/**
 * Validate a BINK2002 product key.
 */
int PIDGEN3_BINK2002_Verify(const PIDGEN3_Curve *curve, uint32_t *serialOut, const char *key) {
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    DWORD serial = 0;
    int valid;
    if (!curve || !key) {
        return 0;
    }
    copyKey(pKey, key);
    valid = PIDGEN3::BINK2002::Verify(curve->curve, &serial, pKey) ? 1 : 0;
    if (serialOut) {
        *serialOut = serial;
    }
    return valid;
}

/**
 * Generate a BINK2002 product key.
 */
int PIDGEN3_BINK2002_Generate(const PIDGEN3_Curve *curve, uint32_t channelID, uint32_t authInfo,
                              int upgrade, uint32_t serialMin, uint32_t serialMax,
                              char keyOut[UMSKT_PK_BUFFER_SIZE]) {
    char pKey[PK_LENGTH + NULL_TERMINATOR] = {0};
    if (!curve || !keyOut) {
        return 0;
    }
    if (!PIDGEN3::BINK2002::Generate(curve->curve, channelID, authInfo, upgrade != 0, serialMin, serialMax, pKey)) {
        return 0;
    }
    memcpy(keyOut, pKey, sizeof(pKey));
    return 1;
}

/**
 * Validate a PIDGEN2 key and give its fields.
 */
int PIDGEN2_Verify(const char *key, PIDGEN2_KeyInfo *infoOut) {
    PIDGEN2::KeyInfo info;
    PIDGEN2::KeyType type = PIDGEN2::Validate(key, &info);
    if (infoOut) {
        infoOut->type = (int)info.type;
        infoOut->site = info.site;
        infoOut->serial = info.serial;
        infoOut->day = info.day;
        infoOut->year = info.year;
        infoOut->oemTail = info.oemTail;
    }
    return (int)type;
}

/**
 * Generate a PIDGEN2 key from its fields.
 */
int PIDGEN2_Generate(const PIDGEN2_KeyInfo *info, char keyOut[UMSKT_PIDGEN2_BUFFER_SIZE]) {
    PIDGEN2::KeyInfo in;
    if (!info || !keyOut) {
        return 0;
    }
    if (info->type < UMSKT_PIDGEN2_RETAIL || info->type > UMSKT_PIDGEN2_OEM) {
        keyOut[0] = 0;
        return 0;
    }
    in.type = (PIDGEN2::KeyType)info->type;
    in.site = info->site;
    in.serial = info->serial;
    in.day = info->day;
    in.year = info->year;
    in.oemTail = info->oemTail;
    return PIDGEN2::Generate(in, keyOut) ? 1 : 0;
}

/**
 * The C type of the confirmation ID constants: one ConfidParams.
 */
struct ConfirmationID_Params {
    umskt::confid::ConfidParams params;
};

/**
 * Get the name of the "Activation" entry of keys.json for a mode.
 */
const char *ConfirmationID_ActivationName(int mode) {
    if (!ConfirmationID::isValidMode(mode)) {
        return NULL;
    }
    return ConfirmationID::activationName((ConfidMode)mode);
}

/**
 * Load the constants of a product family from decimal strings.
 */
ConfirmationID_Params *ConfirmationID_Params_new(const char *p, const char *const x[6], const char *priv,
                                                 const char *iidKey) {
    umskt::confid::ConfidParams params;
    if (!umskt::confid::ConfidParams::fromDecimal(p, x, priv, iidKey, params)) {
        return NULL;
    }
    // malloc, as in PIDGEN3_Curve_new: the type is trivial, and some
    // targets have no global operator new.
    ConfirmationID_Params *out = (ConfirmationID_Params *)malloc(sizeof(ConfirmationID_Params));
    if (out) {
        out->params = params;
    }
    return out;
}

/**
 * Free constants from ConfirmationID_Params_new().
 */
void ConfirmationID_Params_free(ConfirmationID_Params *params) {
    free(params);
}

/**
 * Generate a confirmation ID from an installation ID.
 */
int ConfirmationID_Generate(const ConfirmationID_Params *params, const char *installationID,
                            char confirmationIDOut[UMSKT_CONFID_BUFFER_SIZE], int mode, const char *productID,
                            int overrideVersion) {
    if (!installationID || !confirmationIDOut) {
        return UMSKT_CONFID_ERR_TOO_SHORT;
    }
    if (!params || !ConfirmationID::isValidMode(mode)) {
        return UMSKT_CONFID_ERR_UNKNOWN_VERSION;
    }
    return ConfirmationID::Generate(params->params, installationID, confirmationIDOut, (ConfidMode)mode,
                                    productID, overrideVersion != 0);
}
