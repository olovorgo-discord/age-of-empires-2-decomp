# Doubly linked object detachment

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00561180 through 0x005611E0

- Grouping size 96 bytes
- Grouping instruction count 37
- Grouping SHA-256 `6D4949B286236CFA9490C78A4E8D3B30F67661D4657054D63B2B2D5C8CD424E5`

The exact grouping listing is preserved in
[`doubly_linked_object_detach_561180_disassembly.txt`](doubly_linked_object_detach_561180_disassembly.txt).

The grouping contains two regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Node detachment method | `0x00561180` through `0x005611D8` | 89 bytes | 30 | `6AE0BD4E7C168192D3A9CD2F614AC8A4110855EA13DCE43989F19DEAA681FEA3` |
| Alignment NOP bytes | `0x005611D9` through `0x005611DF` | 7 bytes | 7 | `CA4B9A2EC05863E71B87C84FEB71741348A30400DAEDDEDD67BC4CDBCA737252` |

The final `RET 4` instruction begins at `0x005611D6` and spans three bytes.
The promoted source slice is
[`src/pc/render/doubly_linked_object_detach_561180.cpp`](../src/pc/render/doubly_linked_object_detach_561180.cpp).

## Calling convention

`0x00561180` is a 32-bit x86 non-const `thiscall` method with one stack
argument.

- `ECX` holds the linked-object owner
- `ESP + 0x04` holds a `DoublyLinkedObjectNode *`
- The method returns no value
- `RET 4` removes the four-byte argument

The public MSVC symbol is:

```text
?DetachNode@DoublyLinkedObjectList@pc@aoe2@@QAEXPAUDoublyLinkedObjectNode@23@@Z
```

The type names are provisional. The method and its two direct call sites prove
the layout and behavior, but the original class names are not yet recovered.

## Recovered object layout

The node uses nullable terminators, unlike the circular sentinel list used by
`0x00560600`.

| Object or node field | Offset |
|---|---:|
| Node object pointer | `+0x00` |
| Node previous pointer | `+0x04` |
| Node next pointer | `+0x08` |
| Owner object reference | `+0x3C` |
| Owner first-node pointer | `+0x58` |
| Owner last-node pointer | `+0x5C` |

Two direct calls reach this method:

- `0x00560FB3`, in the `0x00560F60` cleanup sequence
- `0x00562B26`, in the neighboring owner method

At `0x00560FB3`, the caller loads the node from the destroying object at
`+0x54`, loads this owner from `+0x40`, and calls the detachment method. This
proves that the `+0x3C`, `+0x58`, and `+0x5C` fields belong to the nested owner
rather than to the outer object.

## Detachment behavior

The method performs these operations in order:

1. If the owner's first-node pointer equals the node, replace it with the
   node's next pointer.
2. If the owner's last-node pointer equals the node, replace it with the
   node's previous pointer.
3. If the node's previous pointer is non-null, store the node's next pointer
   into that node's next field.
4. If the node's next pointer is non-null, store the node's previous pointer
   into that node's previous field.
5. Save the detached node's object pointer.
6. Clear the detached node's previous and next pointers.
7. Clear the owner's object reference only when it equals the saved object
   pointer.

There is no null check on the incoming node or owner. The method does not
change the node's object pointer, does not release the node, and does not
maintain a node count.

## Regression evidence

The focused Python red run failed on the exact missing production source:

```text
AssertionError: ('render', 'doubly_linked_object_detach_561180.cpp')
```

Its 96-byte grouping, 37 instructions, and SHA-256 were pinned before
implementation.

The intended native link red then reported:

```text
?DetachNode@DoublyLinkedObjectList@pc@aoe2@@QAEXPAUDoublyLinkedObjectNode@23@@Z
```

The first focused source-scope run failed one overly specific token. The
source saves the node object as `nodeObject`, matching the original's use of
`EDI`, while the test initially expected a direct `node->object` comparison.
The expected token was corrected to `objectReference03C == nodeObject`.

The first native green failed this assertion:

```text
FAIL: detaching the first node advances the owner head to its next node
```

The test had not reset the chain after detaching the middle node. After that
detach, `first.next` correctly points to `last`, so detaching `first` advances
the owner head to `last`. The test was strengthened to reset the three-node
chain before exercising first, last, and sole-node cases independently.

The final focused gate passed:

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
| Public symbol | `?DetachNode@DoublyLinkedObjectList@pc@aoe2@@QAEXPAUDoublyLinkedObjectNode@23@@Z` |
| `.text$mn` size | `0x39` bytes |
| Relocations in `.text$mn` | 0 |

The original callable is `0x59` bytes, so the reconstructed public code is
`0x20` bytes smaller. Both versions contain 30 callable instructions. The
reconstructed object uses `EDX` for the node and `EDI` for neighbor traversal,
while the original uses `EAX` for the node and `EDX` for temporary values. The
reconstruction has no external calls and therefore no `.text$mn` relocations.

The object preserves the non-const `thiscall` ABI, four-byte argument cleanup,
void return, head and tail updates, null-safe neighbor repair, node-link
clearing, node object preservation, conditional owner-reference clearing, and
non-releasing behavior. Machine-code equivalence remains pending.

## Limits

The original owner and node type names remain provisional. The relationship
between the owner stored at the outer object's `+0x40` and the node stored at
its `+0x54` still needs integration into the reconstructed outer-object
layout. `0x00560F60` is reconstructed in
[`shared_base_object_destroy_560f60.md`](shared_base_object_destroy_560f60.md).
The surrounding dependency at `0x00562B26` is not yet promoted.
