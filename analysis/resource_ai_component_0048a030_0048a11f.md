# Resource AI base component

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A2121599848FA8AB59A624B674C05E`

This slice promotes the first Resource AI component constructor, the deleting
destructor, the alternate constructor, and the scalar destructor. The component
is a reconstruction view of the identity-bearing Resource AI base subobject. It
does not claim the full retail Resource AI-derived object, whose additional
fields may begin at `+0xF8`.

| Address range | Meaning |
|---|---|
| `0x0048A030` to `0x0048A06B` | First Resource AI component constructor |
| `0x0048A06E` to `0x0048A06F` | Two separator NOP bytes |
| `0x0048A070` to `0x0048A08B` | Resource AI deleting destructor |
| `0x0048A08E` to `0x0048A08F` | Two separator NOP bytes |
| `0x0048A090` to `0x0048A102` | Alternate Resource AI component constructor |
| `0x0048A105` to `0x0048A10F` | Eleven separator NOP bytes |
| `0x0048A110` to `0x0048A116` | Resource AI scalar destructor |
| `0x0048A11B` to `0x0048A11F` | Five separator NOP bytes |

The complete `0x0048A030` through `0x0048A11F` grouping is preserved in
[`resource_ai_component_0048a030_0048a11f_disassembly.txt`](resource_ai_component_0048a030_0048a11f_disassembly.txt).
It contains 240 bytes, 81 instructions, and SHA-256
`55BD28E8FD2BD76878E3E42531437F0A07557BE231BDA0374A043C86ADF710B0`.

The vtable entry at `0x0063996C + 0x3C` points to `0x0048A130`. That callable
is outside this grouping and is not reconstructed or named here.

## Constructor `0x0048A030`

This is a 32-bit x86 `thiscall` constructor. RET 0x18 establishes six
four-byte stack arguments. The RET is at `0x0048A06B`, and the method returns
the object in `EAX`.

The method performs the following observable behavior:

1. Read its first stack argument from `[ESP+4]`.
2. Save `ESI` and set `ESI = ECX`.
3. Push the captured first argument.
4. Read `[ESP+0x10]`, which is now the original second stack argument.
5. Push that second argument.
6. Push module-type value `0x3EF`.
7. Push the retail `"Resource AI"` string at `0x00674410`.
8. Call identity constructor `0x005F61B0` with `ECX = ESI`.
9. Read `[ESP+0x10]` after the identity constructor returns. Because
   `0x005F61B0` ends with `RET 0x10`, this address still refers to the original
   second Resource constructor argument.
10. Store zero at `+0xF0` and its second argument at `+0xF4`.
11. Install vtable `0x0063996C`.
12. Return the object and remove 24 argument bytes.

The base constructor receives these arguments:

| Base-constructor argument | Value |
|---|---|
| `+0x04` | `"Resource AI"` |
| `+0x08` | `0x3EF` |
| `+0x0C` | Resource constructor argument 1 |
| `+0x10` | Resource constructor argument 2 |

The corrected identity layout shows that `0x005F61B0` stores its third argument
at `+0x4C` and does not read its fourth argument. Therefore Resource argument 1
becomes the identity owner identifier. Resource argument 2 reaches both the
unread fourth identity argument and `+0xF4`, while Resource arguments 3 through
6 are not observed to be read.

The direct call site at `0x0048A30E` pushes exactly six stack words. Its
immediate argument sequence is `0x3E8`, `0`, `0x1F4`, `4`, `EBP`, and `EDI`
before the call. Under the observed mapping those are Resource arguments 1
through 6 respectively. This call-site evidence independently supports the
`RET 0x18` arity. The values are not assigned higher-level meanings here.

## Destructor `0x0048A070`

This is the deleting destructor. It saves `ESI`, calls `0x0048A110`, tests only
bit zero of its one stack argument, and passes the object to `0x006137BE` only
when that bit is set. Other flag bits are ignored. It returns the object in
`EAX` and cleans four bytes with `RET 4` at `0x0048A08B`.

## Alternate constructor `0x0048A090`

This is another 32-bit x86 `thiscall` constructor. `RET 8` at `0x0048A102`
establishes two four-byte stack arguments.

The method performs the following observable behavior:

1. Establish an SEH frame.
2. Read its first stack argument.
3. Push zero as the identity constructor's unread fourth argument.
4. Push the captured first argument.
5. Push module-type value `0x3EF`.
6. Push the retail `"ResAI"` string at `0x00674441C`.
7. Call identity constructor `0x005F61B0`.
8. Store zero at `+0xF0`.
9. Install vtable `0x0063996C`.
10. Push byte count `4`, the address of `+0xF4`, and its second stack argument
    as the stream descriptor to guarded-read helper `0x00542850`.
11. Restore the SEH frame.
12. Return the object and remove eight argument bytes.

The observed helper call therefore requests a four-byte guarded read from the
stream identified by its second stack argument into `+0xF4`. The reconstructed
dependency is

```cpp
void ReadGuardedBytes_00542850(std::uint32_t streamDescriptor, void *destination, std::uint32_t count);
```

`0x00542850` validates its first argument against the descriptor bound used by
`0x00614235`, indexes the stream table at `0x00793020`, and passes the
destination and count onward. The helper's internal guarded-read behavior is not
part of this component slice.

## Scalar destructor `0x0048A110`

This scalar destructor first installs `0x0063996C` at `+0x00` and then jumps to
`0x005F6250`. The jump is at `0x0048A116` and is a tail transfer. Consequently,
the observable end state uses the identity outer vtable `0x00648EE4`, not the
temporary Resource AI vtable `0x0063996C`.

Through the identity scalar destructor, `0x0048A110` performs the following
already recovered behavior:

1. Install `0x00648EE4` at outer `+0x00`.
2. Examine `+0x9C`.
3. If `+0x9C` is non-zero and `0x00792A3C` is non-null, close that stream
   through `0x00613896` and clear `0x00792A3C`.
4. Clear `+0xA0`.
5. Invoke the embedded scalar destructor at `0x005F6180`.

The Resource component fields at `+0xF0` and `+0xF4` are preserved.

## Vtable and callers

The Resource AI component vtable at `0x0063996C` begins with:

| Slot | Target |
|---:|---|
| `+0x00` | `0x0048A070` |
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
| `+0x3C` | `0x0048A130` |

The observed direct calls are:

| Call site | Target | Classification |
|---|---|---|
| `0x0048A30E` | `0x0048A030` | Direct call inside an enclosing constructor |
| `0x0048A6AE` | `0x0048A090` | Direct call inside an enclosing constructor |
| `0x0048A073` | `0x0048A110` | Internal deleting-destructor call |
| `0x0048A9E1` | `0x0048A110` | Direct call outside this component grouping |

These call sites show that the promoted object is the identity-bearing base
portion of a larger Resource AI-derived object. The larger layout is not
reconstructed here.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/resource_ai_component_0048a030_0048a11f.cpp`](../src/pc/ai/resource_ai_component_0048a030_0048a11f.cpp).
The component declaration is in
[`src/pc/ai/resource_ai.h`](../src/pc/ai/resource_ai.h). The expanded native
behavior test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The native test checks:

- The exact return object from both constructors.
- Installation of vtable `0x0063996C`.
- The retail `"Resource AI"` and `"ResAI"` names.
- Module type `0x3EF` and all identity fields initialized through
  `0x005F61B0`.
- The six-argument first-constructor call.
- Clearing `+0xF0`.
- Storing Resource argument 2 at `+0xF4`.
- Distinct unread values for Resource arguments 3 through 6.
- The exact stream descriptor, destination, and four-byte count passed to
  `0x00542850` by the alternate constructor.
- Tail transfer to the identity scalar destructor.
- Preservation of `+0xF0` and `+0xF4`.
- Flags-zero and flags-one deleting-destructor behavior.
- Close-before-free ordering.
- The exact pointer passed to `0x006137BE` when bit zero is set.

An incremental MSVC x86 build configured 50 promoted PC-native source units,
1,220 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest executables
and both retail-data checks passed.

## Limits

- `ResourceAIComponent` is a provisional name using the retail strings. The
  image has no usable MSVC RTTI or exported C++ symbol for this type.
- Resource constructor argument 1 is provisionally named `ownerId` because it
  becomes the identity object's `+0x4C` field.
- Resource constructor argument 2 is provisionally named `fieldF4Value` because
  it is stored at `+0xF4` and passed as the identity constructor's unread fourth
  argument.
- The meanings of Resource constructor arguments 3 through 6 remain unknown.
- The meaning of `+0xF0` remains unknown. It is only observed to be cleared and
  preserved.
- The meaning of `+0xF4` remains unknown. The field is only observed to receive
  one four-byte value and survive destruction.
- The larger retail Resource AI-derived object beginning at `+0xF8` is not
  modeled by this component slice.
- The internal behavior of `0x00542850` remains unreconstructed.
- Final linked-image placement and byte equivalence remain pending.
