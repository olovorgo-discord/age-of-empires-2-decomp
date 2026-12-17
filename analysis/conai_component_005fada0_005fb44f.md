# ConAI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A2121599848FA8AB59A624B674C05E`

This slice promotes both ConAI component constructors, the deleting destructor,
and the scalar destructor. The component is a reconstruction view of the
identity-bearing ConAI base subobject. It models the observed layout through
`+0x310` and has size `0x314`. The alternate constructor reconstructs its 39
guarded-read call sites and both serialized list-insertion loops at the
component level, while the deeper callables it invokes remain external
dependencies.

| Address range | Meaning |
|---|---|
| `0x005FADA0` to `0x005FAE8F` | First ConAI component constructor |
| `0x005FAE92` to `0x005FAE9F` | Fourteen separator NOP bytes |
| `0x005FAEA0` to `0x005FAEBB` | ConAI deleting destructor |
| `0x005FAEBE` to `0x005FAEBF` | Two separator NOP bytes |
| `0x005FAEC0` to `0x005FB3C0` | Alternate ConAI component constructor |
| `0x005FB3C3` to `0x005FB3CF` | Thirteen separator NOP bytes |
| `0x005FB3D0` to `0x005FB44F` | ConAI scalar destructor |

The complete `0x005FADA0` through `0x005FB44F` grouping is preserved in
[`conai_component_005fada0_005fb44f_disassembly.txt`](conai_component_005fada0_005fb44f_disassembly.txt).
It contains 1712 bytes, 535 instructions, and SHA-256
`899443A8ADE658D39F10644DDEAAD217649E89A4984C014F4FF76727B3AB298A`.

Two direct enclosing constructors call this component and establish its extent:

| Wrapper | Call site | Behavior after the call |
|---|---|---|
| `0x004A60B0` | `0x004A60BF` | Clears the field at `+0x314` and installs outer vtable `0x00639E84` |
| `0x004A6100` | `0x004A610F` | Clears the field at `+0x314` and installs outer vtable `0x00639E84` |

Those wrapper writes place the first outer field immediately after the ConAI
component at `+0x314`. This is the strongest direct evidence for the component
size. The reconstructed ConAI component size of `0x314` bytes is therefore supported by the wrappers.

## Layout

The identity base occupies `0xF0` bytes, matching the other reconstructed AI
components. Beyond that base, the observed ConAI layout is:

| Offset | Width | Model | Observed meaning |
|---|---:|---|---|
| `+0xF0` | 4 | `std::int32_t fieldF0` | Signed count associated with the first list cleanup routine |
| `+0xF4` | `0x80` | `ConAIObject fieldF4` | First inline object; constructed by `0x005FC160` |
| `+0x174` | 4 | `std::int32_t field174` | Signed count associated with the second list cleanup routine |
| `+0x178` | `0x80` | `ConAIObject field178` | Second inline object; constructed by `0x005FC160` |
| `+0x1F8` | `0x104` | `char field1F8[0x104]` | First constructor writes only its first byte; alternate constructor reads a serialized length and byte string and appends a terminator |
| `+0x2FC` | 4 | `float field2FC` | Initialized to `-1.0f` |
| `+0x300` | 4 | `float field300` | Initialized to `-1.0f` |
| `+0x304` | 4 | `float field304` | Initialized to `-1.0f` |
| `+0x308` | 4 | `std::int32_t field308` | Initialized to `0xFFFFFFFF`; alternate constructor reads this field |
| `+0x30C` | 4 | `std::int32_t field30C` | Initialized to `0xFFFFFFFF`; alternate constructor reads this field |
| `+0x310` | 4 | `std::uint32_t field310` | Initialized to zero and not read by the alternate constructor |

The `ConAIObject` subobject is `0x80` bytes:

| Offset | Width | Model | Observed meaning |
|---|---:|---|---|
| `+0x00` | 4 | `void *vtablePointer` | Installed by `0x005FC160` as `0x006495A0` |
| `+0x04` | 4 | `std::uint32_t field04` | Positional field one; reconstructed by helper `0x005FD6C0` |
| `+0x08` | 4 | `std::uint32_t field08` | Positional field two; reconstructed by helper `0x005FD6C0` |
| `+0x0C` | 4 | `std::uint32_t field0C` | Positional field three; reconstructed by helper `0x005FD6C0` |
| `+0x10` | `0x40` | `char field10[0x40]` | NUL-terminated text buffer reconstructed by helpers `0x005FD6C0` and `0x005FD730` |
| `+0x50` to `+0x64` | `0x18` | Six floats | Reconstructed by accessors `0x005FD7D0` through `0x005FD820` |
| `+0x68` | 4 | `std::uint32_t field68` | Returned by `0x005FD830` |
| `+0x6C` | 4 | `void *field6C` | Older-to-newer link used by both cleanup routines |
| `+0x70` | 4 | `void *field70` | Newest-to-older link used with `+0x6C` |
| `+0x74` | 4 | `std::uint32_t field74` | Stored by `0x005FC2B0`; higher meaning unknown |
| `+0x78` | 4 | `std::uint32_t field78` | Stored by `0x005FC2C0`; higher meaning unknown |
| `+0x7C` | 4 | `std::uint32_t field7C` | Loaded by `0x005FC2A0`, stored by `0x005FC300`, incremented by `0x005FC2D0`, and decremented with zero clamp by `0x005FC2E0` |

The use and direction of `+0x6C` and `+0x70` are supported by `0x005FAEC0`,
`0x005FC0C0`, and `0x005FC110`. The constructors restore those two fields on both
inline objects so each object points back to itself. During insertion, each new
item stores the relevant sentinel at `+0x6C` and the previous newest item at
`+0x70`; the previous item stores the new item at `+0x6C`, and the sentinel
stores the new item at `+0x70`. The sentinel's `+0x6C` retains the oldest item.
Cleanup starts at the sentinel's `+0x6C`, follows each item's `+0x6C`
from older to newer, and ends at the sentinel. The storage and transfer behavior at `+0x04` through `+0x68` is
reconstructed, but its higher-level meaning remains unknown.

## Constructor `0x005FADA0`

This is a 32-bit x86 `thiscall` constructor. RET 8 establishes two four-byte
stack arguments. The method returns the object in `EAX`.

The method clears +0xF0 and +0x174, constructs two inline 0x80-byte ConAI
objects at +0xF4 and +0x178, stores -1.0f at +0x2FC, +0x300, and +0x304,
and stores -1 at +0x308 and +0x30C and zero at +0x310. It writes one
terminator byte to +0x1F8. The scalar destructor calls first-list cleanup helper
0x005FC0C0 only when +0xF0 is non-null; more precisely, it calls it only when
that signed count is greater than zero. It calls second-list cleanup helper
0x005FC110 unconditionally.

The method performs the following observable behavior:

1. Read its first stack argument from `[ESP+4]`.
2. Read its second stack argument from `[ESP+8]`.
3. Push the second argument and the first argument.
4. Push module-type value `0x3EA`.
5. Push the retail `"ConAI"` string at `0x006812F0`.
6. Call identity constructor `0x005F61B0`.
7. Clear the signed count at `+0xF0`.
8. Call inline-object constructor `0x005FC160` with `ECX = this + 0xF4`.
9. Clear the signed count at `+0x174`.
10. Call inline-object constructor `0x005FC160` with `ECX = this + 0x178`.
11. Install vtable `0x006494C4`.
12. Restore the first object's `+0x6C` and `+0x70` fields to point back to itself.
13. Restore the second object's `+0x6C` and `+0x70` fields to point back to itself.
14. Store `-1.0f` at `+0x2FC`, `+0x300`, and `+0x304`.
15. Store `-1` at `+0x308` and `+0x30C`.
16. Store zero at `+0x310`.
17. Write one terminator byte to `+0x1F8`.
18. Return the object and remove eight argument bytes.

The identity constructor receives these arguments:

| Base-constructor argument | Value |
|---|---|
| `+0x04` | `"ConAI"` |
| `+0x08` | `0x3EA` |
| `+0x0C` | ConAI constructor argument 1 |
| `+0x10` | ConAI constructor argument 2 |

The corrected identity layout shows that `0x005F61B0` stores its third argument
at `+0x4C` and does not read its fourth argument. Therefore ConAI argument 1
becomes the identity owner identifier. ConAI argument 2 reaches only the unread
fourth identity argument.

`0x005FC160` is not reconstructed here. Its observed effect on the fields used
by this component is to install vtable `0x006495A0` and clear the fields at
`+0x6C`, `+0x70`, `+0x74`, `+0x78`, and `+0x7C`. The component constructor then
restores `+0x6C` and `+0x70` on both inline objects. This yields two
self-referential list sentinels.

## Alternate constructor `0x005FAEC0`

This is a 32-bit x86 `thiscall` constructor with two four-byte stack arguments.
Its `RET 8` is at `0x005FB3C0`. The first argument becomes the shared identity
object's owner identifier. The second argument is the stream descriptor passed to
guarded-read helper `0x00542850`.

The alternate constructor performs the same identity and inline-object
construction as `0x005FADA0`, then serializes the component fields. Its 39
guarded-read call sites divide as follows:

| Group | Static call sites |
|---|---:|
| Fixed prologue reads | 8 |
| Each first-list item | 15 |
| Second-list count | 1 |
| Each second-list item | 15 |

The fixed prologue reads are:

1. Signed first-list count at `+0xF0`.
2. Unsigned text length for `+0x1F8`.
3. That many bytes into `+0x1F8`.
4. Float at `+0x2FC`.
5. Float at `+0x300`.
6. Float at `+0x304`.
7. Integer at `+0x308`.
8. Integer at `+0x30C`.

`+0x310` is initialized to zero before serialization and is not read.

When the signed count at `+0xF0` is greater than zero, the first-list loop reads
15 values per item:

1. Unsigned text length.
2. That many bytes into a `0x100`-byte stack buffer.
3. Through 15. Thirteen four-byte values.

The loop allocates one `0x80`-byte object through `0x006137B0`, constructs it
through `0x005FC1B0`, and invokes six one-argument methods. Using the stack-local
names from the disassembly, `0x005FC1B0` receives
`local150, local134, local124, local13c, local120, local144, local12c, local110`.
The subsequent calls receive:

| Call | Argument |
|---|---|
| `0x005FC2B0` | `local14c` |
| `0x005FC2C0` | `local148` |
| `0x005FC300` | `local140` |
| `0x004392D0` | `local138` |
| `0x005CA680` | `local130` |
| `0x005FD870` | `local128` |

The second-list count at `+0x174` is read after the first loop. When it is
greater than zero, its item loop also performs 15 guarded-read call sites per
item: one text length, one variable-length text read, and thirteen four-byte
reads. Its `0x005FC1B0` argument order is
`local150, local14c, local148, local140, local138, local130, local128, local110`.
The method calls receive:

| Call | Argument |
|---|---|
| `0x005FC2B0` | `local134` |
| `0x005FC2C0` | `local124` |
| `0x005FC300` | `local13c` |
| `0x004392D0` | `local120` |
| `0x005CA680` | `local144` |
| `0x005FD870` | `local12c` |

Neither item loop bounds the serialized text length before appending its explicit
terminator. The retail code therefore writes beyond the `0x100`-byte stack buffer
when a serialized length is greater than or equal to `0x100`. The reconstruction
preserves this unchecked behavior.

The direct calls inside `0x005FAEC0` are:

| Target | Static call sites |
|---|---:|
| `0x005F61B0` | 1 |
| `0x005FC160` | 2 |
| `0x00542850` | 39 |
| `0x006137B0` | 2 |
| `0x005FC1B0` | 2 |
| `0x005FC2B0` | 2 |
| `0x005FC2C0` | 2 |
| `0x005FC300` | 2 |
| `0x004392D0` | 2 |
| `0x005CA680` | 2 |
| `0x005FD870` | 2 |

## Deleting destructor `0x005FAEA0`

This is the deleting destructor. It saves `ESI`, calls `0x005FB3D0`, tests only
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4` at `0x005FAEBB`.

## Scalar destructor `0x005FB3D0`

This scalar destructor first installs `0x006494C4` at `+0x00`. It then performs
these calls:

1. Inspect the signed count at `+0xF0`.
2. Call `0x005FC0C0` only when that count is greater than zero.
3. Call `0x005FC110` unconditionally.
4. Jump to `0x005F6250`.

The jump is at `0x005FB43B` and is a tail transfer. Consequently, the
observable end state uses the identity outer vtable `0x00648EE4`, not the
temporary ConAI vtable `0x006494C4`.

`0x005FC0C0` is not reconstructed as a separate callable in this slice. Its
component-level observable behavior is:

1. Reset the first inline object's `+0x6C` and `+0x70` fields to point back to
   that same object.
2. Clear the signed count at `+0xF0`.

`0x005FC110` is also not reconstructed as a separate callable here. Its
component-level observable behavior is:

1. Inspect the signed count at `+0x174`.
2. If that count is non-zero, reset the second inline object's `+0x6C` and
   `+0x70` fields to point back to that same object.
3. Clear the signed count at `+0x174`.

Those two helpers also visit any earlier linked elements through their vtables and
perform cleanup beyond this component slice. That earlier cleanup is not reconstructed
here.

## Vtable and callers

The ConAI component vtable at `0x006494C4` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x005FAEA0` |
| `+0x04` | `0x005F6300` |
| `+0x08` | `0x005246B0` |
| `+0x0C` | `0x005246A0` |
| `+0x10` | `0x005246B0` |
| `+0x14` | `0x005FD550` |
| `+0x18` | `0x005F6310` |
| `+0x1C` | `0x005246A0` |
| `+0x20` | `0x004BBE30` |
| `+0x24` | `0x004BBE30` |
| `+0x28` | `0x004BBE30` |
| `+0x2C` | `0x00553E90` |
| `+0x30` | `0x00553E90` |
| `+0x34` | `0x005246B0` |
| `+0x38` | `0x00553E90` |
| `+0x3C` | `0x005FB450` |
| `+0x40` | `0x005FB930` |
| `+0x44` | `0x00553E90` |
| `+0x48` | `0x005FBE10` |
| `+0x4C` | `0x005FBEE0` |

The direct call sites for the ConAI callables recovered here are:

| Call site | Target | Classification |
|---|---|---|
| `0x004A60BF` | `0x005FADA0` | Direct call inside wrapper `0x004A60B0` |
| `0x004A610F` | `0x005FAEC0` | Direct call inside wrapper `0x004A6100` |
| `0x005FAEA3` | `0x005FB3D0` | Internal deleting-destructor call |
| `0x004AA11` | `0x005FB3D0` | Direct call outside this component grouping |

Wrapper `0x004A60B0` and wrapper `0x004A6100` each clear `+0x314` and install
outer vtable `0x00639E84` after their ConAI constructor call. Those writes provide
direct component-size evidence and establish that `+0x314` belongs to the
enclosing object, not to this ConAI base component.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/conai_component_005fada0_005fb44f.cpp`](../src/pc/ai/conai_component_005fada0_005fb44f.cpp).
The component declaration is in
[`src/pc/ai/conai.h`](../src/pc/ai/conai.h). The expanded native behavior test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- The exact return object from the constructor.
- Installation of the ConAI vtable.
- Construction of the identity base through `0x005F61B0`.
- The retail `"ConAI"` name and module type `0x3EA`.
- The two signed counts at `+0xF0` and `+0x174`.
- The two inline objects' vtable `0x006495A0`.
- The restoration of each inline object's `+0x6C` and `+0x70` fields to point
  back to itself.
- The clear state of each inline object's `+0x74`, `+0x78`, and `+0x7C` fields.
- The single terminator written to `+0x1F8`.
- The float and integer fields at `+0x2FC` through `+0x310`.
- The zero-count and positive-count cleanup paths.
- The reset behavior of both inline objects after scalar destruction.
- Flags-zero and flags-one deleting-destructor behavior.
- Close-before-free ordering.
- The observed `0x314`-byte component size and field layout.
- The alternate constructor's two-argument owner-ID and stream-descriptor
  convention.
- Its fixed reads at `+0xF0`, `+0x1F8`, `+0x2FC`, `+0x300`, `+0x304`, `+0x308`,
  and `+0x30C`, while preserving the constructed zero at `+0x310`.
- A two-item first list and one-item second list, exercising 54 dynamic guarded
  reads and all 39 static guarded-read call sites.
- The exact seven-value order passed to `0x005FC1B0` for all three items.
- The arguments passed to `0x005FC2B0`, `0x005FC2C0`, `0x005FC300`,
  `0x004392D0`, `0x005CA680`, and `0x005FD870`.
- The two-ring orientation: each sentinel's `+0x6C` points to its oldest item,
  its `+0x70` points to its newest item, each item's `+0x6C` points toward the
  newer item, and each item's `+0x70` points toward the older item.
- The derived and base helper internals at `0x005FC0C0`, `0x005FC110`,
  `0x005FC160`, `0x005FC190`, `0x005FC1B0`, `0x005FC210`, `0x005FC250`,
  `0x005FD640`, `0x005FD6A0`, `0x005FD6C0`, `0x005FD730`, `0x005FD7B0`,
  `0x005FD7C0`, `0x005FD7D0`, `0x005FD7E0`, `0x005FD7F0`, `0x005FD800`,
  `0x005FD810`, `0x005FD820`, `0x005FD830`, and `0x005FD840`.

An MSVC x86 AddressSanitizer run of the expanded AI native test detected the
unchecked stack-buffer write during development and passed with no sanitizer
finding after the omitted `local13c` reads were restored and the stream fixture
was corrected. The derived and base helper slice adds
`src/pc/ai/conai_object_helpers_005fc0c0_005fc30f_005fd640_005fd84f.cpp` and
`src/pc/ai/pc_conai_object_helpers_test.cpp`, raising the promoted PC-native
source count to 54, the production reconstruction translation-unit count to
1,224, the recovered and PC-native test translation-unit count to 30, and the
registered PC-native CTest executable count to 15. All 15 registered CTest
executables and both retail-data checks passed.

The plan-loader slice at `0x005FB930` adds
`src/pc/ai/conai_plan_loader_005fb930_005fbc0f.cpp` and
`src/pc/ai/pc_conai_plan_loader_test.cpp`, bringing the current totals to
59 promoted PC-native source units, 1,229 production reconstruction
translation units, 35 recovered and PC-native test translation units, and 20
registered PC-native CTest executables. All 20 registered CTest executables
and both retail-data checks passed. The detailed plan-loader evidence is
[`conai_plan_loader_005fb930_005fbc0f.md`](conai_plan_loader_005fb930_005fbc0f.md).

The position-lookup slice at `0x005FBF70`, `0x005FBFA0`, `0x005FBFD0`, and
`0x005FC070` adds `src/pc/ai/conai_position_lookups_005fbf70_005fc0bf.cpp` and
`src/pc/ai/pc_conai_position_lookup_test.cpp`, bringing the current totals to
58 promoted PC-native source units, 1,228 production reconstruction
translation units, 34 recovered and PC-native test translation units, and 19
registered PC-native CTest executables. All 19 registered CTest executables
and both retail-data checks passed. The detailed position-lookup evidence is
[`conai_position_lookups_005fbf70_005fc0bf.md`](conai_position_lookups_005fbf70_005fc0bf.md).

The query-method slice at `0x005FBE10`, `0x005FBE60`, and `0x005FBEE0` adds
`src/pc/ai/conai_query_methods_005fbe10_005fbf6f.cpp` and
`src/pc/ai/pc_conai_query_methods_test.cpp`, bringing the current totals to 57
promoted PC-native source units, 1,227 production reconstruction translation
units, 33 recovered and PC-native test translation units, and 18 registered
PC-native CTest executables. All 18 registered CTest executables and both
retail-data checks passed. The detailed query evidence is in
[`conai_query_methods_005fbe10_005fbf6f.md`](conai_query_methods_005fbe10_005fbf6f.md).

The plan-helper slice at `0x005FBC10` and `0x005FBC20` adds
`src/pc/ai/conai_plan_helpers_005fbc10_005fbe0f.cpp` and
`src/pc/ai/pc_conai_plan_helpers_test.cpp`, bringing the current totals to 56
promoted PC-native source units, 1,226 production reconstruction translation
units, 32 recovered and PC-native test translation units, and 17 registered
PC-native CTest executables. All 17 registered CTest executables and both
retail-data checks passed. The detailed plan-helper evidence is in
[`conai_plan_helpers_005fbc10_005fbe0f.md`](conai_plan_helpers_005fbc10_005fbe0f.md).

The serializer slice at `0x005FB450` subsequently adds
`src/pc/ai/conai_component_serialize_005fb450_005fb92f.cpp` and
`src/pc/ai/pc_conai_component_serialize_test.cpp`, bringing the current totals to
55 promoted PC-native source units, 1,225 production reconstruction translation
units, 31 recovered and PC-native test translation units, and 16 registered
PC-native CTest executables. All 16 registered CTest executables and both
retail-data checks passed. The detailed serializer evidence is in
[`conai_component_serialize_005fb450_005fb92f.md`](conai_component_serialize_005fb450_005fb92f.md).

## Limits

- `ConAIComponent`, `ConAIObject`, `fieldF0`, `field174`, and the positional
  fields from `+0x1F8` through `+0x310` are observational names. The retail
  image has no usable MSVC RTTI or exported C++ symbol for these types.
- The strongest structural evidence says `+0xF0` and `+0x174` are signed counts,
  but their exact gameplay meanings remain unknown.
- The fields at `+0x6C` and `+0x70` are linked-list connections with a proven
  relative order, but their higher-level semantic names remain unknown.
- The fields at `+0x74`, `+0x78`, and `+0x7C` are direct 32-bit values. `+0x7C` has increment and decrement-with-zero-clamp paths, but the higher-level meanings of all three remain unknown.
- Storage and transfer behavior at `+0x04` through `+0x68` is reconstructed,
  but higher-level meanings remain unknown.
- The alternate constructor is reconstructed at component level. The derived
  and base helper internals are reconstructed separately in
  [`conai_object_helpers_005fc0c0_005fd84f.md`](conai_object_helpers_005fc0c0_005fd84f.md).
- The outer wrappers `0x004A60B0` and `0x004A6100`, their field at `+0x314`,
  and their outer vtable `0x00639E84` remain outside this component slice.
- Final linked-image placement and byte equivalence remain pending.
