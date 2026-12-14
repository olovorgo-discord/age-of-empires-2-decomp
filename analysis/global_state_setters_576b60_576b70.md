# Global-state setters

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Setter at 0x00576B60

- Inventory grouping `0x00576B60` through `0x00576B70`
- Callable code `0x00576B60` through `0x00576B6C`
- Three NOP bytes `0x00576B6D` through `0x00576B6F`
- Grouping size 16 bytes
- Callable-code size 13 bytes
- Grouping instruction count 6
- Callable-code instruction count 3
- Grouping SHA-256 `30723AA78189B82732D8C906F1A5A50CF74F2AE51143A7F1210DCCB5D6AA0096`
- Callable bytes `8b 44 24 04 89 81 44 01 00 00 c2 04 00`

The exact grouping listing is preserved in
[`global_state_setter_576b60_disassembly.txt`](global_state_setter_576b60_disassembly.txt).
The promoted source slice is
[`src/pc/render/global_state_setter_576b60.cpp`](../src/pc/render/global_state_setter_576b60.cpp).

### Setter at 0x00576B70

- Inventory grouping `0x00576B70` through `0x00576B80`
- Callable code `0x00576B70` through `0x00576B7C`
- Three NOP bytes `0x00576B7D` through `0x00576B7F`
- Grouping size 16 bytes
- Callable-code size 13 bytes
- Grouping instruction count 6
- Callable-code instruction count 3
- Grouping SHA-256 `1ECD422E20023130F3691B6E14D925C777F6C4431D58FA0CD0F438C80F81B03D`
- Callable bytes `8b 44 24 04 89 81 48 01 00 00 c2 04 00`

The exact grouping listing is preserved in
[`global_state_setter_576b70_disassembly.txt`](global_state_setter_576b70_disassembly.txt).
The promoted source slice is
[`src/pc/render/global_state_setter_576b70.cpp`](../src/pc/render/global_state_setter_576b70.cpp).

## Calling conventions and layout

Both routines are 32-bit x86 `thiscall` methods with one four-byte stack
argument. `ECX` holds a `GlobalStateObject` and `EAX` is used only as the
transient argument register. Each method loads the argument from `ESP + 0x04`,
stores it at its target field, and removes four argument bytes with `ret 4`.

| Field | Offset |
|---|---:|
| Positional state field 144 | `+0x144` |
| Positional state field 148 | `+0x148` |
| Minimum recovered object size | `0x14C` |

The field names remain positional because the surrounding code has not yet
established their higher-level meanings.

## Behavior

`0x00576B60` stores its argument at `GlobalStateObject +0x144`.

`0x00576B70` stores its argument at `GlobalStateObject +0x148`.

Neither method tests the object pointer, alters any other field, saves a
register, or returns a value.

## RenderManager relationship

`0x00418810` reads the global object pointer from `0x0078795C`. If the pointer
is non-null, it calls `0x00576B60` with argument zero. It then reloads the
pointer from `0x0078795C` and calls `0x00576B70` with argument zero. The
promoted scalar destructor preserves this null check and the pointer reload
between the two calls.

Because both setters are now promoted as
`GlobalStateObject::SetStateField144()` and
`GlobalStateObject::SetStateField148()`, the scalar destructor calls the
reconstructed methods directly and no longer routes them through pointer
argument test seams.

## Verification

`src/pc/render/pc_render_manager_destroy_test.cpp` supplies a live
`GlobalStateObject`. It first calls each setter directly with a distinct
nonzero argument and verifies that each method stores only its own field. It
then seeds distinct nonzero sentinel values in both fields and runs the scalar
destructor once and both deleting-destructor flags cases. The release callback
observes both sentinel values at the `+0x34C` release and observes both fields
as zero at the `+0x378` release, proving that both setter calls occur between
those two release events. Every destruction run reseeds both fields and
verifies that `+0x144` and `+0x148` are cleared.

The COFF symbols confirm the promoted method shapes.

- `?SetStateField144@GlobalStateObject@pc@aoe2@@QAEXI@Z` is a public
  `void __thiscall GlobalStateObject::SetStateField144(unsigned int)`.
- `?SetStateField148@GlobalStateObject@pc@aoe2@@QAEXI@Z` is a public
  `void __thiscall GlobalStateObject::SetStateField148(unsigned int)`.

Their COFF `.text$mn` sections are exactly 13 bytes. The object disassembly
matches the original callable bytes exactly for both methods. The original
inventory groupings each contain three additional trailing NOP bytes, and final
linked-image placement remains unresolved by this object comparison.

An incremental MSVC x86 build after this integration passed all eight
PC-native CTest executables and both retail-data checks. CMake reported 20
promoted PC-native source units, 1,190 production reconstruction translation
units, and 23 recovered and PC-native test translation units.

A subsequent clean MSVC x86 build completed with exit code 0. It executed
1,256 Ninja build edges, passed all eight PC-native CTest cases, verified all
three pinned reference binaries, and passed both retail-data checks.

## Limits

Byte-equivalence verification is still pending for the final linked image.
The promoted methods reproduce the recovered callable instruction bytes exactly, but this
slice does not yet place them at addresses `0x00576B60` and `0x00576B70` or
reconstruct the surrounding getters beginning at `0x00576B80`.
