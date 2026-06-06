# dtc-lookup

OBD2 Diagnostic Trouble Code (DTC) lookup library for Arduino and ESP32.

Pass a DTC from an OBD2 Mode 03 response — as a `uint16_t` word or as two raw bytes — and get back a description string, a formatted code, or both combined.

- **SAE J2012 / ISO 15031-6 generic codes** — P0, P2, C0, B0, U0 ranges, valid for any OBD2 vehicle
- **Three output formats** — description only, code string only (`"P0171"`), or combined (`"P0171: System Too Lean"`)
- **Flexible input** — pass a `uint16_t` word directly from your CAN frame, or split `hi`/`lo` bytes, both work
- **Binary search** — O(log n) lookup across 366 entries
- **Extensible** — add a new manufacturer file without touching the core

---

## Currently Supported Codes:


| File          | Standard / Make          | Applies to                                    | Code ranges                       | Systems covered                                                                                                                                                          | Entries |
| ------------- | ------------------------ | --------------------------------------------- | --------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------- |
| `generic.cpp` | SAE J2012 / ISO 15031-6  | All OBD2 vehicles (1996+)                     | P0xxx, P2xxx, C0xxx, B0xxx, U0xxx | Fuel & air metering, O2 sensors, fuel trim, injectors, ignition & misfire, EGR & EVAP, idle & speed control, transmission, ABS/chassis, airbag/restraints, network comms | 244     |
| `gm_opel.cpp` | GM manufacturer-specific | GM, Opel/Vauxhall, Chevrolet, Buick, Cadillac | P1xxx                             | O2 & fuel sensors, fuel/air metering, ignition, idle & speed, A/C, cruise control, PCM/ECM faults, immobiliser, transmission                                             | 122     |


---

## Installation

### PlatformIO

Add to your `platformio.ini`:

```ini
lib_deps =
    https://github.com/Gershy13/dtc-lookup
```

Or search for `dtc-lookup` in the PlatformIO library registry once published.

### Arduino IDE

Search for **DTC Lookup** in the Library Manager (Sketch → Include Library → Manage Libraries).

---

## Usage

### 1. Include the library

```cpp
#include "dtc_lookup.h"
```

### 2. Get the DTC value from your CAN library

All three functions accept **either** a single `uint16_t` word **or** two separate bytes — use whichever form your CAN library gives you, both are identical:

```cpp
// If your library gives you a 16-bit word directly (e.g. ESP32 TWAI, many MCP2515 wrappers):
uint16_t dtc = (uint16_t)(frame.data[0] << 8) | frame.data[1];
lookupDTCFull(dtc);

// If your library gives you a raw byte buffer:
lookupDTCFull(payload[i], payload[i + 1]);
```

Skip any pair where both bytes are `0x00` — that means "no code stored".

How the bytes encode the code number


| Bits        | Meaning                                      |
| ----------- | -------------------------------------------- |
| 7–6 of `hi` | System: `00`=P, `01`=C, `10`=B, `11`=U       |
| 5–4 of `hi` | `00`=generic/SAE, `01`=manufacturer-specific |
| 3–0 of `hi` | First hex digit of the code number           |
| `lo`        | Last two hex digits of the code number       |


Example — P0171 (`uint16_t` = `0x0171`):

```
hi = 0x01  →  00 00 0001  (P-type, generic, digit 1)
lo = 0x71  →  digits 7 and 1
```

### 3. Call the lookup

There are three functions depending on what you need:

#### Description only — `lookupDTC()`

Returns the fault description string, or `nullptr` if the code is not in the library.

```cpp
const char *desc = lookupDTC(0x0171);       // uint16_t form
const char *desc = lookupDTC(0x01, 0x71);   // two-byte form
// → "System Too Lean (Bank 1)"   or nullptr

if (desc)
    Serial.println(desc);
else
    Serial.println("Unknown code");
```

#### Code string only — `formatDTCCode()`

Formats the value into the standard code string. **Always succeeds**, even for codes not in the library — useful for logging unknown codes without a table lookup.

```cpp
const char *code = formatDTCCode(0x0171);       // uint16_t form
const char *code = formatDTCCode(0x01, 0x71);   // two-byte form
// → "P0171"   (always returns a valid string)

Serial.println(code);
```

#### Code + description — `lookupDTCFull()`

Combines both into a single ready-to-display string, or returns `nullptr` if the code is not found.

```cpp
const char *full = lookupDTCFull(0x0171);       // uint16_t form
const char *full = lookupDTCFull(0x01, 0x71);   // two-byte form
// → "P0171: System Too Lean (Bank 1)"   or nullptr

if (full)
    Serial.println(full);
else
    Serial.println("Unknown code");
```

### 4. API reference

Each function accepts either a `uint16_t` or two `uint8_t` bytes — pick whichever matches your data.


| Function        | Returns                             | On unknown code              |
| --------------- | ----------------------------------- | ---------------------------- |
| `lookupDTC`     | Description string                  | `nullptr`                    |
| `formatDTCCode` | Code string e.g. `"P0171"`          | Formatted code (never fails) |
| `lookupDTCFull` | `"P0171: System Too Lean (Bank 1)"` | `nullptr`                    |


> **Note:** Each function returns a pointer to a small internal static buffer — the standard pattern for embedded C/C++ (same as the C standard library's `strerror()`). Do not hold onto the pointer across two calls to the same function; copy the string first if you need to store it.

---

## File structure

```
src/
    dtc_lookup.h             Public API — include this in your sketch
    dtc_lookup.cpp           Dispatcher: iterates ALL_TABLES, calls bsearchDTC()
    dtc_lookup_private.h     Internal: DTCEntry, DTCTable, bsearchDTC()
    manufacturers/
        generic.cpp          SAE J2012 generic codes (all OBD2 vehicles)
        gm_opel.cpp          GM / Opel / Vauxhall manufacturer-specific P1 codes
```

`dtc_lookup.h` lives in `src/` alongside the rest of the library source. Arduino IDE and PlatformIO both add `src/` to the include path automatically, so `#include "dtc_lookup.h"` works from any sketch.

---

## Contributing

Pull requests are welcome. Please follow these guidelines:

- One file per manufacturer in `manufacturers/`
- Table must be **sorted ascending** by packed code — add a comment at the top of the file noting the sort requirement
- Use the existing files as a template
- Source your codes (service manual, OBD documentation, community databases) — a comment at the top of the file is enough
- No vehicle-specific comments in the table itself
- Add a row to the [Supported codes](#supported-codes) table in your PR
  - File Name
  - Standard/Make
  - Applies to (relevant cars/manufacturers)
  - Code Ranges
  - Systems Covered
  - Entries (total codes for this file)

### Adding a manufacturer

Use the `manufacturers/gm_opel.cpp` file as an example, replace the table with your entries, then declare it in `dtc_lookup.cpp`:

1. Create `src/manufacturers/your_make.cpp`

```cpp
#include "../dtc_lookup_private.h"

static const DTCEntry ENTRIES[] = {
    // Sorted ascending by packed code (hi<<8)|lo
    {0x1001, "Your fault description"},
    {0x1002, "Another fault description"},
    // ...
};

const DTCTable DTC_TABLE_YOUR_MAKE = {
    ENTRIES,
    (int)(sizeof(ENTRIES) / sizeof(ENTRIES[0]))
};
```

1. Register it in `dtc_lookup.cpp` — two lines:

```cpp
// Add extern declaration with the others at the top:
extern const DTCTable DTC_TABLE_YOUR_MAKE;

// Add a pointer in ALL_TABLES:
static const DTCTable* ALL_TABLES[] = {
    &DTC_TABLE_GENERIC,
    &DTC_TABLE_GM_OPEL,
    &DTC_TABLE_YOUR_MAKE,   // ← add this
};
```

> **Important:** entries within each table must be sorted ascending by the packed `uint16_t` code value `(hi << 8) | lo`. The binary search will silently return wrong results if they are not.

---

