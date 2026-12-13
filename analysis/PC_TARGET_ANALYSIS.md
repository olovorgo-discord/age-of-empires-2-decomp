# PC target analysis

## Reference images

| File | Size | SHA-256 | Role |
|---|---:|---|---|
| `orig/AGE2_X1_1_0C_EN/age2_x1.exe` | 344,863 | `83F79C176160C2F246BB61ADBAE665753AFF66DCFB72011FBE9D8D5F225E6B9F` | Retail SafeDisc loader |
| `orig/AGE2_X1_1_0C_EN/age2_x1.icd` | 2,699,309 | `A57EE3B6B2A0E5AC566DB215F846E73FC659E69FA0CAAF72E111167777514E11` | Retail SafeDisc-protected game image |
| `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe` | 2,699,309 | `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E` | Readable local 1.0c game image |

The expansion loader is a 32-bit PE with approximately 159 KB of code. Its
section names are `.txt`, `.text`, and `.txt2`, its linker version is 5.10, and
its Rich header identifies Visual Studio 97 SP3 tooling.

The `.icd` is also a 32-bit PE, but its `.text` section is 2,257,305 bytes. Its
linker version is 6.0 and its section names include the SafeDisc markers
`THIS_COD`, `THIS_DAT`, and `Inf32Dat`. Comparing the local retail `.icd` with
the readable image shows 2,442,480 differing bytes out of 2,699,309, or 90.485
percent of the file. The protected `.text` region has entropy 8.000, while the
readable `.text` region has entropy 6.514. This establishes that the `.icd` is
the substantial protected game image and that the expansion-folder loader is
only the outer executable.

## Readable image inventory

The analysis tool records all hashes and emits JSON and CSV evidence under
`artifacts/pc`.

| Metric | Value |
|---|---:|
| Image base | `0x00400000` |
| Entry point | `0x00617522` |
| `.text` virtual size | 2,257,305 bytes |
| `THIS_COD` virtual size | 47,481 bytes |
| Imports | 255 |
| Strings | 22,081 |
| Potential entry points | 4,809 |
| High-confidence entries | 651 |
| Direct-call entries | 650 |
| Image entry evidence | 1 |
| Pointer-only entries | 3,297 |
| Candidates with semantic hints | 122 |
| Conservative semantic hint assignments | 174 |
| MSVC `push ebp; mov ebp, esp` prologue hits | 208 |
| MSVC `push esi; mov esi, ecx` prologue hits | 742 |

Direct calls and the PE entry point form the high-confidence set.
Pointer-sized data words that resolve into executable sections form the larger
candidate set. Many of those pointer hits are likely C++ virtual or callback
methods, but an address in that range is not by itself proof of a function
boundary. The CSV evidence field separates the categories so later work can
promote or discard entries. `semantic_anchors.json` records the 122
string-backed candidates, their referenced strings, and their conservative
hints.

The heuristic RTTI scanner found no MSVC type descriptors. The readable image
still contains substantial C++ behavior and log strings such as
`RGE_Game_World::update()`, `TRIBE_Player::update()`, and
`UnitAIModule::->update()`. Future naming work therefore needs behavioral
recovery and source-history clues. A ready-made RTTI symbol table is absent.

## Verified build

The following command performs a clean MSVC x86 build, verifies all three
reference binaries, generates the PC inventory, and compiles all selected
reconstruction and native test translation units.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean build completed with exit code 0 using Visual Studio 2026 MSVC 14.50
for x86 and CMake 4.2.3. It compiled 1,177 production reconstruction
translation units and 15 recovered and PC-native test translation
units. The 15 test units comprise 14 recovered native tests and one modern
PC-native behavior test. The main
output is `build/windows-msvc-x86/aoe2_generic_reconstruction.lib`.

## PC-native source promotions

All seven promoted routines are 32-bit `thiscall` methods. Six have no stack
arguments. The reconstructed `GraphicSurface`
type is modeled as `0x208` bytes. `0x00419E40` takes one stack argument and removes four bytes on
return. Their source cites the target address range and unresolved helper
addresses. Byte-equivalence verification remains pending.

| Target range | Machine-code size | Behavior | Source |
|---|---:|---|---|
| `0x00419400` to `0x004195CD` | 462 bytes | Build the terrain blend mask and combination tables | `src/pc/render/blend_tables_419400.cpp` |
| `0x00419E40` to `0x00419E52` | 19 bytes | Store the full-map mode and lazily construct the full-map buffer | `src/pc/render/full_map_mode_419e40.cpp` |
| `0x00419E60` to `0x00419EF2` | 147 bytes | Construct and initialize the full-map buffer | `src/pc/render/full_map_buffer_419e60.cpp` |
| `0x00419F00` to `0x00419F34` | 53 bytes | Release the full-map buffer and clear the full-map mode | `src/pc/render/full_map_buffer_419f00.cpp` |
| `0x00419F40` to `0x00419F56` | 23 bytes | Select the active render target | `src/pc/render/active_render_target_419f40.cpp` |
| `0x0041A440` to `0x0041A46A` | 43 bytes | Release the terrain buffer | `src/pc/render/terrain_buffer_41a440.cpp` |
| `0x0041A470` to `0x0041A67B` | 524 bytes | Construct, resize, and rebuild the terrain buffer and its two layers | `src/pc/render/terrain_buffer_41a470.cpp` |

The candidate interval for `0x00419400` extends through `0x00419E40`; its
machine code ends at `0x004195CD`. The candidate interval for `0x00419E40` extends through `0x00419E60`. The
interval for `0x00419E60` extends through `0x00419F00`. The interval for
`0x00419F00` extends through `0x00419F40`. The interval for `0x00419F40`
extends through `0x00419F60`. The interval for `0x0041A440` extends through
`0x0041A470`. The interval for `0x0041A470` extends through `0x0041A680`.

The blend-table builder at `0x00419400` allocates two `0x400` tables, stored at
`RenderManager +0xBE8` and `+0xBEC`, and enumerates all `0x100` combination
indices. Low bits select codes in this order:

| Selection bit | Code |
|---|---:|
| Bit 0 | `0x13` |
| Bit 1 | `0x12` |
| Bit 2 | `0x10` |
| Bit 3 | `0x11` |

Disable bits operate in pairs: bit 4 clears `0x13` and `0x12`, bit 5 clears
`0x12` and `0x10`, bit 6 clears `0x10` and `0x11`, and bit 7 clears `0x11`
and `0x13`. Upper nibbles `0x1` through `0xF` append codes `0x0C`, `0x04`,
`0x17`, `0x00`, `0x15`, `0x19`, `0x1D`, `0x08`, `0x16`, `0x14`, `0x1C`,
`0x18`, `0x1B`, `0x1A`, and `0x1E`, respectively. Upper nibble `0x0` appends
nothing. The mask table is the union of `1 << selected_code`; it does not
include the `0xFF` padding. Each four-byte tuple is padded with `0xFF`.

The terrain constructor at `0x0041A470` returns true when both terrain
dimensions are zero. For nonzero dimensions it allocates a `0x208`-byte
surface, constructs it as `Terrain Buffer` with type `0`, stores it at
`RenderManager +0x344`, and initializes it with mode `1`. For a positive
height it resizes that surface, clears the fields at `+0x2E4` and `+0x2E8`,
updates its offsets with `(0, 0)`, destroys and frees any previous two layers,
allocates two `0x7C`-byte replacements, and initializes each with:

| Layer-initialization argument | Observed expression for width `W` and height `H` |
|---|---|
| Twice padded extent | `2 * (H + 0x1C2)` |
| Padded extent | `H + 0x1C2` |
| Stride | `0x50` |
| Left coordinate | `-200` |
| Right coordinate | `H + 0xF9` |
| Maximum cell count | `0x28` |

Finally, each layer receives signed bounds `(0, 0, W - 1, H - 1)`.

The full-map mode routine stores its argument at `RenderManager +0x338`
and calls the full-map construction routine only when the value is nonzero.
The active render-target getter returns the full-map surface only when the
mode is exactly `1` and the surface is non-null. Otherwise it returns the
primary render target at `RenderManager +0x20`.

The full-map construction routine allocates a `0x208`-byte graphic-surface
object through `0x006137B0`, constructs it through `0x005A2250`, stores it at
`RenderManager + 0x33C`, and initializes it through `0x005A24D0` using the
render target at `+0x20` and dimension fields `+0x18` and `+0x1C` of the object
referenced from `+0x340`.

The two release routines destroy a `GraphicSurface` through `0x005A2390`, free
its storage through `0x006137BE`, and null their owning fields. The full-map
release also clears the full-map mode at `RenderManager + 0x338`. The
terrain-surface field is at `RenderManager + 0x344`.

`src/pc/render/pc_render_test.cpp` supplies mock implementations for the target
helpers and verifies allocation size, construction arguments, initializer
arguments, destruction, deallocation, no-op release behavior, and resulting
field states. CTest registers this executable as `aoe2_pc_render_tests`.

## Source corpus scope

| Corpus group | Translation-unit count |
|---|---:|
| Selected high-level C++ sources | 1,192 |
| Production reconstruction units in `aoe2_generic_reconstruction.lib` | 1,177 |
| Recovered native test units | 14 |
| Promoted PC-native production source units | 7 |
| Modern PC-native behavior test units | 1 |
| Remaining PlayStation 2 and KCET C++ units | 775 |
| Remaining PlayStation 2 and KCET C units | 29 |
| Remaining PlayStation 2 headers | 2 |

The current modern PC build intentionally excludes the PlayStation 2 KCET, MSL,
and overlay layers. The remaining PC reconstruction gaps are concentrated in
unresolved platform and engine symbols.

## Current limitations

The current build is a large static reconstruction corpus. A runnable and
byte-identical replacement game executable is still pending. Many
target-specific symbols remain unresolved and several reconstructed translation
units still overlap at source boundaries. A trusted PC function-name map is
also still pending. The inventory supplies 122 string-backed semantic anchor
candidates for that work.

A public upstream issue states that a contributor has a 1.0c function map with
all functions matched, but that map has not been released. Integrating or
recreating an equivalently strong PC symbol map is the highest-value next step
for turning the readable image into a source reconstruction with measurable
function-level coverage.
