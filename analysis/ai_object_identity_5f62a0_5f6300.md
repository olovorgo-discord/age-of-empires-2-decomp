# AI object identity and base layout

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

The promoted identity slice covers three callables and their symbol-group
padding.

| Address range | Meaning |
|---|---|
| `0x005F62A0` to `0x005F62A3` | Return the four-byte field at `+0x4C` |
| `0x005F62B0` to `0x005F62FC` | Set the identifier at `+0x4C` and the bounded owner name at `+0x50` |
| `0x005F6300` to `0x005F6306` | Return the four-byte field at `+0x98` |

The `0x005F62A0` through `0x005F6310` listing is preserved in
[`ai_object_identity_5f62a0_5f6300_disassembly.txt`](ai_object_identity_5f62a0_5f6300_disassembly.txt).
It contains 112 bytes, 60 instructions, and SHA-256
`DC397FF1B3EA145CEAFC8381A6CBBA195FAFEF278B55BF727B3B0904EE88C9EC`.

Twelve NOP bytes follow the `+0x4C` getter. Three NOP bytes follow the owner
setter. Nine NOP bytes follow the `+0x98` getter.

The base constructor is now promoted alongside the outer constructor. The
`0x005F6100` through `0x005F6160` grouping is preserved in
[`ai_object_base_constructor_5f6100_5f615f_disassembly.txt`](ai_object_base_constructor_5f6100_5f615f_disassembly.txt).
It contains 96 bytes, 43 instructions, and SHA-256
`B889DEA88BE1DAE0335B8727A7CE668736C05A496D51A37350B53972BA1AD8A1`.
Its callable code ends with `RET 8` at `0x005F6159`. Four NOP bytes occupy
`0x005F615C` through `0x005F615F`.

The outer constructor at `0x005F61B0` is also promoted. Its complete
`0x005F61B0` through `0x005F6250` grouping is preserved in
[`ai_object_outer_constructor_5f61b0_5f624f_disassembly.txt`](ai_object_outer_constructor_5f61b0_5f624f_disassembly.txt).
It contains 160 bytes, 58 instructions, and SHA-256
`3843DFC5A3D49EC8E96149405F8A9267D75292C90630F7D26B789CE29C0CE104`.
The constructor, its 17 direct call sites, and the corrected object extent are
documented in
[`ai_object_construction_5f6100_5f624f.md`](ai_object_construction_5f6100_5f624f.md).

The adjacent lifecycle grouping is also promoted. The
`0x005F6160` through `0x005F6250` listing is preserved in
[`ai_object_lifecycle_5f6160_5f624f_disassembly.txt`](ai_object_lifecycle_5f6160_5f624f_disassembly.txt).
It contains 240 bytes, 95 instructions, and SHA-256
`1B04EEC6F2EBF09E10385305354FE62F660CDE292146183581DC8A061AE6B169`.
That grouping reconstructs both deleting/scalar destructor pairs and retains
the overlapping outer constructor at `0x005F61B0` as layout evidence. Full
behavioral details are in
[`ai_object_lifecycle_5f6160_5f624f.md`](ai_object_lifecycle_5f6160_5f624f.md).

## Calling conventions and object layout

All three identity callables are 32-bit x86 `thiscall` methods. `ECX` is the
outer AI object.

`0x005F62A0` returns the four-byte field at `+0x4C`.

`0x005F62B0` consumes two four-byte stack arguments and returns with `RET 8`.
It stores the first argument at `+0x4C`. A non-null second argument is copied
to `+0x50` through the bounded string copier at `0x00614D60` with count
`0x3F`. A null argument copies the retail `"Unknown"` string from
`0x00674424`, including its terminator. It leaves `+0x98` and `+0x9C`
unchanged.

`0x005F6300` returns the four-byte field at `+0x98`.

The base constructor at `0x005F6100` receives the embedded object at outer
`+0x04`. Its second stack argument is stored at embedded `+0x04`, which is
outer `+0x08`; the 17 direct outer-constructor calls identify that value as a
module-type value paired with names such as `"Main Decision AI"` and
`"Trade AI"`. Its first stack argument is copied through `0x00614D60` with
count `0x3F` into embedded `+0x08`, which is outer `+0x0C`. A null source uses
the empty string at `0x00683CE8`. This establishes a `0x48`-byte embedded
object, including a `0x40`-byte name region.

| Object field | Offset | Evidence |
|---|---:|---|
| Outer vtable | `+0x00` | Installed by `0x005F61B0` at `0x00648EE4` |
| Embedded object | `+0x04` to `+0x4B` | Passed as `outer + 0x04` to `0x005F6100` |
| Embedded vtable | `+0x04` | Installed by `0x005F6100` at `0x00648EE0` |
| Module-type value | `+0x08` | Second argument of `0x005F6100`; paired with module names by 17 direct calls |
| Embedded name | `+0x0C` to `+0x4B` | `0x3F`-byte bounded-copy destination of `0x005F6100` |
| Identifier | `+0x4C` | Third argument of `0x005F61B0`; used by `0x005F62A0` and `0x005F62B0` |
| Owner-name region | `+0x50` to `+0x8F` | `"Unknown"` copy destination in `0x005F61B0` and bounded destination in `0x005F62B0` |
| Field | `+0x90` | Cleared by `0x005F61B0` |
| Field | `+0x94` | Cleared by `0x005F61B0` |
| Positional field | `+0x98` | Returned by `0x005F6300` |
| Common-AI history flag | `+0x9C` | Stored by `0x005F6310` and tested by `0x005F6250` |
| Destructor-cleared field | `+0xA0` | Initialized by `0x005F61B0` and cleared by `0x005F6250` |
| Separate byte | `+0xA4` | Cleared by `0x005F61B0`; not modified by `0x005F6250` |
| Reserved region | `+0xA5` to `+0xE3` | Not initialized by `0x005F61B0` |
| Construction fields | `+0xE4`, `+0xE8`, `+0xEC` | Set to `5`, `0x32`, and zero by `0x005F61B0` |
| Derived-object fields | `+0xF0` onward | Initialized by derived constructors after the base call |

The base name, owner identifier, and owner name are named conservatively. The
retail image has no usable MSVC RTTI, and the concrete C++ class name remains
unknown.

## Enclosing-call evidence

The direct-call inventory places `0x005F62A0` and `0x005F62B0` in two large
adjacent functions.

- `0x0048A130` through `0x0048A590`, size 1,120 bytes
- `0x0048A5F0` through `0x0048AA60`, size 1,136 bytes

`0x005F62B0` has twenty direct calls. Eleven are in the first function and
nine are in the second. Most calls reuse the same two locals in the same push
order, establishing a consistent identifier and owner-name pair. They are
applied to the containing object and embedded components at offsets `+0x0000`,
`+0x0104`, `+0x1030`, `+0x1348`, `+0x149C`, `+0x3BBC`, `+0x3CB4`, `+0x458C`,
and `+0x5AEC`. The enclosing vtable at `0x00639AAC` and nearby constants
identify this as an AI object without supplying a trusted class name.

`0x005F62A0` has one direct call at `0x0047DED5`. Its return value is passed
to `0x005C9280`, supporting the interpretation of `+0x4C` as an owner or
player identifier rather than an arbitrary counter.

## History relationship

The separate method at `0x005F6310` stores its argument at `+0x9C` and
manages the common-AI history stream. The record formatter at `0x005F63A0`
uses the identifier at `+0x4C` and the base-name buffer at `+0x0C`. Full
evidence and reconstruction for those callables are in
[`common_ai_history_logging_5f6310_5f6448.md`](common_ai_history_logging_5f6310_5f6448.md).

## Reconstruction and verification

The promoted identity source is
[`src/pc/ai/ai_object_identity_5f62a0_5f6300.cpp`](../src/pc/ai/ai_object_identity_5f62a0_5f6300.cpp),
with the corrected layout in
[`src/pc/ai/ai_object_identity.h`](../src/pc/ai/ai_object_identity.h). The
construction and lifecycle sources are
[`src/pc/ai/ai_object_construction_5f6100_5f6240.cpp`](../src/pc/ai/ai_object_construction_5f6100_5f6240.cpp)
and
[`src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp`](../src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp).
The behavioral test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The initial red MSVC x86 build compiled the identity test and failed at link
with three unresolved symbols. A later disassembly review distinguished
`+0x98` from `+0x9C`. The base constructor subsequently established
`+0x08` and `+0x0C`. The tracked source contracts now require those offsets,
so the earlier coarse base-prefix description cannot silently return.

The corrected implementation passed the complete modern MSVC x86 CTest gate,
all fourteen registered PC-native tests, and both retail-data checks.

## Limits

- `AIObjectEmbedded` and `AIObjectIdentity` are provisional class names
  because the retail image has no usable RTTI.
- The higher-level meanings of `+0x98`, `+0xA0`, and `+0xA4` remain unknown.
- `0x005F6100` and `0x005F61B0` are promoted in
  [`ai_object_construction_5f6100_5f6240.cpp`](../src/pc/ai/ai_object_construction_5f6100_5f6240.cpp).
  The fourth argument of `0x005F61B0` is accepted and ignored, matching
  `RET 0x10`.
- `0x005F6160`, `0x005F6180`, `0x005F6190`, and `0x005F6250` are promoted in
  [`ai_object_lifecycle_5f6160_5f6250.cpp`](../src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp).
- `0x00614D60` is treated as a bounded string copier with count `0x3F`.
- Final linked-image placement and byte equivalence remain pending.
