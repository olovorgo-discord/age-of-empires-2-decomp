# Shared-base registry name membership

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00560570 through 0x005605A0

- Grouping size 48 bytes
- Grouping instruction count 22
- Grouping SHA-256 `B088B8ABC3A170DD5CD3C24143B9EB76A9E1D30B33C01F8E6D4140F22903ADF8`

The exact grouping listing is preserved in
[`shared_base_registry_contains_560570_disassembly.txt`](shared_base_registry_contains_560570_disassembly.txt).

The grouping contains two regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Name membership method | `0x00560570` through `0x0056059A` | 43 bytes | 17 | `C9651A8D2FA1F863A6DAA8CE2AB3385E5F519FFCFC0D3322007FBF29D6C4C195` |
| Alignment NOP bytes | `0x0056059B` through `0x0056059F` | 5 bytes | 5 | `18E800921EAC4B6EA289FFC28ABB7E2D58E7521D3568DCACD9E3AA55096F35DE` |

The final `RET 4` instruction begins at `0x00560598` and spans three bytes.
The promoted source slice is
[`src/pc/render/shared_base_registry_contains_560570.cpp`](../src/pc/render/shared_base_registry_contains_560570.cpp).

## Calling convention

`0x00560570` is a 32-bit x86 const `thiscall` method with one stack argument.

- `ECX` holds the `SharedBaseRegistry`
- `ESP + 0x04` holds a `const SharedBaseObject *`
- `EAX` returns a zero-or-one 32-bit integer
- `RET 4` removes the four-byte argument

The public reconstruction returns `std::int32_t` because the original explicitly
sets all of `EAX` to zero or one. The MSVC symbol is:

```text
?ContainsObject@SharedBaseRegistry@pc@aoe2@@QBEHPBUSharedBaseObject@23@@Z
```

## Membership behavior

A null object returns zero before the method calls the name getter.

For a non-null object, the method calls the exact getter at `0x00438F30` and
passes the returned 16-bit name to the recovered finder at `0x00560600`. It
returns one when the finder returns a non-null node and zero when the finder
returns null.

The check is name-based, not pointer-based. If an unregistered object has the
same name as a registered node, the method still returns one. Conversely, a
non-null object with no name can be passed safely to the finder and returns
zero. No registry or object field is modified.

## Regression evidence

The focused Python red run failed on the exact missing production source:

```text
AssertionError: ('render', 'shared_base_registry_contains_560570.cpp')
```

Its 48-byte grouping, 22 instructions, and SHA-256 were pinned before
implementation.

The intended native link red then reported:

```text
?ContainsObject@SharedBaseRegistry@pc@aoe2@@QBEHPBUSharedBaseObject@23@@Z
```

The native test uses the same three-node registry as the finder and removal
tests. It verifies:

- A null object returns zero.
- A non-null object with no name returns zero.
- The object referenced by the first node returns one.
- A different object with the same name as the first node also returns one.
- The object referenced by the second node returns one.
- An object with an absent name returns zero.
- The count and sentinel are unchanged.
- The first forward match remains unchanged after all membership checks.

The first green source failed one focused source-scope assertion because it used
a ternary and omitted the explicit `return 1;` token. The implementation was
changed to an explicit successful-return branch. The final focused gate passed:

```powershell
python -m flake8 tests	est_pc_target.py
python -m pytest -q tests	est_pc_target.py
ctest --test-dir build\windows-msvc-x86 --output-on-failure
```

Result:

```text
10 passed
100% tests passed, 0 tests failed out of 8
```

## Object evidence

The final MSVC COFF object contains one public `.text$mn` section.

| Property | Value |
|---|---:|
| Public symbol | `?ContainsObject@SharedBaseRegistry@pc@aoe2@@QBEHPBUSharedBaseObject@23@@Z` |
| `.text$mn` size | `0x1C` bytes |
| Relocations in `.text$mn` | 2 |
| Relocation 0 | Call to `GetSharedBaseName` at `0x00438F30` |
| Relocation 1 | Call to `FindNodeByName` at `0x00560600` |

The original callable is `0x2B` bytes, so the reconstructed public code is
`0xF` bytes smaller. Both versions contain 17 callable instructions. MSVC
derives the explicit zero-or-one `EAX` result from the finder pointer with
`NEG`, `SBB`, and `NEG`, while the original uses separate constants and
branches. The two relocations correspond exactly to the getter and finder
calls.

The object preserves the const `thiscall` ABI, four-byte argument cleanup,
zero-or-one `EAX` return, null-object behavior, getter-before-finder order,
name-based comparison, non-mutation, and both dependency calls.
Machine-code equivalence remains pending.

The latest clean MSVC x86 build completed with exit code 0 after adding
0x00560290 and 0x00560570. It reported 28 promoted PC-native source units,
1,198 production reconstruction translation units, and 23 recovered and
PC-native test translation units. The graph executed 1,272 Ninja edges, passed
all eight PC-native CTest executables, verified all three pinned reference
binaries, and passed both retail-data checks.

## Limits

The original method name and registry type name remain provisional. The
meanings of the five reference slots cleared by `0x005602E0` remain future
reconstruction targets. The `0x00560F60` caller still needs promotion before
these shared-base predicates and removal routines are integrated into its full
cleanup sequence.
