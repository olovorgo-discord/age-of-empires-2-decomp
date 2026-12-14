# Terrain-layer destructor

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Destructor at 0x00422FC0

- Inventory grouping `0x00422FC0` through `0x00423050`
- Callable code `0x00422FC0` through `0x00423048`
- Seven NOP bytes `0x00423049` through `0x0042304F`
- Following method begins at `0x00423050`
- Grouping size 144 bytes
- Callable-code size 137 bytes
- Grouping instruction count 64
- Callable-code instruction count 57
- Grouping SHA-256 `C04C878593368CEDF1BF8B3FDA18803C78BD7C96AF7E72D66B820B8CE3EB123A`

The exact grouping listing is preserved in
[`terrain_layer_destructor_422fc0_disassembly.txt`](terrain_layer_destructor_422fc0_disassembly.txt).
The promoted source slice is
[`src/pc/render/terrain_layer_destructor_422fc0.cpp`](../src/pc/render/terrain_layer_destructor_422fc0.cpp).

## Calling convention

`0x00422FC0` is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds a `TerrainLayer` object. It saves `ESI` and `EDI`, uses `ESI` as the
object pointer, uses `EDI` as the element index, and returns with `RET`.

## Recovered layout

The constructor at `0x00422EF0` allocates a `0x7C`-byte object and establishes
the following offsets relevant to destruction.

| Field | Offset |
|---|---:|
| Primary pointer array | `+0x00` |
| Secondary pointer array | `+0x04` |
| Element count | `+0x08` |
| Auxiliary array | `+0x58` |
| Auxiliary array | `+0x5C` |
| Auxiliary array | `+0x60` |
| Auxiliary array | `+0x6C` |
| Total recovered object size | `0x7C` |

The still-packed middle region from `+0x10` through `+0x57` and the region
around `+0x64` through `+0x6B` remain positional until the constructor and its
mutators are reconstructed.

## Destruction behavior

The method reads the signed element count at `+0x08`.

| Condition | Result |
|---|---|
| Count is zero or negative | Skip the element loop |
| Count is positive | Dereference the primary array and visit every element in index order |
| Primary element is non-null | Release it through `0x006139B4` |
| Primary element is null | Skip that element release |
| Primary array | Release it only when non-null after the loop |
| Secondary or auxiliary array is non-null | Release it through `0x006139B4` |
| Secondary or auxiliary array is null | Skip that array release |

The release order is:

1. Every non-null pointer in the primary array, in increasing index order.
2. The primary array at `+0x00`.
3. The secondary array at `+0x04`.
4. The auxiliary array at `+0x58`.
5. The auxiliary array at `+0x5C`.
6. The auxiliary array at `+0x60`.
7. The auxiliary array at `+0x6C`.

The original method dereferences the primary array whenever the element count is
positive and does not add a null check before those element accesses. After the
loop it reloads the primary array and releases it only when that pointer is
non-null. None of the object fields or array elements are cleared.
The destructor does not release the `TerrainLayer` object itself. Both
`0x0041A470` and
`0x00418810` call the destructor first and then release the owning object
through `0x006137BE`.

## Call-site relationship

The terrain-buffer constructor at `0x0041A470` maintains two `TerrainLayer`
objects at `RenderManager +0x354` and `+0x358`. Before replacing either object
it now calls the reconstructed `TerrainLayer::Destroy()` method directly and
then releases the object storage.

The `RenderManager` scalar destructor at `0x00418810` performs the same
direct method call on both non-null layer pointers before freeing their
storage. This removes the previous pointer-argument test seam at
`0x00422FC0` from both call paths.

## Verification

`src/pc/render/pc_render_test.cpp` first calls `Destroy()` on a zero-count
layer whose `+0x00` primary array is null while its other five arrays are
non-null. The test verifies exactly five releases, proving that the post-loop
primary-array check is preserved and that no field is cleared.

The same test populates both allocated layer objects before its second
`EnsureTerrainBuffer()` call. The primary layer has a two-element primary array
containing one non-null pointer and one null pointer. The secondary layer has a
negative element count. The test verifies:

- Thirteen new releases across the two rebuilt layers.
- One element release from the primary array.
- Null primary-array entries are skipped.
- A negative count skips all element releases.
- All six non-null array pointers of each layer are released in exact order.
- The layer object pointers are subsequently freed through `0x006137BE`.
- No layer field or element pointer is cleared by the destructor.
- The full harness records 18 releases, five from the direct null-primary case
  and 13 from the two rebuilt layers.

`src/pc/render/pc_render_manager_destroy_test.cpp` supplies two live
`TerrainLayer` objects to the `RenderManager` destructor. It verifies the same
primary two-element/null-entry case, the same negative-count case, all
thirteen release events, the two outer object frees, and the preservation of
every field after destruction.

The final clean MSVC x86 build used the corrected post-loop primary-array
check and completed with exit code 0. CMake reported 21 promoted PC-native
source units, 1,191 production reconstruction translation units, and 23
recovered and PC-native test translation units. The build executed 1,258 Ninja
edges, passed all eight PC-native CTest cases, verified all three pinned
reference binaries, and passed both retail-data checks.

The compiled object confirms the public method shape as
`?Destroy@TerrainLayer@pc@aoe2@@QAEXXZ`, a public `void __thiscall`
member with no arguments. Its COFF `.text$mn` section is `0x88` bytes, one byte
larger than the original callable span. It contains the same field offsets,
signed-count element loop, element null check, post-loop primary-array null
check, five remaining array null checks, seven release-call sites, and
non-clearing behavior. It loads `ECX` into `EDI`, uses `ESI` as the element
index, loads `+0x08` before entering the loop and again as the loop bound, and
returns through `RET`.

Compared with the original callable, the reconstructed object swaps the saved
callee registers and index roles, emits alignment padding before the loop, and
increments the index before comparing it to the reloaded count. These are code
shape differences only. Observable release conditions, release order, field
preservation, and the 32-bit `thiscall` ABI are preserved.

## Limits

Machine-code equivalence is still pending. The promoted method preserves the
recovered `thiscall` ABI, field offsets, loop behavior, release order, and
non-clearing behavior. The constructor at `0x00422EF0`, its mutators, and the
middle of the `TerrainLayer` layout remain future reconstruction targets.
