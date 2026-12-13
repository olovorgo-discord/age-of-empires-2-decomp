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
for x86 and CMake 4.2.3. It compiled 1,171 production reconstruction
translation units and 14 recovered native test translation units. The main
output is `build/windows-msvc-x86/aoe2_generic_reconstruction.lib`.

## First PC-native source promotion

| Item | Value |
|---|---|
| Target function | `0x00419E60` through `0x00419EF2`, inclusive |
| Machine-code size | 147 bytes |
| Candidate interval | 160 bytes through `0x00419F00` |
| Calling convention evidence | `thiscall` with no stack arguments |
| Allocation helper | `0x006137B0` |
| Graphic-surface constructor | `0x005A2250` |
| Graphic-surface initializer | `0x005A24D0` |
| Diagnostic name | `Full Map Buffer` |
| Source file | `src/pc/render/full_map_buffer_419e60.cpp` |
| Verification status | Compiles in the MSVC x86 build. Byte-equivalence verification is still pending. |

The translated routine allocates a `0x208`-byte graphic-surface object,
constructs it with the diagnostic name `Full Map Buffer` and type value `1`,
stores it at `RenderManager + 0x33C`, and initializes it from the render target
at `+0x20` plus the two dimension fields at `+0x18` and `+0x1C` of the object
referenced from `+0x340`.

## Source corpus scope

| Corpus group | Translation-unit count |
|---|---:|
| Selected high-level C++ sources | 1,185 |
| Production reconstruction units in `aoe2_generic_reconstruction.lib` | 1,171 |
| Recovered native test units | 14 |
| Promoted PC-native production source units | 1 |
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
