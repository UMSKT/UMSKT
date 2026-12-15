/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The C interface of libumskt. This header is plain C (C89 with
 * <stdint.h>) and C++. Programs in C, C++ and other languages with a C
 * foreign function interface can use it.
 *
 * Link with the static library: define UMSKT_STATIC before you include this
 * header (the CMake target and the pkg-config file do this for you).
 * Link with the shared library: no definition is necessary.
 *
 * Refer to doc/LIBRARY.md.
 */

#ifndef UMSKT_UMSKT_H
#define UMSKT_UMSKT_H

#include <stddef.h>
#include <stdint.h>

#include "umskt/version.h"

/* UMSKT_API marks the functions of the C interface. With Emscripten, the
 * functions stay in the WebAssembly module, so that JavaScript can call them. */
#if defined(__EMSCRIPTEN__)
#  include <emscripten/emscripten.h>
#  define UMSKT_API EMSCRIPTEN_KEEPALIVE __attribute__((visibility("default")))
#elif defined(UMSKT_STATIC)
#  define UMSKT_API
#elif defined(_WIN32) || defined(__CYGWIN__)
#  if defined(UMSKT_BUILDING_LIBRARY)
#    define UMSKT_API __declspec(dllexport)
#  else
#    define UMSKT_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) || defined(__clang__)
#  define UMSKT_API __attribute__((visibility("default")))
#else
#  define UMSKT_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** Version of the C interface. It changes when a function changes. */
#define UMSKT_API_VERSION 2

/** Characters in a product key, without dashes and terminator. */
#define UMSKT_PK_LENGTH 25

/** Size of a product key buffer: the key and a terminator. */
#define UMSKT_PK_BUFFER_SIZE (UMSKT_PK_LENGTH + 1)

/** Size of a confirmation ID buffer: 7 groups of 6 digits, 6 dashes and a terminator. */
#define UMSKT_CONFID_BUFFER_SIZE 49

/* Product families for ConfirmationID_Generate(). */
#define UMSKT_CONFID_MODE_WINDOWS 0    /**< Windows XP and Server 2003. */
#define UMSKT_CONFID_MODE_OFFICE_XP 1  /**< Office XP. */
#define UMSKT_CONFID_MODE_OFFICE_2K3 2 /**< Office 2003. Needs a product ID. */
#define UMSKT_CONFID_MODE_OFFICE_2K7 3 /**< Office 2007. Needs a product ID. */
#define UMSKT_CONFID_MODE_PLUS_DME 4   /**< Plus! Digital Media Edition. */
#define UMSKT_CONFID_MODE_OFFICE_ACC 5 /**< Office Accounting. */

/* Results of ConfirmationID_Generate(). */
#define UMSKT_CONFID_SUCCESS 0                 /**< The confirmation ID is ready. */
#define UMSKT_CONFID_ERR_TOO_SHORT 1           /**< The installation ID is too short. */
#define UMSKT_CONFID_ERR_TOO_LARGE 2           /**< The installation ID is too long. */
#define UMSKT_CONFID_ERR_INVALID_CHARACTER 3   /**< The installation ID has a character that is not a digit or a dash. */
#define UMSKT_CONFID_ERR_INVALID_CHECK_DIGIT 4 /**< A check digit of the installation ID is wrong. */
#define UMSKT_CONFID_ERR_UNKNOWN_VERSION 5     /**< The installation ID has an unknown version. */
#define UMSKT_CONFID_ERR_UNLUCKY 6             /**< No confirmation ID is possible for this installation ID. */

/* Types of PIDGEN2 keys (Windows 95, Windows NT 4.0, Office 97). */
#define UMSKT_PIDGEN2_INVALID 0 /**< Not a valid PIDGEN2 key. */
#define UMSKT_PIDGEN2_RETAIL 1  /**< Retail key: CCC-NNNNNNK. */
#define UMSKT_PIDGEN2_OFFICE 2  /**< Office 97 key: CCCE-NNNNNNK. */
#define UMSKT_PIDGEN2_OEM 3     /**< OEM key: DDDYY-OEM-0NNNNNK-TTTTT. */

/** Size of a PIDGEN2 key buffer: the longest key with dashes and a terminator. */
#define UMSKT_PIDGEN2_BUFFER_SIZE 24

/**
 * The fields of a PIDGEN2 key, without the check digits.
 * Retail and Office keys use site and serial. OEM keys use day, year,
 * serial and oemTail.
 */
typedef struct PIDGEN2_KeyInfo {
    int type;         /**< One of the UMSKT_PIDGEN2_ values. */
    uint32_t site;    /**< Site (channel) ID, 0 to 998. Not 333, 444, 555, 666, 777 or 888. */
    uint32_t serial;  /**< Serial without the check digit: 0 to 999999, or 0 to 99999 for OEM. */
    uint32_t day;     /**< OEM: day of the year, 1 to 366. */
    uint32_t year;    /**< OEM: last two digits of the year: 95 to 99, or 0 to 2. */
    uint32_t oemTail; /**< OEM: last group, 0 to 99999. */
} PIDGEN2_KeyInfo;

/**
 * The elliptic curve, the generator, the public key and (to generate keys)
 * the order and the private key of one BINK. The type is opaque.
 */
typedef struct PIDGEN3_Curve PIDGEN3_Curve;

/**
 * The constants of one confirmation ID product family, from the
 * "Activation" section of keys.json. The type is opaque.
 */
typedef struct ConfirmationID_Params ConfirmationID_Params;

/**
 * Get the version of the C interface of the library.
 *
 * @return UMSKT_API_VERSION of the library.
 */
UMSKT_API int UMSKT_GetApiVersion(void);

/**
 * Get the version of the library, for example "0.5.0" or "0.5.0-beta".
 *
 * @return UMSKT_VERSION_STRING of the library. Do not free it.
 */
UMSKT_API const char *UMSKT_GetVersionString(void);

/**
 * Load the curve of a BINK from decimal strings, as in keys.json.
 *
 * @param p Prime of the field.
 * @param a Curve coefficient a.
 * @param b Curve coefficient b.
 * @param gx Coordinate x of the generator G.
 * @param gy Coordinate y of the generator G.
 * @param kx Coordinate x of the public key K.
 * @param ky Coordinate y of the public key K.
 * @param n Order of G. NULL or "" to validate keys only.
 * @param k Private key. NULL or "" to validate keys only.
 * @return The curve, or NULL if a value is not valid or a point is not on
 *         the curve. Free it with PIDGEN3_Curve_free().
 */
UMSKT_API PIDGEN3_Curve *PIDGEN3_Curve_new(const char *p, const char *a, const char *b,
                                           const char *gx, const char *gy,
                                           const char *kx, const char *ky,
                                           const char *n, const char *k);

/**
 * Free a curve from PIDGEN3_Curve_new().
 *
 * @param curve The curve, or NULL.
 */
UMSKT_API void PIDGEN3_Curve_free(PIDGEN3_Curve *curve);

/**
 * Tell if a curve can generate keys.
 *
 * @param curve The curve.
 * @return 1 if the curve has the order and the private key, else 0.
 */
UMSKT_API int PIDGEN3_Curve_canGenerate(const PIDGEN3_Curve *curve);

/**
 * Validate a BINK1998 product key (Windows XP and earlier).
 *
 * @param curve The curve of the BINK.
 * @param key Product key: 25 characters, without dashes.
 * @return 1 if the key is valid, else 0.
 */
UMSKT_API int PIDGEN3_BINK1998_Verify(const PIDGEN3_Curve *curve, const char *key);

/**
 * Generate a BINK1998 product key.
 *
 * @param curve The curve of the BINK, with the order and the private key.
 * @param serial Serial: channel ID * 1000000 + sequence.
 * @param upgrade 1 for an upgrade key, else 0.
 * @param keyOut Receives the key: UMSKT_PK_BUFFER_SIZE bytes, without dashes.
 * @return 1 on success, else 0.
 */
UMSKT_API int PIDGEN3_BINK1998_Generate(const PIDGEN3_Curve *curve, uint32_t serial, int upgrade,
                                        char keyOut[UMSKT_PK_BUFFER_SIZE]);

/**
 * Validate a BINK2002 product key (Windows Server 2003 and later).
 *
 * @param curve The curve of the BINK.
 * @param serialOut Receives the serial of the key, if not NULL.
 * @param key Product key: 25 characters, without dashes.
 * @return 1 if the key is valid, else 0.
 */
UMSKT_API int PIDGEN3_BINK2002_Verify(const PIDGEN3_Curve *curve, uint32_t *serialOut, const char *key);

/**
 * Generate a BINK2002 product key.
 *
 * @param curve The curve of the BINK, with the order and the private key.
 * @param channelID Channel ID (0 to 999).
 * @param authInfo AuthInfo value (10 bits).
 * @param upgrade 1 for an upgrade key, else 0.
 * @param serialMin Lowest serial that is accepted.
 * @param serialMax Highest serial that is accepted.
 * @param keyOut Receives the key: UMSKT_PK_BUFFER_SIZE bytes, without dashes.
 * @return 1 on success, else 0.
 */
UMSKT_API int PIDGEN3_BINK2002_Generate(const PIDGEN3_Curve *curve, uint32_t channelID, uint32_t authInfo,
                                        int upgrade, uint32_t serialMin, uint32_t serialMax,
                                        char keyOut[UMSKT_PK_BUFFER_SIZE]);

/**
 * Validate a PIDGEN2 key. The type comes from the number of digits.
 *
 * @param key Key, with or without dashes. The "OEM" group is permitted.
 * @param infoOut Receives the fields of the key, if not NULL.
 * @return The UMSKT_PIDGEN2_ type of the key if it is valid, else UMSKT_PIDGEN2_INVALID.
 */
UMSKT_API int PIDGEN2_Verify(const char *key, PIDGEN2_KeyInfo *infoOut);

/**
 * Generate a PIDGEN2 key from its fields. The function adds the check digits.
 *
 * @param info Fields of the key. info->type selects the format.
 * @param keyOut Receives the key with dashes: UMSKT_PIDGEN2_BUFFER_SIZE bytes.
 * @return 1 on success. 0 if a field is out of range or not permitted.
 */
UMSKT_API int PIDGEN2_Generate(const PIDGEN2_KeyInfo *info, char keyOut[UMSKT_PIDGEN2_BUFFER_SIZE]);

/**
 * Get the name of the "Activation" entry of keys.json for a mode.
 *
 * @param mode One of the UMSKT_CONFID_MODE_ values.
 * @return The entry name, for example "Windows XP", or NULL for an unknown
 *         mode. Do not free it.
 */
UMSKT_API const char *ConfirmationID_ActivationName(int mode);

/**
 * Load the constants of a product family from decimal strings, as in the
 * "Activation" section of keys.json.
 *
 * @param p The prime of the field ("p").
 * @param x The six curve coefficients ("x" "0" to "5"), lowest degree first.
 * @param priv The secret divisor multiplier ("priv").
 * @param iidKey The key of the installation ID ("iid_key").
 * @return The constants, or NULL if a value is not valid. Free them with
 *         ConfirmationID_Params_free().
 */
UMSKT_API ConfirmationID_Params *ConfirmationID_Params_new(const char *p, const char *const x[6],
                                                           const char *priv, const char *iidKey);

/**
 * Free constants from ConfirmationID_Params_new().
 *
 * @param params The constants, or NULL.
 */
UMSKT_API void ConfirmationID_Params_free(ConfirmationID_Params *params);

/**
 * Generate a confirmation ID from an installation ID.
 *
 * @param params The constants of the product family of the mode: the
 *               "Activation" entry that ConfirmationID_ActivationName(mode) names.
 * @param installationID Installation ID. Dashes and spaces are permitted.
 * @param confirmationIDOut Receives the confirmation ID: UMSKT_CONFID_BUFFER_SIZE bytes.
 * @param mode Product family: one of the UMSKT_CONFID_MODE_ values. Other values give UMSKT_CONFID_ERR_UNKNOWN_VERSION.
 * @param productID Product ID, for UMSKT_CONFID_MODE_OFFICE_2K3 and
 *                  UMSKT_CONFID_MODE_OFFICE_2K7. Else NULL.
 * @param overrideVersion 1 to skip the version check of the installation ID, else 0.
 * @return UMSKT_CONFID_SUCCESS, or one of the UMSKT_CONFID_ERR_ values.
 *         UMSKT_CONFID_ERR_UNKNOWN_VERSION also if params is NULL.
 */
UMSKT_API int ConfirmationID_Generate(const ConfirmationID_Params *params, const char *installationID,
                                      char confirmationIDOut[UMSKT_CONFID_BUFFER_SIZE], int mode,
                                      const char *productID, int overrideVersion);

#ifdef __cplusplus
}
#endif

#endif /* UMSKT_UMSKT_H */
