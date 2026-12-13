# Render-data loader at 0x00418F30

## Scope

The readable local 1.0c image is:

- File: `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256: `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`
- Function slot: `0x00418F30` through `0x00419400`
- Callable code: `0x00418F30` through `0x004193F6`
- Alignment bytes: `0x004193F7` through `0x004193FF`
- Inventory size: `1,232` bytes

The exact instruction listing is preserved in
[`loader_418f30_disassembly.txt`](loader_418f30_disassembly.txt). The source
slice is
[`src/pc/render/render_data_loader_418f30.cpp`](../src/pc/render/render_data_loader_418f30.cpp).

## Calling convention

The routine is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds `RenderManager`. It uses an SEH prologue, saves `EBX`, `EBP`, `ESI`, and
`EDI`, and converges on one cleanup path at `0x004193D0`.

The principal helper calls are:

| Address | Purpose |
|---|---|
| `0x006137B0` | Allocate memory |
| `0x006137BE` | Free memory |
| `0x00542B70` | Construct the `0x110`-byte reader from a path |
| `0x00542D10` | Open the reader |
| `0x00542CE0` | Close, replace the path, and reopen |
| `0x00542DD0` | Close the reader |
| `0x00542EA0` | Read an exact byte count |
| `0x00419400` | Build the terrain blend tables |
| `0x004DB010` | Construct the dynamically generated SLP object |

The `0x004DB010` helper removes four stack bytes on return. The reconstruction
declares it as `extern "C" void *__stdcall`.

## Reader layout and semantics

`src/pc/render/binary_file_reader.h` models the target object:

```text
+0x000  char     path[0x105]
+0x105  bool     open
+0x106  uint8_t  padding[2]
+0x108  HANDLE   handle
+0x10C  uint32_t file size
sizeof  0x110
```

Opening an already open reader seeks to zero, ignores the seek result, and
returns true. A new open uses `CreateFileA` with `GENERIC_READ`,
`FILE_SHARE_READ`, and `OPEN_EXISTING`. A failed CreateFile stores the
invalid-handle value and `0xFFFFFFFF` as the file size. On success
`GetFileSize` records the length, `SetFilePointer` moves to zero, and the open
flag is published afterward. If `GetFileSize` fails, the original stores
`0xFFFFFFFF`, leaves the returned Win32 handle in place, and keeps the open
flag false. A later close therefore returns false without closing that handle.

Reading requires an open handle, a non-null destination, a positive signed
size, and an exact `ReadFile` result. The original read helper follows the
same rules.

## Input formats

The loader opens seven files in this order:

| File | Retail size | Layout |
|---|---:|---|
| `DATA\VIEW_ICM.DAT` | 327,680 | Ten fixed `0x8000`-byte blocks |
| `DATA\STEMPLET.DAT` | 7,208 | Seventeen size-prefixed blocks |
| `DATA\FilterMaps.dat` | 300,124 | Seventeen size-prefixed blocks |
| `DATA\LightMaps.dat` | 73,800 | Eighteen size-prefixed blocks |
| `DATA\PatternMasks.dat` | 164,000 | Forty size-prefixed blocks |
| `DATA\blendomatic.dat` | 741,518 | Two consumed header words and nine groups |
| `DATA\LoqMaps.dat` | 124,623 | Seventeen size-prefixed blocks |

Every size-prefixed block begins with a little-endian `uint32_t` size. A zero
size stores a null pointer and skips the payload read. A non-zero size is
always allocated before the payload is read.

Each `STemplet` block carries two offsets at `+0x14` and `+0x18`. The loader
adds the allocated block address to both fields after reading. Retail templates
repeat the raw offset `0x1C` at `+0x14` and use raw offsets `0xE0`, `0x80`,
`0x140`, or `0xE0` at `+0x18`.

## RenderManager and blend-group layouts

The loader observes these `RenderManager` offsets:

| Field | Offset | Count or size |
|---|---:|---:|
| View ICM blocks | `+0x384` | 10 pointers |
| Terrain templates | `+0x3AC` | 17 pointers |
| Filter map blocks | `+0x3F0` | 17 pointers |
| LOQ map blocks | `+0x434` | 17 pointers |
| Light map blocks | `+0x478` | 18 pointers |
| Pattern mask blocks | `+0x4C0` | 40 pointers |
| Blend groups | `+0x560` | 9 groups |
| Blend coordinate span | `+0xB24` | 49 words |
| Blend mask table | `+0xBE8` | 1 pointer |
| Blend combination table | `+0xBEC` | 1 pointer |
| Dynamically generated SLP object | `+0xBF0` | 1 pointer |

The critical `BlendGroup` layout is:

```text
+0x00  uint32_t   layer count
+0x04  uint32_t * mode table
+0x08  void *     layer rows[31]
+0x84  uint8_t    active flags[31]
+0xA3  uint8_t    alignment[1]
sizeof 0xA4
```

`0x00419610` verifies this interpretation independently. It frees the pointer
at group `+0x04`, iterates and clears thirty-one pointers from group `+0x08`,
clears thirty-one flags from group `+0x80` relative to `+0x564`, and advances
by `0xA4`.

`blendomatic.dat` starts with the words nine and thirty-one. The original reads
both words but encodes both counts as immediate loop bounds. Each group has one
`uint32_t` entry count, thirty-one active bytes, one count-by-four mode table,
and one count-byte row for every non-zero active byte. An active byte is
normalized to one before it is stored. Inactive row pointers stay null.

The local retail `blendomatic.dat` has nine groups. Every group has `2,353`
entries and activates all thirty-one rows. The decoder consumes the complete
741,518-byte file with no tail.

The loader makes this retail allocation sequence:

| Step | Allocations |
|---|---:|
| Reader | 1 |
| View ICM blocks | 10 |
| Terrain templates | 17 |
| Filter blocks | 17 |
| Light blocks | 18 |
| Pattern blocks | 40 |
| Blend groups | 9 × 32 = 288 |
| LOQ blocks | 17 |
| Blend tables | 2 |
| Dynamically generated SLP object | 1 |
| Total | 411 |

## Coordinate span, success publication, and failure behavior

The loader writes the odd sequence `1, 5, ..., 97` twenty-five times forward
from `+0xB24` and backward from `+0xBE4`. The 49-word span ends at `+0xBE8`
because the two streams overlap at `+0xB84`.

After building the blend tables, the routine allocates `0x1C` bytes for a
dynamically generated SLP object and constructs it through `0x004DB010` using
the terrain-template pointer. On success it writes one to the global flag at
`0x00683CC0` and stores the address of the ten view-ICM pointers in the global
pointer at `0x00683C80`.

Every input, allocation, and read failure jumps to the common cleanup path. The
original closes and frees only the reader. Assets allocated before a failure
remain owned by `RenderManager`.

## Verification evidence

The C++ regression was driven red before implementation. Building
`aoe2_pc_loader_test` against the original header first rejected
`offsetof` use inside the still-incomplete `BlendGroup`. After moving those
assertions outside the type, the same target rejected the old layout because
`BlendGroup` had no `layerCount`, `layerTable`, or `layerRows` members and its
active flags were still expected at `+0x84`. The intended static assertions
were therefore observed before the implementation was promoted.

The authoritative green command was:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean run completed with exit code 0 and executed 1,214 C++ build jobs.
CMake reported eight promoted PC-native production translation units, 1,178
PC production units, and 17 recovered and PC-native test units. The build
verified all three reference binaries and regenerated the PC inventory. CTest
passed both `aoe2_pc_render_tests` and `aoe2_pc_loader_tests`. The explicit
retail loader executable then loaded the local retail data and reported
`411` verified allocations. This test compares every decoded byte with its
input file and associates every allocation with its manager field or success
object.

The focused Python integration gate was also driven red and green:

```powershell
python -m pytest -q tests/test_pc_target.py
```

The red run failed because the test still pinned the old 1,177 production,
1,192 selected, and 15 test-unit counts. After extending the test to the
loader, both loaders, the retail harness, and the expanded ABI assertions,
the same command passed all nine tests. `flake8 tests/test_pc_target.py`
also passed.

The broader native-Windows pytest environment is not a green baseline. After
installing `requirements-dev.txt`, one collection error came from the
Unix-only `fcntl` import in `scripts/agy`. Ignoring `tests/test_agy_delegate.py`,
the full run produced 808 passed, 4192 skipped, 1093 failed, 221 errors, and
34 deselected in 426.31 seconds. Visible causes include an outdated MinGW
5.3 standard-library configuration, missing administrator rights for symlinks,
and legacy matcher toolchain assumptions. These environmental results do not
replace the successful clean MSVC x86 gate. Repository-wide `flake8` also has
a large pre-existing backlog, while the changed `tests/test_pc_target.py`
passes its focused flake8 gate.

The clean MSVC build emits pre-existing warnings in older reconstruction
units, including unused-local warnings and repeated-symbol `LNK4006` messages
for historical overlapping PS2 test units. No new loader-specific warning or
error remains.

## Verification and limits

The synthetic native test `aoe2_pc_loader_test` uses mock target helpers and
small fixture files. It verifies the complete allocation order, template
rebasing, blend-group decoding, coordinate span, blend-table samples, success
globals, and reader cleanup after missing input.

The optional retail native test `aoe2_pc_loader_retail_test` takes the local
game install directory as its argument. It loads the real seven `DATA` files
through the promoted routine, compares every decoded payload with its source
file, and verifies all `411` retail allocations.

Neither test proves machine-code equivalence. The promoted source is a
behavioral reconstruction and byte-equivalence verification remains pending.
