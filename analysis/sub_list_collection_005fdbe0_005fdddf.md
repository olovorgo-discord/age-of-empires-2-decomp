#SubList collection at 0x005FDBE0 through 0x005FDDDF

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FDBE0` through `0x005FDDDF` |
| Size | 512 bytes |
| Capstone instruction count | 212 |
| Raw-code SHA-256 | `9FA3A3EEC77EB2A57096D2E4075364B080C65B513E3CC8285030735843906F75` |
| Raw-code SHA-1 | `130CA86A06C565885C8C32A2809763EAC6F2C41B` |

The complete raw listing is
[`sub_list_collection_005fdbe0_005fdddf_disassembly.txt`](sub_list_collection_005fdbe0_005fdddf_disassembly.txt).

| Callable | Bytes | Instructions | Return paths |
|---|---:|---:|---|
| `0x005FDBE0` through `0x005FDC4F` | 112 | 42 | Success `RET 4` at `0x005FDC2D` and allocation-failure `RET 4` at `0x005FDC41`, followed by twelve NOP bytes |
| `0x005FDC50` through `0x005FDC9F` | 80 | 35 | Plain `RET` at `0x005FDC9A`, followed by five NOP bytes |
| `0x005FDCA0` through `0x005FDDCF` | 304 | 122 | `RET 4` at `0x005FDDCA`, followed by three NOP bytes |
| `0x005FDDD0` through `0x005FDDDF` | 16 | 13 | Plain `RET` at `0x005FDDD4`, followed by eleven NOP bytes |

PC vtable `0x00649908` places `0x005FDBE0` in virtual slot 3. The retail
image has no usable RTTI or exported C++ symbols for this family, so all
method and field names below remain observational.

## Collection creation at 0x005FDBE0

`0x005FDBE0` is a 32-bit x86 thiscall method with one four-byte stack
argument. It does not read that argument. Instead it reads the owning
`SubList` field at `+0x08`.

The method requests twelve bytes from allocator `0x006137B0`. If allocation
returns null, it returns null without calling the collection constructor.

On success it invokes constructor `0x006014B0` with the new allocation in
`ECX` and the owner's `+0x08` value as its stack argument. It then returns
the allocation. The prologue installs an SEH frame, but no allocation retry
or object-manager operation is present.

The observed constructor at `0x006014B0` installs vtable `0x0064A140`, stores
its context at `+0x04`, and clears the linked-list head at `+0x08`.

## Reference repair at 0x005FDC50

`0x005FDC50` processes the two possibly serialized references at `+0x10` and
`+0x14` in that order. For each non-null field it calls resolver `0x004D1380`
with the owner context at `+0x08` in `ECX` and the reference on the stack.

Each result replaces its input field. If a result is non-null, the dword at
that result's `+0x04` becomes the corresponding identifier at `+0x18` or
`+0x1C`. If the input is null or the resolver returns null, the method clears
the reference field but leaves the corresponding identifier field unchanged.

After both references are processed, the method loads `+0x34`. If it is
non-null, the method tail-jumps to `0x00601580`. That routine walks the
collection's linked list beginning at collection `+0x08` and invokes each
item's vtable method at `+0x10`. If `+0x34` is null, `0x005FDC50` returns
without calling `0x00601580`.

The observed resolver `0x004D1380` reads its context field at `+0x0C`, reads
the object source at that object's `+0x8C`, and delegates to `0x00411460`.

## Serialization at 0x005FDCA0

`0x005FDCA0` is a 32-bit x86 thiscall method with one four-byte stack
argument. It passes that serializer to transfer helper `0x00542AA0`.

The method performs fourteen direct transfers in this order.

| Order | Source | Bytes | Behavior |
|---:|---|---:|---|
| 1 | `+0x04` | 2 | Raw signed 16-bit field |
| 2 | `+0x0C` | 1 | Raw byte |
| 3 | `+0x10` reference | 4 | Dword at referenced object `+0x04`, or `-1` for null |
| 4 | `+0x14` reference | 4 | Dword at referenced object `+0x04`, or `-1` for null |
| 5 | `+0x18` | 4 | Raw dword |
| 6 | `+0x1C` | 4 | Raw dword |
| 7 | `+0x20` | 4 | Raw dword |
| 8 | `+0x24` | 4 | Raw dword |
| 9 | `+0x28` | 4 | Raw dword |
| 10 | `+0x2C` | 4 | Raw dword |
| 11 | `+0x3D` | 1 | Raw byte |
| 12 | `+0x30` reference | 2 | Word at referenced object `+0x02`, or `-1` for null |
| 13 | `+0x3C` | 1 | Raw byte |
| 14 | `+0x38` reference | 2 | Word at referenced object `+0x72`, or `-1` for null |

Order 14 does not occur until after the collection call described below. The
references at `+0x30` and `+0x38` stage their values and null markers in
four-byte stack temporaries, but retail passes the immediate size two to
`0x00542AA0`. Therefore only the low sixteen bits are transferred.

After direct transfer thirteen, the method calls `0x006015A0` with `+0x34`
in `ECX` and the serializer on the stack. This call is unconditional. The
observed `0x006015A0` walks the collection's linked list, invokes each item's
vtable method at `+0x14` with the serializer, and then transfers one two-byte
zero marker through `0x00542AA0`. After that routine returns, `0x005FDCA0`
emits direct transfer fourteen for the `+0x38` reference.

Including the marker emitted by `0x006015A0`, one call to `0x005FDCA0`
results in fifteen transfer operations. The `SubList` method itself makes
fourteen direct calls to `0x00542AA0`.

## Getter at 0x005FDDD0

`0x005FDDD0` loads the word at `+0x04` into `AX` and returns. The upper
sixteen bits of `EAX` are not part of the observed operation.

## Native regression evidence

The promoted production source is
[`sub_list_collection_005fdbe0_005fdddf.cpp`](../src/pc/core/sub_list_collection_005fdbe0_005fdddf.cpp).
The native behavior test is
[`pc_sub_list_collection_test.cpp`](../src/pc/core/pc_sub_list_collection_test.cpp).
CMake registers it as `aoe2_pc_sub_list_collection_tests`.

The required red state was reproduced before implementation. The focused
MSVC build failed with these four unresolved methods.

```text
SubList::CreateSubList_005FDBE0
SubList::ResolveReferencesAndRefreshItems_005FDC50
SubList::Serialize_005FDCA0
SubList::GetField4LowWord_005FDDD0
```

The linker result was `fatal error LNK1120: 4 unresolved externals`.

The first implementation compiled but the native test exposed a real width
error. It transferred four bytes for the `+0x30` and `+0x38` references
because their null markers were stored in four-byte locals. The recorded
sequence showed both transfers with size four. The expected assertion failed.

```text
FAIL: 0x005FDCA0 emits the +0x38 reference identifier after collection serialization
```

The correction uses the retail immediate size two for both references while
keeping the four-byte `-1` null marker. The focused executable then passed.

The fixture checks both allocation outcomes, the ignored creator argument,
the owner context passed to `0x006014B0`, that observed constructor installing
vtable `0x0064A140` and clearing the collection head at `+0x08`, the absence
of construction after allocation failure, both resolver inputs and results,
the differing behavior for successful and failed reference resolution, the
conditional `0x00601580` call, all fourteen direct serialization transfers in
order, the unconditional `0x006015A0` call and its two-byte zero collection
terminator, the two-byte widths for the `+0x30` and `+0x38` identifiers, and
the `+0x04` getter.

## Limits

- `0x006137B0`, `0x006014B0`, `0x00601580`, `0x006015A0`, `0x004D1380`,
  `0x00411460`, and `0x00542AA0` remain unreconstructed.
- The SEH prologue in `0x005FDBE0` is documented, but no unwinding behavior
  beyond the observed allocation and constructor calls is inferred.
- `0x005FDCA0` intentionally calls `0x006015A0` even when `+0x34` is null,
  matching retail behavior.
- No null, cycle, allocation retry, or object-manager guards absent from
  retail code are added.
- Final linked-image placement and byte equivalence remain pending.
