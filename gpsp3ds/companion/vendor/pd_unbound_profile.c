// Unbound Dual extra ROM profiles; GPL-3.0.
// Runtime table pointers were verified against the respective ROM's code.
#include "pd_unbound_profile.h"
#include <stddef.h>
#include <string.h>
extern const struct pd_text pd_text_unbound_es;
extern const struct pd_text pd_text_unbound_es_sinza;
extern const struct pd_text pd_text_unbound_es_2111;
extern const struct pd_text pd_text_unbound_za;
extern const struct pd_text pd_text_unbound_de;
static const struct pd_unbound_profile profiles[] = {
    {
        "5a4354488753896608125d4dbdaa33451b1fbeb7", "Unbound Z-A Megas (English)",
        'E', &pd_text_unbound_za,
        0x095FBC90, 0x0963BC90, 0x09FF7C70, 0x09FE6C64, 0x09FEBE84,
        0x09FF10A4, 0x09FF252C, 0x096040BC, 0x4EEA4916, 0xC3CEC263, 0xEAEF5632, 0xA431E0C0, 0, 0
    },
    {
        "d5b312465c0a95bcb6428bd61cc170994a2a65fc", "Unbound ES v1.08",
        'S', &pd_text_unbound_es,
        0x095FBC90, 0x0963BC90, 0x09FF7C70, 0x09FE6C64, 0x09FEBE84,
        0x09FF10A4, 0x09FF252C, 0x096040BC, 0xF95367FD, 0x51A98C02, 0xE80D98B8, 0xA431E0C0, 0, 0
    },
    {
        "117449bd7822fad0db293a4f7e364787e4f8543a", "Unbound ES v1.08 sinza",
        'S', &pd_text_unbound_es_sinza,
        0x08876200, 0x099E0C9C, 0x09A41FEC, 0x09A1D5B4, 0x09A32BDC,
        0x09A2457C, 0x09A217FC, 0x0825A554, 0xF95367FD, 0x51A98C02, 0xE80D98B8, 0xA431E0C0, 0, 0
    },
    {
        "1104054a3061b35b85b04757fbca5a3686cca60c", "Unbound ES 2.1.1.1",
        'S', &pd_text_unbound_es_2111,
        0x08876200, 0x099E0C9C, 0x09A41FEC, 0x09A1D5B4, 0x09A32BDC,
        0x09A2457C, 0x09A217FC, 0x0825A554, 0x4EEA4916, 0xC3CEC263, 0xEAEF5632, 0x75613347, 0, 0
    },
    // The German port keeps the mapsec name table at 0x083f1CAC but patched
    // the code that loads it, so its literal at 0xC0C94 no longer points there.
    // Its fonts and party backdrop sit at the stock addresses but carry the
    // German graphics, so their CRCs differ from the English fingerprints and
    // are given here; the status art is still found by fingerprint.
    {
        "24cd4082d89760d02e3563c1c3bc9704b7a80dbf", "Unbound DE 2.1.1.1 (Port 2.1.0)",
        'D', &pd_text_unbound_de,
        0x08876200, 0x099E0C9C, 0x09A41FEC, 0x09A1D5B4, 0x09A32BDC,
        0x09A2457C, 0x09A217FC, 0x0825A554, 0x28F5BD03, 0xC3CEC263, 0xD5606BB7, 0, 0x41B3DA66, 0x083f1CAC
    },
    {
        "87d1485eaa64e242d39874add766a34f46cd9b32", "Unbound RU 2.1.1.1 (P.E.)",
        'R', NULL,
        0x08876200, 0x099E0C9C, 0x09A41FEC, 0x09A1D5B4, 0x09A32BDC,
        0x09A2457C, 0x09A217FC, 0x0825A554, 0xF2E91A15, 0x22A7EE5D, 0x8C9C1492, 0xDA5F5B3B, 0x8BFBF30A, 0
    }
};
const struct pd_unbound_profile* pd_unbound_profile(const char* sha1) {
    if (!sha1) return NULL;
    for (unsigned i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++)
        if (!strcmp(sha1,profiles[i].sha1)) return &profiles[i];
    return NULL;
}
