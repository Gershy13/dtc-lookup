#pragma once
#include <stdint.h>

struct DTCEntry {
    uint16_t    code;
    const char *desc;
};

struct DTCTable {
    const DTCEntry *entries;
    int             count;
};

static inline const char* bsearchDTC(const DTCTable &t, uint16_t code)
{
    int left = 0, right = t.count - 1;
    while (left <= right) {
        int mid = (left + right) / 2;
        if (t.entries[mid].code == code) return t.entries[mid].desc;
        if (t.entries[mid].code <  code) left  = mid + 1;
        else                             right = mid - 1;
    }
    return nullptr;
}
