# BuildAI constructors at 0x005FC310 and 0x005FD350

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Build AI constructor range | `0x005FC310` through `0x005FC44F` |
| Build AI constructor size | 320 bytes |
| Build AI constructor instruction count | 108 |
| Build AI constructor raw-code SHA-256 | `898AEF76F0A80C76A573BD1F3FEA6D635084F3BAD434EC8FF504BE5A1FFEF002` |
| Embedded list constructor range | `0x005FD350` through `0x005FD3BF` |
| Embedded list constructor size | 112 bytes |
| Embedded list constructor instruction count | 28 |
| Embedded list constructor raw-code SHA-256 | `A927297F15EF7FBB41C45B194AA5FCA571AEDF9668FB05ECB9C3C3701083750B` |

The complete raw listings are
[`build_ai_component_005fc310_005fc44f_disassembly.txt`](build_ai_component_005fc310_005fc44f_disassembly.txt)
and
[`build_ai_list_constructor_005fd350_005fd3bf_disassembly.txt`](build_ai_list_constructor_005fd350_005fd3bf_disassembly.txt).

| Callable | Size | Instructions | Terminating instruction |
|---|---:|---:|---|
| `0x005FC310` through `0x005FC44F` | 320 | 108 | `RET 8` at `0x005FC446`, followed by twelve NOP bytes |
| `0x005FD350` through `0x005FD3BF` | 112 | 28 | `RET` at `0x005FD3BD`, followed by two NOP bytes |

The only direct call to `0x005FC310` is at `0x004A6C40`. Immediately after
that call, the caller stores zero at `+0x5C0`, installs its own vtable at the
enclosing object base, and begins clearing at `+0x5C4`. This establishes that
`+0x5C0` belongs to the enclosing object and the reconstructed BuildAI
component ends after five dwords at `+0x5AC`. Direct calls to `0x005FD350`
occur at `0x005FC358` and `0x005FC4C1`. The second call belongs to the
still-unreconstructed alternate constructor beginning at `0x005FC450`.

The retail image has no usable RTTI or exported C++ symbol for this family.
`BuildAIComponent`, `BuildAIListComponent`, all method names, and all positional
field names are observational reconstruction names.

The PlayStation 2 corpus independently identifies `func_0013CC60` as a
`BuildAI` constructor supplying `"Build AI"` and type `1001`, four 257-byte
text regions, and `"None"` in three of those regions. That cross-platform
evidence supports the PC class name and confirms that `0x00681364` is the
retail `"None"` string in the three repeated copy sequences.

## Embedded list constructor

`0x005FD350` first invokes the reconstructed `ConAIObject` base constructor at
`0x005FD640`. That base call initializes the three identifier fields at
`+0x04`, `+0x08`, and `+0x0C` to `-1`, writes one terminating byte at `+0x10`,
clears the six float fields at `+0x50` through `+0x64`, clears `+0x68`, and
installs vtable `0x00649804`.

The derived constructor then changes the vtable to `0x00649780`, clears
`+0x6C`, `+0x70`, `+0x78`, `+0x7C`, `+0x80`, `+0x84`, `+0x88`, `+0x9C`,
`+0xA0`, `+0xA8`, and the byte at `+0xAC`. It stores `-1` at `+0x74`, `+0x8C`,
`+0x90`, `+0x94`, `+0x98`, and `+0xA4`.

`+0x80` through `+0xAC` are therefore the separately modeled derived fields.
The object size is `0xB0` bytes. The base text tail beyond its first byte and
every field not listed above retain the values present before the constructor
runs. The constructor takes no stack arguments.

## Build AI component constructor

`0x005FC310` is a thiscall method with two four-byte stack arguments. It invokes
the common identity constructor `0x005F61B0` with the retail `"Build AI"` string
at `0x0068136C`, module type `0x3E9`, its first argument as the owner ID, and
that same first argument as the identity constructor's unread fourth argument.
Its second stack argument is not read.

The constructor initializes the embedded list object at `+0x0F0` through
`0x005FD350`. It leaves the word at `+0x1A0` unchanged, clears `+0x1A4`, copies
the retail empty string at `0x00683CE8` into the first `0x101`-byte text region
at `+0x1A8`, then copies the retail `"None"` string at `0x00681364` into the
remaining three regions at `+0x2A9`, `+0x3AA`, and `+0x4AB`, clears the five
dwords at `+0x5AC` through `+0x5BC`, and finally installs vtable
`0x006496A4`.

The component size is `0x5C0` bytes:

| Offset | Span | Modeled meaning |
|---:|---:|---|
| `0x000` through `0x0EF` | 240 bytes | `AIObjectIdentity` |
| `0x0F0` through `0x19F` | 176 bytes | Embedded `BuildAIListComponent` |
| `0x1A0` through `0x1A3` | 4 bytes | Uninitialized positional field |
| `0x1A4` through `0x1A7` | 4 bytes | Cleared positional field |
| `0x1A8` through `0x5AB` | 1028 bytes | Four `0x101`-byte text regions, holding `""`, `"None"`, `"None"`, and `"None"` |
| `0x5AC` through `0x5BF` | 20 bytes | Five cleared dwords |

`0x005FC310` uses a structured-exception-handler prologue, but no exception
unwrap behavior beyond restoring the frame state is modeled. The constructor does
not initialize `+0x1A0`, and no default value is invented for it.

## Native regression evidence

The promoted production source is
[`src/pc/ai/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.cpp`](../src/pc/ai/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.cpp).
The native behavior test is
[`src/pc/ai/pc_build_ai_constructors_test.cpp`](../src/pc/ai/pc_build_ai_constructors_test.cpp).
CMake registers it as `aoe2_pc_build_ai_constructors_tests`.

The required red state was reproduced before implementation. After configuring
the MSVC x86 environment, the new test executable failed to link with exactly
two unresolved external methods:

```text
aoe2::pc::BuildAIListComponent::Construct005FD350
aoe2::pc::BuildAIComponent::Construct005FC310
```

The linker result was `fatal error LNK1120: 2 unresolved externals`.

Reviewing the PlayStation 2 `BuildAI` constructor exposed a green-state
interpretation error. The stronger native fixture expected the first PC text
region to hold `""` and the remaining three to hold `"None"`. The initial
implementation wrote an empty string into all four regions and failed at
runtime with:

```text
FAIL: 0x005FC310 writes one empty region followed by three retail None regions
```

The production code was then corrected to copy `""` into `+0x1A8` and
`"None"` into the three following regions. This second red-green cycle is part
of the behavioral evidence.

Rechecking the direct caller at `0x004A6C40` exposed a layout mistake in the
first implementation. The strengthened size assertion expected `0x5C0`, but
the temporary `0x5C4` model failed to compile with
`error C2607: static assertion failed`. The model was reduced to five
`+0x5AC`-series dwords and rebuilt successfully. This third red-green cycle is
part of the layout evidence.

The green native fixture seeds both objects with `0xA5` before invoking each
constructor. It checks the embedded list's base initialization, vtable, links,
cleared fields, and `-1` fields. It checks the outer component's retail identity
name, module type, owner ID, single bounded `0x3F`-byte identity copy, embedded
list, preserved `+0x1A0`, cleared `+0x1A4`, the uncopied suffix of each text
region, the exact `""` and three `"None"` text values, five cleared trailing
fields, and final vtable. It also verifies the
`0xB0`-byte embedded object size and `0x5C0`-byte component size.

## Limits

- `BuildAIComponent`, `BuildAIListComponent`, all method names, and all
  positional field names remain observational.
- The second stack argument of `0x005FC310` is not read, but no unused-argument
  meaning is inferred.
- `+0x1A0` remains uninitialized by retail code and keeps its incoming value.
- The four `0x101`-byte text regions receive only `"\0"`, `"None\0"`,
  `"None\0"`, and `"None\0"`. The bytes after each copied terminator are not
  cleared.
- Exception unwind state beyond the observed prologue and frame restoration is
  not reconstructed.
- The alternate constructor at `0x005FC450` and its remaining family remain
  unreconstructed.
- Final linked-image placement and byte equivalence remain pending.
