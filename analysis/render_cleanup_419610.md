# Render-data cleanup at 0x00419610

## Scope

The readable local 1.0c image has the following identity and extent.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`
- Inventory symbol slot `0x00419610` through `0x004197D0`
- Callable code `0x00419610` through `0x004197C7`
- Alignment bytes `0x004197C8` through `0x004197CF`
- Symbol-slot size 448 bytes
- Callable-code size 440 bytes
- Symbol-slot SHA-256 `DF0054E2520557978A24E172A6E6945FBF90F156E14E854FC523665C6F4921D8`

The exact instruction listing is preserved in
[`render_cleanup_419610_disassembly.txt`](render_cleanup_419610_disassembly.txt).
The promoted source slice is
[`src/pc/render/render_data_cleanup_419610.cpp`](../src/pc/render/render_data_cleanup_419610.cpp).

The only observed direct call is at `0x00418887`, inside the larger cleanup
routine at `0x00418810`. Before that call, `0x00418810` clears the global
success flag at `0x00683CC0` and the global table pointer at `0x00683C80`.
Routine `0x00419610` itself does not touch those globals.

## Calling convention and helper calls

The routine is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds `RenderManager`. It saves `EBX`, `EBP`, `ESI`, and `EDI`.

The reconstructed helper calls are listed below.

| Address | Purpose |
|---|---|
| `0x006137BE` | Free a buffer or object |
| `0x00586640` | Clean the render-support object referenced from `+0x110` |
| `0x004DB110` | Destroy a dynamically generated SLP object |

The render-support object pointer is retained after cleanup. `0x00586640`
cleans internal buffers and objects while the `RenderManager` continues to own
the support object. The dynamically generated SLP pointer at `+0xBF0` is
destroyed, released, and cleared when it is non-null.

## Participating RenderManager fields

| Field | Offset | Cleanup behavior |
|---|---:|---|
| Render-support object | `+0x110` | Callback receives pointer, pointer is retained |
| View ICM blocks | `+0x384` | 10 pointers are freed and cleared |
| Terrain templates | `+0x3AC` | 17 pointers are freed and cleared |
| Filter map blocks | `+0x3F0` | 17 pointers are freed and cleared |
| LOQ map blocks | `+0x434` | 17 pointers are freed last |
| Light map blocks | `+0x478` | 18 pointers are freed and cleared |
| Pattern mask blocks | `+0x4C0` | 40 pointers are freed and cleared |
| Blend groups | `+0x560` | Rows and mode tables are released |
| Group mode tables | group `+0x04` | Released and cleared |
| Blend mask table | `+0xBE8` | Released and cleared |
| Blend combination table | `+0xBEC` | Released and cleared |
| Dynamically generated SLP object | `+0xBF0` | Destroyed, released, and cleared |

The exact blend-group layout remains the one verified from `0x00418F30`,
`0x00419400`, and teardown at `0x00419610`.

```text
+0x00  uint32_t   entry count
+0x04  uint32_t * mode table
+0x08  void *     layer rows[31]
+0x84  uint8_t    active flags[31]
+0xA3  uint8_t    alignment[1]
sizeof 0xA4
```

## Exact release order

The routine releases data in this order.

1. The ten view-ICM blocks.
1. The seventeen terrain templates.
1. The seventeen filter blocks.
1. The eighteen light blocks.
1. The forty pattern-mask blocks.
1. Each of the nine blend groups.
1. The blend mask table.
1. The blend combination table.
1. The render-support object cleanup callback.
1. The dynamically generated SLP object, when present.
1. The seventeen LOQ blocks.

Within each blend group the routine walks all thirty-one row pointers. For a
non-null row it frees the row, clears the row pointer, and clears the matching
active flag. A null row leaves its active flag untouched. After walking the
rows, the routine frees and clears the group mode table.

The blend-group entry count is intentionally preserved. This is a meaningful
ABI and behavior detail, because the mode table pointer is cleared while the
count remains for later diagnostics or reuse.

## Fully loaded retail free count

Against the local retail files, `0x00418F30` makes 411 allocations, including
the reader. The loader frees the reader during its own cleanup, leaving 410
live allocations in `RenderManager`.

`0x00419610` then frees the following.

| Resource | Free calls |
|---|---:|
| View ICM blocks | 10 |
| Terrain templates | 17 |
| Filter blocks | 17 |
| Light blocks | 18 |
| Pattern blocks | 40 |
| Blend rows | 9 × 31 = 279 |
| Blend mode tables | 9 |
| Blend mask table | 1 |
| Blend combination table | 1 |
| Dynamically generated SLP object | 1 |
| LOQ blocks | 17 |
| Total cleanup frees | 410 |

Together with the loader's reader free, the complete retail load-and-release
cycle accounts for all 411 allocations.

The render-support cleanup callback and dynamically generated SLP destructor
each execute exactly once in this retail cycle.

## Verification and limits

The red build was created before the production implementation. It rejected
the missing `RenderSupportObject` field, `ReleaseRenderData` method, and the
required `RenderManager` ABI assertions. It then found a test-only missing
equality operation for `CleanupEvent`. Those failures were corrected before
the production behavior was accepted.

The native CTest `aoe2_pc_cleanup_tests` records every free, render-support
callback, and dynamic-SLP destructor. It verifies the complete event order,
null handling, cleared arrays and lookup tables, retention of the
render-support owner, preservation of every blend-group entry count, and that
active flags clear only for rows that were actually released.

After validating every retail render-data byte,
`aoe2_pc_loader_retail_test` invokes `ReleaseRenderData`. It confirms that
the render-support callback and dynamic-SLP destructor each execute once and
that all 411 retail allocations are freed exactly once.

The authoritative green command was the following.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean run completed with exit code 0 and executed 1,224 C++ build jobs.
CMake reported ten promoted PC-native production units, 1,180 PC production
units, and 19 recovered and PC-native test units. The run verified all three
reference binaries, regenerated the PC inventory, and passed all four
PC-native CTest executables. Explicit retail execution passed the
411-allocation render-data load-and-release cycle and the terrain edge-loader
check.

Machine-code equivalence is still pending. The promoted source is a behavioral
and ABI reconstruction, and the helper routines at `0x00586640` and
`0x004DB110` are represented by declared target helpers in the modern build
rather than fully reconstructed here.
