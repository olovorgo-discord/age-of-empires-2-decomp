# Game-world accessors 0x0043E320 through 0x0043E3D0

This slice reconstructs three `GameWorld` accessors and the shared-base object
lookup helper they use. Higher-level method names remain provisional because
the readable image has no MSVC RTTI or exported symbol table.

| Callable | Grouping | Machine-code bytes | Callable behavior |
|---|---|---:|---|
| `0x0043E320` | through `0x0043E370` | 80 including eight trailing NOP bytes | Returns the first paired field selected by the game-mode field |
| `0x0043E370` | through `0x0043E3D0` | 96 including the second paired accessor, the `+0x1B34` accessor, and NOP bytes | Returns the second paired field selected by the game-mode field |
| `0x0043E3C0` | through `0x0043E3D0` | 16 including eight trailing NOP bytes | Returns the inline storage at `+0x1B34` |
| `0x005601E0` | through `0x00560200` | 32 including eight trailing NOP bytes | Returns the shared-base object selected by a node-name search |

## Binary observations

Both paired accessors read the mode at `+0x1E0`. They accept modes `4`, `5`,
and `6` through the same branch target. Those modes dereference the pointer at
`+0x1820`. A null reference immediately returns a null pointer.

| Mode group | Source object | First field | Second field |
|---|---|---:|---:|
| `4`, `5`, and `6` | Indirect object at `+0x1820` | `+0x1070` | `+0x1074` |
| `7` | Shared-base lookup result | `+0x90C` | `+0x910` |
| All other values | None | `0` | `0` |

Mode `7` uses the shared-base registry object at `0x007861B8`. It passes the
name string at `0x0066F050`, which contains `"Scenario Editor Screen"`
followed by two zero bytes. The lookup helper at `0x005601E0` forwards that
name to the reconstructed node search at `0x00560600`. A matching node returns
the referenced `SharedBaseObject`. A missing name or null node returns a null
pointer.

The mode `7` result is treated as an object whose `SharedBaseObject` prefix
occupies the first `0xF8` bytes. The paired fields begin at `+0x90C` and
`+0x910`. The fixture models that complete object as `0x914` bytes. This
matches the original access sequence where the registry result itself is
cast and the fields are read at fixed offsets.

`0x0043E3C0` computes `this + 0x1B34` and returns that address. It is a small
six-byte callable with two leading bytes of padding inside the preceding group
and eight trailing NOP bytes. The reconstruction represents the destination as
inline `0x20`-byte storage and proves that the returned address equals that
member.

Reference disassembly is stored in these files.

| Range | Listing |
|---|---|
| `0x005601E0` through `0x00560200` | `shared_base_registry_find_object_5601e0_disassembly.txt` |
| `0x0043E320` through `0x0043E370` | `game_world_accessor_a_43e320_disassembly.txt` |
| `0x0043E370` through `0x0043E3D0` | `game_world_accessor_b_43e370_disassembly.txt` |
| `0x0043E3C0` through `0x0043E3D0` | `game_world_subobject_43e3c0_disassembly.txt` |

## Regression evidence

The red command was `powershell -ExecutionPolicy Bypass -File
tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData`. Before
method definitions existed, MSVC compiled the new test and failed at link time
with four unresolved 32-bit thiscall symbols. They corresponded exactly to
`SharedBaseRegistry::FindObjectByName`, both paired `GameWorld` accessors, and
the `+0x1B34` accessor. The link ended with `LNK1120` and four unresolved
externals.

The green command was the same `tools/build_windows.ps1` invocation. It
compiled 1,205 production reconstruction translation units and 24 recovered
and PC-native test translation units. CTest ran all nine registered PC-native
executables and passed all nine.

Behavioral coverage is complete for the tested mode range, null indirect
references, successful and missing registry lookups, both paired fields, and
the inline `+0x1B34` result. The source does not yet prove byte-for-byte
equality with the original callable machine code. The original global
addresses remain modeled as address-named C++ symbols, so final linked-image
placement and object-code equivalence are still pending.
