# Diplomacy AI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A2121599848FA8AB59A624B674C05E`

This slice promotes the first Diplomacy AI component constructor, the deleting
destructor, the alternate constructor, and the scalar destructor. The component
is a reconstruction view of the identity-bearing Diplomacy AI base subobject. It
models the observed fields through `+0x150` and has size `0x154`. It does not
claim any larger retail derived layout.

| Address range | Meaning |
|---|---|
| `0x005FA470` to `0x005FA4CE` | First Diplomacy AI component constructor |
| `0x005FA4D1` to `0x005FA4DF` | Fifteen separator NOP bytes |
| `0x005FA4E0` to `0x005FA4FB` | Diplomacy AI deleting destructor |
| `0x005FA4FE` to `0x005FA4FF` | Two separator NOP bytes |
| `0x005FA500` to `0x005FA5AE` | Alternate Diplomacy AI component constructor |
| `0x005FA5B1` to `0x005FA5BF` | Fifteen separator NOP bytes |
| `0x005FA5C0` to `0x005FA5D4` | Diplomacy AI scalar destructor |
| `0x005FA5D5` to `0x005FA5DF` | Eleven separator NOP bytes |

The complete `0x005FA470` through `0x005FA5DF` grouping is preserved in
[`diplomacy_ai_component_005fa470_005fa5df_disassembly.txt`](diplomacy_ai_component_005fa470_005fa5df_disassembly.txt).
It contains 368 bytes, 139 instructions, and SHA-256
`EC3D60E677791CACE6546437B91FD65D14230F9AB161697B565B6C3D6266C1D0`.

The vtable entries at `0x00649404 + 0x30` and `+0x3C` point to `0x005FA5E0`
and `0x005FA680`. Those callables lie outside this grouping and are not
reconstructed or named here.

## Constructor `0x005FA470`

This is a 32-bit x86 `thiscall` constructor. RET 8 establishes two four-byte
stack arguments. The method returns the object in `EAX`.

The method performs the following observable behavior:

1. Read its first stack argument from `[ESP+4]`.
2. Save `ESI` and set `ESI = ECX`.
3. Push the captured first argument.
4. Read the original second stack argument.
5. Push that second argument.
6. Push module-type value `0x3EB`.
7. Push the retail `"Diplomacy AI"` string at `0x006812E0`.
8. Call identity constructor `0x005F61B0`.
9. Clear `+0xF0`.
10. Install vtable `0x00649404`.
11. For indices zero through nine, write `0x31` to the dword at `+0xF4 + index*4`, write `0x31` to the dword at `+0x11C + index*4`, and write one to the byte at `+0x144 + index`.
12. Leave the two bytes at `+0x14E` and `+0x14F` unchanged.
13. Store `0xFFFFFFFF` at `+0x150`.
14. Return the object and remove eight argument bytes.

The first constructor writes `0x31` to all ten `+0xF4`-series and `+0x11C`-series
fields. It also sets all ten `+0x144`-series bytes to one. Neither constructor
argument controls those values.

The corrected identity layout shows that `0x005F61B0` stores its third argument
at `+0x4C` and does not read its fourth argument. Therefore Diplomacy argument 1
becomes the identity owner identifier. Diplomacy argument 2 reaches only the
unread fourth identity argument.

The direct call site at `0x0048A2C8` pushes two stack words. It pushes `EBP` as
argument 1 and `EDI` as argument 2 before the call.

## Destructor `0x005FA4E0`

This is the deleting destructor. It saves `ESI`, calls `0x005FA5C0`, tests only
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4` at `0x005FA4FB`.

## Alternate constructor `0x005FA500`

This is another 32-bit x86 `thiscall` constructor. RET 8 establishes two
four-byte stack arguments.

The method performs the following observable behavior:

1. Establish an SEH frame.
2. Read its first stack argument.
3. Push zero as the identity constructor's unread fourth argument.
4. Push the captured first argument.
5. Push module-type value `0x3EB`.
6. Push the retail `"Diplomacy AI"` string at `0x006812E0`.
7. Call identity constructor `0x005F61B0`.
8. Read the original second stack argument into `EDI`. This word is the stream
   descriptor for helper `0x00542850`.
9. Clear `+0xF0`.
10. Install vtable `0x00649404`.
11. Perform ten rounds of four-byte, four-byte, and one-byte guarded reads.
    Every round uses the same stream descriptor. It first reads four bytes into
    the next `+0xF4`-series field, then four bytes into the next `+0x11C`-series
    field, and finally one byte into the next `+0x144`-series byte.
12. Clean the 36 argument bytes pushed for the three helper calls in each round
    after loading the remaining round count.
13. Leave `+0x14E` and `+0x14F` unchanged.
14. Store `0xFFFFFFFF` at `+0x150`.
15. Restore the SEH frame.
16. Return the object and remove eight argument bytes.

The alternate constructor performs ten rounds of four-byte, four-byte, and
one-byte guarded reads. It passes one unchanged stream descriptor to all thirty
helper calls. `0x00542850` consumes the underlying stream, so the ten rounds
receive ninety sequential bytes in the order 4, 4, 1 per round. It does not
advance the descriptor value itself between calls.

The direct call site at `0x0048A678` pushes two stack words. It pushes `EBX` as
argument 1 and `EDI` as argument 2 before the call.

## Scalar destructor `0x005FA5C0`

This scalar destructor first installs `0x00649404` at `+0x00`, clears `+0xF0`,
and then jumps to `0x005F6250`. The jump is at `0x005FA5D0` and is a tail
transfer. Consequently, the observable end state uses the identity outer vtable
`0x00648EE4`, not the temporary Diplomacy AI vtable `0x00649404`.

Through the identity scalar destructor, `0x005FA5C0` performs the following
already recovered behavior:

1. Install `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and `0x00792A3C` is non-null, close that stream
   through `0x00613896` and clear `0x00792A3C`.
4. Clear `+0xA0`.
5. Invoke the embedded scalar destructor at `0x005F6180`.

The ten `+0xF4`-series fields, ten `+0x11C`-series fields, ten `+0x144`-series
bytes, the two reserved bytes at `+0x14E`, and `+0x150` are preserved. The field
at `+0xF0` is cleared before the identity tail transfer.

## Vtable and callers

The Diplomacy AI component vtable at `0x00649404` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x005FA4E0` |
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
| `+0x30` | `0x005FA5E0` |
| `+0x34` | `0x005246B0` |
| `+0x38` | `0x00553E90` |
| `+0x3C` | `0x005FA680` |

The observed direct calls are:

| Call site | Target | Classification |
|---|---|---|
| `0x0048A2C8` | `0x005FA470` | Direct call inside an enclosing constructor |
| `0x0048A678` | `0x005FA500` | Direct call inside an enclosing constructor |
| `0x005FA4E3` | `0x005FA5C0` | Internal deleting-destructor call |
| `0x0048AA11` | `0x005FA5C0` | Direct call outside this component grouping |

These call sites show that the promoted object is the identity-bearing base
portion of a larger Diplomacy AI-derived object. The reconstructed component has
a Diplomacy AI component size of `0x154` bytes. Anything beyond `+0x154` is not
part of this slice.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/diplomacy_ai_component_005fa470_005fa5df.cpp`](../src/pc/ai/diplomacy_ai_component_005fa470_005fa5df.cpp).
The component declaration is in
[`src/pc/ai/diplomacy_ai.h`](../src/pc/ai/diplomacy_ai.h). The expanded native
behavior test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- The exact return object from both constructors.
- Installation of vtable `0x00649404`.
- The retail `"Diplomacy AI"` name and module type `0x3EB`.
- Both two-argument constructor conventions.
- Clearing `+0xF0`.
- Initialization of all ten `+0xF4`-series and `+0x11C`-series fields to
  `0x31`.
- Initialization of all ten `+0x144`-series bytes to one.
- Preservation of the two reserved bytes at `+0x14E`.
- Storage of `0xFFFFFFFF` at `+0x150`.
- Ten rounds of four-byte, four-byte, and one-byte sequential guarded reads from
  one descriptor.
- The exact descriptor, destination, and count of all thirty helper calls.
- Clearing `+0xF0` and preserving every other modeled field during scalar
  destruction.
- Flags-zero and flags-one deleting-destructor behavior.
- Close-before-free ordering.
- The exact pointer passed to `0x006137BE` when bit zero is set.
- The observed `0x154`-byte component size and field layout.

An incremental MSVC x86 build configured 52 promoted PC-native source units,
1,222 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest executables
and both retail-data checks passed.

## Limits

- `DiplomacyAIComponent` is a provisional name using the retail string. The
  image has no usable MSVC RTTI or exported C++ symbol for this type.
- Diplomacy constructor argument 1 is provisionally named `ownerId` because it
  becomes the identity object's `+0x4C` field.
- The meanings of Diplomacy constructor argument 2, `+0xF0`, the ten
  `+0xF4`-series fields, the ten `+0x11C`-series fields, the ten `+0x144`-series
  bytes, the two bytes at `+0x14E`, and `+0x150` remain unknown.
- The alternate constructor's second argument is provisionally named
  `streamDescriptor` only because helper `0x00542850` receives it as its first
  stream-descriptor argument.
- The larger retail Diplomacy AI-derived object beginning at `+0x154` is not
  modeled by this component slice.
- `0x005FA5E0`, `0x005FA680`, and helper `0x00542AA0` remain unreconstructed.
- The internal behavior of `0x00542850` remains unreconstructed.
- Final linked-image placement and byte equivalence remain pending.
