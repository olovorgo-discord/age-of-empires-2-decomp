# Terrain edge loader at 0x00418BD0

## Scope

The readable local 1.0c image has the following identity and extent.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`
- Inventory symbol slot `0x00418BD0` through `0x00418F30`
- Callable code `0x00418BD0` through `0x00418F26`
- Alignment bytes `0x00418F27` through `0x00418F2F`
- Symbol-slot size 864 bytes
- Symbol-slot SHA-256 `2EF1BEFB91A54E222898C5C26274DDA4B4C7E2C76600EE6FC0894712473900EA`

The exact instruction listing is preserved in
[`edge_loader_418bd0_disassembly.txt`](edge_loader_418bd0_disassembly.txt).
The promoted source slice is
[`src/pc/render/edge_data_loader_418bd0.cpp`](../src/pc/render/edge_data_loader_418bd0.cpp).

The routine is called from `0x00418B44`, immediately before the render-data
loader at `0x00418F30`. The `RenderManager` cleanup routine at `0x00418810`
later releases the two database pointers loaded here.

## Calling convention and helper calls

The routine is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds `RenderManager`. It saves `EBX`, `EBP`, `ESI`, and `EDI` and converges on
the cleanup block at `0x00418F00`.

The reconstructed helper calls are listed below.

| Address | Purpose |
|---|---|
| `0x006137B0` | Allocate memory |
| `0x006137BE` | Free memory |
| `0x00542B70` | Construct the `0x110`-byte reader from a path |
| `0x00542D10` | Open the reader |
| `0x00542CE0` | Close, replace the path, and reopen |
| `0x00542EA0` | Read an exact byte count |
| `0x00542DD0` | Close the reader |

Three allocations occur on the success path. One reader is allocated first,
followed by one complete buffer for each retail file. Only the reader is
destroyed and freed during cleanup. The two database buffers remain owned by
`RenderManager`.

The original checks the first allocation and clears the reader register when
it is null, but it still passes that null pointer to the open helper at
`0x00542D10`. That helper reads `reader + 0x105`, so the original takes an
access fault under ordinary Win32 paging. The portable reconstruction returns
from `LoadEdgeData` instead. This exceptional allocation path is documented
and is not asserted by the native tests.

## Input files

| File | Retail size | SHA-256 | Loaded into | Group layout |
|---|---:|---|---|---|
| `DATA\TILEEDGE.DAT` | 209,287 | `BD537716C53ABBC7788A01B970982B3D61775D70F1E4A05071F42ECE8D5C712B` | `RenderManager +0x198` | 47 pairs of 32-bit words |
| `DATA\BLKEDGE.DAT` | 84,471 | `8785C8C00B0CADCBB4EA82953FB4C92619B53E9F9450DBA1589CB381493FC7A8` | `RenderManager +0x19C` | 47 32-bit words |

Both files begin with seventeen little-endian 32-bit relative offsets. The
loader adds the allocated base address to all seventeen words. It then follows
each relocated word as a group pointer.

The retail `TILEEDGE.DAT` group offsets are listed below.

```text
0x00044 0x02e8f 0x04a20 0x08e52 0x0bf2b 0x0efd7 0x10b68 0x14fee
0x16b5b 0x1afcf 0x1cb60 0x20f92 0x2406b 0x27117 0x28c72 0x2d03b
0x300e1
```

Each TILEEDGE group contains forty-seven 8-byte pairs. The loader adds the
allocated base address to every non-zero 32-bit field and leaves a zero field
equal to zero. The retail file has 17 groups, 799 pairs, and 1,598 32-bit
fields. None of those fields is zero.

The retail `BLKEDGE.DAT` group offsets are listed below.

```text
0x00044 0x01357 0x01e4e 0x039aa 0x04d2f 0x060d8 0x06be1 0x08773
0x0929d 0x0ae56 0x0b94d 0x0d4a9 0x0e82e 0x0fbd7 0x1070a 0x122c9
0x1364e
```

Each BLKEDGE group contains forty-seven 32-bit words. The loader adds the
allocated base address to every non-zero word and preserves a zero word. The
retail file has 799 words, and none of them is zero.

The group offsets are much farther apart than the 47-item tables themselves.
The bytes after each table are retained unchanged in the allocated database
buffers. Only the seventeen group offsets and the fields inside each table are
relocated.

## Edge transition table

A 256-byte table begins at `RenderManager +0x1B4`. The routine first fills all
256 bytes with `0xFF`.

An arrangement is unusable when any of these conditions is true.

- Bit 7 is set and bit 0 or bit 3 is set.
- Bit 6 is set and bit 2 or bit 3 is set.
- Bit 5 is set and bit 1 or bit 2 is set.
- Bit 4 is set and bit 0 or bit 1 is set.

The first pass assigns sequential values only when bit 4 is set, bits 0 and 1
are clear, and the arrangement remains usable. The thirteen retail-canonical
assignments follow.

| Arrangement | Stored value |
|---|---:|
| `0x10` | 0 |
| `0x14` | 1 |
| `0x18` | 2 |
| `0x1C` | 3 |
| `0x30` | 4 |
| `0x38` | 5 |
| `0x50` | 6 |
| `0x70` | 7 |
| `0x90` | 8 |
| `0x94` | 9 |
| `0xB0` | 10 |
| `0xD0` | 11 |
| `0xF0` | 12 |

Every remaining `0xFF` entry goes through a reduction pass. Higher bits
supersede lower opposing bits in the following order.

- Bit 7 clears bits 3 and 0.
- Bit 6 clears bits 3 and 2.
- Bit 5 clears bits 2 and 1.
- Bit 4 clears bits 1 and 0.

The routine packs the surviving bits and copies the transition for that
reduced arrangement. If the reduced arrangement remains unsupported, the entry
stays `0xFF`. Exactly 128 entries are populated and 128 entries remain
`0xFF` on retail data.

## Verification and limits

The synthetic CTest `aoe2_pc_edge_loader_tests` writes small files with both
retail layouts. It includes deliberate zero fields to verify that zero
relocations are preserved. It checks the three-allocation sequence, every
relocated byte, the complete 256-byte transition table, and cleanup after
deleted input.

The same executable accepts the local game install directory as an optional
argument. In retail mode it changes to that directory, loads the real
`TILEEDGE.DAT` and `BLKEDGE.DAT`, and compares every relocated byte with the
retail inputs. It verifies all three retail allocations and the complete
transition table.

The first red build rejected the missing `tileEdgeData`, `blockEdgeData`,
`edgeTransitionTable`, and `LoadEdgeData` members. It also found a test-only
constant bit 3 that prevented the expected reduction. Those errors were
corrected before the production implementation was accepted.

Two later disassembly reviews corrected errors that the first mutually matching
tests had concealed. The canonical transition pass is controlled by bit 4 and
requires bits 0 and 1 to be clear. An initial implementation and comparator
used bit 5. The group widths were also corrected. TILEEDGE groups contain 47
8-byte pairs, while BLKEDGE groups contain 47 four-byte words. The initial
draft had those layouts reversed. Both corrections were verified against the
retail files before the clean build.

The authoritative green command was the following.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean run completed with exit code 0 and executed 1,219 C++ build jobs.
CMake reported nine promoted PC-native production units, 1,179 PC production
units, and 18 recovered and PC-native test units. It verified all three
reference binaries and regenerated the PC inventory. CTest passed
`aoe2_pc_render_tests`, `aoe2_pc_loader_tests`, and
`aoe2_pc_edge_loader_tests`. Explicit retail execution passed the 411-allocation
render-data check and the terrain edge-loader check.

The focused integration gate also passed after the corrections with these commands.

```powershell
python -m flake8 tests/test_pc_target.py
python -m pytest -q tests/test_pc_target.py
```

The result was nine passing tests.

Machine-code equivalence is still pending. The promoted source is a behavioral
and ABI reconstruction, and no original-compiler byte comparison has been made
for this routine.
