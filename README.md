# Age of Empires II The Conquerors reversal

## Local PC status on December 17 2026

The local PC target now uses three verified 1.0c files under
`orig/AGE2_X1_1_0C_EN`. The expansion-folder `age2_x1.exe` is the 344 KB
SafeDisc loader. The shipped `age2_x1.icd` is the protected 2.7 MB game image.
A readable 2.7 MB local `age2_x1.exe` from the game root is the current
analysis target.

Run `tools/restore_originals.ps1` to copy and verify all three local reference
files. The tool checks both SHA-1 and SHA-256 before accepting each file.

The verified modern build command is:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_windows.ps1 -CleanConfigure
```

The latest clean run used the MSVC 14.50.35717 toolset and compiler 19.50 for x86, and completed with exit code 0.
It verified all three reference binaries, generated the PC inventory, executed
1,420 Ninja build edges, compiled 1,239 production reconstruction translation
units, and compiled 45 test translation units. The 45 test units comprise 15
recovered native tests and thirty modern PC-native behavior tests. The build
promotes sixty-nine PC-native source units, including thirty-five render-path
sources, nineteen AI sources covering identity, construction, lifecycle, history,
and the ConAI, BuildAI, Diplomacy, Emotional, Resource, Trade, Tactical,
Strategy, and InfAI components, object helpers, plan updater, serializer, plan
loader, query methods, position lookups, and embedded list initialization, nine
core sources covering game-world accessors, SubList lifecycle, SubList
collection, SubList targets, SubList master notification, SubList
action-name and field accessors, SubList target resolvers and derived
constructors, the SubList Move-or-Wait selector, and the SubList action
setter, two UI
sources, one performance source, and two memory helpers.

The newest render routines are the RenderManager deleting destructor at
`0x004187F0`, its scalar destructor at `0x00418810`, its node-chain cleanup
method at `0x00421D00`, and its terrain-layer destructor at `0x00422FC0`.
The shared-base registry active-object accessors are at `0x004370B0` and
`0x00553EA0`, and input-capture cleanup is at `0x00562850`. The owned-object teardown pair is at `0x004D6E30` and
`0x004D70F0`, the shared-base name getter is at `0x00438F30`, registry node removal is at
`0x00560290`. Registry object selection is at `0x00560320`, secondary
selection refresh is at `0x00560490`, deleting registration is at
`0x00560510`, direct object activation is at `0x005606B0`, registry name
membership is at `0x00560570`, the one-button technology-tree command is at
`0x005AF0C0`, and its zero-return fallback is at `0x0051DCB0`. The extended
technology-tree state command is at `0x005B1960`, with catalog lookup at
`0x0058F550`, query at `0x005D92E0`, and state refresh at `0x005E7380` and
`0x005E7450`. The performance formatter is at `0x005E8F70`, its window text
publisher is at `0x005E9000`, and its options submitter is at `0x005E9020`,
with the bounded options setter at `0x005DBBB0` and clear method at
`0x005DBC60`. Registry reference clearing is at `0x005602E0`, registry name
lookup is at `0x00560600`, and registry object lookup is at `0x005601E0`.
The paired game-world accessors are at
`0x0043E320` and `0x0043E370`, their `+0x1B34` accessor is at `0x0043E3C0`,
doubly linked object detachment is at `0x00561180`, and shared-base cleanup is
at `0x00560F60`. They first install the `0x00635F84` vtable, tear down the
`g_wtr.slp` dynamic SLP, release terrain and render data, drain owned objects
and arrays, call both global-state setters, and invoke the shared base cleanup
twice. The deleting destructor honors bit
zero of its flags word before returning the object pointer.

The dynamically generated SLP routines remain the deepest recovered object
lifecycle. The constructor at `0x004DB010` receives the first retail STEMPLET
descriptor, the destructor at `0x004DB110` handles both allocation formats and
indexed frame cleanup, and `0x004DC160` releases one indexed frame and its two
resources.

The shared-base getter at `0x00438F30` reproduces its four-byte callable
exactly. Its caller family also establishes a `0xF8`-byte `SharedBaseObject`
prefix with geometry at `+0x0C`, `+0x10`, `+0x14`, and `+0x18`, a 16-bit
name pointer at `+0x1C`, a primary render target at `+0x20`, a linked-object
owner at `+0x40`, captured-input state at `+0x68`, and a GDI object at
`+0x8C`. The reconstructed cleanup at `0x00560F60` is now invoked twice by
`RenderManager::Destroy` without an intervening test seam, and it leaves
`0x00642A90` in the vtable slot. The global-state setters are `0x00576B60` and
`0x00576B70`. Their
COFF objects reproduce the original 13-byte callable sequences exactly, and
final linked-image placement remains pending.

The newest AI identity callables are `0x005F62A0`, `0x005F62B0`, and
`0x005F6300`. The first getter returns the field at `+0x4C`. The setter stores
that identifier, copies a `0x3F`-byte bounded owner name into the `+0x50`
buffer, and falls back to the retail `"Unknown"` string for a null name. The
second getter returns the positional field at `+0x98`.

The ConAI base component is at `0x005FADA0`, `0x005FAEA0`, `0x005FAEC0`, and
`0x005FB3D0`. Both constructors supply the retail `"ConAI"` name and module
type `0x3EA`, clear the two signed list counts at `+0xF0` and `+0x174`,
construct two inline 0x80-byte objects at `+0xF4` and `+0x178` through
`0x005FC160`, install vtable `0x006494C4`, restore both objects' `+0x6C` and
`+0x70` fields to point back to themselves, store `-1.0f` at `+0x2FC`,
`+0x300`, and `+0x304`, store -1 at `+0x308` and `+0x30C`, store zero at
`+0x310`, and use `+0x1F8` as text storage. The alternate constructor consumes
39 static guarded-read call sites, deserializes one text field and two item
lists, and inserts each item into a two-way ring: `+0x6C` points from older to
newer, while `+0x70` points from newer to older. The scalar destructor resets
both inline objects and clears both counts through `0x005FC0C0` and
`0x005FC110`. The direct wrappers `0x004A60B0` and `0x004A6100` clear the
first outer field at `+0x314`, proving the component size is `0x314` bytes.

The ConAI serializer at `0x005FB450` returns one and walks both inline lists
without mutating them. It emits eight fixed component transfers, one raw count,
and fifteen transfers for every linked item. Neither stored count controls its
corresponding loop. The native fixture uses a first-list count of two with three
linked items and a second-list count of zero with two linked items, producing
eighty-four transfers.

The ConAI plan loader is `0x005FB930`. It passes its bounds arguments to
`0x005FBC20`, clears both lists, copies the plan name, handles `"NONE"` and
empty names, opens a text plan, skips `//` comments, scans each data row as
six floats, one integer, and one string, suppresses duplicate positions,
constructs `0x80`-byte items, and passes `.tmp` names to `0x006146B8`. The
first three parsed floats receive the three plan offsets, while the fourth
parsed float remains unchanged. Detailed evidence is in
[`analysis/conai_plan_loader_005fb930_005fbc0f.md`](analysis/conai_plan_loader_005fb930_005fbc0f.md).

The ConAI plan helpers are `0x005FBC10` and `0x005FBC20`. The first returns the
component text at `+0x1F8`. The five-argument updater stores two signed extents
and three float offsets, rejects four invalid argument classes, translates every
visited first-list item, and removes items outside the observed bounds. Equality
is retained at all four bounds, each removal decrements the count once, and the
count never bounds traversal. The native fixture links eight items with a
stored count of nine, removes three, and retains five.

The ConAI query methods are `0x005FBE10`, `0x005FBE60`, and `0x005FBEE0`.
All three walk the first list and stop at the first match. The first method
updates the matched item's `+0x78`. The other two clear `+0x74` and `+0x78`,
read `+0x0C`, pass `-1` to `0x005CA680`, optionally decrement `+0x7C`, and
return `+0x0C`, or `-1` when no item matches. The native fixture uses a count of
zero with three linked items and two duplicate positions.

The ConAI position lookup slice spans `0x005FBF70` through `0x005FC0BF`. The
parallel vtable methods at `0x005FBF70` and `0x005FBFA0` pass coordinates to
the shared lookup at `0x005FBFD0`, then increment or decrement the selected
item's `+0x7C` field once for each positive repeat count. A missing result is
checked for null before the count is read. `0x005FBFD0` searches the first
list and then the second list, while `0x005FC070` searches only the second
list. Neither lookup consults either stored list count or detects cycles.
Detailed evidence is in
[`analysis/conai_position_lookups_005fbf70_005fc0bf.md`](analysis/conai_position_lookups_005fbf70_005fc0bf.md).

The ConAI helper ranges are `0x005FC0C0` through `0x005FC30F` and
`0x005FD640` through `0x005FD84F`. They recover the base-object default,
parameterized, and copy constructors; both scalar and deleting destructors; the
derived-object constructors and destructors; the two list cleanup routines;
the two-field equality predicate; and the accessors for the base text, six
float fields, integer field, and three derived fields. The list cleanup paths
walk from the oldest node to the sentinel, call each nodeÃ¢â‚¬â„¢s deleting destructor
with flags value one, reset both sentinel links, and clear the signed count.


The BuildAI constructor is `0x005FC310`, with the embedded list constructor at
`0x005FD350`. The outer constructor supplies the retail `"Build AI"` name and
module type `0x3E9`, passes its first argument as both the owner ID and the
identity constructor's unread fourth argument, and installs vtable
`0x006496A4`. The component is `0x5C0` bytes. It leaves `+0x1A0` unchanged,
clears `+0x1A4`, copies `""` into the first 257-byte text region, copies
`"None"` into the other three, and clears five dwords from `+0x5AC` through
`+0x5BC`. Its caller at `0x004A6C40` stores zero at `+0x5C0`, establishing the
component boundary. The embedded `0xB0`-byte list constructor invokes the
reconstructed `ConAIObject` base constructor at `0x005FD640`, installs vtable
`0x00649780`, clears its links and selected fields, and stores `-1` at six
positional fields. Detailed evidence is in
[`analysis/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.md`](analysis/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.md).


The SubList lifecycle and setup methods span `0x005FD970` through
`0x005FDBDF`. The six callables cover 624 bytes, 252 instructions, and raw
SHA-256 `8B121BD182EF365F60B4498F1026D4D610407D6055D35990010FEB346541721C`.
The initializers at `0x005FD970` and `0x005FD9D0` store `-1` at `+0x18` and
`+0x1C`, clear `+0x3D`, install vtable `0x00649908`, and conditionally call
`0x005FDA30` or `0x005FDB90`. Streaming setup `0x005FDA30` ignores its first
argument, keeps its second argument at `+0x08`, invokes virtual slot 3 through
`0x005FDBE0`, performs thirteen guarded reads, converts two `-1` values at
`+0x10` and `+0x14` to zero, and resolves `+0x30` and `+0x38` through context
references. Non-streaming setup `0x005FDB90` clears the in-memory fields while
preserving the two `-1` sentinels. The deleting destructor at `0x005FD9B0`
calls scalar teardown `0x005FDA00`, honors only bit zero, and optionally calls
`0x006137BE`. Scalar teardown calls `0x005FDE90` and then `0x005FDF10`,
destroys a non-null `+0x34` item through its first vtable slot with flags
value one, and clears `+0x34`. Detailed evidence is in
[`analysis/sub_list_lifecycle_005fd970_005fdbdf.md`](analysis/sub_list_lifecycle_005fd970_005fdbdf.md).


The SubList collection and serialization slice is `0x005FDBE0` through
`0x005FDDDF`. Its 512 bytes contain 212 instructions and hash to
`9FA3A3EEC77EB2A57096D2E4075364B080C65B513E3CC8285030735843906F75`.
`0x005FDBE0` ignores its stack argument, allocates a twelve-byte collection
through `0x006137B0`, and constructs it through `0x006014B0` using the owner
field at `+0x08`. `0x005FDC50` resolves the references at `+0x10` and
`+0x14`, updates their identifiers only on successful resolution, and refreshes
a non-null collection through `0x00601580`. `0x005FDCA0` performs fourteen
direct transfers, calls `0x006015A0` unconditionally, includes that routine's
two-byte zero collection terminator, and transfers the `+0x30` and `+0x38`
identifiers as two-byte values. `0x005FDDD0` returns the
signed 16-bit field at `+0x04`. Detailed evidence is in
[`analysis/sub_list_collection_005fdbe0_005fdddf.md`](analysis/sub_list_collection_005fdbe0_005fdddf.md).


The SubList target slice is `0x005FDDF0` through `0x005FDF8F`. Its 416 bytes
contain 204 instructions and hash to
`BCD3EEDF2E67DDDBCAC4E92C8EAFB1EAC328A7673704FDB40D88F4862209E5BF`.
`0x005FDDF0` always returns false. `0x005FDE00` clears an eligible `+0x10`
target through virtual slot `+0x54`, clears an eligible `+0x14` target through
virtual slot `+0x58`, requires target state `+0x48` to be at least seven, and
always returns true. `0x005FDE40` repeats those invalidations, evaluates the
first item at collection `+0x08`, and returns either that item method's result
or whether `+0x0C` equals one. The parallel setters `0x005FDE90` and
`0x005FDF10` resolve an old target through context `+0x08`, context `+0x0C`,
and lookup context `+0x8C`, detach a resolved old target through slot `+0xD0`,
store `-1` for a null new target, and attach a non-null new target through slot
`+0xCC` with the owner context, low word `+0x04`, and zero. Detailed evidence
is in
[`analysis/sub_list_targets_005fddf0_005fdf8f.md`](analysis/sub_list_targets_005fddf0_005fdf8f.md).


The SubList master notification method is `0x005FDF90` through
`0x005FE06F`. Its 224 bytes contain 95 instructions and hash to
`F86C4A47F47C8638680C128492ECA580B3A7FF25AABD12344EFA57367E6F6F1E`.
PC vtable `0x00649908` places it at slot 17, matching the PlayStation 2
`SubList::func_0013C0D0` counterpart. It searches the world's master-object
table backward using a signed 16-bit count and a 16-bit identifier at
`+0x06`. A null `+0x30` or world header `+0xFC` dispatches two fallback events.
A match compares player `+0x10` with record candidates at `+0x34`, `+0x38`,
`+0x3C`, and `+0x40`, then sends an optional player notification through slot
`+0x4C`, this-object event through slot `+0x44`, and collection event through
slot `+0x1C` before replacing `+0x30`. The retail sequence retains the final
candidate value when no comparison succeeds, so a non-zero `+0x40` still causes
a player notification. Detailed evidence is in
[`analysis/sub_list_master_notification_005fdf90_005fe06f.md`](analysis/sub_list_master_notification_005fdf90_005fe06f.md).


The SubList action-name and field-accessor slice is `0x005FE070` through
`0x005FE1CF`. Its 352 bytes contain 150 linear instructions and hash to
`DA5D64AF42B4E554FF8066359CBA04375EDB3BEC4AD982C7742623DBFE9F17B3`.
`0x005FE070` dispatches action byte `+0x0C` through a sixteen-entry jump table
embedded at `0x005FE148`, copies the selected string plus its terminator with
inline length scanning and dword/remainder copies, and selects `"Unknown"` for
every action above fifteen. The exact PC order is `"None"`, `"Done"`, `"Wait"`,
`"Search"`, `"Goto"`, `"Goto2"`, `"Work"`, `"Work2"`, `"Return"`, `"Turn"`,
`"Delay"`, `"Move"`, `"Attack"`, `"Failed"`, `"Invalidated"`, and
`"MoveNoSearch"`. The following three callables return the dword values at
`+0x20`, `+0x24`, and `+0x28`, and `0x005FE1C0` stores one byte at `+0x3C`.
Detailed evidence is in
[`analysis/sub_list_action_name_accessors_005fe070_005fe1cf.md`](analysis/sub_list_action_name_accessors_005fe070_005fe1cf.md).


The SubList target-resolver and derived-constructor slice is `0x005FE1D0`
through `0x005FE27F`. Its 176 bytes contain 72 instructions and hash to
`3978D813E561277A8F758D38195E1A1BA80459A566D079A17F443383494AE3E5`.
`0x005FE1D0` and `0x005FE1F0` return null for negative identifiers at `+0x18`
and `+0x1C`, and otherwise resolve through context `+0x08`, context `+0x0C`,
source `+0x8C`, and `0x00411460`. `0x005FE210` passes its two arguments and
setup one to master constructor `0x005FD970`. `0x005FE240` passes its first
argument and setup one to player constructor `0x005FD9D0`, then stores raw
arguments two through five at `+0x30`, `+0x20`, `+0x24`, and `+0x28`. Both
constructors install vtable `0x006499EC` and store `0x0C` at `+0x04`. Detailed
evidence is in
[`analysis/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.md`](analysis/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.md).


The SubList Move-or-Wait selector is `0x005FE280` through `0x005FE2CF`. Its
80 bytes contain 35 instructions, including ten trailing NOP bytes, and hash to
`F304F9B05C30F81609ACB57C3E987A61AE9C5F99AC93BE3AECF6DDDB925989E6`. The method
occupies slot `+0x1C` of derived vtable `0x006499EC` and calls action setter
`0x005FE2D0` at slot `+0x5C`. It sends action `11`, `"Move"`, when its argument
is nonzero and both `+0x20` and `+0x24` compare nonnegative against `0.0f`. It
sends action `2`, `"Wait"`, for a zero argument, a negative field, or an
unordered field. Negative zero follows the Move path, while NaN follows the Wait
path. Detailed evidence is in
[`analysis/sub_list_move_wait_selector_005fe280.md`](analysis/sub_list_move_wait_selector_005fe280.md).


The SubList action setter is `0x005FE2D0` through `0x005FE47F`. Its 432 bytes
contain 148 instructions and hash to
`BFB32043161912E8D71D39C47F748A46B08558B28972A633E51FB4649F9A8FA6`. The method
occupies derived vtable slot `+0x5C`. It clears the collection at `+0x34`,
stores the low action byte at `+0x0C`, and specializes actions `2`, `4`, and
`11`. Wait invokes context slot `+0x40` with context `+0x04` and world `+0x18`.
Goto and Move resolve through global `+0x424`, owner `+0x74`, and
`0x0057EE00`, optionally transform `+0x20` and `+0x24` through `0x0057B7E0`,
allocate a `0x44`-byte object, construct it through `0x005FFCA0`, add it
through `0x00601C20`, and set its `+0x3C` byte to one through `0x005FE1C0`.
Allocation failure and a null constructor result recursively run Wait through
slot `+0x5C`. Detailed evidence is in
[`analysis/sub_list_action_setter_005fe2d0.md`](analysis/sub_list_action_setter_005fe2d0.md).


The SubList action processor is `0x005FE480` through `0x005FE65F`. Its 480 bytes
contain 169 linear Capstone instructions and hash to
`0021A27309DE7A7348DDEBB6FA7671BA4CE743D806BB913913E8388DD59AB343`. The method
occupies derived vtable slot `+0x28` and correlates with the PlayStation 2
validation-and-execution method `func_0013BE90`. Done returns one, Goto evaluates
the collection and transitions a result from one through five to Wait, Work
performs its two-position validation, optional virtual gate, three terminal
terrain checks, and resolver notifications, and Failed notifies context slot
`+0x170` with code `0x1F9` before transitioning to Wait and returning three.
Every unrecognized action returns zero. The native fixture also proves that Work
checks context `+0x24` before and after virtual slot `+0x60`, suppressing the
resolver callback if that field becomes null. Detailed evidence is in
[`analysis/sub_list_action_processor_005fe480.md`](analysis/sub_list_action_processor_005fe480.md).


The Diplomacy AI component is at `0x005FA470`, `0x005FA4E0`,
`0x005FA500`, and `0x005FA5C0`. Both constructors supply the retail
`"Diplomacy AI"` name and module type `0x3EB`, clear `+0xF0`, install vtable
`0x00649404`, preserve the two bytes at `+0x14E`, and store -1 at `+0x150`.
The first constructor sets ten `+0xF4`-series and ten `+0x11C`-series fields to
`0x31` and ten `+0x144`-series bytes to one. The alternate constructor consumes
ten rounds of 4-byte, 4-byte, and 1-byte guarded reads from one stream
descriptor. The scalar destructor clears `+0xF0`, preserves every other modeled
field, and tail-transfers to the identity scalar destructor. The deleting
destructor honors only bit zero and closes the shared history stream before
freeing.

The Emotional AI component is at `0x005F9FB0`, `0x005FA0F0`,
`0x005FA110`, and `0x005FA280`. Both constructors supply the retail
`"Emotional AI"` name and module type `0x3EC`, clear `+0xF0`, install vtable
`0x00649344`, and copy six retail stance strings into 30-byte regions beginning
at `+0x10C`. The first constructor sets all six `+0xF4`-series fields to
`0x31`. The alternate constructor calls `0x00542850` six times with one
unchanged stream descriptor and successive four-byte destinations, consuming six
sequential four-byte values from that stream. The scalar
destructor clears `+0xF0`, preserves those six fields and stance regions, and
tail-transfers to the identity scalar destructor. The deleting destructor honors
only bit zero and closes the shared history stream before freeing.

The Resource AI component is at `0x0048A030`, `0x0048A070`,
`0x0048A090`, and `0x0048A110`. Its first constructor supplies the retail
`"Resource AI"` name and module type `0x3EF`, takes six stack words, passes
its first word as the identity owner ID, passes its second word as the
identity constructor's unread fourth argument, and stores that second word at
`+0xF4`. Words three through six are not observed to be read. The alternate
constructor supplies `"ResAI"`, passes its first word as the owner ID, and
moves four source bytes to `+0xF4` through `0x00542850`. Both install vtable
`0x0063996C`. The scalar destructor tail-transfers to the identity scalar
destructor, and the deleting destructor honors only bit zero and closes the
shared history stream before freeing.

The InfAI component is at `0x005F6FA0`, `0x005F6FD0`, and
`0x005F6FF0`. Its constructor supplies the retail `"InfAI"` name and module
type `0x3ED`, passes its first argument as the identity owner ID, accepts a
second argument that the identity base constructor does not read, and installs
vtable `0x00649100`. Its scalar destructor tail-transfers to the identity
scalar destructor, and its deleting destructor honors only bit zero and closes
the shared history stream before freeing.

The Trade AI component is at `0x005F5B90`, `0x005F5BD0`, `0x005F5BF0`, and
`0x005F5C20`. Both constructors supply the retail `"Trade AI"` name and module
type `0x3F2`. `0x005F5B90` passes its first argument as the identity owner ID
and its second argument to the identity constructor's unread fourth argument.
`0x005F5BF0` passes its first argument as the identity owner ID, passes zero to
the unread fourth argument, and does not read its own second stack argument. Both
constructors clear `+0xF0` and install vtable `0x00648924`. The scalar
destructor clears `+0xF0` and tail-transfers to the identity scalar destructor.
The deleting destructor honors only bit zero and closes the shared history stream
before freeing.

The Tactical AI component is at `0x005F5D90`, `0x005F5DC0`, and
`0x005F5DE0`. Its constructor supplies the retail `"TacAI"` name and module
type `0x3F1`, passes its first argument as the identity owner ID, accepts a
second argument that the identity base constructor does not read, and installs
vtable `0x00648AE4`. Its scalar destructor tail-transfers to the identity
scalar destructor, and its deleting destructor honors only bit zero and closes
the shared history stream before freeing.

The Strategy AI component is at `0x005F5DF0`, `0x005F5E20`, and
`0x005F5E40`. Its constructor supplies the retail `"Strategy AI"` name and
module type `0x3F0`, passes its first argument as the identity owner ID, accepts
a second argument that the identity base constructor does not read, and installs
vtable `0x00648BA0`. Its scalar destructor tail-transfers to the identity scalar
destructor, and its deleting destructor honors only bit zero and closes the
shared history stream before freeing.

The new AI lifecycle callables are `0x005F6160`, `0x005F6180`,
`0x005F6190`, and `0x005F6250`. They restore the embedded and outer vtables,
honor only bit zero of each deleting-destructor flag, close and clear the
shared history stream when `+0x9C` is enabled, clear `+0xA0`, and destroy the
embedded object at `+0x04`.

The embedded constructor at `0x005F6100` installs the embedded vtable at
`+0x04`, stores a module-type value at `+0x08`, and copies `0x3F` name bytes
into the `0x40`-byte region at `+0x0C`. Seventeen direct calls to the outer
constructor pair module names with type values from `0x3E8` through `0x3F2`.
The outer constructor at `0x005F61B0` constructs that embedded object, stores
its third argument at `+0x4C`, clears `+0x90`, `+0x94`, `+0x98`, `+0x9C`, and
`+0xA0`, initializes `+0xE4`, `+0xE8`, and `+0xEC`, installs the outer vtable,
copies `"Unknown"` to `+0x50`, clears the byte at `+0xA4`, and accepts but does
not read a fourth stack argument. Derived constructors begin extending the
`0xF0`-byte outer base object at `+0xF0`. The common-AI history method at
`0x005F6310` stores its
flag at `+0x9C`, opens `c:\aoeai.txt` in mode `"wa"`, and closes the shared
stream when disabled. Its record formatter at `0x005F63A0` filters on the
owner ID at `+0x4C`, formats into a `0x400`-byte buffer, writes either
`"P#%d\n"` or `"P#%d %s: %s\n"` using the base-name buffer at `+0x0C`, and
flushes the stream. Twenty direct cdecl callers across the AI subsystem pass the
AI object first and the format second, and none consume the formatter return
value.

The two newest memory helpers are `0x00543950` and `0x006139B4`. The first
validates a signed size and calls `VirtualFree` with `MEM_DECOMMIT`. The second
dispatches between the CRT small-block release path and `HeapFree`.

The next render routine is terrain edge-data loading at `0x00418BD0`. It loads
the retail `TILEEDGE.DAT` and `BLKEDGE.DAT` databases, verifies every decoded
byte, and reconstructs the complete 256-entry edge transition table. The next
routine is render-data loading at `0x00418F30`. It loads all seven retail
terrain-render data files and verifies the decoded bytes exactly against the
local retail inputs. The other render routines are terrain blend-table
construction at `0x00419400`, render-data cleanup at `0x00419610`, full-map mode
assignment at `0x00419E40`, full-map buffer construction at `0x00419E60`,
full-map buffer release at `0x00419F00`, active render-target selection at
`0x00419F40`, terrain buffer release at `0x0041A440`, and terrain buffer
construction at `0x0041A470`. CTest registers `aoe2_pc_render_tests`,
`aoe2_pc_loader_tests`, `aoe2_pc_edge_loader_tests`, `aoe2_pc_cleanup_tests`,
`aoe2_pc_dynamic_slp_tests`, `aoe2_pc_dynamic_slp_destructor_tests`,
`aoe2_pc_memory_helper_tests`, `aoe2_pc_render_manager_destroy_tests`,
`aoe2_pc_game_world_accessors_tests`,
`aoe2_pc_shared_base_registry_transition_tests`,
`aoe2_pc_one_button_tech_tree_command_tests`,
`aoe2_pc_one_button_tech_tree_state_tests`,
`aoe2_pc_game_session_performance_tests`, and
`aoe2_pc_ai_object_identity_tests`. The build script also runs
`aoe2_pc_loader_retail_test` and `aoe2_pc_edge_loader_test` against the local
retail game data.

The main output is
`build/windows-msvc-x86/aoe2_generic_reconstruction.lib`. The production
selection covers the current high-level C++ reconstruction groups and excludes
the PlayStation 2 KCET, MSL, and overlay layers.

The current PC inventory records 22,081 strings, 255 imported symbols, 4,809
potential entry points, 651 high-confidence entries backed by direct calls or
the PE entry point, and 122 string-backed semantic anchor candidates carrying
174 conservative hints. Full evidence and limitations are in
[`analysis/PC_TARGET_ANALYSIS.md`](analysis/PC_TARGET_ANALYSIS.md). The
terrain edge-loader notes are in
[`analysis/edge_loader_418bd0.md`](analysis/edge_loader_418bd0.md), the
render-data loader notes are in
[`analysis/render_loader_418f30.md`](analysis/render_loader_418f30.md), the
render-data cleanup notes are in
[`analysis/render_cleanup_419610.md`](analysis/render_cleanup_419610.md), and
the dynamically generated SLP constructor notes are in
[`analysis/dynamic_slp_4db010.md`](analysis/dynamic_slp_4db010.md), the
destructor and frame cleanup notes are in
[`analysis/dynamic_slp_destructor_4db110.md`](analysis/dynamic_slp_destructor_4db110.md),
the memory helper notes are in
[`analysis/pc_memory_helpers_543950_6139b4.md`](analysis/pc_memory_helpers_543950_6139b4.md),
the RenderManager destructor notes are in
[`analysis/render_manager_destructors_4187f0_418810.md`](analysis/render_manager_destructors_4187f0_418810.md),
the node-chain cleanup notes are in
[`analysis/node_chain_cleanup_421d00.md`](analysis/node_chain_cleanup_421d00.md),
the terrain-layer destructor notes are in
[`analysis/terrain_layer_destructor_422fc0.md`](analysis/terrain_layer_destructor_422fc0.md),
the owned-object teardown notes are in
[`analysis/render_owned_object_teardown_4d6e30_4d70f0.md`](analysis/render_owned_object_teardown_4d6e30_4d70f0.md),
the shared-base registry active-object notes are in
[`analysis/shared_base_registry_active_object_553ea0_4370b0.md`](analysis/shared_base_registry_active_object_553ea0_4370b0.md),
the input-capture cleanup notes are in
[`analysis/input_capture_release_562850.md`](analysis/input_capture_release_562850.md),
the shared-base getter notes are in
[`analysis/shared_base_name_438f30.md`](analysis/shared_base_name_438f30.md),
the shared-base registry membership notes are in
[`analysis/shared_base_registry_contains_560570.md`](analysis/shared_base_registry_contains_560570.md),
the shared-base registry removal notes are in
[`analysis/shared_base_registry_remove_560290.md`](analysis/shared_base_registry_remove_560290.md),
the shared-base registry reference-clearing notes are in
[`analysis/shared_base_registry_forget_5602e0.md`](analysis/shared_base_registry_forget_5602e0.md),
the shared-base registry finder notes are in
[`analysis/shared_base_registry_find_560600.md`](analysis/shared_base_registry_find_560600.md),
the shared-base object lookup and game-world accessor notes are in
[`analysis/game_world_accessors_43e320_43e3d0.md`](analysis/game_world_accessors_43e320_43e3d0.md),
the registry selection and deleting-registration notes are in
[`analysis/shared_base_registry_transition_560320_560510.md`](analysis/shared_base_registry_transition_560320_560510.md),
the one-button technology-tree command notes are in
[`analysis/one_button_tech_tree_command_5af0c0.md`](analysis/one_button_tech_tree_command_5af0c0.md),
the extended technology-tree state notes are in
[`analysis/technology_tree_state_447950_5b1960.md`](analysis/technology_tree_state_447950_5b1960.md),
the game-session performance and host-options notes are in
[`analysis/game_session_performance_5dbbb0_5e9020.md`](analysis/game_session_performance_5dbbb0_5e9020.md),
the AI object identity notes are in
[`analysis/ai_object_identity_5f62a0_5f6300.md`](analysis/ai_object_identity_5f62a0_5f6300.md),
the AI object construction notes are in
[`analysis/ai_object_construction_5f6100_5f624f.md`](analysis/ai_object_construction_5f6100_5f624f.md),
the ConAI component notes are in
[`analysis/conai_component_005fada0_005fb44f.md`](analysis/conai_component_005fada0_005fb44f.md),
the ConAI plan-loader notes are in
[`analysis/conai_plan_loader_005fb930_005fbc0f.md`](analysis/conai_plan_loader_005fb930_005fbc0f.md),
the ConAI query-method notes are in
[`analysis/conai_query_methods_005fbe10_005fbf6f.md`](analysis/conai_query_methods_005fbe10_005fbf6f.md),
the ConAI position lookup notes are in
[`analysis/conai_position_lookups_005fbf70_005fc0bf.md`](analysis/conai_position_lookups_005fbf70_005fc0bf.md),
the BuildAI constructor notes are in
[`analysis/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.md`](analysis/build_ai_constructors_005fc310_005fc44f_005fd350_005fd3bf.md),
the SubList lifecycle notes are in
[`analysis/sub_list_lifecycle_005fd970_005fdbdf.md`](analysis/sub_list_lifecycle_005fd970_005fdbdf.md),
the SubList collection notes are in
[`analysis/sub_list_collection_005fdbe0_005fdddf.md`](analysis/sub_list_collection_005fdbe0_005fdddf.md),
the SubList target notes are in
[`analysis/sub_list_targets_005fddf0_005fdf8f.md`](analysis/sub_list_targets_005fddf0_005fdf8f.md),
the SubList master-notification notes are in
[`analysis/sub_list_master_notification_005fdf90_005fe06f.md`](analysis/sub_list_master_notification_005fdf90_005fe06f.md),
the SubList action-name and field-accessor notes are in
[`analysis/sub_list_action_name_accessors_005fe070_005fe1cf.md`](analysis/sub_list_action_name_accessors_005fe070_005fe1cf.md),
the SubList target-resolver and derived-constructor notes are in
[`analysis/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.md`](analysis/sub_list_target_resolvers_constructors_005fe1d0_005fe27f.md),
the SubList Move-or-Wait selector notes are in
[`analysis/sub_list_move_wait_selector_005fe280.md`](analysis/sub_list_move_wait_selector_005fe280.md),
the SubList action-setter notes are in
[`analysis/sub_list_action_setter_005fe2d0.md`](analysis/sub_list_action_setter_005fe2d0.md),
the Diplomacy AI component notes are in
[`analysis/diplomacy_ai_component_005fa470_005fa5df.md`](analysis/diplomacy_ai_component_005fa470_005fa5df.md),
the Emotional AI component notes are in
[`analysis/emotional_ai_component_005f9fb0_005fa29f.md`](analysis/emotional_ai_component_005f9fb0_005fa29f.md),
the Resource AI component notes are in
[`analysis/resource_ai_component_0048a030_0048a11f.md`](analysis/resource_ai_component_0048a030_0048a11f.md),
the InfAI component notes are in
[`analysis/inf_ai_component_5f6fa0_5f6fff.md`](analysis/inf_ai_component_5f6fa0_5f6fff.md),
the Trade AI component notes are in
[`analysis/trade_ai_component_5f5b90_5f5c3f.md`](analysis/trade_ai_component_5f5b90_5f5c3f.md),
the Tactical AI component notes are in
[`analysis/tactical_ai_component_5f5d90_5f5def.md`](analysis/tactical_ai_component_5f5d90_5f5def.md),
the Strategy AI component notes are in
[`analysis/strategy_ai_component_5f5df0_5f5e4f.md`](analysis/strategy_ai_component_5f5df0_5f5e4f.md),
the AI object lifecycle notes are in
[`analysis/ai_object_lifecycle_5f6160_5f624f.md`](analysis/ai_object_lifecycle_5f6160_5f624f.md),
the common-AI history notes are in
[`analysis/common_ai_history_logging_5f6310_5f6448.md`](analysis/common_ai_history_logging_5f6310_5f6448.md),
the doubly linked object detachment notes are in
[`analysis/doubly_linked_object_detach_561180.md`](analysis/doubly_linked_object_detach_561180.md),
the shared-base cleanup notes are in
[`analysis/shared_base_object_destroy_560f60.md`](analysis/shared_base_object_destroy_560f60.md),
and the global-state setter notes are in
[`analysis/global_state_setters_576b60_576b70.md`](analysis/global_state_setters_576b60_576b70.md).

The focused PC integration gate passes with `python -m pytest -q
tests/test_pc_target.py`. The broader native-Windows pytest corpus is not a
green baseline because of pre-existing Unix, MinGW, and symlink assumptions.
The clean MSVC x86 build remains the primary modern verification gate.

The current artifact is a large compilable reconstruction corpus. A runnable
replacement game executable and a measured byte-for-byte PC coverage percentage
are still pending. `NOTICE.md` records the upstream commit and the unresolved
upstream license question.

## Baseline project and legacy matching workflow

Work-in-progress matching decompilation of **Age of Empires II** for:

- **PC**: Age of Empires II: The Conquerors 1.0c (primary), Age of Kings 2.0a (secondary)
- **PlayStation 2**: Age of Kings, PAL `SLES-50282` (primary), NTSC-J `SLPM-62076` (secondary)

The choice of editions and the reasons for it are in
[ADR 0001](docs/adr/0001-target-editions.md).

**Status: matching in progress.** Multiple slices and functions have been matched in pure C++ against original binaries. Verified status, matching bytes, and telemetry can be inspected via the [observability tool](docs/observability.md).

Expected dynamic dashboard (pending GitHub Pages activation): `https://samuelcaldas.github.io/age-of-empires-2-decomp/`

Badges show the last verified integrated C++ measurement, not the current HEAD. Refresh them after a new successful verification. GitHub may cache images briefly.

![Last verified C++](docs/badges/bytes.svg) ![Current verification](docs/badges/state.svg) ![Last verified UTC](docs/badges/verified-at.svg)

Refresh the tracked badges locally with `.venv/bin/python -m scripts.observability badges`, then commit the generated `docs/badges/*.svg` alongside the change.

This repository does **not** contain any game assets or original binaries. You
need your own copy of the game.

## Quick start

1. Create the virtual environment and install dependencies:

   ```sh
   python3 -m venv .venv
   .venv/bin/pip install -r requirements.txt
   ```

2. Place the original files as described in [docs/game_files.md](docs/game_files.md).

3. Configure one version. The compilers are licensed and must be supplied
   (see [docs/toolchain.md](docs/toolchain.md)):

   ```sh
   .venv/bin/python configure.py --version AGE2_X1_1_0C_EN --compilers <DIR>
   ```

   `configure.py` exits with the expected path if a binary is missing, or with
   the expected and actual SHA-1 if a pinned hash does not match.

4. Build (once objects have been registered):

   ```sh
   ninja
   ```

## Documentation

- [docs/README.md](docs/README.md): index of all project docs
- [docs/game_files.md](docs/game_files.md): where each original file comes from and how to verify it
- [docs/toolchain.md](docs/toolchain.md): compilers, how to identify them, what is still unverified
- [docs/observability.md](docs/observability.md): decompilation progress observatory, tmux dashboard, and metric badges
- [docs/adr/0001-target-editions.md](docs/adr/0001-target-editions.md): edition decision and sources
- [docs/agy_orchestration.md](docs/agy_orchestration.md): delegating tasks to the agy CLI through `scripts/agy/`

## Method

The layout follows the [Need for Speed: Most Wanted decompilation](https://github.com/samuelcaldas/nfsmw-decomp):
a generated `build.ninja` from `configure.py`, a per-version `config/<VERSION>/`
directory, original binaries kept under `orig/`, and objdiff for comparison.
`tools/` is copied from that project and kept close to upstream.

Formatting follows the same setup: `.clang-format` and `.clang-tidy` for C/C++,
and `.flake8` for Python.
