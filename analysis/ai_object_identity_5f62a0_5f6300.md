# AI object identity methods

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

The promoted slice covers three callables and their symbol-group padding.

| Address range | Meaning |
|---|---|
| `0x005F62A0` to `0x005F62A3` | Return the four-byte field at `+0x4C` |
| `0x005F62B0` to `0x005F62FC` | Set the identifier at `+0x4C` and the bounded name at `+0x50` |
| `0x005F6300` to `0x005F6306` | Return the four-byte field at `+0x98` |

The complete `0x005F62A0` through `0x005F6310` listing is preserved in
[`ai_object_identity_5f62a0_5f6300_disassembly.txt`](ai_object_identity_5f62a0_5f6300_disassembly.txt).
It contains 112 bytes, 60 instructions, and SHA-256
`DC397FF1B3EA145CEAFC8381A6CBBA195FAFEF278B55BF727B3B0904EE88C9EC`.

Twelve NOP bytes follow the `+0x4C` getter, three NOP bytes follow the setter,
and nine NOP bytes follow the `+0x98` getter.

## Calling conventions and layout

All three callables are 32-bit x86 `thiscall` methods. `ECX` is the object.

`0x005F62A0` returns `*(std::uint32_t *)(this + 0x4C)`.

`0x005F62B0` consumes two four-byte stack arguments and returns with `RET 8`.
It stores the first argument at `+0x4C`. When the second argument is non-null,
it calls the bounded string copier at `0x00614D60` with destination
`this + 0x50`, the source pointer, and count `0x3F`. When it is null, the
inline path copies the retail string `"Unknown"` from `0x00674424`, including
its terminator. It does not modify the four-byte fields at `+0x98` or `+0x9C`.

`0x005F6300` returns `*(std::uint32_t *)(this + 0x98)`.

| Object field | Offset | Evidence |
|---|---:|---|
| Vtable and base-subobject prefix | `+0x00` to `+0x4B` | Constructors and destructors at `0x005F61B0` and `0x005F6250` |
| Identifier | `+0x4C` | `0x005F62A0` and `0x005F62B0` |
| Bounded name | `+0x50` to `+0x97` | Destination of `0x00614D60`, and fields through `+0xA0` are separately initialized at `0x005F61B0` |
| Positional field | `+0x98` | Returned by `0x005F6300` |
| Common-AI history flag | `+0x9C` | Stored by `0x005F6310` and tested by destructor `0x005F6250` |
| Additional field | `+0xA0` | Initialized by `0x005F61B0` and cleared by `0x005F6250` |

The identifier and name are named conservatively. The retail image has no
usable MSVC RTTI, and the concrete C++ class name remains unknown.

## Enclosing-call evidence

The direct-call inventory places `0x005F62A0` and `0x005F62B0` in two large
adjacent functions:

- `0x0048A130` through `0x0048A590`, size 1,120 bytes
- `0x0048A5F0` through `0x0048AA60`, size 1,136 bytes

`0x005F62B0` has twenty direct calls. Eleven are in the first function and nine
are in the second. The call sites are `0x0048A3BB`, `0x0048A45C`,
`0x0048A469`, `0x0048A476`, `0x0048A483`, `0x0048A48C`, `0x0048A499`,
`0x0048A4A6`, `0x0048A4B3`, `0x0048A4C0`, `0x0048A72E`, `0x0048A7BF`,
`0x0048A7CC`, `0x0048A7D9`, `0x0048A7E6`, `0x0048A7F3`, `0x0048A800`,
`0x0048A80D`, `0x0048A81A`, and `0x0048A827`.

Most calls use the same two locals in the same `push` order, establishing a
consistent identifier/name pair. They are applied to the containing object and
embedded components at offsets `+0x0000`, `+0x0104`, `+0x1030`, `+0x1348`,
`+0x149C`, `+0x3BBC`, `+0x3CB4`, `+0x458C`, and `+0x5AEC`. The enclosing
vtable at `0x00639AAC` and nearby constants identify this as an AI object, but
do not provide a trusted class name.

`0x005F62A0` has one direct call at `0x0047DED5`. Its return value is passed to
`0x005C9280`, supporting the interpretation of `+0x4C` as an owner or player
identifier rather than an arbitrary counter.

The separate method at `0x005F6310` stores its argument at `+0x9C`, references
`c:\aoeai.txt`, `Common AI History File Started %s`, `P#%d`, and
`P#%d %s: %s`, and manages the global resource at `0x00792A3C`. The destructor
at `0x005F6250` tests `+0x9C` before releasing that global resource. This is
why `+0x9C` is named the common-AI history flag. Conversely, `0x005F6300`
returns `+0x98`, so that field remains positional.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/ai_object_identity_5f62a0_5f6300.cpp`](../src/pc/ai/ai_object_identity_5f62a0_5f6300.cpp),
with the layout in
[`src/pc/ai/ai_object_identity.h`](../src/pc/ai/ai_object_identity.h). The
behavioral test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The initial red MSVC x86 build compiled the new test and failed at link with
three unresolved symbols for the three methods. After the first implementation,
a review of the disassembly exposed a test-layout mistake. The name buffer ends
at `+0x97`, and `0x005F6300` reads `+0x98`, while history logging is at
`+0x9C`. A revised red test failed with the exact assertion
`0x005F6300 returns the positional field at +0x98`. The corrected
implementation passed the complete modern MSVC x86 CTest gate, all fourteen
registered PC-native tests, and both retail-data checks.

The behavioral test checks the `+0x4C` getter, the `+0x98` getter, identifier
replacement, the exact `0x3F`-byte bounded copy, zero padding, preservation of
the uncopied name-tail bytes, the exact `"Unknown"` null substitute, and
preservation of both four-byte fields after the name setter.

## Limits

- The class name `AIObjectIdentity` is provisional because the retail image has
  no usable RTTI.
- The higher-level meaning of `+0x98` remains unknown.
- `0x005F6310` is documented as layout evidence but is not reconstructed in
  this slice.
- `0x00614D60` is treated as a bounded string copier with count `0x3F`. The
  promoted source models the observable copy and zero-padding behavior. It does
  not yet perform byte-for-byte MSVC code matching.
- Final linked-image placement and byte equivalence remain pending.
