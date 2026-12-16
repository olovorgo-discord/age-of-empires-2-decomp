# AI object construction and corrected layout

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

This slice promotes the embedded constructor at `0x005F6100` and the outer
constructor at `0x005F61B0`. It also corrects the earlier coarse layout model.

| Address range | Meaning |
|---|---|
| `0x005F6100` to `0x005F6159` | Embedded-object constructor |
| `0x005F615C` to `0x005F615F` | Four separator NOP bytes |
| `0x005F61B0` to `0x005F6240` | Outer-object constructor |
| `0x005F6243` to `0x005F624F` | Thirteen separator NOP bytes |

The `0x005F6100` listing is
[`ai_object_base_constructor_5f6100_5f615f_disassembly.txt`](ai_object_base_constructor_5f6100_5f615f_disassembly.txt),
with 96 bytes, 43 instructions, and SHA-256
`B889DEA88BE1DAE0335B8727A7CE668736C05A496D51A37350B53972BA1AD8A1`.

The `0x005F61B0` listing is
[`ai_object_outer_constructor_5f61b0_5f624f_disassembly.txt`](ai_object_outer_constructor_5f61b0_5f624f_disassembly.txt),
with 160 bytes, 58 instructions, and SHA-256
`3843DFC5A3D49EC8E96149405F8A9267D75292C90630F7D26B789CE29C0CE104`.

## Embedded constructor `0x005F6100`

This is a 32-bit x86 `thiscall` method with two four-byte stack arguments. It
returns the embedded object in `EAX` and removes eight bytes with `RET 8`.

The stack reads occur around `PUSH EBX`. Before that push, `[ESP+8]` is the
second stack argument. After the push, `[ESP+8]` becomes the first argument.
The method therefore performs the following operations:

1. Store the second argument at embedded `+0x04`, which is outer `+0x08`.
2. Install `0x00648EE0` at embedded `+0x00`.
3. If the first argument is non-null, call `0x00614D60` with destination
   embedded `+0x08`, source equal to the first argument, and count `0x3F`.
4. If the first argument is null, copy only the terminating byte of the retail
   empty string at `0x00683CE8`.
5. Return the embedded object.

The second argument is a small module-type value, not a pointer. The 17 direct
calls to the outer constructor pair names with values from `0x3E8` through
`0x3F2`. The `+0x08` field is therefore named `moduleTypeId` provisionally.

`0x00614D60` copies exactly `count` bytes. It truncates a longer source and
zero-pads a shorter source. With count `0x3F`, the embedded name copy covers
embedded `+0x08` through `+0x46`, or outer `+0x0C` through `+0x4A`. The final
byte of the `0x40`-byte embedded name region, outer `+0x4B`, is not written.

## Outer constructor `0x005F61B0`

This is a 32-bit x86 `thiscall` method with four four-byte stack arguments. It
returns the outer object in `EAX` and removes sixteen bytes with `RET 0x10`.

At entry, `EAX = [ESP+8]` captures the second argument before two register
pushes. After `PUSH EBX` and `PUSH EBP`, `ECX = [ESP+0xC]` captures the first
argument. The method pushes `EAX` and then `ECX` before invoking
`0x005F6100` on outer `+0x04`. This preserves the embedded constructor's
argument order.

After the embedded constructor returns with `RET 8`, the outer method reads
`[ESP+0x1C]`. With four registers pushed, this is the outer constructor's
third argument, which it stores at `+0x4C`.

The fourth stack argument at original `+0x10` is never read. It remains part
of the call contract because the function returns with `RET 0x10`. It is named
`unusedArgument010` in the reconstruction.

The constructor then:

1. Clears the dword fields at `+0x90`, `+0x94`, `+0x98`, `+0x9C`, and
   `+0xA0`.
2. Stores `5` at `+0xE4`, `0x32` at `+0xE8`, and zero at `+0xEC`.
3. Installs `0x00648EE4` at outer `+0x00`.
4. Copies the retail `"Unknown"` string from `0x00674424` to `+0x50`,
   including its terminating byte.
5. Clears the separate byte at `+0xA4`.
6. Returns the outer object.

Derived constructors call `0x005F61B0`, install their own vtables, and then
initialize fields beginning at `+0xF0`. For example, the Resource AI
constructor at `0x0048A030` sets `+0xF0` to zero and stores one argument at
`+0xF4`. This establishes an outer base-object extent of `0xF0` bytes.

## Direct constructor call inventory

`0x005F61B0` has seventeen direct relative calls. The last two immediate
arguments at each call are the module name and module-type value.

| Module-type value | Copied name | Direct calls |
|---:|---|---|
| `0x3E8` | `"Main Decision AI"` | `0x005F647E`, `0x005F6522` |
| `0x3E9` | `"Build AI"` | `0x005FC345`, `0x005FC4AD` |
| `0x3EA` | `"ConAI"` | `0x005FADD6`, `0x005FAEF9` |
| `0x3EB` | `"Diplomacy AI"` | `0x005FA489`, `0x005FA532` |
| `0x3EC` | `"Emotional AI"` | `0x005F9FCB`, `0x005FA142` |
| `0x3ED` | `"InfAI"` | `0x005F6FB9` |
| `0x3EF` | `"Resource AI"` | `0x0048A049` |
| `0x3EF` | `"ResAI"` | `0x0048A0BE` |
| `0x3F0` | `"Strategy AI"` | `0x005F5E09` |
| `0x3F1` | `"TacAI"` | `0x005F5DA9` |
| `0x3F2` | `"Trade AI"` | `0x005F5BA9`, `0x005F5C04` |

No direct `0x005F61B0` call in this inventory uses `0x3EE`, so that value is
not assigned a name. Resource AI is the only name family observed twice with
different spelling: the full `"Resource AI"` string and abbreviated `"ResAI"`
both use `0x3EF`.

## Corrected outer layout

The constructor and derived callers support the following corrected model.

| Object field | Offset | Evidence |
|---|---:|---|
| Outer vtable | `+0x00` | Installed by `0x005F61B0` at `0x00648EE4` |
| Embedded object | `+0x04` to `+0x4B` | Passed as `outer + 0x04` to `0x005F6100` |
| Embedded vtable | `+0x04` | Installed by `0x005F6100` at `0x00648EE0` |
| Module-type value | `+0x08` | Second argument of `0x005F6100` |
| Embedded name | `+0x0C` to `+0x4B` | Bounded destination of `0x005F6100` |
| Owner identifier | `+0x4C` | Third argument of `0x005F61B0`, used by identity methods |
| Owner name | `+0x50` to `+0x8F` | Destination of the `"Unknown"` copy in `0x005F61B0` and bounded copy in `0x005F62B0` |
| Field | `+0x90` | Cleared by `0x005F61B0` |
| Field | `+0x94` | Cleared by `0x005F61B0` |
| Positional field | `+0x98` | Returned by `0x005F6300`; meaning remains unknown |
| History flag | `+0x9C` | Stored by `0x005F6310`, tested by `0x005F6250` |
| Destructor-cleared field | `+0xA0` | Cleared by both construction and `0x005F6250` |
| Separate byte | `+0xA4` | Cleared by construction, preserved by `0x005F6250` |
| Reserved region | `+0xA5` to `+0xE3` | Not initialized by `0x005F61B0` |
| Construction field | `+0xE4` | Set to `5` by `0x005F61B0` |
| Construction field | `+0xE8` | Set to `0x32` by `0x005F61B0` |
| Construction field | `+0xEC` | Cleared by `0x005F61B0` |
| Derived-object fields | `+0xF0` onward | Initialized by derived constructors after the base call |

`moduleTypeId`, `ownerId`, and `ownerName` are observational names. The exact
higher-level enum and class names are not recoverable from retail symbols or
RTTI.

## Reconstruction and verification

The promoted source is
[`src/pc/ai/ai_object_construction_5f6100_5f6240.cpp`](../src/pc/ai/ai_object_construction_5f6100_5f6240.cpp).
The corrected object and external helper contracts are in
[`src/pc/ai/ai_object_identity.h`](../src/pc/ai/ai_object_identity.h). The
expanded native test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The incremental MSVC x86 build configured 45 promoted PC-native source units,
1,215 production reconstruction translation units, and 29 recovered and
PC-native test translation units. All 14 registered PC-native CTest
executables and both retail-data checks passed.

The subsequent clean MSVC x86 build executed 1,324 Ninja edges, verified all
three pinned local reference binaries by SHA-1 and SHA-256, and repeated all
14 registered PC-native CTest executables and both retail-data checks with no
failures.

The native test checks both embedded constructor name paths, the module-type
store, the exact `0x3F` bounded copy, preservation of the final name byte, the
outer vtable, all cleared and initialized outer fields, the `"Unknown"` owner
copy, preservation of the reserved region, and the unread fourth argument.

## Limits

- The type and class names remain provisional because the retail image has no
  usable MSVC RTTI or exported C++ symbols for this family.
- The meanings of `+0x90`, `+0x94`, `+0x98`, `+0xA0`, `+0xA4`, `+0xE4`,
  `+0xE8`, and `+0xEC` remain unknown.
- The fourth argument of `0x005F61B0` is part of its calling convention but is
  not used by its machine code.
- `0x00614D60` is named from observed copy behavior, not from a retail symbol.
- Final linked-image placement and byte equivalence remain pending.
