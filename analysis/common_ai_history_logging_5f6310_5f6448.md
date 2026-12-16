# Common AI history logging

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

The promoted slice covers two callables and their separator.

| Address range | Meaning |
|---|---|
| `0x005F6310` to `0x005F6390` | Store the history flag and open or close the shared stream |
| `0x005F63A0` to `0x005F6448` | Filter, format, write, and flush one history record |

Fifteen NOP bytes occupy `0x005F6391` through `0x005F639F`.

The complete `0x005F6310` through `0x005F6449` listing is preserved in
[`common_ai_history_logging_5f6310_5f6449_disassembly.txt`](common_ai_history_logging_5f6310_5f6449_disassembly.txt).
It contains 313 bytes, 108 instructions, and SHA-256
`7E1D2B9DACA5E861141E7528EE15ACC01CBC490B94934609169C1F099C48FC4A`.

## Callable behavior

### `0x005F6310`

This is a 32-bit x86 `thiscall` method with one four-byte stack argument. It
stores the argument at `AIObjectIdentity +0x9C`.

A non-zero argument examines the shared stream at `0x00792A3C`. If that
stream is null, it opens `c:\aoeai.txt` in mode `wa` through `0x006139A1`
and stores the returned stream in `0x00792A3C`. The method then obtains the
current time through `0x00614159`, converts it to local time through
`0x00613FF9`, and formats that value through `0x0061480B`. These three calls
happen even when opening the stream fails.

The method sends two startup records to `0x005F63A0`. The first formats the
retail string `"Common AI History File Started %s"` with the formatted local
time. The second formats the empty string at `0x00683CE8`. Because
`0x005F63A0` suppresses records when the shared stream is null, a failed open
leaves the flag enabled but produces no file records.

A zero argument closes a non-null shared stream through `0x00613896`, stores
null in `0x00792A3C`, and leaves `+0x9C` at zero. A null shared stream causes
no close call.

### `0x005F63A0`

This is a 32-bit x86 cdecl variadic function. Its first argument is the outer
AI object. Its second argument is the record format. Further arguments belong
to that format.

The filter at `0x00680A3C` permits every owner when its bit pattern is
`0xFFFFFFFF`. Otherwise its 32-bit value must equal the object identifier at
`+0x4C`. A null shared stream suppresses the record.

A permitted record reserves a `0x400`-byte stack buffer and calls
`0x006154AC` with the destination, format, and variadic argument pointer.
`0x006154AC` behaves as the variadic formatting helper. If the resulting text
has length zero, `0x005F63A0` writes the retail format `"P#%d\n"` with the
object identifier. If the formatted text is non-empty, it writes the retail
format `"P#%d %s: %s\n"` with the object identifier, the base-name buffer at
`+0x0C`, and the formatted text. Both paths flush the shared stream through
`0x00617115`.

## Strings and globals

| Value | Address | Use |
|---|---|---|
| `"wa"` | `0x0067BA6C` | History-file open mode |
| `"Unknown"` | `0x00674424` | Null owner-name fallback in `0x005F62B0` |
| `"Common AI History File Started %s"` | `0x00681198` | First startup record |
| Empty string | `0x00683CE8` | Second startup record and null base-name fallback |
| `"c:\aoeai.txt"` | `0x006811BC` | Shared history file |
| `"P#%d\n"` | `0x006811CC` | Empty-message record format |
| `"P#%d %s: %s\n"` | `0x006811D4` | Detailed record format |

| Global | Address | Behavior |
|---|---|---|
| Shared history stream | `0x00792A3C` | Opened by `0x005F6310`, used by `0x005F63A0`, and closed by `0x005F6310` and `0x005F6250` |
| History owner filter | `0x00680A3C` | Begins as `0xFFFFFFFF`, permitting every owner |

The image data at `0x00680A3C` begins with twelve `0xFF` bytes, and the
tracked disassembly finds its only code reference at `0x005F63A1`. The name
`CommonAIHistoryFilterOwnerId_00680A3C` is therefore provisional.

Both direct calls to `0x005F6310` come from the enclosing AI builders at
`0x0048A3E1` and `0x0048A744`. Each call passes zero or one according to the
global at `0x007911D8`.

`0x005F63A0` has twenty direct cdecl callers:

- `0x004593DE`
- `0x00459913`
- `0x0045994F`
- `0x00459A2D`
- `0x00459AD8`
- `0x00459BE1`
- `0x00459C2C`
- `0x00459C8C`
- `0x00472754`
- `0x00479A64`
- `0x00479B33`
- `0x0048AB66`
- `0x0048ABAD`
- `0x005F635F`
- `0x005F636A`
- `0x005F6D4B`
- `0x005FB9F7`
- `0x005FBBDE`
- `0x005FCF02`
- `0x005FD017`

Every caller pushes the AI object first, pushes the record format second, and
cleanups the stack after the call. None consumes the return value. This call
family establishes `0x005F63A0` as a shared history helper rather than a method
belonging exclusively to `0x005F6310`.

## Helper identification

The helper names below describe observed behavior rather than recovered
symbol names.

| Address | Observed behavior |
|---|---|
| `0x006139A1` | Receives a path and mode and forwards constant `0x40` to the lower-level opener |
| `0x00613896` | Closes and clears a stream object |
| `0x00614159` | Obtains the current time through a caller-provided storage pointer |
| `0x00613FF9` | Converts the current-time storage to a local-time object |
| `0x0061480B` | Renders a local-time object as an ASCII text string |
| `0x006154AC` | Formats a destination buffer from a format and variadic argument pointer |
| `0x006144AF` | Writes a formatted record to a stream |
| `0x00617115` | Flushes a stream |

## Reconstruction and verification

The promoted source is
[`src/pc/ai/common_ai_history_logging_5f6310_5f6448.cpp`](../src/pc/ai/common_ai_history_logging_5f6310_5f6448.cpp).
The layout and external helper contracts are in
[`src/pc/ai/ai_object_identity.h`](../src/pc/ai/ai_object_identity.h). The shared
behavioral test is
[`src/pc/ai/pc_ai_object_identity_test.cpp`](../src/pc/ai/pc_ai_object_identity_test.cpp).

The intended red MSVC x86 build compiled the expanded native test and failed
at link with exactly two unresolved symbols.

- `AIObjectIdentity::SetHistoryLoggingEnabled005F6310`
- `aoe2::pc::AppendHistoryRecord005F63A0`

A review of `0x005F6310` corrected one initial test expectation before the
green run. The original retrieves and formats the current time even when
opening the stream fails. The revised test records the open attempt plus the
three time calls, then verifies that no history records are emitted because
the stream is null.

The first green incremental build reported 43 promoted PC-native source
units, 1,213 production reconstruction translation units, and 29 test
translation units. It passed all fourteen registered PC-native CTest
executables and both retail-data checks.

The authoritative clean MSVC x86 build then executed 1,320 Ninja build
edges. It verified all three pinned reference binaries, regenerated the PC
inventory, and repeated the same fourteen-test and two-retail-data result.

The behavioral test checks the `+0x08` module-type value, the `+0x0C`
embedded-name region, the `+0x9C` flag, both owner-filter outcomes, null-stream
suppression, open-mode `"wa"`, the exact startup sequence, both exact record
formats, a repeated enable operation, disable with an existing stream,
disable with a null stream, and a failed open.

## Limits

- Final linked-image placement and byte equivalence remain pending.
- `0x005F6100`, `0x005F6250`, and the CRT-style helper callables were not
  reconstructed by this history slice. The two AI-object callables are now
  promoted by the construction and lifecycle slices.
- The helper names describe observed control flow. No retail symbols or RTTI
  names identify their original C++ names.
- `0x006154AC` receives a `0x400`-byte destination. The promoted source
  delegates the exact formatting behavior to that helper and does not assume
  an additional size argument.
- The concrete meaning of `+0x98` remains unknown.
