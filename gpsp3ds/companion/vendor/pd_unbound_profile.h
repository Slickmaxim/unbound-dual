// Exact additional ROM profiles for Unbound Dual. GPL-3.0.
#ifndef PD_UNBOUND_PROFILE_H
#define PD_UNBOUND_PROFILE_H
#include <stdint.h>
struct pd_text;
struct pd_unbound_profile {
    const char *sha1, *label;
    char language;
    const struct pd_text *text;
    uint32_t itemDescs, speciesInfo, speciesToNational, frontPics, palettes;
    uint32_t learnsets, monIconTable, itemIconTable;
    uint32_t normalFontCRC, normalWidthsCRC;
    uint32_t smallFontCRC, statusGfxCRC, partyGfxCRC;
    // ROM address of the mapsec name table when the port moved the pointer's
    // literal pool but kept the table itself (0: read the stock literal).
    uint32_t mapsecsTable;
};
// Unknown patches are deliberately not accepted by filename or game header.
const struct pd_unbound_profile* pd_unbound_profile(const char* sha1);
// The English 2.1.1.1 build shares its type numbering with the localised profiles.
void pd_unbound_en_text(struct pd_text* text);
#endif
