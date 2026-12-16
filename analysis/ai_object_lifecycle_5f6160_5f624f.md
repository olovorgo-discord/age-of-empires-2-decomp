# AI object lifecycle

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

The promoted lifecycle grouping covers four callables and their separators. It
also contains the outer constructor at `0x005F61B0`, which is promoted
separately with `0x005F6100` by the construction slice.

| Address range | Meaning |
|---|---|
| `0x005F6160` to `0x005F617B` | Embedded-object deleting destructor |
| `0x005F617E` to `0x005F617F` | Two separator NOP bytes |
| `0x005F6180` to `0x005F6186` | Embedded-object scalar destructor |
| `0x005F6187` to `0x005F618F` | Nine separator NOP bytes |
| `0x005F6190` to `0x005F61AB` | Outer-object deleting destructor |
| `0x005F61AE` to `0x005F61AF` | Two separator NOP bytes |
| `0x005F61B0` to `0x005F6240` | Outer constructor, promoted by the construction slice |
| `0x005F6243` to `0x005F624F` | Thirteen separator NOP bytes |

The complete `0x005F6160` through `0x005F624F` listing is preserved in
[`ai_object_lifecycle_5f6160_5f624f_disassembly.txt`](ai_object_lifecycle_5f6160_5f624f_disassembly.txt).
It contains 240 bytes, 95 instructions, and SHA-256
`1B04EEC6F2EBF09E10385305354FE62F660CDE292146183581DC8A061AE6B169`.

## Callable behavior

### `0x005F6160`

This is the embedded object's 32-bit x86 deleting destructor. `ECX` is the
embedded object at outer `+0x04`, and the method has one four-byte stack
argument. It calls `0x005F6180`, tests bit zero of the stack argument, and
passes the embedded object to `0x006137BE` only when that bit is set. Bits
above bit zero are ignored. The method returns the embedded object in `EAX`
with `RET 4`.

### `0x005F6180`

This is the embedded scalar destructor. It stores `0x00648EE0` at embedded
`+0x00` and returns with a plain `RET`. Because there is no stack argument,
a plain return implements the expected no-stack-argument `thiscall` epilogue.

### `0x005F6190`

This mirrors `0x005F6160` for the outer AI object. `ECX` is the outer object.
It calls `0x005F6250`, tests bit zero of its stack argument, optionally passes
the outer object to `0x006137BE`, returns the outer object in `EAX`, and cleans
four bytes with `RET 4`.

### `0x005F6250`

This is the outer scalar destructor. Its exact observable order is:

1. Store `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and the shared stream at `0x00792A3C` is non-null,
   pass that stream to `0x00613896` and store null in `0x00792A3C`.
4. Clear the dword at `+0xA0`.
5. Invoke `0x005F6180` with `ECX = outer + 0x04`.

A zero `+0x9C` skips examination of the shared stream entirely. Consequently,
a non-null shared stream remains unchanged when this history flag is zero. The
destructor does not clear `+0x98`, `+0x9C`, `+0xA4`, or the two name regions.

## Object and vtable evidence

The constructor establishes that the outer object has an embedded object at
`+0x04`, with its own vtable at `0x00648EE0`. The outer vtable is
`0x00648EE4`.

| Vtable | First slots |
|---|---|
| `0x00648EE0` | `0x005F6160`, `0x005F6190`, `0x005F6300` |
| `0x00648EE4` | `0x005F6190`, `0x005F6300` |

Both vtables also contain `0x005F6310` and common no-op or stub entries. The
absence of usable MSVC RTTI means `AIObjectEmbedded` and `AIObjectIdentity`
are provisional, evidence-based names.

| Object field | Offset | Evidence |
|---|---:|---|
| Outer vtable | `+0x00` | Restored to `0x00648EE4` by `0x005F6250` |
| Embedded object | `+0x04` to `+0x4B` | Passed as `outer + 0x04` to `0x005F6100` and `0x005F6180` |
| Module-type value | `+0x08` | Second argument of `0x005F6100`; paired with module names by 17 direct calls |
| Embedded name | `+0x0C` to `+0x4B` | Destination of the bounded `0x005F6100` copy |
| Owner identifier | `+0x4C` | Used by `0x005F62A0` and `0x005F62B0` |
| Owner-name region | `+0x50` to `+0x8F` | Destination of the bounded `0x005F62B0` copy |
| Fields | `+0x90`, `+0x94` | Separately cleared by `0x005F61B0` |
| Positional field | `+0x98` | Returned by `0x005F6300`; meaning remains unknown |
| History flag | `+0x9C` | Tested by `0x005F6250` and stored by `0x005F6310` |
| Destructor-cleared field | `+0xA0` | Cleared by `0x005F6250` |
| Separate byte | `+0xA4` | Written by `0x005F61B0`; not modified by `0x005F6250` |

The constructor also initializes dword fields at `+0xE4`, `+0xE8`, and
`+0xEC` before returning with `RET 0x10`. It accepts an unread fourth stack
argument. Derived constructors begin extending the object at `+0xF0`.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp`](../src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp).
The overlapping constructors are promoted by
[`src/pc/ai/ai_object_construction_5f6100_5f6240.cpp`](../src/pc/ai/ai_object_construction_5f6100_5f6240.cpp).
The object and external helper declarations are in
[`src/pc/ai/ai_object_identity.h`](../src/pc/ai/ai_object_identity.h). The
extended native test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The test records the free-memory helper and tracks deallocation order. It
checks both embedded deleting-destructor flag outcomes, both outer
deleting-destructor flag outcomes, both vtable restorations, the close-and-
clear sequence, the no-close path when `+0x9C` is zero, clearing `+0xA0`,
and preservation of `+0x98` and `+0xA4`. It verifies that the flagged outer
destructor closes the shared stream before freeing the outer object.

An incremental MSVC x86 build configured 44 promoted PC-native source units,
1,214 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest
executables and both retail-data checks passed.

The subsequent clean MSVC x86 build executed 1,322 Ninja edges, verified all
three pinned local reference binaries by SHA-1 and SHA-256, and repeated all
14 registered PC-native CTest executables and both retail-data checks with no
failures.
## Limits

- `AIObjectEmbedded` and `AIObjectIdentity` remain provisional names.
- `0x005F61B0` is promoted by the construction slice and documented as
  object-extent evidence here.
- The meanings of `+0x98`, `+0xA0`, and `+0xA4` remain unknown.
- `0x006137BE` and `0x00613896` are observational helper names.
- Final linked-image placement and byte equivalence remain pending.
