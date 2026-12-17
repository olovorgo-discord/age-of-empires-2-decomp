# SubList target resolvers and derived constructors at 0x005FE1D0 through 0x005FE27F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FE1D0` through `0x005FE27F` |
| Size | 176 bytes |
| Capstone instruction count | 72 |
| Raw-code SHA-256 | `3978D813E561277A8F758D38195E1A1BA80459A566D079A17F443383494AE3E5` |
| Raw-code SHA-1 | `938F34F9523361A39635E869A42D3AEACB2669FD` |

The complete raw listing is
[`sub_list_target_resolvers_constructors_005fe1d0_005fe27f_disassembly.txt`](sub_list_target_resolvers_constructors_005fe1d0_005fe27f_disassembly.txt).

| Callable | Bytes | Instructions | Terminator |
|---|---:|---:|---|
| `0x005FE1D0` through `0x005FE1EF` | 32 | 14 | Plain `RET` at `0x005FE1E9` or `0x005FE1EC`, followed by three NOP bytes |
| `0x005FE1F0` through `0x005FE20F` | 32 | 14 | Plain `RET` at `0x005FE209` or `0x005FE20C`, followed by three NOP bytes |
| `0x005FE210` through `0x005FE23F` | 48 | 22 | `RET 8` at `0x005FE235`, followed by eight NOP bytes |
| `0x005FE240` through `0x005FE27F` | 64 | 22 | `RET 0x14` at `0x005FE27A`, followed by three NOP bytes |

`0x005FE1D0` and `0x005FE1F0` correspond to PlayStation 2 `func_0013C470`
and `func_0013C4B0`. The PC replacements use resolver `0x00411460` and the
PC context chain. The two constructors install derived vtable `0x006499EC`.
The PC image provides no class name for that vtable.

## Target resolution

`0x005FE1D0` loads the signed identifier at `SubList +0x18`. A negative value
returns null without a dependency call. A non-negative value follows this
chain.

1. Load `SubList +0x08`.
2. Load the pointer at context `+0x0C`.
3. Load the pointer at that object `+0x8C`.
4. Place the resulting lookup context in `ECX`.
5. Call `0x00411460` with the identifier on the stack.
6. Return the resolver result.

`0x005FE1F0` is identical except that it reads `SubList +0x1C`. Neither
method guards the context pointers. Identifier zero is valid and reaches the
resolver.

## Derived constructors

`0x005FE210` is a thiscall constructor with two four-byte arguments. It pushes
setup value one, then pushes its second argument, then its first argument,
and calls master constructor `0x005FD970`. The callee receives the first
argument, second argument, and setup one. The constructor then installs
vtable `0x006499EC`, stores `0x0C` at `+0x04`, returns `this`, and removes
eight stack bytes.

An earlier fixture draft misread the pushed setup constant as replacing the
first argument with the second. A stack-layout audit corrected that reading
before this analysis was finalized. The final fixture uses distinct pointers
for both arguments.

`0x005FE240` is a thiscall constructor with five four-byte arguments. It
pushes setup one and its first argument, then calls player constructor
`0x005FD9D0`. After that call removes its two stack arguments, it stores
argument two at `+0x30`, argument four at `+0x24`, installs vtable
`0x006499EC`, stores `0x0C` at `+0x04`, stores argument three at `+0x20`,
stores argument five at `+0x28`, returns `this`, and removes twenty stack
bytes. Arguments two through five remain raw 32-bit values.

## Reconstruction and regression evidence

The production source is
[`sub_list_target_resolvers_constructors_005fe1d0_005fe27f.cpp`](../src/pc/core/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.cpp).
The native test is
[`pc_sub_list_target_resolvers_constructors_test.cpp`](../src/pc/core/pc_sub_list_target_resolvers_constructors_test.cpp).
CMake registers it as `aoe2_pc_sub_list_target_resolvers_constructors_tests`.

`CallSubListConstruct005FD970` and `CallSubListConstruct005FD9D0` are native
calling adapters for the two recovered direct calls. They let the fixture
observe exact arguments while the constructor units retain their existing
lifecycle coverage. The names are observational.

The test-first red link reported these four missing methods.

```text
SubList::ResolveField18Target_005FE1D0
SubList::ResolveField1CTarget_005FE1F0
SubList::ConstructDerivedSubList_005FE210
SubList::ConstructDerivedParameterSubList_005FE240
fatal error LNK1120: 4 unresolved externals
```

The first implementation link exposed two fixture-only defects.

```text
FAIL: 0x005FE1D0 resolves one positive identifier
FAIL: 0x005FE240 passes its first argument and setup one to the player constructor
```

The first failure came from retaining the identifier-zero event in the
positive case. The second compared the setup field with the raw value destined
for `+0x30`. After correcting those checks, the focused executable passed.

```text
PASS: SubList target resolvers and derived constructors at 0x005FE1D0 through 0x005FE27F
```

The fixture checks negative, zero, and positive identifiers, the exact lookup
context and identifier, both constructor argument positions, setup one, raw
assignments to `+0x20`, `+0x24`, `+0x28`, and `+0x30`, vtable `0x006499EC`,
and type value `0x0C`.

## Limits

- All method names in this slice are observational.
- The class associated with vtable `0x006499EC` is unidentified.
- No synthetic null guard is added to the resolver context chain.
- Arguments two through five of `0x005FE240` remain raw 32-bit values.
- Final linked-image placement and byte equivalence remain pending.