# InfAI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

This slice promotes the InfAI component constructor and both destructors. The
component is a reconstruction view of the InfAI base subobject. It does not
claim the full retail InfAI-derived object, whose additional fields begin at
`+0xF0`.

| Address range | Meaning |
|---|---|
| `0x005F6FA0` to `0x005F6FC7` | InfAI component constructor |
| `0x005F6FCA` to `0x005F6FCF` | Six separator NOP bytes |
| `0x005F6FD0` to `0x005F6FEB` | InfAI deleting destructor |
| `0x005F6FEE` to `0x005F6FEF` | Two separator NOP bytes |
| `0x005F6FF0` to `0x005F6FF6` | InfAI scalar destructor |
| `0x005F6FFB` to `0x005F6FFF` | Five separator NOP bytes |

The complete `0x005F6FA0` through `0x005F6FFF` grouping is preserved in
[`inf_ai_component_5f6fa0_5f6fff_disassembly.txt`](inf_ai_component_5f6fa0_5f6fff_disassembly.txt).
It contains 96 bytes, 40 instructions, and SHA-256
`B738A3EA7CA058A4CD7B8564360D4D5AF59530327CC88F1930028A359FB003BF`.

A coarse function inventory may associate the preceding `0x005F6F40` grouping
with the `"InfAI"` string because both fall in a broad nearby interval. That
preceding grouping uses vtable `0x0064907C` and tail-transfers to
`0x005C31C0`, so it is a different component and is excluded from this slice.

## Constructor `0x005F6FA0`

This is a 32-bit x86 `thiscall` constructor with two four-byte stack
arguments. It returns the object in `EAX` and removes eight bytes with
`RET 8`.

The method performs the following observable behavior:

1. Capture `[ESP+4]`, the first stack argument, in `EAX`.
2. Save `ESI`, then set `ESI = ECX`.
3. Push the captured first argument.
4. Read `[ESP+0x10]`, which is now the original second stack argument, into
   `ECX`.
5. Push that second argument.
6. Push module-type value `0x3ED`.
7. Push the retail `"InfAI"` string at `0x00681224`.
8. Call the identity constructor `0x005F61B0` with `ECX = ESI`.
9. Install vtable `0x00649100` at `+0x00`.
10. Return the object and remove eight argument bytes.

The base constructor receives these arguments:

| Base-constructor argument | Value |
|---|---|
| `+0x04` | `"InfAI"` |
| `+0x08` | `0x3ED` |
| `+0x0C` | This method's first argument |
| `+0x10` | This method's second argument |

The corrected identity layout shows that `0x005F61B0` stores its third
argument at `+0x4C` and ignores its fourth argument. Therefore, this method's
first argument becomes the InfAI component's owner identifier, while its second
argument is retained only by the calling convention and is not stored by the
identity constructor. The first argument is named `ownerId`
provisionally, and the second is named `argument008`.

## Destruction

### `0x005F6FD0`

This is the deleting destructor. It saves `ESI`, calls `0x005F6FF0`, tests
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4`.

### `0x005F6FF0`

This is the scalar destructor. It first installs `0x00649100` at `+0x00` and
then jumps to `0x005F6250`. The jump is a tail transfer. Consequently, the
observable end state uses the identity outer vtable `0x00648EE4`, not the
temporary InfAI vtable `0x00649100`.

Through the identity scalar destructor, `0x005F6FF0` performs the following
already recovered behavior:

1. Install `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and `0x00792A3C` is non-null, close that stream
   through `0x00613896` and clear `0x00792A3C`.
4. Clear `+0xA0`.
5. Invoke the embedded scalar destructor at `0x005F6180`.

## Vtable and callers

The InfAI component vtable at `0x00649100` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x005F6FD0` |
| `+0x04` | `0x005F6300` |
| `+0x08` | `0x005246B0` |
| `+0x0C` | `0x005246A0` |
| `+0x10` | `0x005246B0` |
| `+0x14` | `0x005FD550` |
| `+0x18` | `0x005F6310` |

The constructor has two direct relative calls:

- `0x0048F31C`
- `0x0048FA00`

Those calls occur inside larger enclosing constructors, not in this component
slice. They establish that this component is the identity-bearing base portion of
a larger InfAI object. The larger derived layout begins at `+0xF0`, but its
fields are outside this slice and remain pending.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/inf_ai_component_5f6fa0_5f6fff.cpp`](../src/pc/ai/inf_ai_component_5f6fa0_5f6fff.cpp).
The component declaration is in
[`src/pc/ai/inf_ai.h`](../src/pc/ai/inf_ai.h). The expanded native behavior
test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- The exact return object from the constructor.
- Installation of the InfAI vtable.
- The retail `"InfAI"` name and module type `0x3ED`.
- Passing the first method argument as the identity owner identifier.
- All identity fields initialized through `0x005F61B0`.
- Tail transfer to the identity scalar destructor.
- Restoration of the final identity vtable after the temporary InfAI vtable is
  installed.
- Close-and-clear behavior for the shared history stream.
- Clearing `+0xA0`.
- Flags-zero and flags-one deleting-destructor behavior.
- Close-before-free ordering.
- The exact pointer passed to `0x006137BE` when bit zero is set.

An incremental MSVC x86 build configured 49 promoted PC-native source units,
1,219 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest executables
and both retail-data checks passed.

The subsequent clean MSVC x86 build executed 1,332 Ninja edges, verified all
three pinned local reference binaries by SHA-1 and SHA-256, and repeated all
14 registered PC-native CTest executables and both retail-data checks with no
failures.

## Limits

- `InfAIComponent` is a provisional name using the retail abbreviation. The
  image has no usable MSVC RTTI or exported C++ symbol for this type.
- The first constructor argument is provisionally named `ownerId` because it
  becomes the identity object's `+0x4C` field.
- The meaning of the second constructor argument remains unknown. The identity
  constructor receives but does not read it.
- The larger retail InfAI-derived object beginning at `+0xF0` is not modeled
  by this component slice.
- The meanings of the identity fields at `+0x90`, `+0x94`, `+0x98`, `+0xA0`,
  `+0xA4`, `+0xE4`, `+0xE8`, and `+0xEC` remain unknown.
- Final linked-image placement and byte equivalence remain pending.
