# Emotional AI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A2121599848FA8AB59A624B674C05E`

This slice promotes the first Emotional AI component constructor, the deleting
destructor, the alternate constructor, and the scalar destructor. The component
is a reconstruction view of the identity-bearing Emotional AI base subobject. It
models the observed fields through the six 30-byte stance regions ending at
`+0x1C0`. It does not claim any larger retail derived layout.

| Address range | Meaning |
|---|---|
| `0x005F9FB0` to `0x005FA0E7` | First Emotional AI component constructor |
| `0x005FA0EA` to `0x005FA0EF` | Six separator NOP bytes |
| `0x005FA0F0` to `0x005FA10B` | Emotional AI deleting destructor |
| `0x005FA10E` to `0x005FA10F` | Two separator NOP bytes |
| `0x005FA110` to `0x005FA27C` | Alternate Emotional AI component constructor |
| `0x005FA27F` | One separator NOP byte |
| `0x005FA280` to `0x005FA294` | Emotional AI scalar destructor |
| `0x005FA295` to `0x005FA29F` | Eleven separator NOP bytes |

The complete `0x005F9FB0` through `0x005FA29F` grouping is preserved in
[`emotional_ai_component_005f9fb0_005fa29f_disassembly.txt`](emotional_ai_component_005f9fb0_005fa29f_disassembly.txt).
It contains 752 bytes, 279 instructions, and SHA-256
`C0C9ACCC7637F5B991D50B94CCCF63514DA86ACD7CD3D8291FA3840C9F1B9E97`.

The vtable entry at `0x00649344 + 0x3C` points to `0x005FA2A0`. That callable
uses helper `0x00542AA0`, lies outside this grouping, and is not reconstructed
or named here.

## Constructor `0x005F9FB0`

This is a 32-bit x86 `thiscall` constructor. RET 8 establishes two four-byte
stack arguments. The method returns the object in `EAX`.

The method performs the following observable behavior:

1. Read its first stack argument from `[ESP+4]`.
2. Save `EBX`, `ESI`, and `EDI`.
3. Read the original second stack argument.
4. Push the first argument and the second argument.
5. Push module-type value `0x3EC`.
6. Push the retail `"Emotional AI"` string at `0x006812D0`.
7. Call identity constructor `0x005F61B0`.
8. Clear `+0xF0`.
9. Install vtable `0x00649344`.
10. Write `0x31` to the six dwords at `+0xF4`, `+0xF8`, `+0xFC`, `+0x100`,
    `+0x104`, and `+0x108`.
11. Copy each retail stance string and its terminator into its own 30-byte
    region beginning at `+0x10C`.
12. Return the object and remove eight argument bytes.

The base constructor receives these arguments:

| Base-constructor argument | Value |
|---|---|
| `+0x04` | `"Emotional AI"` |
| `+0x08` | `0x3EC` |
| `+0x0C` | Emotional constructor argument 1 |
| `+0x10` | Emotional constructor argument 2 |

The corrected identity layout shows that `0x005F61B0` stores its third argument
at `+0x4C` and does not read its fourth argument. Therefore Emotional argument 1
becomes the identity owner identifier. Emotional argument 2 reaches only the
unread fourth identity argument.

The first constructor writes `0x31` to all six `+0xF4`-series fields. It does
not use either constructor argument to initialize those fields.

The six retail stance strings are:

| Region | Retail string |
|---|---|
| `+0x10C` | `"Aggressive"` |
| `+0x12A` | `"Compassionate"` |
| `+0x148` | `"Defensive"` |
| `+0x166` | `"Friendly"` |
| `+0x184` | `"Passive"` |
| `+0x1A2` | `"Vengeful"` |

Each region is 30 bytes. The inline copies include each terminating null byte
and leave the remaining bytes unchanged. These strings justify the provisional
stance-oriented description of the regions, but their gameplay semantics remain
unknown.

The direct call site at `0x0048A2DA` pushes two stack words. It pushes `EBP` as
argument 1 and `EDI` as argument 2 before the call.

## Destructor `0x005FA0F0`

This is the deleting destructor. It saves `ESI`, calls `0x005FA280`, tests only
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4` at `0x005FA10B`.

## Alternate constructor `0x005FA110`

This is another 32-bit x86 `thiscall` constructor. RET 8 establishes two
four-byte stack arguments.

The method performs the following observable behavior:

1. Establish an SEH frame.
2. Read its first stack argument.
3. Push zero as the identity constructor's unread fourth argument.
4. Push the captured first argument.
5. Push module-type value `0x3EC`.
6. Push the retail `"Emotional AI"` string at `0x006812D0`.
7. Call identity constructor `0x005F61B0`.
8. Read the original second stack argument into `EBP`. This word is a stream
   descriptor for helper `0x00542850`.
9. Clear `+0xF0`.
10. Install vtable `0x00649344`.
11. Call helper `0x00542850` six times with byte count four. Every call receives
    the same stream descriptor in `EBP`, a successive `+0xF4`-series destination,
    and count four.
12. Copy the same six retail stance strings into the same six 30-byte regions.
13. Restore the SEH frame.
14. Return the object and remove eight argument bytes.

The reconstructed dependency is

```cpp
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);
```

The alternate constructor passes one unchanged stream descriptor to all six
helper calls. The underlying stream consumed by `0x00542850` advances, so the
six `+0xF4`-series fields receive six sequential four-byte values. The
internal guarded-read behavior of `0x00542850` is not part of this component
slice.

The direct call site at `0x0048A68A` pushes two stack words. It pushes `EBX` as
argument 1 and `EDI` as argument 2 before the call.

## Scalar destructor `0x005FA280`

This scalar destructor first installs `0x00649344` at `+0x00`, clears `+0xF0`,
and then jumps to `0x005F6250`. The jump is at `0x005FA290` and is a tail
transfer. Consequently, the observable end state uses the identity outer vtable
`0x00648EE4`, not the temporary Emotional AI vtable `0x00649344`.

Through the identity scalar destructor, `0x005FA280` performs the following
already recovered behavior:

1. Install `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and `0x00792A3C` is non-null, close that stream
   through `0x00613896` and clear `0x00792A3C`.
4. Clear `+0xA0`.
5. Invoke the embedded scalar destructor at `0x005F6180`.

The six `+0xF4`-series dwords and the six stance regions are preserved. The
field at `+0xF0` is cleared before the identity tail transfer.

## Vtable and callers

The Emotional AI component vtable at `0x00649344` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x005FA0F0` |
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
| `+0x3C` | `0x005FA2A0` |

The observed direct calls are:

| Call site | Target | Classification |
|---|---|---|
| `0x0048A2DA` | `0x005F9FB0` | Direct call inside an enclosing constructor |
| `0x0048A68A` | `0x005FA110` | Direct call inside an enclosing constructor |
| `0x005FA0F3` | `0x005FA280` | Internal deleting-destructor call |
| `0x0048AA01` | `0x005FA280` | Direct call outside this component grouping |

These call sites show that the promoted object is the identity-bearing base
portion of a larger Emotional AI-derived object. The reconstructed component has
an Emotional AI component size of `0x1C0` bytes. Anything beyond `+0x1C0` is not
part of this slice.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/emotional_ai_component_005f9fb0_005fa29f.cpp`](../src/pc/ai/emotional_ai_component_005f9fb0_005fa29f.cpp).
The component declaration is in
[`src/pc/ai/emotional_ai.h`](../src/pc/ai/emotional_ai.h). The expanded native
behavior test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- The exact return object from both constructors.
- Installation of vtable `0x00649344`.
- The retail `"Emotional AI"` name and module type `0x3EC`.
- Both two-argument constructor conventions.
- Clearing `+0xF0`.
- Initialization of all six `+0xF4`-series fields to `0x31`.
- Copying one unchanged stream descriptor to all six helper calls in the
  alternate constructor.
- The exact stream descriptor, destination, and four-byte count of all six
  helper calls.
- Six sequential four-byte values consumed from that one descriptor.
- All six retail stance strings and their terminators.
- Preservation of every uncopied byte in all six 30-byte stance regions.
- Clearing `+0xF0` and preserving all six `+0xF4`-series fields during scalar
  destruction.
- Flags-zero and flags-one deleting-destructor behavior.
- Close-before-free ordering.
- The exact pointer passed to `0x006137BE` when bit zero is set.
- The observed `0x1C0`-byte component size and field layout.

An incremental MSVC x86 build configured 51 promoted PC-native source units,
1,221 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest executables
and both retail-data checks passed.

## Limits

- `EmotionalAIComponent` is a provisional name using the retail string. The
  image has no usable MSVC RTTI or exported C++ symbol for this type.
- Emotional constructor argument 1 is provisionally named `ownerId` because it
  becomes the identity object's `+0x4C` field.
- The meanings of Emotional constructor argument 2, `+0xF0`, the six
  `+0xF4`-series fields, and the six stance strings remain unknown.
- The alternate constructor's second argument is provisionally named
  `fieldF4StreamDescriptor` only because helper `0x00542850` receives it as its
  first stream-descriptor argument for each of the six reads.
- The larger retail Emotional AI-derived object beginning at `+0x1C0` is not
  modeled by this component slice.
- `0x005FA2A0` and helper `0x00542AA0` remain unreconstructed.
- The internal behavior of `0x00542850` remains unreconstructed.
- Final linked-image placement and byte equivalence remain pending.
