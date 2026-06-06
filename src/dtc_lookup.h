#pragma once
#include <stdint.h>

// All three functions come in two forms:
//   (uint16_t dtc)        — pass the raw 16-bit word directly from a CAN frame
//   (uint8_t hi, uint8_t lo) — pass the two bytes separately
// Both forms are equivalent; use whichever matches what your CAN library gives you.

// Returns the description string for a DTC, or nullptr if not found.
// e.g. lookupDTC(0x0171) → "System Too Lean (Bank 1)"
const char* lookupDTC(uint16_t dtc);
const char* lookupDTC(uint8_t hi, uint8_t lo);

// Returns the formatted DTC code string. Always succeeds (even for unknown codes).
// e.g. formatDTCCode(0x0171) → "P0171"
const char* formatDTCCode(uint16_t dtc);
const char* formatDTCCode(uint8_t hi, uint8_t lo);

// Returns the code and description together, or nullptr if not found.
// e.g. lookupDTCFull(0x0171) → "P0171: System Too Lean (Bank 1)"
const char* lookupDTCFull(uint16_t dtc);
const char* lookupDTCFull(uint8_t hi, uint8_t lo);
