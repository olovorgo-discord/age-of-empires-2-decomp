# Dynamically generated SLP constructor at 0x004DB010

## Scope

The readable local 1.0c image has the following identity and extent.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`
- Inventory symbol slot `0x004DB010` through `0x004DB110`
- Callable code `0x004DB010` through `0x004DB104`
- Alignment bytes `0x004DB105` through `0x004DB10F`
- Symbol-slot size 256 bytes
- Callable-code size 245 bytes
- Symbol-slot SHA-256 `82F03424B12124DB8356B36D10BE778F2EC53133B94D00E799CB483DE326F6E7`
- Instruction count 98

The exact instruction listing is preserved in
[`dynamic_slp_4db010_disassembly.txt`](dynamic_slp_4db010_disassembly.txt).
The promoted source slice is
[`src/pc/render/dynamic_slp_4db010.cpp`](../src/pc/render/dynamic_slp_4db010.cpp).

## Calling convention

The routine is a 32-bit x86 `thiscall` method with one stack argument. `ECX`
holds the newly allocated `DynamicSlp` object of `0x1C` bytes. The stack
argument is the first loaded STemplet block. It removes four argument bytes
with `ret 4` and returns `this` in `EAX`.

The reconstructed helper call is `0x006146C3`. That allocator receives the
complete internal-buffer size as its only stack argument and returns the
internal buffer pointer in `EAX`.

The original does not check the allocator result. If `0x006146C3` returns
null, the constructor stores `null + 0x20` in the object and then writes
through the null allocation pointer at `+0x04`. The modern reconstruction
preserves this unchecked behavior.

## Input terrain-template layout

The stack argument points to the first `STemplt.DAT` block loaded and
relocated by `0x00418F30`.

| Field | Offset | Meaning |
|---|---:|---|
| Width | `+0x00` | Template width |
| Height | `+0x04` | Number of entries in each table |
| Origin X | `+0x08` | Frame origin X |
| Origin Y | `+0x0C` | Frame origin Y |
| Pixel storage size | `+0x10` | Reserved byte count following the two tables |
| First table | `+0x14` | Runtime pointer to `height` 32-bit entries |
| Second table | `+0x18` | Runtime pointer to `height` 32-bit entries |
| Total size | `0x1C` | Fixed descriptor size |

An earlier draft of the render-data loader passed the address of the
seventeen-pointer `terrainTemplates` array. The original assembly at
`0x004193A0` loads `terrainTemplates[0]` into `ECX` and pushes that first
block pointer. The loader and its tests were corrected before this slice was
promoted.

A second draft typed the two relocated descriptor fields as `uint32_t *` and
used pointer addition with the block address. That produced scaled pointer
arithmetic and corrupted the relocated addresses. The synthetic loader test
caught the mismatch. The reconstruction now converts each pointer to
`uintptr_t`, adds the block address, and converts the sum back to
`uint32_t *`.

## DynamicSlp object layout

The `0x1C`-byte object is allocated separately by `0x006137B0` at
`0x00419387`.

| Field | Offset | Constructor value |
|---|---:|---|
| Format | `+0x00` | `1` |
| Internal allocation size | `+0x04` | Complete internal buffer size |
| Frame array | `+0x08` | Null |
| Internal allocation | `+0x0C` | Pointer from `0x006146C3` |
| Frame table | `+0x10` | Internal allocation `+0x20` |
| Valid flag | `+0x14` | True |
| Frame count | `+0x18` | One |
| Total size | `0x1C` | Fixed object size |

The frame-array and frame-count fields are also consumed by the destructor at
`0x004DB110`. That destructor remains unresolved in the modern build.

## Internal buffer layout

The internal allocation size is

```text
0x40 + height * 8 + pixelDataSize
```

Its layout is fixed.

| Region | Offset | Size |
|---|---:|---:|
| Signature | `+0x00` | 4 bytes |
| Format | `+0x04` | 4 bytes |
| Name | `+0x08` | 24 bytes |
| Frame table | `+0x20` | 32 bytes |
| First table | `+0x40` | `height * 4` bytes |
| Second table | `+0x40 + height * 4` | `height * 4` bytes |
| Reserved pixel storage | `+0x40 + height * 8` | `pixelDataSize` bytes |

The signature is `0x322E304E`. The format value is one. The name is the exact
24-byte string `Dynamically GeneratedSLP`.

The frame table contains eight 32-bit words.

| Word | Value |
|---|---|
| 0 | `0x40 + height * 4` |
| 1 | `0x40` |
| 2 | Zero |
| 3 | Zero |
| 4 | Template width |
| 5 | Template height |
| 6 | Template origin X |
| 7 | Template origin Y |

The constructor copies both height-sized tables and leaves the reserved pixel
storage unchanged.

## Retail first template

The local retail first STemplet block has these values.

| Field | Retail value |
|---|---:|
| Width | 97 |
| Height | 49 |
| Origin X | 0 |
| Origin Y | 0 |
| Pixel storage size | 2,924 |
| First-table offset before relocation | 28 |
| Second-table offset before relocation | 224 |

The retail internal allocation size is therefore

```text
0x40 + 49 * 8 + 2924 = 3380
```

The first table begins with `0x00300030` and ends with the same value. The
second table begins with 456 and ends with 2921. These values are checked by
the retail render-data test.

## Verification and limits

The red build was created before the production implementation. It rejected
the missing `TerrainTemplate` and `DynamicSlp` types and their ABI assertions.
After adding those types, it found one test-only pointer-type mismatch. Those
errors were corrected before the production behavior was accepted.

The native CTest `aoe2_pc_dynamic_slp_tests` verifies the exact object layout,
one internal allocation, allocation size, signature, format, 24-byte name,
eight-word frame table, both copied tables, returned `this` pointer, and the
unchanged reserved pixel area.

The synthetic render-data test verifies that the loader passes the first
template descriptor and that the resulting object is stored at
`RenderManager +0xBF0`.

The retail render-data test loads the real first STemplet block and verifies
the complete 3,380-byte internal allocation, its header, frame table, first
and last values from both tables, and its separation from the 411 allocations
made through `0x006137B0`.

The authoritative green command was the following.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean run completed with exit code 0 and executed 1,229 C++ build jobs.
CMake reported eleven promoted PC-native production units, 1,181 PC production
units, and 20 recovered and PC-native test units. It verified all three
reference binaries and regenerated the PC inventory. All five PC-native CTest
executables passed. Explicit retail execution verified the 411-allocation
render-data load-and-release cycle, its dynamic SLP, and the terrain edge
loader.

The focused integration gate also passed after the corrections.

```powershell
python -m flake8 tests/test_pc_target.py
python -m pytest -q tests/test_pc_target.py
```

The result was nine passing tests.

Machine-code equivalence is still pending. The promoted source is a behavioral
and ABI reconstruction, and `0x006146C3` is represented by a declared target
helper rather than fully reconstructed here.
