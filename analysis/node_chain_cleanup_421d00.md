# RenderManager node-chain cleanup

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Cleanup at 0x00421D00

- Inventory grouping `0x00421D00` through `0x00421D80`
- Callable code `0x00421D00` through `0x00421D33`
- Twelve NOP bytes `0x00421D34` through `0x00421D3F`
- Following method begins at `0x00421D40`
- Grouping size 128 bytes
- Callable-code size 52 bytes
- Grouping instruction count 61
- Callable-code instruction count 20
- Grouping SHA-256 `E702E80D61E725DFF8634972D0E29B18A66DAA1762DFF2D45764C749FA8D6034`

The exact grouping listing is preserved in
[`node_chain_cleanup_421d00_disassembly.txt`](node_chain_cleanup_421d00_disassembly.txt).
The promoted source slice is
[`src/pc/render/node_chain_cleanup_421d00.cpp`](../src/pc/render/node_chain_cleanup_421d00.cpp).

## Calling convention and node layout

`0x00421D00` is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds a `RenderManager` object. It saves `EDI`, uses `EDI` as the object
pointer, saves `ESI` only on the non-null-chain path, and returns with `RET`.

Each chain node is four bytes for the purposes of this method.

| Field | Offset |
|---|---:|
| Next node pointer | `+0x00` |
| Total size | `0x04` |

The first dword of every node is loaded into `ESI` before the current node is
released. This establishes the forward-link layout used by the promoted
`RenderManagerLinkedNode` type.

## Behavior

The method reads the chain head from `RenderManager +0x374`.

| Initial head | Result |
|---|---|
| Null | Write null to `+0x374` and return |
| Non-null | Traverse every node, save each next pointer, release each node, then clear `+0x374` |

For every non-null node it performs the following steps in order.

1. Read the node pointer at offset `+0x00`.
2. Push the current node pointer.
3. Call `0x006139B4`.
4. Remove the four argument bytes.
5. Continue with the saved node pointer.

Traversal ends when a node's next pointer is null. The terminating node is
also released. Finally, the method writes null to `RenderManager +0x374`.

Neither the current node's next pointer nor any other node field is cleared
before release. The owning head field is the only field written by this
method.

## RenderManager relationship

`0x00418810` calls this method late in the `RenderManager` scalar destructor,
after releasing the pointer at `+0x378` and before destroying the full-map
surface at `+0x33C`.

Because this method is now promoted as
`RenderManager::DrainAndClearNodeChain()`, the scalar destructor calls the
reconstructed method directly. It no longer routes this behavior through an
address-named external test seam.

`src/pc/render/pc_render_manager_destroy_test.cpp` supplies a three-node chain
through `RenderManager +0x374`. It verifies release order, preservation of all
three next pointers, and final clearing of the owning field. The same test
keeps the chain null in both deleting-destructor flags cases.

An incremental MSVC x86 build after this integration passed all eight
PC-native CTest executables and both retail-data checks. CMake reported 18
promoted PC-native source units, 1,188 production reconstruction translation
units, and 23 recovered and PC-native test translation units.

The COFF symbol confirms the promoted method shape as
`?DrainAndClearNodeChain@RenderManager@pc@aoe2@@QAEXXZ`, a public
`void __thiscall` member with no arguments. Its object disassembly pushes
`EDI`, moves `ECX` into `EDI`, reads `+0x374`, tests the head, saves `ESI` on
the non-null path, loads the next pointer before each release call, removes
the four release arguments, and returns through the same field-offset sequence.

The object compiler merges the final owner-field store and common `EDI`
epilogue across the two paths. It also places one alignment NOP before the
loop body. These choices preserve behavior but do not reproduce the original
branch placement byte-for-byte, so machine-code equivalence remains pending.

A subsequent clean MSVC x86 build completed with exit code 0. It executed
1,252 Ninja build edges, passed all eight PC-native CTest cases, verified all
three pinned reference binaries, and passed both retail-data checks.

## Limits

Machine-code equivalence is still pending. The promoted method preserves the
recovered `thiscall` ABI, traversal order, release calls, null-head write, and
owner-field clear. It does not yet guarantee identical instruction encodings
or register allocation.
