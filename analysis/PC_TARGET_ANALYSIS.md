# PC target analysis

## Reference images

| File | Size | SHA-256 | Role |
|---|---:|---|---|
| `orig/AGE2_X1_1_0C_EN/age2_x1.exe` | 344,863 | `83F79C176160C2F246BB61ADBAE665753AFF66DCFB72011FBE9D8D5F225E6B9F` | Retail SafeDisc loader |
| `orig/AGE2_X1_1_0C_EN/age2_x1.icd` | 2,699,309 | `A57EE3B6B2A0E5AC566DB215F846E73FC659E69FA0CAAF72E111167777514E11` | Retail SafeDisc-protected game image |
| `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe` | 2,699,309 | `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E` | Readable local 1.0c game image |

The expansion loader is a 32-bit PE with approximately 159 KB of code. Its
section names are `.txt`, `.text`, and `.txt2`, its linker version is 5.10, and
its Rich header identifies Visual Studio 97 SP3 tooling.

The `.icd` is also a 32-bit PE, but its `.text` section is 2,257,305 bytes. Its
linker version is 6.0 and its section names include the SafeDisc markers
`THIS_COD`, `THIS_DAT`, and `Inf32Dat`. Comparing the local retail `.icd` with
the readable image shows 2,442,480 differing bytes out of 2,699,309, or 90.485
percent of the file. The protected `.text` region has entropy 8.000, while the
readable `.text` region has entropy 6.514. This establishes that the `.icd` is
the substantial protected game image and that the expansion-folder loader is
only the outer executable.

## Readable image inventory

The analysis tool records all hashes and emits JSON and CSV evidence under
`artifacts/pc`.

| Metric | Value |
|---|---:|
| Image base | `0x00400000` |
| Entry point | `0x00617522` |
| `.text` virtual size | 2,257,305 bytes |
| `THIS_COD` virtual size | 47,481 bytes |
| Imports | 255 |
| Strings | 22,081 |
| Potential entry points | 4,809 |
| High-confidence entries | 651 |
| Direct-call entries | 650 |
| Image entry evidence | 1 |
| Pointer-only entries | 3,297 |
| Candidates with semantic hints | 122 |
| Conservative semantic hint assignments | 174 |
| MSVC `push ebp; mov ebp, esp` prologue hits | 208 |
| MSVC `push esi; mov esi, ecx` prologue hits | 742 |

Direct calls and the PE entry point form the high-confidence set.
Pointer-sized data words that resolve into executable sections form the larger
candidate set. Many of those pointer hits are likely C++ virtual or callback
methods, but an address in that range is not by itself proof of a function
boundary. The CSV evidence field separates the categories so later work can
promote or discard entries. `semantic_anchors.json` records the 122
string-backed candidates, their referenced strings, and their conservative
hints.

The heuristic RTTI scanner found no MSVC type descriptors. The readable image
still contains substantial C++ behavior and log strings such as
`RGE_Game_World::update()`, `TRIBE_Player::update()`, and
`UnitAIModule::->update()`. Future naming work therefore needs behavioral
recovery and source-history clues. A ready-made RTTI symbol table is absent.

## Verified build

The following command performs a clean MSVC x86 build, verifies all three
reference binaries, generates the PC inventory, and compiles all selected
reconstruction and native test translation units.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The clean build completed with exit code 0 using Visual Studio 2026, MSVC toolset
14.50.35717, compiler 19.50, and CMake 4.2.3. The clean Ninja graph executed 1,415 build edges. It
compiled 1,238 production reconstruction translation units and 44 recovered
and PC-native test translation units. The 44 test units comprise 14 recovered
native tests and thirty modern PC-native behavior tests. The main output is
`build/windows-msvc-x86/aoe2_generic_reconstruction.lib`.

## PC-native source promotions

All sixty-eight promoted source units are 32-bit x86 reconstruction slices.
Thirty-five render-path sources use `thiscall`, including the two global-state
setters. The AI identity source contributes three thiscall methods, with two
plain `RET` getters and one `RET 8` setter. The Trade AI component source
contributes two `RET 8` constructors, one `RET 4` deleting destructor, and
one scalar destructor that clears `+0xF0` and tail-transfers to the identity
scalar destructor. The Tactical AI component source contributes one `RET 8`
thiscall constructor, one `RET 4` deleting destructor, and one scalar
destructor that tail-transfers to the identity scalar destructor. The
Strategy AI component source contributes the same three callable kinds with
the retail `"Strategy AI"` name and module type `0x3F0`. The InfAI component
source contributes the same three callable kinds with the retail `"InfAI"`
name and module type `0x3ED`. The Resource AI component source contributes a
`RET 0x18` constructor, a `RET 8` constructor, a `RET 4` deleting destructor,
and a scalar destructor that tail-transfers to the identity scalar destructor.
Its first constructor stores argument two at `+0xF4`, while its alternate
constructor moves four source bytes there through `0x00542850`. The Emotional AI
component source contributes two `RET 8` constructors, one `RET 4` deleting
destructor, and one scalar destructor that clears `+0xF0` and tail-transfers to
the identity scalar destructor. Its first constructor fills six `+0xF4`-series
fields with `0x31`, while its alternate constructor copies four bytes from one
unchanged stream descriptor into all six fields through `0x00542850`. The
Diplomacy AI component source contributes two `RET 8` constructors, one `RET 4`
deleting destructor, and one scalar destructor that clears `+0xF0` and
tail-transfers to the identity scalar destructor. Its first constructor fills
ten `+0xF4`-series and ten `+0x11C`-series fields with `0x31`, sets ten
`+0x144`-series bytes to one, and stores -1 at `+0x150`. Its alternate
constructor consumes ten rounds of 4-byte, 4-byte, and 1-byte guarded reads from
one descriptor. The ConAI component source contributes two `RET 8`
constructors, one `RET 4` deleting destructor, and one scalar destructor that
resets two inline lists and tail-transfers to the identity scalar destructor.
Both constructors supply the retail `"ConAI"` name and module type `0x3EA`,
construct two 0x80-byte inline objects through `0x005FC160`, restore both
objects' `+0x6C` and `+0x70` fields to themselves, initialize three float fields
to `-1.0f`, store -1 at `+0x308` and `+0x30C`, store zero at `+0x310`, and use
`+0x1F8` as text storage. The alternate constructor consumes its second argument
as the stream descriptor, executes 39 static guarded-read call sites, deserializes
two lists, and inserts each item into a two-way ring using `+0x6C` from older to
newer and `+0x70` from newer to older. The scalar destructor clears the signed
counts at `+0xF0` and `+0x174` and resets both inline objects. Direct wrappers at
`0x004A60B0` and `0x004A6100` clear `+0x314` after each constructor call,
fixing the ConAI component size at `0x314` bytes. The ConAI plan-loader source contributes one `RET 0x18` six-stack-argument thiscall method. It forwards bounds to `0x005FBC20`, clears both lists, copies the plan name, distinguishes `"NONE"` and empty names, logs through `0x005F63A0`, opens and parses a text plan, skips `//` comments, adds the three plan offsets to the first three parsed floats while preserving the fourth, suppresses duplicate rows through `0x005FBFD0`, constructs `0x80`-byte items, and passes a copied name containing `".tmp"` to `0x006146B8`. The ConAI plan-helper source contributes one plain-`RET` text getter and one `RET 0x14` five-argument thiscall updater. The updater stores its arguments, rejects four invalid argument classes, translates every linked first-list item, and removes items outside the observed bounds while decrementing the count once per removal. The ConAI query-method source contributes three first-list search methods. One updates the first matching item's `+0x78`, one searches with a query object, and one searches by two direct coordinates. The latter two clear `+0x74` and `+0x78`, call getter `0x005812D0`, pass `-1` to method `0x005CA680`, conditionally decrement `+0x7C`, and return `+0x0C` or `-1`. The ConAI position-lookup source contributes four callables. The two `RET 0xC` vtable wrappers pass coordinates to shared lookup `0x005FBFD0`, test the lookup result for null, and apply a positive signed repeat count to `+0x7C` through `0x005FC2D0` or `0x005FC2E0`. Lookup `0x005FBFD0` searches the first list and then the second list, while `0x005FC070` searches only the second list. The BuildAI constructor source contributes one `RET 8` thiscall constructor and one plain-`RET` embedded-list constructor. The outer constructor supplies the retail `"Build AI"` name and module type `0x3E9`, passes its first argument as both the owner ID and the identity constructor's unread fourth argument, initializes the `0xB0`-byte embedded object at `+0x0F0` through `0x005FD350`, leaves `+0x1A0` unchanged, clears `+0x1A4`, copies `""` into the first 257-byte text region and `"None"` into the other three, clears the five dwords from `+0x5AC` through `+0x5BC`, and installs vtable `0x006496A4`. Its direct caller at `0x004A6C40` stores zero at `+0x5C0`, proving the BuildAI component is `0x5C0` bytes and that `+0x5C0` belongs to the enclosing object. The embedded constructor invokes `0x005FD640`, installs vtable `0x00649780`, clears its links and selected derived fields, stores `-1` at six positional fields, and leaves `+0x1A0` untouched by the inner constructor. The SubList lifecycle source contributes two `RET 8` thiscall initializers,
one `RET 4` deleting destructor, one plain-`RET` scalar teardown method, the
`RET 8` streaming setup method `0x005FDA30`, and the `RET 4` non-streaming
setup method `0x005FDB90`. The initializers store `-1` at `+0x18` and
`+0x1C`, clear `+0x3D`, install vtable `0x00649908`, and conditionally call the
recovered setup methods. Streaming setup ignores its first argument, stores its
second argument at `+0x08`, calls vtable slot 3 `0x005FDBE0`, performs thirteen
guarded reads, converts `-1` streamed values at `+0x10` and `+0x14` to zero,
selects `+0x30` through context `+0x08`, world `+0xFC`, holder `+0x04`, and a
signed index, and resolves `+0x38` through `0x004D13A0`. Non-streaming setup
clears its in-memory fields and preserves the `+0x18` and `+0x1C` sentinels.
The scalar teardown calls vtable slots 21 and 22 through `0x005FDE90` and
`0x005FDF10`, destroys a non-null `+0x34` item through its first vtable slot
with flags value one, and clears `+0x34`. The deleting destructor calls that
scalar teardown, honors only bit zero of its flags, and optionally calls
`0x006137BE`. PC vtable `0x00649908` and the PS2 `SubList` corpus independently
establish the family and teardown order. The SubList collection source contributes the
virtual-slot-3 creator `0x005FDBE0`, reference-repair method `0x005FDC50`,
serializer `0x005FDCA0`, and getter `0x005FDDD0`. The creator ignores its stack
argument, allocates twelve bytes through `0x006137B0`, and constructs the
collection through `0x006014B0` using the owner's `+0x08` field. Reference
repair resolves `+0x10` and `+0x14` through `0x004D1380`, replaces each
reference, updates `+0x18` or `+0x1C` only after a successful resolution, and
refreshes a non-null `+0x34` collection through `0x00601580`. Serialization
makes fourteen direct calls to `0x00542AA0`, calls `0x006015A0` unconditionally
after thirteen of them, and transfers the `+0x30` and `+0x38` identifiers as
two-byte values. Including the two-byte zero emitted by `0x006015A0`, one
serialization call results in fifteen transfer operations. The getter returns
the signed 16-bit field at `+0x04`. The SubList target source contributes the
constant-false method `0x005FDDF0`, target invalidator `0x005FDE00`,
invalidator and collection evaluator `0x005FDE40`, and parallel setters
`0x005FDE90` and `0x005FDF10`. An eligible target has a non-null pointer and
unsigned state byte at target `+0x48` of at least seven. Both invalidators call
the appropriate setter with null; `0x005FDE40` then evaluates the first item
at collection `+0x08` and returns either that item's result or whether `+0x0C`
equals one. The setters resolve an old target through context `+0x08`, context
`+0x0C`, and lookup context `+0x8C`, optionally detach the resolved old target
through slot `+0xD0`, compare the stored target again, store `-1` for null, and
attach a non-null target through slot `+0xCC` with the owner context, low word
`+0x04`, and zero. The Move-or-Wait selector source contributes one `RET 4`
thiscall method with one low-byte argument. It occupies slot `+0x1C` of derived
vtable `0x006499EC` and calls action setter `0x005FE2D0` at slot `+0x5C`. It
sends action `11`, `"Move"`, when its argument is nonzero and both `+0x20` and
`+0x24` compare nonnegative against `0.0f`. It sends action `2`, `"Wait"`, for
a zero argument, a negative field, or an unordered field. Negative zero follows
the Move path, while NaN follows the Wait path. The SubList action setter
source contributes one `RET 4` thiscall method at derived vtable slot `+0x5C`.
It clears collection `+0x34`, stores the low action byte at `+0x0C`, and
specializes actions `2`, `4`, and `11`. Wait invokes context slot `+0x40`
with context `+0x04` and world `+0x18`. Search and Move resolve global state
`0x007912A0`, lookup owner `+0x424`, and lookup context `+0x74`, then pass
the world pointer at context `+0x08` to `0x0057EE00`. An optional transform
through `0x0057B7E0` updates `+0x20` and `+0x24`. The method allocates a
`0x44`-byte object, constructs it through `0x005FFCA0`, adds it through
`0x00601C20`, and stores one at `+0x3C` through `0x005FE1C0`. Allocation
failure and a null constructor result recursively select Wait through vtable
slot `+0x5C`. The ConAI serializer source
contributes one `RET 4` thiscall method. It
transfers eight fixed component fields, walks the first list, transfers the
second count, walks the second list, and returns one. Each linked item contributes
fifteen transfers, while the raw list counts do not control either traversal. The
AI construction source contributes two thiscall constructors, with one `RET 8`
embedded constructor and one `RET 0x10` outer constructor. The AI lifecycle source contributes two deleting destructors
with `RET 4` and two scalar destructors with plain `RET`. The common-AI history source contributes one `RET 4` thiscall method and
one cdecl variadic function. The
new performance source contributes five thiscall methods, with four plain
`RET` methods and one `RET 8` method. Nineteen of the render methods use plain `RET` with no stack
argument. The reconstructed `GraphicSurface` type is
modeled as `0x208` bytes. The fourteen `RET 4` render methods are `0x004187F0`,
`0x00419E40`, `0x004370B0`, `0x004DB010`, `0x004DC160`, `0x00560290`,
`0x005602E0`, `0x00560510`, `0x00560570`, `0x00560600`, `0x005601E0`,
`0x00561180`, `0x00576B60`, and `0x00576B70`. `0x00560320` uses `RET 8`
because it takes two stack arguments. The two global-state setters at `0x00576B60`
and `0x00576B70` also use `thiscall`, take one stack argument, and remove four
bytes on return. The two memory helpers use caller-cleaned x86
conventions. `0x00543950` takes an address and signed size and returns an
integer. `0x006139B4` takes one pointer. Every source cites the target range
and unresolved helper or import addresses. Byte-equivalence verification
remains pending.

| Target range | Machine-code size | Behavior | Source |
|---|---:|---|---|
| `0x004187F0` to `0x0041880B` | 32 bytes including the symbol grouping through `0x00418810` | Call the scalar destructor, honor the deleting flags bit, and return the object | `src/pc/render/render_manager_deleting_destroy_4187f0.cpp` |
| `0x00418810` to `0x00418A06` | 912 bytes including the symbol grouping and initializer through `0x00418BA0` | Tear down the complete `RenderManager`, including the water-animation SLP, GDI pen, render data, owned objects, arrays, global state, and full-map surface | `src/pc/render/render_manager_scalar_destroy_418810.cpp` |
| `0x00418BD0` to `0x00418F26` | 864 bytes including the symbol slot through `0x00418F30` | Load the two retail terrain edge databases and build the edge transition table | `src/pc/render/edge_data_loader_418bd0.cpp` |
| `0x00418F30` to `0x004193F6` | 1,232 bytes including the symbol slot through `0x00419400` | Load the seven retail terrain-render data files | `src/pc/render/render_data_loader_418f30.cpp` |
| `0x004370B0` to `0x004370B9` | 16 bytes including six trailing NOP bytes through `0x004370C0` | Replace the shared-base registry active object at `+0x04` | `src/pc/render/shared_base_registry_set_active_object_4370b0.cpp` |
| `0x00419400` to `0x004195CD` | 462 bytes | Build the terrain blend mask and combination tables | `src/pc/render/blend_tables_419400.cpp` |
| `0x00419610` to `0x004197C7` | 448 bytes including the symbol slot through `0x004197D0` | Release every render-data buffer and destroy the dynamic SLP object | `src/pc/render/render_data_cleanup_419610.cpp` |
| `0x004DB010` to `0x004DB104` | 256 bytes including the symbol slot through `0x004DB110` | Construct the one-frame dynamically generated SLP object from the first terrain template | `src/pc/render/dynamic_slp_4db010.cpp` |
| `0x004DB110` to `0x004DB16C` | 624 bytes including the symbol grouping through `0x004DB380` | Release the dynamic SLP internal allocation and frame array | `src/pc/render/dynamic_slp_destructor_4db110.cpp` |
| `0x004DC160` to `0x004DC1B2` | 1,280 bytes including the symbol grouping through `0x004DC660` | Release one indexed dynamic SLP frame and its resources | `src/pc/render/dynamic_slp_frame_cleanup_4dc160.cpp` |
| `0x00419E40` to `0x00419E52` | 19 bytes | Store the full-map mode and lazily construct the full-map buffer | `src/pc/render/full_map_mode_419e40.cpp` |
| `0x00419E60` to `0x00419EF2` | 147 bytes | Construct and initialize the full-map buffer | `src/pc/render/full_map_buffer_419e60.cpp` |
| `0x00419F00` to `0x00419F34` | 53 bytes | Release the full-map buffer and clear the full-map mode | `src/pc/render/full_map_buffer_419f00.cpp` |
| `0x00419F40` to `0x00419F56` | 23 bytes | Select the active render target | `src/pc/render/active_render_target_419f40.cpp` |
| `0x0041A440` to `0x0041A46A` | 43 bytes | Release the terrain buffer | `src/pc/render/terrain_buffer_41a440.cpp` |
| `0x0041A470` to `0x0041A67B` | 524 bytes | Construct, resize, and rebuild the terrain buffer and its two layers | `src/pc/render/terrain_buffer_41a470.cpp` |
| `0x00421D00` to `0x00421D33` | 128 bytes including the symbol grouping through `0x00421D80` | Drain and clear the singly linked node chain at `RenderManager +0x374` | `src/pc/render/node_chain_cleanup_421d00.cpp` |
| `0x00422FC0` to `0x00423048` | 144 bytes including seven trailing NOP bytes through `0x00423050` | Release every non-null primary element, then release each non-null element and auxiliary array | `src/pc/render/terrain_layer_destructor_422fc0.cpp` |
| `0x00438F30` to `0x00438F33` | 16 bytes including twelve trailing NOP bytes through `0x00438F40` | Return the 16-bit shared-base name pointer at `+0x1C` | `src/pc/render/shared_base_name_438f30.cpp` |
| `0x005601E0` to `0x005601F5` | 32 bytes including eight trailing NOP bytes through `0x00560200` | Convert a shared-base node-name lookup into its referenced object | `src/pc/render/shared_base_registry_find_object_5601e0.cpp` |
| `0x0043E320` to `0x0043E367` | 80 bytes including eight trailing NOP bytes through `0x0043E370` | Select the first paired game-world field using modes 4 through 7 | `src/pc/core/game_world_accessors_43e320.cpp` |
| `0x0043E370` to `0x0043E3B7` | 96 bytes including the following `+0x1B34` accessor and trailing NOP bytes through `0x0043E3D0` | Select the second paired game-world field using modes 4 through 7 | `src/pc/core/game_world_accessors_43e320.cpp` |
| `0x0043E3C0` to `0x0043E3C6` | 16 bytes including eight trailing NOP bytes through `0x0043E3D0` | Return the inline game-world storage at `+0x1B34` | `src/pc/core/game_world_accessors_43e320.cpp` |
| `0x004D6E30` to `0x004D6E79` | 80 bytes including seven trailing NOP bytes through `0x004D6E80` | Release every non-null primary element, then release the primary and secondary arrays when non-null | `src/pc/render/render_owned_object_pointer_release_4d6e30.cpp` |
| `0x004D70F0` to `0x004D714B` | 96 bytes including four trailing NOP bytes through `0x004D7150` | Release five owned arrays, then invoke the pointer-list release method | `src/pc/render/render_owned_object_destructor_4d70f0.cpp` |
| `0x00447950` to `0x00447956` | 16 bytes including six trailing NOP bytes through `0x00447960` | Return the technology-tree catalog pointer at state +0x12AC | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x0058F550` to `0x0058F5A3` | 96 bytes including the following callable and trailing NOP bytes through `0x0058F5B0` | Bound a signed group, scan 0x0C-byte entries, compare one dword and three bytes, and return the index or -1 | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005D92E0` to `0x005D92EE` | 16 bytes including seven trailing NOP bytes through `0x005D92F0` | Return one only when query object +0x1E3C equals four | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005DBBB0` to `0x005DBC39` | 144 bytes through `0x005DBC40` | Bound the options size, clear the old allocation, copy exactly the requested bytes, retain the size, and set the broadcast byte when required | `src/pc/performance/game_session_performance_5e8f70.cpp` |
| `0x005DBC60` to `0x005DBC85` | 48 bytes including ten trailing NOP bytes through `0x005DBC90` | Release and clear a non-null options allocation while preserving the size when no allocation exists | `src/pc/performance/game_session_performance_5e8f70.cpp` |
| `0x005EAE80` to `0x005EAE88` | 16 bytes including eight trailing NOP bytes through `0x005EAE90` | Return the technology-tree state byte at +0x9B1 | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005EAE90` to `0x005EAE98` | 16 bytes including eight trailing NOP bytes through `0x005EAEA0` | Return the technology-tree state byte at +0x9B2 | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005E7380` to `0x005E73B5` | 64 bytes including five trailing NOP bytes through `0x005E73C0` | Suppress refresh for mode seven, honor the force flag and +0x9B2, then query +0x1B8 for state four | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005E7450` to `0x005E7493` | 80 bytes including seven trailing NOP bytes through `0x005E74A0` | Refresh +0xB44, update +0xB48 on a change, and invoke vtable slot +0x18 | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x005E8F70` to `0x005E8FFE` | 144 bytes including the following callable through `0x005E9000` | Average ten performance accumulators, format them in fixed order into a 0x100-byte text buffer, and return the formatting result | `src/pc/performance/game_session_performance_5e8f70.cpp` |
| `0x005E9000` to `0x005E9011` | 32 bytes including the following callable through `0x005E9020` | Pass +0x2C and +0x438 to USER32 SetWindowTextA and return its result | `src/pc/performance/game_session_performance_5e8f70.cpp` |
| `0x005E9020` to `0x005E903C` | 32 bytes including the following callable through `0x005E9040` | Submit the 0xB0-byte buffer at +0x92C to the options sink at +0x1B8, or return this when that sink is null | `src/pc/performance/game_session_performance_5e8f70.cpp` |
| `0x005B1960` to `0x005B1A43` | 240 bytes including six trailing NOP bytes through `0x005B1A50` | Search the catalog with fixed group one, take category 0x2B or command 0x1B, refresh state, select the screen, delete the technology-tree entry, and return zero | `src/pc/ui/technology_tree_state_447950_5b1960.cpp` |
| `0x0051DCB0` to `0x0051DCB2` | 16 bytes including eleven trailing NOP bytes through `0x0051DCC0` | Return zero for the technology-tree command fallback | `src/pc/ui/one_button_tech_tree_command_5af0c0.cpp` |
| `0x00560290` to `0x005602D9` | 80 bytes including six trailing NOP bytes through `0x005602E0` | Find the first matching 16-bit name, decrement the count, unlink and release that node | `src/pc/render/shared_base_registry_remove_560290.cpp` |
| `0x005602E0` to `0x00560314` | 64 bytes including nine trailing NOP bytes through `0x00560320` | Clear matching references at five offsets while retaining the registry sentinel and count | `src/pc/render/shared_base_registry_forget_5602e0.cpp` |
| `0x00560320` to `0x00560364` | 80 bytes including two trailing NOP bytes through `0x00560370` | Release the old captured input, clear two registry references, and forward a named object and transition value to the selection method | `src/pc/render/shared_base_registry_select_object_560320.cpp` |
| `0x00560490` to `0x005604BB` | 48 bytes including four trailing NOP bytes through `0x005604C0` | Copy the selected object to +0x0C while retaining the prior object at selected object +0x08 | `src/pc/render/shared_base_registry_select_object_5606b0.cpp` |
| `0x00560510` to `0x00560569` | 96 bytes including four trailing NOP bytes through `0x00560570` | Decrement, unlink, invoke the referenced object's deleting destructor with flags one, and release the node | `src/pc/render/shared_base_registry_delete_object_560510.cpp` |
| `0x00560570` to `0x0056059A` | 48 bytes including five trailing NOP bytes through `0x005605A0` | Query an object by its 16-bit name and return one when the registry contains a matching node | `src/pc/render/shared_base_registry_contains_560570.cpp` |
| `0x005606B0` to `0x0056070A` | 96 bytes including three trailing NOP bytes through `0x00560710` | Store the old selected object at new object +0x04, deactivate and activate vtable slot +0xD0, notify slot +0x20, call USER32 UpdateWindow, and optionally refresh the secondary selection | `src/pc/render/shared_base_registry_select_object_5606b0.cpp` |
| `0x00560600` to `0x005606A3` | 176 bytes including the 9-byte internal null-result branch and three trailing NOP bytes through `0x005606B0` | Walk the circular shared-base registry and return the first node whose 16-bit name matches | `src/pc/render/shared_base_registry_find_560600.cpp` |
| `0x00561180` to `0x005611D8` | 96 bytes including seven trailing NOP bytes through `0x005611E0` | Detach a nullable-terminator doubly linked node and repair the owner head, tail, neighbors, and object reference | `src/pc/render/doubly_linked_object_detach_561180.cpp` |
| `0x00560F60` to `0x00561004` | 176 bytes including eleven trailing NOP bytes through `0x00561010` | Install the shared-base vtable, release captured input, remove and clear registry membership, detach a linked node, delete a GDI object, notify the owner, and release the name | `src/pc/render/shared_base_object_destroy_560f60.cpp` |
| `0x005AF0C0` to `0x005AF11D` | 96 bytes | Select and activate the technology-tree screen, delete its registry entry, dispatch command and argument through vtable slot +0x64, and fall back on a null screen or zero result | `src/pc/ui/one_button_tech_tree_command_5af0c0.cpp` |
| `0x00553EA0` to `0x00553EA3` | 16 bytes including twelve trailing NOP bytes through `0x00553EB0` | Return the shared-base registry active object at `+0x04` | `src/pc/render/shared_base_registry_get_active_object_553ea0.cpp` |
| `0x00562850` to `0x00562882` | 64 bytes including thirteen trailing NOP bytes through `0x00562890` | Clear a captured-input receiver and release Win32 capture only when it is the registry active object | `src/pc/render/input_capture_release_562850.cpp` |
| `0x00543950` to `0x00543970` | 304 bytes including the inventory grouping through `0x00543A00` | Validate an address and signed size, then call `VirtualFree` with `MEM_DECOMMIT` | `src/pc/memory/virtual_memory_decommit_543950.cpp` |
| `0x00576B60` to `0x00576B6C` | 16 bytes including three trailing NOP bytes through `0x00576B70` | Store one argument in the positional global-state field at `+0x144` | `src/pc/render/global_state_setter_576b60.cpp` |
| `0x00576B70` to `0x00576B7C` | 16 bytes including three trailing NOP bytes through `0x00576B80` | Store one argument in the positional global-state field at `+0x148` | `src/pc/render/global_state_setter_576b70.cpp` |
| `0x005F6100` to `0x005F615F` | 96 bytes including the embedded constructor and four trailing NOP bytes | Store the module-type value at `+0x08`, install the embedded vtable, copy `0x3F` name bytes into `+0x0C`, and return the embedded object | `src/pc/ai/ai_object_construction_5f6100_5f6240.cpp` |
| `0x005F61B0` to `0x005F624F` | 160 bytes including the outer constructor and thirteen trailing NOP bytes | Construct the embedded object, store the owner ID at `+0x4C`, clear selected fields, initialize `+0xE4` through `+0xEC`, install the outer vtable, and copy `"Unknown"` to `+0x50` | `src/pc/ai/ai_object_construction_5f6100_5f6240.cpp` |
| `0x005FADA0` to `0x005FB44F` | 1712 bytes including both ConAI constructors, deleting destructor, scalar destructor, and symbol-group padding | Supply the retail `"ConAI"` name and module type `0x3EA`, construct two 0x80-byte inline objects, reconstruct the alternate constructor's 39 guarded-read call sites and two serialized list rings, initialize the serialized float and integer fields, reset both lists on scalar destruction, and preserve the `0x314` component extent | `src/pc/ai/conai_component_005fada0_005fb44f.cpp` |
| `0x005FB930` to `0x005FBC0F` | 736 bytes including ten trailing NOP bytes | Forward bounds to `0x005FBC20`, clear both lists, copy and classify the plan name, open and scan a text plan, skip comments, transform parsed fields, suppress duplicate rows, construct and link items, and pass `.tmp` names to `0x006146B8` | `src/pc/ai/conai_plan_loader_005fb930_005fbc0f.cpp` |
| `0x005FBC10` to `0x005FBE0F` | 512 bytes including nine separating NOP bytes and one trailing NOP byte | Return the component text at `+0x1F8`, then store two signed extents and three float offsets, reject four invalid argument classes, translate every linked first-list item, and remove items outside the observed bounds | `src/pc/ai/conai_plan_helpers_005fbc10_005fbe0f.cpp` |
| `0x005FBE10` to `0x005FBF6F` | 352 bytes including the three query methods and fourteen trailing NOP bytes | Search the first list by query object or coordinates, update only the first match, clear two fields, make two external calls in fixed order, conditionally decrement `+0x7C`, and return `+0x0C` or `-1` | `src/pc/ai/conai_query_methods_005fbe10_005fbf6f.cpp` |
| `0x005FBF70` to `0x005FC0BF` | 336 bytes including two parallel vtable wrappers and two lookup helpers | Search the first list and then the second list by both coordinates, update the selected item's `+0x7C` field once per positive repeat count, and return safely when both lists miss | `src/pc/ai/conai_position_lookups_005fbf70_005fc0bf.cpp` |
| `0x005FB450` to `0x005FB92F` | 1,248 bytes including seven trailing NOP bytes | Emit eight fixed component transfers, walk the first list, transfer the second-list count, walk the second list, emit fifteen transfers per item, and return one without mutating the component | `src/pc/ai/conai_component_serialize_005fb450_005fb92f.cpp` |
| `0x005FC310` to `0x005FC44F` | 320 bytes including twelve trailing NOP bytes | Construct the `0x5C0`-byte BuildAI component, preserve `+0x1A0`, copy `""` and three `"None"` strings into four 257-byte regions, clear five trailing dwords, and install vtable `0x006496A4` | `src/pc/ai/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.cpp` |
| `0x005FD350` to `0x005FD3BF` | 112 bytes including two trailing NOP bytes | Construct the `0xB0`-byte embedded BuildAI list object through the `ConAIObject` base constructor, clear its links and selected fields, and store `-1` at six positional fields | `src/pc/ai/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.cpp` |
| `0x005FD970` to `0x005FDBDF` | 624 bytes across six contiguous callables and 252 instructions | Initialize, stream-load, or in-memory-initialize a `SubList`, resolve `+0x30` and `+0x38`, invoke teardown slots 21 and 22 in order, destroy a non-null `+0x34` item with flags one, and honor only deleting-destructor bit zero | `src/pc/core/sub_list_lifecycle_005fd970_005fdbdf.cpp` |
| `0x005FDBE0` to `0x005FDDDF` | 512 bytes across four contiguous callables and 212 instructions | Create and construct the twelve-byte collection, resolve the two serialized references and refresh a non-null collection, emit fourteen direct transfers plus the collection marker, and return the signed 16-bit field at `+0x04` | `src/pc/core/sub_list_collection_005fdbe0_005fdddf.cpp` |
| `0x005FDDF0` to `0x005FDF8F` | 416 bytes across five contiguous callables and 204 instructions | Return false, invalidate target fields with state at least seven, evaluate the collection's first item, and implement the two parallel old-target detach and new-target attach setters | `src/pc/core/sub_list_targets_005fddf0_005fdf8f.cpp` |
| `0x005FDF90` to `0x005FE06F` | 224 bytes across one 95-instruction callable with three `RET 4` paths | Correlate with PlayStation 2 `SubList::func_0013C0D0`, search the master table backward by signed count and 16-bit identifier, retain the final candidate when no player type matches, dispatch optional player plus `+0x44` and `+0x1C` events, and replace `+0x30` | `src/pc/core/sub_list_master_notification_005fdf90_005fe06f.cpp` |
| `0x005FE070` to `0x005FE1CF` | 352 bytes across five callables and 150 linear instructions | Reconstruct the sixteen-action name dispatcher and default path with its embedded jump table, inline string scan, and dword/remainder copy, then return the three fields at `+0x20`, `+0x24`, and `+0x28` and store one byte at `+0x3C` | `src/pc/core/sub_list_action_name_accessors_005fe070_005fe1cf.cpp` |
| `0x005FE1D0` to `0x005FE27F` | 176 bytes across four callables and 72 instructions | Resolve the two stored identifiers through the PC context chain, wrap the master and player constructors with setup one, preserve five raw constructor arguments, and install derived vtable `0x006499EC` with type `0x0C` | `src/pc/core/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.cpp` |
| `0x005FE280` to `0x005FE2CF` | 80 bytes across one callable and 35 instructions, including ten NOPs | Occupy derived vtable slot `+0x1C`, compare `+0x20` and `+0x24` with `0.0f`, and call action setter `0x005FE2D0` with action `11`, `"Move"`, only when both compare nonnegative; otherwise call it with action `2`, `"Wait"` | `src/pc/core/sub_list_move_wait_selector_005fe280.cpp` |
| `0x005FE2D0` to `0x005FE47F` | 432 bytes across one callable and 148 instructions | Occupy derived vtable slot `+0x5C`, clear the collection, store the low action byte, specialize actions `2`, `4`, and `11`, resolve and optionally transform coordinates, allocate and construct a `0x44`-byte action object, add it to the collection, and recursively run Wait on allocation or constructor failure | `src/pc/core/sub_list_action_setter_005fe2d0.cpp` |
| `0x005FC0C0` to `0x005FC30F` and `0x005FD640` to `0x005FD84F` | 1,120 bytes across two separated ranges | Recover the ConAI derived-object list cleanup, base and derived constructors and destructors, field accessors, equality predicate, and deleting-destructor flag semantics | `src/pc/ai/conai_object_helpers_005fc0c0_005fc30f_005fd640_005fd84f.cpp` |
| `0x005FA470` to `0x005FA5DF` | 368 bytes including two Diplomacy AI component constructors, both destructors, and symbol-group padding | Supply the retail `"Diplomacy AI"` name and module type `0x3EB`, install vtable `0x00649404`, clear `+0xF0`, initialize ten `+0xF4`-series and ten `+0x11C`-series fields, set ten `+0x144`-series bytes, store -1 at `+0x150`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/diplomacy_ai_component_005fa470_005fa5df.cpp` |
| `0x005F9FB0` to `0x005FA29F` | 752 bytes including two Emotional AI component constructors, both destructors, and symbol-group padding | Supply the retail `"Emotional AI"` name and module type `0x3EC`, install vtable `0x00649344`, clear `+0xF0`, initialize six `+0xF4`-series fields, copy six retail stance strings into 30-byte regions, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/emotional_ai_component_005f9fb0_005fa29f.cpp` |
| `0x0048A030` to `0x0048A11F` | 240 bytes including two Resource AI component constructors, both destructors, and symbol-group padding | Supply the retail `"Resource AI"` and `"ResAI"` names and module type `0x3EF`, install vtable `0x0063996C`, store constructor argument two at `+0xF4`, move four alternate-constructor source bytes through `0x00542850`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/resource_ai_component_0048a030_0048a11f.cpp` |
| `0x005F5B90` to `0x005F5C3F` | 176 bytes including two Trade AI component constructors, both destructors, and symbol-group padding | Supply the retail `"Trade AI"` name and module type `0x3F2`, store each constructor's first argument as the identity owner ID, clear `+0xF0`, install vtable `0x00648924`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/trade_ai_component_5f5b90_5f5c3f.cpp` |
| `0x005F5D90` to `0x005F5DEF` | 144 bytes including the Tactical AI component constructor, both destructors, and symbol-group padding | Supply the retail `"TacAI"` name and module type `0x3F1`, store the first argument as the identity owner ID, install vtable `0x00648AE4`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/tactical_ai_component_5f5d90_5f5def.cpp` |
| `0x005F5DF0` to `0x005F5E4F` | 96 bytes including the Strategy AI component constructor, both destructors, and symbol-group padding | Supply the retail `"Strategy AI"` name and module type `0x3F0`, store the first argument as the identity owner ID, install vtable `0x00648BA0`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/strategy_ai_component_5f5df0_5f5e4f.cpp` |
| `0x005F6FA0` to `0x005F6FFF` | 96 bytes including the InfAI component constructor, both destructors, and symbol-group padding | Supply the retail `"InfAI"` name and module type `0x3ED`, store the first argument as the identity owner ID, install vtable `0x00649100`, and tail-transfer scalar destruction to `0x005F6250` | `src/pc/ai/inf_ai_component_5f6fa0_5f6fff.cpp` |
| `0x005F6160` to `0x005F6250` | 240 bytes including the four lifecycle callables, the overlapping outer constructor grouping, and symbol-group padding | Restore the embedded and outer vtables, honor deleting-destructor bit zero, close and clear the shared history stream, clear `+0xA0`, and destroy the embedded object at `+0x04` | `src/pc/ai/ai_object_lifecycle_5f6160_5f6250.cpp` |
| `0x005F62A0` to `0x005F6306` | 112 bytes including the three callables and symbol-group padding through `0x005F6310` | Return the AI owner identifier at `+0x4C`, set the identifier and bounded `+0x50` name, and return the positional `+0x98` field | `src/pc/ai/ai_object_identity_5f62a0_5f6300.cpp` |
| `0x005F6310` to `0x005F6448` | 313 bytes including fifteen separator NOP bytes through `0x005F6449` | Store the history flag at `+0x9C`, open or close the shared `c:\aoeai.txt` stream, then filter, format, write, and flush each history record | `src/pc/ai/common_ai_history_logging_5f6310_5f6448.cpp` |
| `0x006139B4` to `0x006139E2` | 48 bytes including the separator through `0x006139E4` | Dispatch between the CRT small-block release path and `HeapFree` | `src/pc/memory/release_memory_6139b4.cpp` |

The candidate interval for `0x00419400` extends through `0x00419E40`. Its
machine code ends at `0x004195CD`. The candidate interval for `0x00419E40` extends through `0x00419E60`. The
interval for `0x00419E60` extends through `0x00419F00`. The interval for
`0x00419F00` extends through `0x00419F40`. The interval for `0x00419F40`
extends through `0x00419F60`. The interval for `0x0041A440` extends through
`0x0041A470`. The interval for `0x0041A470` extends through `0x0041A680`.

The terrain edge loader at `0x00418BD0` has callable code through
`0x00418F26`. Its inventory symbol slot extends through `0x00418F30` and
includes nine alignment NOP bytes. The routine allocates one `0x110`-byte
reader, loads all of `DATA\TILEEDGE.DAT` into `RenderManager +0x198`, reopens
for `DATA\BLKEDGE.DAT`, and loads that file into `+0x19C`.

Both files begin with seventeen relative offsets. The loader adds each
database base address to all seventeen offsets and then follows each relocated
word as a group pointer. Every TILEEDGE group contains forty-seven 8-byte
pairs, while every BLKEDGE group contains forty-seven four-byte words. Zero
fields stay zero, and every non-zero field receives the database base address.
The retail TILEEDGE file contains 799 pairs and therefore 1,598 32-bit fields.
The retail BLKEDGE file contains 799 words. Neither file contains a zero field.

The routine builds a 256-byte transition table at `RenderManager +0x1B4`. An
arrangement is unusable when bit 7 conflicts with bit 0 or 3, bit 6 conflicts
with bit 2 or 3, bit 5 conflicts with bit 1 or 2, or bit 4 conflicts with bit
0 or 1. The first pass assigns values `0` through `12` only when bit 4 is set,
bits 0 and 1 are clear, and the arrangement remains usable. The canonical
retail assignments are `0x10`, `0x14`, `0x18`, `0x1C`, `0x30`, `0x38`, `0x50`,
`0x70`, `0x90`, `0x94`, `0xB0`, `0xD0`, and `0xF0`.

The second pass reduces every remaining arrangement. Bit 7 clears bits 3 and
0, bit 6 clears bits 3 and 2, bit 5 clears bits 2 and 1, and bit 4 clears bits
1 and 0. It then copies the transition for the reduced arrangement. Exactly
128 entries are populated and 128 entries remain `0xFF`. Complete file sizes,
group offsets, hashes, and the thirteen canonical assignments are recorded in
[`edge_loader_418bd0.md`](edge_loader_418bd0.md).

The render-data loader at `0x00418F30` has callable code through
`0x004193F6`. Its inventory symbol slot extends through `0x00419400` and
includes nine alignment NOP bytes. The routine allocates a `0x110`-byte
reader, opens seven files in this order, and publishes its results only after
every input and the blend tables have been constructed successfully:

| File | Decoded layout |
|---|---|
| `DATA\VIEW_ICM.DAT` | Ten fixed `0x8000`-byte blocks |
| `DATA\STEMPLET.DAT` | Seventeen size-prefixed blocks, with offsets at `+0x14` and `+0x18` rebased to runtime pointers |
| `DATA\FilterMaps.dat` | Seventeen size-prefixed blocks |
| `DATA\LightMaps.dat` | Eighteen size-prefixed blocks |
| `DATA\PatternMasks.dat` | Forty size-prefixed blocks |
| `DATA\blendomatic.dat` | Two consumed header words, then nine fixed groups of thirty-one rows |
| `DATA\LoqMaps.dat` | Seventeen size-prefixed blocks |

The reader uses these Win32 semantics: `CreateFileA` opens for read-only
access with read sharing, `GetFileSize` records the file length, seek uses
`SetFilePointer`, and read requires an exact byte count. Opening an already
open reader seeks to zero and returns true.

The loader stores ten view-ICM pointers at `+0x384`, seventeen template
pointers at `+0x3AC`, seventeen filter pointers at `+0x3F0`, seventeen LOQ
pointers at `+0x434`, eighteen light pointers at `+0x478`, and forty pattern
pointers at `+0x4C0`.

Each `BlendGroup` is `0xA4` bytes. It stores an entry count at `+0x00`, one
pointer to a thirty-two-bit mode table at `+0x04`, thirty-one row pointers
from `+0x08`, thirty-one normalized active flags from `+0x84`, and one
alignment byte. The two header words in `blendomatic.dat` are consumed but the
group and row counts are immediate loop bounds. For each group the loader reads
one count, thirty-one active bytes, one count-by-four mode table, and one
count-byte row for each active layer. Inactive row pointers remain null. The
local retail file has nine groups, every group has `2,353` entries, and every
group activates all thirty-one rows. The loader therefore makes `411`
allocations against retail data.

A forty-nine word coordinate span begins at `+0xB24`. The routine writes the
odd values `1, 5, ..., 97` forward and backward from `+0xBE4`, so the two
25-word streams overlap at `+0xB84`. It then calls the blend-table builder,
allocates a `0x1C`-byte object, constructs it through the dynamically
generated SLP constructor at `0x004DB010`, and stores it at `+0xBF0`. Success
sets the global flag at `0x00683CC0` to one and stores the address of the ten
view-ICM pointers in the global pointer at `0x00683C80`.

An input or allocation failure closes and frees only the reader. Resources
allocated before that failure are retained, matching the original routine.

Additional file sizes, allocation order, layout tables, and verification
details are recorded in
[`render_loader_418f30.md`](render_loader_418f30.md).

The blend-table builder at `0x00419400` allocates two `0x400` tables, stored at
`RenderManager +0xBE8` and `+0xBEC`, and enumerates all `0x100` combination
indices. Low bits select codes in this order:

| Selection bit | Code |
|---|---:|
| Bit 0 | `0x13` |
| Bit 1 | `0x12` |
| Bit 2 | `0x10` |
| Bit 3 | `0x11` |

Disable bits operate in pairs: bit 4 clears `0x13` and `0x12`, bit 5 clears
`0x12` and `0x10`, bit 6 clears `0x10` and `0x11`, and bit 7 clears `0x11`
and `0x13`. Upper nibbles `0x1` through `0xF` append codes `0x0C`, `0x04`,
`0x17`, `0x00`, `0x15`, `0x19`, `0x1D`, `0x08`, `0x16`, `0x14`, `0x1C`,
`0x18`, `0x1B`, `0x1A`, and `0x1E`, respectively. Upper nibble `0x0` appends
nothing. The mask table is the union of `1 << selected_code`. It does not
include the `0xFF` padding. Each four-byte tuple is padded with `0xFF`.

The dynamically generated SLP constructor at `0x004DB010` is a thiscall method
with one stack argument. The render-data loader allocates a `0x1C`-byte
`DynamicSlp` object through `0x006137B0`, loads `terrainTemplates[0]`, and
passes that first STemplet descriptor to the constructor. An earlier
reconstruction draft passed the address of the seventeen-pointer array. The
disassembly at `0x004193A0` established that the original passes the first
block pointer, and the loader and tests were corrected.

A second draft used pointer addition on the two typed table pointers. That
scaled the block address and corrupted the relocated addresses. The synthetic
loader test caught the mismatch. The reconstruction now adds the block address
through `uintptr_t` before restoring each `uint32_t *` field.

The input descriptor is `0x1C` bytes. It contains width at `+0x00`, height at
`+0x04`, origin X at `+0x08`, origin Y at `+0x0C`, reserved pixel storage size
at `+0x10`, and relocated pointers to two height-sized tables at `+0x14` and
`+0x18`.

The constructor allocates one internal buffer through `0x006146C3`. Its size
is `0x40 + height * 8 + pixelDataSize`. The buffer begins with signature
`0x322E304E`, format value one, and the 24-byte name
`Dynamically GeneratedSLP`. The frame table begins at `+0x20`, the first table
at `+0x40`, and the second table at `+0x40 + height * 4`. The reserved pixel
area follows the two tables and is left unchanged.

The `DynamicSlp` object stores format one at `+0x00`, the internal allocation
size at `+0x04`, a null frame-array pointer at `+0x08`, the internal
allocation at `+0x0C`, the frame-table pointer at `+0x10`, true at `+0x14`,
and frame count one at `+0x18`.

The local retail first template has width 97, height 49, origin `(0, 0)`, and
reserved pixel storage size 2,924. Its internal allocation size is therefore
3,380 bytes. Complete input and output layouts, the 256-byte symbol-slot
identity, and all verification evidence are recorded in
[`dynamic_slp_4db010.md`](dynamic_slp_4db010.md).

The dynamically generated SLP destructor at `0x004DB110` is a thiscall method
without stack arguments. For a non-null internal allocation it releases
format-one allocations through `0x006139B4` and calls `0x00543950` for format
zero with the allocation and its size. `0x00543950` validates the signed size
before calling `VirtualFree(address, size, MEM_DECOMMIT)` and returns zero for
a null address or non-positive size. Any other format retains the internal
allocation.

If the frame-array pointer at `+0x08` is non-null and the signed count at
`+0x18` is greater than zero, the destructor calls the frame cleanup method at
`0x004DC160` with indices `0`, `1`, and so on. It then releases the frame
array through `0x006137BE`. A zero or negative count skips the frame calls but
still releases a non-null frame array. No object fields are cleared.

`DynamicSlpFrame` is `0x14` bytes. `0x004DC160` reads a pointer-sized
frame-array entry, returns false for a null frame, and otherwise releases the
non-null resources at frame `+0x0C` and `+0x10` before releasing the frame
itself. It does not clear the frame-array entry or either resource pointer.
The complete grouping hashes, instruction counts, calling conventions, retail
release path, corrections, and verification evidence are recorded in
[`dynamic_slp_destructor_4db110.md`](dynamic_slp_destructor_4db110.md).

`0x00543950` is a caller-cleaned function with an address argument and a signed
size argument. It returns zero without calling the import for a null address or
non-positive size. For a valid pair it calls the `KERNEL32.VirtualFree` slot at
`0x006350E8` with `MEM_DECOMMIT` and returns the imported Boolean result.

`0x006139B4` is a caller-cleaned release function with one pointer argument. It
ignores a null pointer. For a non-null pointer it calls the small-block-header
search at `0x006178C8`. A non-null result sends the header and original pointer
to the small-block release at `0x006178F3`. A null result reads the CRT process
heap from `0x0079314C` and calls the `KERNEL32.HeapFree` slot at `0x00635250`
with zero flags. The surrounding CRT code identifies the managed path as the
small-block heap, but `0x006178C8` and `0x006178F3` remain future
reconstruction targets. Complete grouping identities and dependency-call
evidence are recorded in
[`pc_memory_helpers_543950_6139b4.md`](pc_memory_helpers_543950_6139b4.md).

`0x004187F0` is the `RenderManager` deleting destructor. It takes one flags
word, always calls the scalar destructor at `0x00418810`, frees the object
through `0x006137BE` when bit zero is set, returns the original object pointer,
and removes four argument bytes with `ret 4`.

`0x00418810` initially restores the vtable pointer at `+0x000` to
`0x00635F84`. Its two direct calls to the reconstructed cleanup at
`0x00560F60` leave `0x00642A90` at `+0x000`. The first dword at
`0x00635F84` is `0x004187F0`, linking the scalar and deleting destructors
through the object vtable.

The scalar destructor destroys and releases the water-animation dynamic SLP at
`+0x168`, calls `0x0041A440` to release and clear the terrain surface at
`+0x344`, and deletes and clears the GDI pen at `+0x160`. It clears the
render-data loaded flag at `0x00683CC0`, clears the render-data table pointer
at `0x00683C80`, and calls `0x00419610`.

It then releases four CRT-owned pointers at `+0x34C`, `+0x2DC`, `+0x2F0`, and
`+0x378`; destroys and releases three objects at `+0x18C`, `+0x190`, and
`+0x194`; releases both edge databases at `+0x198` and `+0x19C`; destroys and
releases both terrain layers at `+0x354` and `+0x358`; and releases the five
pointers beginning at `+0x310`. If the global state pointer at `0x0078795C`
is non-null, it invokes the reconstructed setter methods at `0x00576B60` and
`0x00576B70`, then invokes the reconstructed method at `0x00421D00` to drain
and clear the node-chain head at `+0x374`. It destroys and releases the
full-map surface at `+0x33C` without clearing its pointer and calls
`0x00560F60` twice. The complete shared-base cleanup method is reconstructed in
[`shared_base_object_destroy_560f60.md`](shared_base_object_destroy_560f60.md).

The embedded initializer at `0x00418A10` established the surrounding layout.
It stores a stock GDI object at `+0x15C`, a created pen at `+0x160`, a helper
result at `+0x164`, and the dynamic SLP constructed from `g_wtr.slp` at
`+0x168`. It allocates five blocks as sixty-four twenty-byte elements and
stores their pointers at `+0x310` through `+0x320`. Complete grouping hashes,
instruction counts, calling conventions, field ownership, red-build
corrections, and event-order evidence are recorded in
[`render_manager_destructors_4187f0_418810.md`](render_manager_destructors_4187f0_418810.md).

The promoted node-chain method has complete grouping identity, node-layout,
behavior, and verification evidence in
[`node_chain_cleanup_421d00.md`](node_chain_cleanup_421d00.md). The promoted
terrain-layer destructor has complete grouping identity, layout, release
behavior, and verification evidence in
[`terrain_layer_destructor_422fc0.md`](terrain_layer_destructor_422fc0.md). The
owned-object pointer-list release and destructor have grouping identity,
layout, release behavior, and verification evidence in
[`render_owned_object_teardown_4d6e30_4d70f0.md`](render_owned_object_teardown_4d6e30_4d70f0.md).
The shared-base registry reference-clearing method has grouping identity,
layout, comparison order, null-pointer behavior, and verification evidence in
[`shared_base_registry_forget_5602e0.md`](shared_base_registry_forget_5602e0.md).
The shared-base registry finder has grouping identity, list layout, 16-bit
comparison behavior, first-match behavior, null-name behavior, and verification
evidence in
[`shared_base_registry_find_560600.md`](shared_base_registry_find_560600.md).
The two positional global-state setters have grouping identity, field layout,
exact callable bytes, COFF symbols, and verification evidence in
[`global_state_setters_576b60_576b70.md`](global_state_setters_576b60_576b70.md).

The render-data cleanup routine at `0x00419610` releases the buffers loaded by
`0x00418F30`. It releases all ten view-ICM blocks, seventeen terrain
templates, seventeen filter blocks, eighteen light blocks, and forty pattern
blocks through `0x006137BE`.

For each of the nine blend groups it visits all thirty-one row pointers. Every
non-null row is released, its pointer is cleared, and the matching active flag
is cleared. A null row leaves its active flag untouched. After the row pass the
group mode table is released and cleared. The entry count at group `+0x00`
survives cleanup.

The blend mask and combination tables are released next. The routine calls
`0x00586640` on the object referenced from `RenderManager +0x110`. If the
dynamically generated SLP object at `+0xBF0` is present, its destructor at
`0x004DB110` runs before its storage is released. The seventeen LOQ blocks are
released last. The render-support owner pointer at `+0x110` remains intact. The exact
symbol-slot evidence, free counts, and verification history are recorded in
[`render_cleanup_419610.md`](render_cleanup_419610.md).

The terrain constructor at `0x0041A470` returns true when both terrain
dimensions are zero. For nonzero dimensions it allocates a `0x208`-byte
surface, constructs it as `Terrain Buffer` with type `0`, stores it at
`RenderManager +0x344`, and initializes it with mode `1`. For a positive
height it resizes that surface, clears the fields at `+0x2E4` and `+0x2E8`,
updates its offsets with `(0, 0)`, destroys and frees any previous two layers,
allocates two `0x7C`-byte replacements, and initializes each with:

| Layer-initialization argument | Observed expression for width `W` and height `H` |
|---|---|
| Twice padded extent | `2 * (H + 0x1C2)` |
| Padded extent | `H + 0x1C2` |
| Stride | `0x50` |
| Left coordinate | `-200` |
| Right coordinate | `H + 0xF9` |
| Maximum cell count | `0x28` |

Finally, each layer receives signed bounds `(0, 0, W - 1, H - 1)`.

The full-map mode routine stores its argument at `RenderManager +0x338`
and calls the full-map construction routine only when the value is nonzero.
The active render-target getter returns the full-map surface only when the
mode is exactly `1` and the surface is non-null. Otherwise it returns the
primary render target at `SharedBaseObject +0x20`.

The full-map construction routine allocates a `0x208`-byte graphic-surface
object through `0x006137B0`, constructs it through `0x005A2250`, stores it at
`RenderManager + 0x33C`, and initializes it through `0x005A24D0` using the
render target at `SharedBaseObject +0x20` and dimension fields `+0x18` and
`+0x1C` of the object referenced from `+0x340`.

The two release routines destroy a `GraphicSurface` through `0x005A2390`, free
its storage through `0x006137BE`, and null their owning fields. The full-map
release also clears the full-map mode at `RenderManager + 0x338`. The
terrain-surface field is at `RenderManager + 0x344`.

`src/pc/render/pc_render_test.cpp` supplies mock implementations for the target
helpers and verifies allocation size, construction arguments, initializer
arguments, destruction, deallocation, no-op release behavior, and resulting
field states. CTest registers this executable as `aoe2_pc_render_tests`.

`src/pc/render/pc_loader_test.cpp` supplies mock allocation, freeing, and
dynamically generated SLP helpers. It writes small fixture files with the
retail layouts, checks the complete allocation sequence, verifies template
pointer rebasing and blend-group decoding, checks the coordinate span and
blend tables, and repeats the load after deleting the fixture to verify failed
input cleanup. CTest registers this executable as `aoe2_pc_loader_tests`.

`src/pc/render/pc_loader_retail_test.cpp` accepts the local Age of Empires II
install directory as its argument, changes to that directory, and invokes the
promoted loader against the real retail data. It compares all view, template,
filter, light, pattern, blend-mode, blend-row, and LOQ bytes against the input
files, verifies all `411` retail allocations, and checks the success globals.
The Windows build script runs this executable after CTest. It can be skipped
with `-SkipRetailData` on a machine without the local retail installation.

`src/pc/render/pc_edge_loader_test.cpp` supplies one executable with two modes.
Without arguments it writes synthetic `TILEEDGE.DAT` and `BLKEDGE.DAT` fixtures
and runs as CTest `aoe2_pc_edge_loader_tests`. The fixtures include deliberate
zero fields, check all three allocations, compare every relocated byte, verify
the complete 256-byte transition table, and repeat the load after deleting the
fixtures to verify cleanup. With an install-directory argument it changes to
that directory and compares both decoded databases byte-for-byte with the real
retail files. The Windows build script runs this retail mode after CTest.

`src/pc/render/pc_cleanup_test.cpp` records every free, render-support
cleanup, and dynamic-SLP destruction. It verifies the exact cleanup event
sequence, null handling, preservation of every blend-group entry count, and
that active flags are cleared only for released rows. CTest registers this
executable as `aoe2_pc_cleanup_tests`.

After validating every retail render-data payload,
`src/pc/render/pc_loader_retail_test.cpp` now invokes `ReleaseRenderData`. It
confirms that the render-support cleanup callback and dynamic-SLP destructor
each execute once and that all `411` retail allocations are ultimately freed
exactly once.

`src/pc/render/pc_dynamic_slp_test.cpp` verifies the exact `TerrainTemplate`
and `DynamicSlp` layouts, one internal allocation, the calculated allocation
size, signature, format, 24-byte name, eight-word frame table, both copied
tables, the returned `this` pointer, and the unchanged reserved pixel area.
CTest registers this executable as `aoe2_pc_dynamic_slp_tests`.

After loading the real retail render data, the retail loader test also checks
the reconstructed dynamic SLP. It verifies its separate 3,380-byte internal
allocation, header, frame table, first and last values from both tables, and
its storage at `RenderManager +0xBF0`.

`src/pc/render/pc_dynamic_slp_destructor_test.cpp` verifies the `0x14`-byte
frame layout, format-one release, format-zero decommit, all other formats, a
null allocation, indexed cleanup of two real frames, null frame handling, and
zero and negative signed frame counts. CTest registers this executable as
`aoe2_pc_dynamic_slp_destructor_tests`.

`src/pc/memory/pc_memory_helper_test.cpp` records the `VirtualFree`, CRT
small-block search, small-block release, and `HeapFree` dependencies. It checks
all decommit argument and return combinations and both non-null release
dispatch paths. CTest registers this executable as `aoe2_pc_memory_helper_tests`.

`src/pc/render/pc_render_manager_destroy_test.cpp` records every unresolved
dependency call in the scalar and deleting destructors. It supplies two
independent dynamic SLPs, checks the exact event sequence, seeds and verifies
both positional global-state fields, verifies retained and cleared fields, and
exercises both flags cases of the deleting destructor.
CTest registers this executable as `aoe2_pc_render_manager_destroy_tests`.

`src/pc/core/pc_game_world_accessors_test.cpp` links one shared-base node to a
complete `0x914`-byte named-screen object. It checks the object lookup at
`0x005601E0`, every mode from `0` through `9`, both indirect fields, both
named-screen fields, null references, an empty registry, and the `+0x1B34`
accessor. CTest registers this executable as
`aoe2_pc_game_world_accessors_tests`.

`src/pc/render/pc_shared_base_registry_transition_test.cpp` records the
direct selection, refresh, and deletion contracts. It checks misses,
captured-input cleanup, cleared references, new-object and selected-registry
fields, old and new activation state, notification argument, `UpdateWindow`
argument, null transition behavior, the three `0x00560490` prior-object cases,
count retention and decrement, bidirectional unlinking, vtable-slot-zero flags
value `1`, node release, and event order. CTest registers this executable as
`aoe2_pc_shared_base_registry_transition_tests`.

`src/pc/ui/pc_one_button_tech_tree_command_test.cpp` records command
`0x17D3`, captured-input release, old and new activation state, notification
argument `2`, `UpdateWindow` with the global window handle, technology-tree
registry deletion, vtable slot `+0x64`, a zero callback result, a null screen
object, and the zero-return fallback. CTest registers this executable as
`aoe2_pc_one_button_tech_tree_command_tests`.

`src/pc/ui/pc_one_button_tech_tree_state_test.cpp` records the catalog
bounds, matching records, query state, state bytes, refresh gate, state
update, command category `0x2B`, command `0x1B`, and no-op path. It checks
captured-input release, state callback, old and new activation, screen
notification, `UpdateWindow`, technology-tree deletion, node release, event
order, and every command return value. CTest registers this executable as
`aoe2_pc_one_button_tech_tree_state_tests`.

`src/pc/performance/pc_game_session_performance_test.cpp` records the
options allocation, replacement, rejection, allocation-failure, null-source,
zero-size, broadcast, exact-copy, and submission paths. It checks all ten
averaged counters, the exact 161-byte maximum text, zero-sample substitution,
`USER32!SetWindowTextA` arguments and return propagation, the null options
sink, and the object-pointer return on that path. CTest registers this
executable as `aoe2_pc_game_session_performance_tests`.

`src/pc/ai/pc_ai_object_identity_test.cpp` records the `+0x00`, `+0x04`,
`+0x08`, `+0x0C`, `+0x4C`, `+0x50`, `+0x90`, `+0x94`, `+0x98`, `+0x9C`,
`+0xA0`, `+0xA4`, `+0xE4`, `+0xE8`, `+0xEC`, and `+0xF0` layout. It also
covers the ConAI, Diplomacy, Emotional, Resource, Trade, Tactical, Strategy,
and InfAI component constructors and their destructor sets, including the retail
`"ConAI"`, `"Diplomacy AI"`, `"Emotional AI"`,
`"Resource AI"`,
`"ResAI"`, `"Trade AI"`, `"TacAI"`, `"Strategy AI"`, and `"InfAI"` names,
module types `0x3EC`, `0x3EF`, `0x3F2`, `0x3F1`, `0x3F0`, and `0x3ED`, the
first-argument-to-owner-ID transfers, Resource's six-word first-constructor
convention and argument-two-to-`+0xF4` transfer, its alternate guarded-helper
call, ConAI's two 0x80-byte inline objects, two signed list counts, 54 dynamic
guarded reads for two first-list items and one second-list item, serialized
seven-value item construction, setter and method call arguments, proven two-way
ring orientation, three float fields, two serialized integer fields, and the
caller-established `0x314` component size, Diplomacy's ten `+0xF4`-series fields, ten `+0x11C`-series fields, ten
`+0x144`-series bytes, thirty unchanged-descriptor helper calls, and preserved
`+0x14E` and `+0x150`, Emotional's six `+0xF4`-series fields, six unchanged-source helper calls,
six retail stance strings, and cleared `+0xF0`, Trade's two constructor
conventions and cleared `+0xF0` field, tail
transfer to the identity scalar destructor, close-before-free ordering, and
flags outcomes zero, one, and two for each component. It checks the
embedded constructor with non-null and null names, the module-type values,
both exact `0x3F` bounded copies, preservation of the final name bytes, the
unread fourth outer-constructor argument, the `"Unknown"` owner copy, and every
observed outer construction field. It checks both identity getters, identifier replacement, both exact
`0x3F`-byte bounded copies, zero padding, preservation of both uncopied name
tails, and the retail `"Unknown"` owner-name fallback. It tracks both
embedded and outer deleting-destructors for flags zero and one, both scalar
destructors, embedded and outer vtable restoration, close-and-clear order, the
no-close path when `+0x9C` is zero, clearing `+0xA0`, preserving `+0x98` and
`+0xA4`, and close-before-free for the outer object. It records the shared
history stream, the owner filter,
the current-time conversion sequence, the exact `"wa"` open mode, both startup
records, the failed-open path, repeated enabling, both disable paths, owner
filtering, null-stream suppression, and record flushing. CTest registers this
executable as `aoe2_pc_ai_object_identity_tests`.

`src/pc/core/pc_sub_list_lifecycle_test.cpp` defines the shared `SubList` virtual methods and records the indirect slot-3, teardown, item-destruction, guarded-read, list-loading, and reference-resolution calls. It checks all thirteen streaming reads, the two `-1` sentinel conversions, the exact `+0x30` reference chain, both enabled and disabled setup paths, direct scalar teardown, and flags outcomes zero, one, and two. CTest registers this executable as `aoe2_pc_sub_list_lifecycle_tests`.

`src/pc/core/pc_sub_list_collection_test.cpp` defines the collection allocation, construction, reference-resolution, item-refresh, serialization, and getter contracts. It checks both allocation outcomes, the ignored creator argument, the owner context passed to `0x006014B0`, that observed constructor installing vtable `0x0064A140` and clearing the collection head at `+0x08`, the absence of construction after allocation failure, successful and failed reference resolution, all fourteen direct serialization transfers in retail order, the unconditional `0x006015A0` call and its two-byte zero terminator, the two-byte widths for `+0x30` and `+0x38`, and the `+0x04` getter. CTest registers this executable as `aoe2_pc_sub_list_collection_tests`.

`src/pc/core/pc_sub_list_targets_test.cpp` defines the constant-false, target-eligibility, setter, old-target resolution, detach, attach, first-item, and empty-collection contracts. It checks state six versus seven for both target fields, both setter identities, the second stored-target comparison, `-1` null identifiers, the exact attach arguments, empty-collection boolean fallback, and first-item method propagation. CTest registers this executable as `aoe2_pc_sub_list_targets_tests`.

`src/pc/core/pc_sub_list_master_notification_test.cpp` defines the master-object, player, event, and collection contracts. It checks both null fallback paths, failed lookup, zero and negative signed counts, every candidate position, retention of a non-zero `+0x40` value when no player type matches, suppression when that retained value is zero, the three-event order, and replacement of `+0x30`. CTest registers this executable as `aoe2_pc_sub_list_master_notification_tests`.

`src/pc/core/pc_sub_list_action_name_accessors_test.cpp` defines the seventeen action-name outcomes and four field-accessor contracts. It checks all sixteen mapped strings and two default values, the exact copied terminator, every unchanged destination byte after that terminator, all three field loads, the byte stored at `+0x3C`, and the unchanged neighboring bytes. CTest registers this executable as `aoe2_pc_sub_list_action_name_accessors_tests`.

`src/pc/core/pc_sub_list_target_resolvers_constructors_test.cpp` defines both resolver contracts and both derived-constructor contracts. It checks negative, zero, and positive identifiers, the exact lookup context and identifier, distinct master-constructor arguments, setup one, raw assignments to `+0x20`, `+0x24`, `+0x28`, and `+0x30`, vtable `0x006499EC`, and type value `0x0C`. CTest registers this executable as `aoe2_pc_sub_list_target_resolvers_constructors_tests`.

`src/pc/core/pc_sub_list_move_wait_selector_005fe280_test.cpp` records each action setter call and checks both the object pointer and exact action value. It sends `Wait` for a false argument, a negative field, or NaN at either compared field. It sends `Move` for nonnegative values, including negative zero. CTest registers this executable as `aoe2_pc_sub_list_move_wait_selector_tests`.

`src/pc/core/pc_sub_list_action_setter_005fe2d0_test.cpp` defines the collection, context, lookup, transform, allocation, construction, add, recursive-fallback, and layout contracts. It checks the exact call order and arguments, the `0x44`-byte allocation, the world pointer passed to `0x0057EE00`, both updated and unchanged coordinates, action storage at `+0x0C`, the one stored at `+0x3C`, allocation failure, and constructor-null failure. CTest registers this executable under test name `aoe2_pc_sub_list_action_setter_tests`.

`src/pc/ai/pc_build_ai_constructors_test.cpp` seeds both the `0xB0`-byte embedded list and the `0x5C0`-byte BuildAI component with `0xA5`. It checks the base constructor transfer, every cleared and `-1` field, the retail `"Build AI"` identity, module type `0x3E9`, one bounded `0x3F`-byte identity copy, the preserved `+0x1A0` word, cleared `+0x1A4`, the exact `""` and three `"None"` text regions, their unchanged suffixes, the five cleared `+0x5AC`-series fields, and both vtables. CTest registers this executable as `aoe2_pc_build_ai_constructors_tests`.

The history formatter `0x005F63A0` has twenty direct cdecl callers across the AI
subsystem. Every caller pushes the AI object first and the format second. None
consumes the return value.

## Source corpus scope

| Corpus group | Translation-unit count |
|---|---:|
| Selected high-level C++ sources | 1,256 |
| Production reconstruction units in `aoe2_generic_reconstruction.lib` | 1,238 |
| Recovered native test units | 14 |
| Promoted PC-native production source units | 68 |
| Modern PC-native behavior test units | 30 |
| Remaining PlayStation 2 and KCET C++ units | 775 |
| Remaining PlayStation 2 and KCET C units | 29 |
| Remaining PlayStation 2 headers | 2 |

The current modern PC build intentionally excludes the PlayStation 2 KCET, MSL,
and overlay layers. The remaining PC reconstruction gaps are concentrated in
unresolved platform and engine symbols.

## Current limitations

The current build is a large static reconstruction corpus. A runnable and
byte-identical replacement game executable is still pending. The broader
native-Windows pytest corpus is not a green baseline because one agy wrapper
imports Unix-only `fcntl` and because several historical matcher suites assume
a different compiler, Docker, or symlink-capable environment. The clean MSVC
x86 build and its twenty-nine PC-native CTest executables remain the primary modern
gate. Many
target-specific symbols remain unresolved and several reconstructed translation
units still overlap at source boundaries. A trusted PC function-name map is
also still pending. The inventory supplies 122 string-backed semantic anchor
candidates for that work.

A public upstream issue states that a contributor has a 1.0c function map with
all functions matched, but that map has not been released. Integrating or
recreating an equivalently strong PC symbol map is the highest-value next step
for turning the readable image into a source reconstruction with measurable
function-level coverage.
