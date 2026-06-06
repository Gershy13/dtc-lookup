#include "dtc_lookup.h"
#include "dtc_lookup_private.h"
#include <stdio.h>

// Each manufacturers/*.cpp defines one DTCTable and declares it extern here.
// To add a new manufacturer: create manufacturers/your_make.cpp, then add an extern declaration and a pointer entry in ALL_TABLES below.

extern const DTCTable DTC_TABLE_GENERIC;
extern const DTCTable DTC_TABLE_GM_OPEL;

static const DTCTable* ALL_TABLES[] = {
    &DTC_TABLE_GENERIC,
    &DTC_TABLE_GM_OPEL,
};

const char* lookupDTC(uint16_t dtc)
{
    for (const DTCTable *t : ALL_TABLES) {
        const char *r = bsearchDTC(*t, dtc);
        if (r) return r;
    }
    return nullptr;
}

const char* formatDTCCode(uint16_t dtc)
{
    static char buf[6];
    const char systems[] = "PCBU";
    snprintf(buf, sizeof(buf), "%c%04X", systems[(dtc >> 14) & 0x3], dtc & 0x3FFF);
    return buf;
}

const char* lookupDTCFull(uint16_t dtc)
{
    static char buf[128];
    const char *desc = lookupDTC(dtc);
    if (!desc) return nullptr;
    snprintf(buf, sizeof(buf), "%s: %s", formatDTCCode(dtc), desc);
    return buf;
}

// Two-byte convenience overloads — delegate to the uint16_t versions above.
const char* lookupDTC(uint8_t hi, uint8_t lo)     { return lookupDTC(    (uint16_t)hi << 8 | lo); }
const char* formatDTCCode(uint8_t hi, uint8_t lo)  { return formatDTCCode((uint16_t)hi << 8 | lo); }
const char* lookupDTCFull(uint8_t hi, uint8_t lo)  { return lookupDTCFull((uint16_t)hi << 8 | lo); }
