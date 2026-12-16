# Trade AI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

This slice promotes the Trade AI component constructors and both destructors.
The component is a reconstruction view of the Trade AI base subobject. It does
not claim the full retail Trade AI-derived object, whose additional fields
begin at `+0xF4`.

| Address range | Meaning |
|---|---|
| `0x005F5B90` to `0x005F5BC1` | First Trade AI component constructor |
| `0x005F5BC4` to `0x005F5BCF` | Twelve separator NOP bytes |
| `0x005F5BD0` to `0x005F5BEB` | Trade AI deleting destructor |
| `0x005F5BEE` to `0x005F5BEF` | Two separator NOP bytes |
| `0x005F5BF0` to `0x005F5C1C` | Second Trade AI component constructor |
| `0x005F5C1F` | One separator NOP byte |
| `0x005F5C20` to `0x005F5C30` | Trade AI scalar destructor |
| `0x005F5C35` to `0x005F5C3F` | Eleven separator NOP bytes |

The complete `0x005F5B90` through `0x005F5C3F` grouping is preserved in
[`trade_ai_component_5f5b90_5f5c3f_disassembly.txt`](trade_ai_component_5f5b90_5f5c3f_disassembly.txt).
It contains 176 bytes, 68 instructions, and SHA-256
`DF472EDA1E71E4FF9D08E9D0B9C4098ABB053237106C0E662D104877F6A4CD0C`.

## First constructor `0x005F5B90`

This is a 32-bit x86 `thiscall` constructor with two four-byte stack
arguments. It returns the object in `EAX` and removes eight bytes with
`RET 8`.

It performs the following observable behavior:

1. Capture `[ESP+4]`, the first stack argument, in `EAX`.
2. Save `ESI`, then set `ESI = ECX`.
3. Push the captured first argument.
4. Read `[ESP+0x10]`, which is now the original second stack argument, into
   `ECX`.
5. Push that second argument.
6. Push module-type value `0x3F2`.
7. Push the retail `"Trade AI"` string at `0x00681160`.
8. Call the identity constructor `0x005F61B0` with `ECX = ESI`.
9. Store zero at `+0xF0`.
10. Install vtable `0x00648924` at `+0x00`.
11. Return the object and remove eight argument bytes.

The base constructor receives these arguments:

| Base-constructor argument | Value |
|---|---|
| `+0x04` | `"Trade AI"` |
| `+0x08` | `0x3F2` |
| `+0x0C` | This method's first argument |
| `+0x10` | This method's second argument |

The corrected identity layout shows that `0x005F61B0` stores its third
argument at `+0x4C` and ignores its fourth argument. Therefore, this method's
first argument becomes the Trade AI component's owner identifier, while its
second argument is retained only by the calling convention and is not stored by
the identity constructor. The first argument is named `ownerId`
provisionally, and the second is named `argument008`.

## Second constructor `0x005F5BF0`

This second constructor also has two four-byte stack arguments and returns
with `RET 8`. It differs materially from `0x005F5B90`:

1. It captures only its first stack argument in `EAX`.
2. It pushes literal zero.
3. It pushes the captured first argument.
4. It pushes module-type value `0x3F2`.
5. It pushes the retail `"Trade AI"` string.
6. It calls `0x005F61B0`.
7. It stores zero at `+0xF0`.
8. It installs vtable `0x00648924`.

The base constructor receives this method's first argument as its third
argument and zero as its fourth argument. `0x005F5BF0` never reads its own
second stack argument. That argument is retained only by the two-argument
calling convention and is named `unusedArgument008` in the reconstruction.

Both constructors clear `+0xF0` after the base identity constructor returns.
This establishes a Trade AI component size of `0xF4` bytes.

## Destruction

### `0x005F5BD0`

This is the deleting destructor. It saves `ESI`, calls `0x005F5C20`, tests
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4`.

### `0x005F5C20`

This is the scalar destructor. It performs these operations in order:

1. Install `0x00648924` at `+0x00`.
2. Store zero at `+0xF0`.
3. Jump to `0x005F6250`.

The jump is a tail transfer. Consequently, the observable end state uses the
identity outer vtable `0x00648EE4`, not the temporary Trade AI vtable
`0x00648924`.

Through the identity scalar destructor, `0x005F5C20` performs the following
already recovered behavior:

1. Install `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and `0x00792A3C` is non-null, close that stream
   through `0x00613896` and clear `0x00792A3C`.
4. Clear `+0xA0`.
5. Invoke the embedded scalar destructor at `0x005F6180`.

## Vtable and callers

The Trade AI component vtable at `0x00648924` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x005F5BD0` |
| `+0x04` | `0x005F6300` |
| `+0x08` | `0x005246B0` |
| `+0x0C` | `0x005246A0` |
| `+0x10` | `0x005246B0` |
| `+0x14` | `0x005FD550` |
| `+0x18` | `0x005F6310` |
| `+0x3C` | `0x005F12B0` |

The first constructor has one direct relative call:

- `0x0048A344`

The second constructor has one direct relative call:

- `0x0048A6E4`

Those calls occur inside larger enclosing constructors, not in this component
slice. Both callers operate on a component instance embedded at `+0x5AEC`
within a much larger AI object. They establish that the component is the
identity-bearing base portion of a larger Trade AI object.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/trade_ai_component_5f5b90_5f5c3f.cpp`](../src/pc/ai/trade_ai_component_5f5b90_5f5c3f.cpp).
The component declaration is in
[`src/pc/ai/trade_ai.h`](../src/pc/ai/trade_ai.h). The expanded native
behavior test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- Both exact constructor return objects.
- Installation of the Trade AI vtable.
- The retail `"Trade AI"` name and module type `0x3F2`.
- Passing each first method argument as the identity owner identifier.
- Clearing `+0xF0` in both constructors.
- The `0x0F0` offset and `0x0F4` size of the Trade component.
- All identity fields initialized through `0x005F61B0`.
- Tail transfer to the identity scalar destructor.
- Restoration of the final identity vtable after the temporary Trade AI
  vtable is installed.
- Clearing `+0xF0` during scalar destruction.
- Close-and-clear behavior for the shared history stream.
- Clearing `+0xA0`.
- Flags-zero and flags-one deleting-destructor behavior.
- Clearing `+0xF0` before deallocation.
- Close-before-free ordering.
- The exact pointer passed to `0x006137BE` when bit zero is set.

An incremental MSVC x86 build configured 48 promoted PC-native source units,
1,218 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest
executables and both retail-data checks passed.

The subsequent clean MSVC x86 build executed 1,330 Ninja edges, verified all
three pinned local reference binaries by SHA-1 and SHA-256, and repeated all
14 registered PC-native CTest executables and both retail-data checks with no
failures.

## Limits

- `TradeAIComponent` is a provisional name. The retail image has no usable
  MSVC RTTI or exported C++ symbol for this type.
- The first constructor argument is provisionally named `ownerId` because it
  becomes the identity object's `+0x4C` field.
- The meaning of the first constructor's second argument remains unknown. The
  identity constructor receives but does not read it.
- The second constructor's second argument is unread by its entire machine
  code and is named `unusedArgument008`.
- The meaning of `+0xF0` remains unknown; it is only observed to be cleared.
- The larger retail Trade AI-derived object beginning at `+0xF4` is not
  modeled by this component slice.
- The meanings of the identity fields at `+0x90`, `+0x94`, `+0x98`, `+0xA0`,
  `+0xA4`, `+0xE4`, `+0xE8`, and `+0xEC` remain unknown.
- Final linked-image placement and byte equivalence remain pending.
