# Shared-base registry node removal

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00560290 through 0x005602E0

- Grouping size 80 bytes
- Grouping instruction count 35
- Grouping SHA-256 `F4044D987DCF62345C2C88BFA0D4C31B0ED7C3C20437C3F7D39F37A2972FEC30`

The exact grouping listing is preserved in
[`shared_base_registry_remove_560290_disassembly.txt`](shared_base_registry_remove_560290_disassembly.txt).

The grouping contains two regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Node removal method | `0x00560290` through `0x005602D9` | 74 bytes | 29 | `EEAC55EA96F4BA45DC67F8AF24B5134B2D2B927095E1E881E2A824B1E08F19EB` |
| Alignment NOP bytes | `0x005602DA` through `0x005602DF` | 6 bytes | 6 | `FF35FFE14925642DA6F3A258B35811E08101C03F8B5DB346E5AFCCA448677564` |

The final `RET 4` instruction begins at `0x005602D7` and spans three bytes. The
promoted source slice is
[`src/pc/render/shared_base_registry_remove_560290.cpp`](../src/pc/render/shared_base_registry_remove_560290.cpp).

## Calling convention

`0x00560290` is a 32-bit x86 non-const `thiscall` method with one stack
argument.

- `ECX` holds the `SharedBaseRegistry`
- `ESP + 0x04` holds a `const char16_t *` name
- `EAX` returns a zero-or-one 32-bit integer
- `RET 4` removes the four-byte argument

The public reconstruction returns `std::int32_t` rather than `bool` because the
original explicitly sets all of `EAX` to zero or one. The MSVC symbol is:

```text
?RemoveNodeByName@SharedBaseRegistry@pc@aoe2@@QAEHPB_S@Z
```

## Recovered registry layout

The method uses the registry and node layouts established by `0x005602E0` and
`0x00560600`.

| Object or node field | Offset |
|---|---:|
| Registry circular-list sentinel | `+0x14` |
| Registry signed node count | `+0x18` |
| Node referenced object | `+0x00` |
| Node previous pointer | `+0x04` |
| Node next pointer | `+0x08` |

## Removal behavior

A null name returns zero without calling `0x00560600`. The original still moves
`ECX` into `ESI`, but it does not read a registry field before returning.

For a non-null name, the method calls the exact finder at `0x00560600`. The
finder starts after the sentinel and returns the first forward matching node.
If it returns a null node, this method returns zero without changing the count
or releasing memory.

For a found node, the original performs these operations in order:

1. Load the signed node count from registry `+0x18`.
2. Save the found node pointer on the stack for the release call.
3. Decrement the count and store it at registry `+0x18`.
4. Load the node's previous and next pointers from `+0x04` and `+0x08`.
5. Store the next pointer into the previous node's `+0x08`.
6. Reload the node's next and previous pointers.
7. Store the previous pointer into the next node's `+0x04`.
8. Call `0x006139B4` with the found node.
9. Remove the four-byte release argument from the stack.
10. Set `EAX` to one and return with `RET 4`.

The count is a signed 32-bit field and is decremented without a lower-bound
check. The method does not rewrite the removed node's own `+0x04` or `+0x08`
fields, and it does not change the node's referenced object at `+0x00`.

Because the neighbor links are repaired before `0x006139B4` is called, a release
observer can see that the removed node is detached and that both surviving
links are repaired. The method still passes the removed node pointer to the
release routine.

## Regression evidence

The focused Python red run failed on the exact missing production source:

```text
AssertionError: ('render', 'shared_base_registry_remove_560290.cpp')
```

Its 80-byte grouping, 35 instructions, and SHA-256 were pinned before
implementation.

The first native scaffold run hit a harness compile error before the intended
link red. The new global mock pointers at lines 60 and 61 omitted the
`aoe2::pc::` namespace qualifier and MSVC reported `C2143`. A follow-up editing
mistake wrote the test file without line breaks and produced a misleading
unresolved `_main`. That file was restored and the intended test block was
reapplied with newline-preserving writes.

The intended native link red then reported:

```text
?RemoveNodeByName@SharedBaseRegistry@pc@aoe2@@QAEHPB_S@Z
```

The native test constructs the same three-node circular list used by the finder
test. The first and third nodes are named `u"first"`, and the second is named
`u"\u0100"`. It verifies:

- A null name returns zero.
- A name with a different high 16-bit code unit returns zero.
- Rejected removals do not release a node or change the count.
- Rejected removals preserve the complete forward chain.
- Removing `u"first"` returns one, changes the count from three to two, detaches
  the first node, and releases only that node.
- Removing `u"first"` again selects the third node and detaches it.
- Removing `u"\u0100"` selects the second node and restores the sentinel's
  self-links.
- Each release observes both repaired neighbor links.
- Removed nodes retain their own previous, next, and object fields.

The first green implementation run passed the native harness and all eight
PC-native CTest executables, but one focused Python assertion failed because the
source comment omitted the pinned `RET 4` start address `0x005602D7`. That
boundary was added. The final focused gate passed:

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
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
| Public symbol | `?RemoveNodeByName@SharedBaseRegistry@pc@aoe2@@QAEHPB_S@Z` |
| `.text$mn` size | `0x2F` bytes |
| Relocations in `.text$mn` | 2 |
| Relocation 0 | Call to `FindNodeByName` at `0x00560600` |
| Relocation 1 | Call to `ReleaseMemory_006139B4` at `0x006139B4` |

The original callable is `0x4A` bytes, so the reconstructed public code is `0x1B`
bytes smaller. Both versions contain 29 callable instructions. The reconstructed
object is shorter mainly because MSVC emits a direct decrement at
`[EDI + 0x18]` where the original loads, decrements, and stores the count. The
reconstruction also preserves `EDI` in addition to `ESI`. The two relocations
correspond exactly to the finder and release calls.

The object preserves the non-const `thiscall` ABI, four-byte argument cleanup,
zero-or-one `EAX` return, null and unmatched behavior, first-forward-match
selection, count decrement, link-repair order, node-release order, untouched
node fields, and both dependency calls. Machine-code equivalence remains
pending.

## Limits

The original method name and registry type name remain provisional. The
meanings of the five reference slots cleared by `0x005602E0` remain future
reconstruction targets. `0x006139B4` remains a promoted helper with its own
pending byte-equivalence verification.