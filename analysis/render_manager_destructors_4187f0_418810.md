# RenderManager deleting and scalar destructors

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Deleting destructor at 0x004187F0

- Inventory grouping `0x004187F0` through `0x00418810`
- Callable instruction range starts at `0x004187F0`
- Final `ret 4` starts at `0x0041880B` and spans through `0x0041880D`
- Trailing NOP bytes `0x0041880E` and `0x0041880F`
- Grouping size 32 bytes
- Callable bytes 30
- Grouping instruction count 13
- Callable instruction count 11
- Grouping SHA-256 `E5F90BE840392D7AFB27A2AA78CA0719BD12F3658758A2C1803E7C840DECDCAE`

The exact grouping listing is preserved in
[`render_manager_deleting_destroy_4187f0_disassembly.txt`](render_manager_deleting_destroy_4187f0_disassembly.txt).
The promoted source slice is
[`src/pc/render/render_manager_deleting_destroy_4187f0.cpp`](../src/pc/render/render_manager_deleting_destroy_4187f0.cpp).

### Scalar destructor at 0x00418810

- Inventory grouping `0x00418810` through `0x00418BA0`
- Callable code `0x00418810` through `0x00418A06`
- Nine NOP bytes `0x00418A07` through `0x00418A0F`
- Contextual initializer `0x00418A10` through `0x00418B91`
- Fourteen trailing NOP bytes `0x00418B92` through `0x00418B9F`
- Grouping size 912 bytes
- Callable-code size 503 bytes
- Grouping instruction count 274
- Callable-code instruction count 154
- Contextual initializer instruction count 97
- Grouping SHA-256 `E0FE12A726A05D368C3807D1666089C7296A1176E55C21F2EE30669FAECC198A`

The exact grouping listing is preserved in
[`render_manager_scalar_destroy_418810_disassembly.txt`](render_manager_scalar_destroy_418810_disassembly.txt).
The promoted source slice is
[`src/pc/render/render_manager_scalar_destroy_418810.cpp`](../src/pc/render/render_manager_scalar_destroy_418810.cpp).

## Calling conventions

`0x004187F0` is a 32-bit x86 `thiscall` deleting destructor with one stack
argument. `ECX` holds the `RenderManager` object, and the stack argument is a
flags word. It calls `0x00418810`, tests bit zero of the flags, removes four
argument bytes with `ret 4`, and returns the object pointer in `EAX`.

The flags cases are as follows.

| Flags condition | Result |
|---|---|
| Bit zero is clear | Run the scalar destructor and retain the object storage |
| Bit zero is set | Run the scalar destructor and release the object through `0x006137BE` |

`0x00418810` is a 32-bit x86 `thiscall` scalar destructor with no stack
arguments. It installs an SEH frame, stores the original exception chain, and
restores `fs:[0]` before returning.

The MSVC x86 object symbols confirm the promoted method shapes.

- `?Destroy@RenderManager@pc@aoe2@@QAEXXZ` is a public `void __thiscall`
  member with no arguments.
- `?DeletingDestroy@RenderManager@pc@aoe2@@QAEPAU123@I@Z` is a public
  `RenderManager * __thiscall` member with one `unsigned int` argument.
- `_Import_DeleteObject_00635034@4` models the four-byte `stdcall` GDI import.

The COFF disassembly of `DeletingDestroy` reproduces the original
eleven-instruction sequence and control flow after relocation resolution. It pushes
`ESI`, moves `ECX` into `ESI`, calls `Destroy`, tests the flags byte, optionally
frees through `0x006137BE`, moves `ESI` back into `EAX`, pops `ESI`, and returns
with `ret 4`. The two call displacements remain relocation fields in the object
file.

## Vtable relationship

The scalar destructor initially writes `0x00635F84` to the first dword of
the object. The first dword at `0x00635F84` is `0x004187F0`, so this vtable
slot contains the deleting destructor reconstructed by the first method.

The two final calls to the reconstructed cleanup at `0x00560F60` each write
`0x00642A90` to the same dword. Therefore the scalar destructor ends with
`0x00642A90` at `+0x000`.

## Embedded initializer context

The scalar grouping also contains the separate initializer beginning at
`0x00418A10`. It is not promoted in this slice, but its stores establish
important `RenderManager` layout facts.

The initializer calls `0x00561010`, stores the result of
`GetStockObject(6)` at `+0x15C`, creates a pen through `CreatePen(0, 1, 0xFF)`
and stores it at `+0x160`, calls `0x0061442B`, and stores that result at
`+0x164`.

It then allocates a `0x1C`-byte object through `0x006137B0`, constructs it
through `0x004DAE00` with resource identifier `0x3A9A` and the string
`g_wtr.slp`, and stores it at `+0x168`. The later scalar destructor calls
`0x004DB110` on this object, matching the reconstructed dynamic-SLP
destructor.

The initializer makes five allocator calls to `0x006137C9` with arguments
`0x40` and `0x14`. `0x006137C9` multiplies those arguments, so these calls
allocate five blocks of sixty-four twenty-byte elements. The five pointers are
stored at `+0x310`, `+0x314`, `+0x318`, `+0x31C`, and `+0x320`. The five
following dwords through `+0x334` are initialized to zero. Finally the
initializer calls the edge-data loader at `0x00418BD0` and the render-data
loader at `0x00418F30`.

This context identified the `+0x164` and `+0x348` slots that were absent from
the earlier coarse padding model.

## Scalar destruction order

The scalar destructor initially restores the vtable pointer to `0x00635F84`.

If the water-animation SLP pointer at `+0x168` is non-null, it calls
`0x004DB110`, releases the object through `0x006137BE`, and clears the field.

It calls `0x0041A440`. That routine destroys and releases the terrain surface
at `+0x344` and clears that field.

If the GDI pen at `+0x160` is non-null, it calls the `GDI32.DeleteObject`
import slot at `0x00635034` and clears the field.

It clears the render-data loaded flag at `0x00683CC0`, clears the render-data
table pointer at `0x00683C80`, and calls `0x00419610`. The render-data cleanup
may destroy and release a second dynamic SLP at `+0xBF0`.

The remainder of the teardown proceeds as follows.

1. Release the pointer at `+0x34C` through `0x006139B4`.
2. Destroy the objects at `+0x18C`, `+0x190`, and `+0x194` through
   `0x004D70F0`, then release each through `0x006137BE`.
3. Release the tile-edge and block-edge pointers at `+0x198` and `+0x19C`
   through `0x006137BE`.
4. Release the pointers at `+0x2DC` and `+0x2F0` through `0x006139B4`.
5. Destroy the terrain layers at `+0x354` and `+0x358` through
   `0x00422FC0`, then release each through `0x006137BE`.
6. Release all five pointers beginning at `+0x310` through `0x006139B4`.
7. If the object pointer at `0x0078795C` is non-null, invoke the
   reconstructed setters at `0x00576B60` and `0x00576B70` with argument zero.
   They write zero to fields `+0x144` and `+0x148` of the referenced
   `GlobalStateObject`.
8. Release the pointer at `+0x378` through `0x006139B4`.
9. Invoke the reconstructed method at `0x00421D00` on this `RenderManager`.
   It drains the singly linked node chain at `+0x374` and clears the head
   field.
10. If the full-map surface pointer at `+0x33C` is non-null, destroy it
    through `0x005A2390` and release it through `0x006137BE`.
11. Call `0x00560F60` with `ECX` set to the `RenderManager`.
12. Call `0x00560F60` again with the same object.

The repeated `0x00560F60` calls are preserved exactly. Identical base
destructors may have been folded by the linker, so the evidence does not merge
them into one call.

## Cleared and retained fields

| Field or global | Result |
|---|---|
| Vtable pointer at `+0x000` | Initially restored to `0x00635F84` and left at `0x00642A90` |
| Water-animation SLP at `+0x168` | Destroyed, freed, and cleared |
| Terrain surface at `+0x344` | Destroyed, freed, and cleared by `0x0041A440` |
| GDI pen at `+0x160` | Deleted and cleared |
| Loaded flag at `0x00683CC0` | Cleared |
| Table pointer at `0x00683C80` | Cleared |
| Render-data SLP at `+0xBF0` | Released and cleared by `0x00419610` |
| Node-chain head at `+0x374` | Cleared by the reconstructed method at `0x00421D00` |
| Stock GDI object at `+0x15C` | Retained |
| Helper result at `+0x164` | Retained |
| Objects at `+0x18C`, `+0x190`, and `+0x194` | Pointers retained |
| Edge data at `+0x198` and `+0x19C` | Pointers retained |
| Transition table at `+0x1B4` | Retained |
| CRT pointers at `+0x2DC`, `+0x2F0`, `+0x34C`, and `+0x378` | Retained |
| Five allocated arrays at `+0x310` | Pointers retained |
| Full-map mode at `+0x338` | Retained |
| Full-map surface pointer at `+0x33C` | Pointer retained after destruction and free |
| Dimensions pointer at `+0x340` | Retained |
| Terrain-layer pointers at `+0x354` and `+0x358` | Pointers retained |
| Global-state fields at `+0x144` and `+0x148` | Cleared to zero |
| Global state pointer at `0x0078795C` | Retained |

## Integrated cleanup object evidence

The latest COFF object contains two `.text$mn` COMDAT sections.

| Property | `RenderManager::Destroy` | Other `.text$mn` COMDAT |
|---|---:|---:|
| Symbol | `?Destroy@RenderManager@pc@aoe2@@QAEXXZ` | `??_GGraphicSurface@pc@aoe2@@QAEPAXI@Z` |
| Size | `0x1EC` bytes | `0x23` bytes |
| Instruction count | 134 | 11 |
| Relocations | 21 | 2 |
| Relationship to this target | Reconstructs `0x00418810` | Separate `GraphicSurface` destructor emitted in the same translation unit |

The reconstructed `RenderManager::Destroy` is 11 bytes smaller than the
original callable's 503 bytes. It contains 134 instructions versus the
original 154. The original and reconstructed callable hashes are:

```text
Original callable:
8891A6399F4F75F8B844D60B1130EC346B07871174B05A59B705775010761C81
```

The first cleanup invocation is a direct `call` to
`SharedBaseObject::Destroy`. The second is emitted as a tail `jmp` to the
same method after the frame-pop sequence. Both preserve the `ECX` receiver
and the original two-invocation behavior. The object has 21 relocations in the
`RenderManager::Destroy` section. They include the two relocations to
`SharedBaseObject::Destroy`, the reconstructed helper calls, the reconstructed
global-state access, and the address-named memory-helper imports.

The promoted method no longer uses an `InvokeSharedBaseCleanup_00560F60` seam.
Machine-code equivalence is still pending because the tail call differs from the
original second direct call and because the complete code sequence is not yet
byte-identical.

## Verification and limits

`src/pc/render/pc_render_manager_destroy_test.cpp` records every unresolved
helper call and checks the exact scalar destruction sequence. It retains and
checks the helper result at `+0x164`, supplies two
separate dynamic SLPs, one for `g_wtr.slp` at `+0x168` and one for the primary
render-data asset at `+0xBF0`. It verifies both internal-release and outer-free
events, every owned-object destruction, both edge-data releases, both terrain
layers, all five allocated arrays, both live global-state fields, the
reconstructed three-node chain cleanup, the full-map surface destruction, and
both final shared-base calls.

The same test invokes `DeletingDestroy(0)` and `DeletingDestroy(1)`. It verifies
that both call the scalar destructor and re-enter the global-state cleanup,
while only the flags-one case calls `FreeMemory_006137BE` on the manager.

Three early red MSVC runs improved the evidence. The first exposed the omitted
`+0x164` helper-result slot. The second exposed the omitted `+0x348` slot
before the pointer released at `+0x34C`. The third demonstrated that the
deleting-destructor tests must account for both global-state calls at that
stage. After `0x00576B60` and `0x00576B70` were promoted, those mock events
were replaced by distinct sentinel values and direct field-clear checks. All
layout assertions and event sequences then passed.

After those corrections, an incremental MSVC x86 build passed all eight
PC-native CTest executables and both retail-data checks.

The initial scalar-destructor clean run completed with exit code 0 and executed
1,250 Ninja build edges. Promoting `0x00421D00` increased that graph to 1,252
edges, promoting both global-state setters increased it to 1,256 edges,
promoting the terrain-layer destructor increased it to 1,258 edges, and
promoting the owned-object teardown pair increased it to 1,262 edges, and
promoting the shared-base name getter increased it to 1,264 edges. Each clean
run passed all eight PC-native CTest cases, verified all three pinned reference
binaries, and passed both retail-data checks.

Machine-code equivalence is still pending. The promoted `Destroy` and
`DeletingDestroy` methods use the recovered x86 `thiscall` shapes, and
`Import_DeleteObject_00635034@4` preserves the GDI import stack.

The methods at `0x00421D00`, `0x00422FC0`, `0x004D6E30`, `0x004D70F0`,
`0x00560F60`, `0x00576B60`, and `0x00576B70` are reconstructed directly and
no longer use pointer-argument seams. The reconstructed
`RenderManager::Destroy` emits one direct call and one tail call to
`SharedBaseObject::Destroy`; the original emits two direct calls. Machine-code
equivalence for the complete scalar destructor remains pending.
