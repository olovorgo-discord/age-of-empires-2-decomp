# Shared-base registry name lookup

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00560600 through 0x005606B0

- Grouping size 176 bytes
- Grouping instruction count 81
- Grouping SHA-256 `6B6B7AF900E042EB12D5A9536EC572AF8CC270285F6DA59DAB4307602A85E01E`

The exact grouping listing is preserved in
[`shared_base_registry_find_560600_disassembly.txt`](shared_base_registry_find_560600_disassembly.txt).

The grouping contains three distinct regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Name lookup method | `0x00560600` through `0x005606A3` | 164 bytes | 72 | `4FE2EF608D1588AFE84655170A88600481FF0FDB0238748723C84C1EBD6ADF9C` |
| Internal null-result branch | `0x005606A4` through `0x005606AC` | 9 bytes | 6 | `B1769D93A4BD5627FCF0231E64E30FF9BED72231B4C509BDB0EE6D2C2D6DA42B` |
| Alignment NOP bytes | `0x005606AD` through `0x005606AF` | 3 bytes | 3 | `E65CA7C06AE3E9BACD16F6D87026D2FD51447F87F8771676568AF93C6313D707` |

The promoted source slice is
[`src/pc/render/shared_base_registry_find_560600.cpp`](../src/pc/render/shared_base_registry_find_560600.cpp).

## Calling convention

`0x00560600` is a 32-bit x86 const `thiscall` method with one stack argument.

- `ECX` holds the `SharedBaseRegistry`
- `ESP + 0x04` holds a `const char16_t *` name
- `EAX` returns a `SharedBaseRegistryNode *`
- `RET 4` removes the four-byte argument

## Recovered list layout

The method uses the registry and node prefixes established by `0x00560290`,
`0x005602E0`, and this method.

| Object or node field | Offset |
|---|---:|
| Registry circular-list sentinel | `+0x14` |
| Registry node count | `+0x18` |
| Node referenced object | `+0x00` |
| Node previous pointer | `+0x04` |
| Node next pointer | `+0x08` |

The lookup method does not read or modify the count at `+0x18`. It starts at
the node after the sentinel and follows each node's next pointer.

## Lookup behavior

A null name returns a null node before the method reads the sentinel or any
node.

For a non-null name, the method performs a forward walk:

1. Load the sentinel from registry `+0x14`.
2. Load the first node from sentinel `+0x08`.
3. Stop when the current node is the sentinel.
4. Load the referenced object from node `+0x00`.
5. Obtain its name through the exact getter at `0x00438F30`.
6. Compare the candidate name with the requested name.
7. On equality select that node and stop the forward walk.
8. Otherwise follow node `+0x08` and repeat.

After the forward walk, the original performs a second equality check against
the selected node before returning it. This reconstruction preserves that
two-phase shape. If the walk reaches the sentinel, or if the second comparison
does not return equality, the method returns a null node.

The comparison is 16 bits per code unit. `0x00560600` compares the low byte
first and the high byte second on the little-endian x86 target, which is
lexicographically equivalent to comparing each `char16_t` value as an unsigned
16-bit unit. The comparison stops only when a code unit differs or both sides
contain a terminating zero.

Because the walk starts after the sentinel and follows next pointers, the method
returns the first matching node in forward list order. It performs no null check
on the referenced object before calling the getter, and it does not modify any
registry or node field.

## Regression evidence

The focused Python red run failed because
`src/pc/render/shared_base_registry_find_560600.cpp` was missing. Its 176-byte
grouping, 81 instructions, and SHA-256 were pinned before implementation.

The first native red exposed a harness collision: the new registry nodes reused
the names `firstNode` and `secondNode`, which were already `RenderManager` linked
nodes. The second native red exposed two stale pointers after renaming the
declarations. Both were corrected before the intended method red.

The intended native link red then reported:

```text
?FindNodeByName@SharedBaseRegistry@pc@aoe2@@QBEPAUSharedBaseRegistryNode@23@PB_S@Z
```

The native test constructs a three-node circular list:

- First node name `u"first"`
- Second node name `u"\u0100"`
- Third node name `u"first"`

It verifies:

- A null name returns a null node.
- Searching `u"first"` returns the first node, not the duplicate third node.
- Searching `u"\u0100"` returns the second node.
- Searching `u"\u0200"` returns a null node. Its low byte is zero like
  `u"\u0100"`, but the high code unit differs.
- The count remains unchanged.

A first focused run after implementation failed because two expected string
tokens in the Python test were implicitly concatenated by a missing comma. The
comma was restored.

The final focused Python gate passed.

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
```

Result:

```text
10 passed
```

## Object evidence

The final MSVC object contains two `.text$mn` COMDAT sections.

| Section | Symbol | Size |
|---|---|---:|
| Comparator helper | Internal `CompareSharedBaseNames` | `0x45` bytes |
| Public finder | `?FindNodeByName@SharedBaseRegistry@pc@aoe2@@QBEPAUSharedBaseRegistryNode@23@PB_S@Z` | `0x61` bytes |

The combined `.text$mn` code is `0xA6` bytes, two bytes larger than the
original 164-byte callable. The public finder is much smaller because it calls the
69-byte comparator helper twice, while the original inlines both comparison
loops. The public finder has four relocations, two calls to the getter and two
calls to the helper. The comparator has no relocations.

The public object loads the registry into `EDI`, the requested name into `EBX`,
and the current node into `ESI`. It preserves the null-name path, forward list
walk, node-offset reads, two-phase equality check, null-node result, and `RET 4`
calling convention. The comparator uses whole 16-bit code units rather than the
original explicit low-byte and high-byte loads.

The latest clean MSVC x86 build completed with exit code 0 after adding
0x00560290, 0x00560570, and 0x00561180. It reported 29 promoted PC-native
source units, 1,199 production reconstruction translation units, and 23
recovered and PC-native test translation units. The graph executed 1,274 Ninja
edges, passed all eight PC-native CTest executables, verified all three pinned
reference binaries, and passed both retail-data checks.

## Limits

Machine-code equivalence is still pending. The region at `0x005606A4` is an
internal null-result branch, reached only by jumps at `0x0056060C` and
`0x0056065F`. Entering it directly would consume the return address with
`POP EDI`. The original registry type name and the meanings of the five
reference slots cleared by `0x005602E0` remain future reconstruction targets.
