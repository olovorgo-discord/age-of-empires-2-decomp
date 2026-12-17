# ConAI object helpers and list cleanup

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

This slice promotes the two helper ranges adjacent to the reconstructed
ConAI component and its serialized constructor.

| Address range | Size | Callable family |
|---|---:|---|
| `0x005FC0C0` through `0x005FC30F` | 592 bytes | Derived-list cleanup, derived-object constructors and destructors, field equality, and accessors for `+0x74` through `+0x7C` |
| `0x005FD640` through `0x005FD84F` | 528 bytes | Base-object default, parameterized, and copy constructors; scalar and deleting destructors; and accessors for the six float fields and `+0x68` |

The two ranges are separated by the reconstructed BuildAI constructor pair at
`0x005FC310` through `0x005FC44F` and `0x005FD350` through `0x005FD3BF`, plus
still-unreconstructed code at `0x005FC450` through `0x005FD34F` and
`0x005FD3C0` through `0x005FD63F`. Those ranges are outside this source slice. The complete derived range
listing is
[`conai_derived_object_005fc0c0_005fc30f_disassembly.txt`](conai_derived_object_005fc0c0_005fc30f_disassembly.txt).
The complete base range listing is
[`conai_base_object_005fd640_005fd84f_disassembly.txt`](conai_base_object_005fd640_005fd84f_disassembly.txt).

## Derived range `0x005FC0C0 .. 0x005FC30F`

The 592-byte range contains 299 x86 instructions and SHA-256
`08BED94AEB0D9C8CE82206E7F21C96517543F1B7126D507AA3F31D72415685F2`.

### First-list cleanup `0x005FC0C0`

This helper owns the first list, whose signed count is `ConAIComponent +0xF0`.
It begins at the `ConAIObject` sentinel's `+0x6C` link. If that pointer equals the
sentinel itself or is null, the loop body is skipped. Otherwise, for every list
element, the helper

1. Loads the next element from `[current + 0x6C]`.
2. Loads the element’s vtable pointer.
3. Pushes `1` as the one stack argument.
4. Calls the first vtable slot.
5. Stops when the loaded next pointer equals the sentinel or is null.

The virtual call always uses `1`. This is consistent with the first vtable slot
being the deleting destructor at `0x005FC190`, whose flags argument honors only
bit zero.

After the loop, `0x005FC0C0` stores the inline sentinel’s address into both
sentinel links at `ConAIComponent +0x160` and `+0x164`, and clears the signed
count at `+0xF0`. These three writes happen even when the initial list pointer
already equals the sentinel.

The traversal path is `sentinel +0x6C`, then each node’s `+0x6C`, then back to
the sentinel. The sentinel’s other link at `+0x70` is therefore the
newest-to-older direction, while `+0x6C` is the oldest-to-newest direction.

### Second-list cleanup `0x005FC110`

This helper owns the second list, whose signed count is
`ConAIComponent +0x174`. It first tests that count. A zero count returns
immediately and leaves the two sentinel links unchanged. Any nonzero count,
positive or negative, selects the same traversal and reset path as
`0x005FC0C0`, using the second inline object as the sentinel and clearing
`+0x174`.

The asymmetric count test is significant. A negative count still visits the
same list as a positive count. Only zero is treated as the empty-list special
case.

### Base and derived object lifecycles

The following table summarizes the reconstructed lifecycles.

| Address | Kind | Argument count | Observable behavior |
|---|---|---:|---|
| `0x005FD640` | Base default constructor | 0 | Initialize three identifiers to `-1`, clear six floats and `+0x68`, install base vtable `0x00649804`, and terminate `+0x10` |
| `0x005FD6A0` | Base deleting destructor | 1 | Call `0x005FD7B0`, honor deleting-flag bit zero, and optionally free the object |
| `0x005FD6C0` | Base parameterized constructor | 10 | Store three identifiers, a text pointer, and six floats; clear `+0x68`; install base vtable `0x00649804` |
| `0x005FD730` | Base copy constructor | 1 | Copy the three identifiers, the NUL-terminated text, the six floats, and `+0x68`; install base vtable `0x00649804` |
| `0x005FD7B0` | Base scalar destructor | 0 | Install base vtable `0x00649804` |
| `0x005FC160` | Derived default constructor | 0 | Call `0x005FD640`, install derived vtable `0x006495A0`, and clear `+0x6C`, `+0x70`, `+0x74`, `+0x78`, and `+0x7C` |
| `0x005FC190` | Derived deleting destructor | 1 | Call `0x005FC250`, honor deleting-flag bit zero, and optionally free the object |
| `0x005FC1B0` | Derived parameterized constructor | 8 | Call `0x005FD6C0` with the first six floats, the identifier stored at `+0x04`, and the text pointer; fix the other two identifiers to `-1`; install derived vtable `0x006495A0`; clear the five derived fields |
| `0x005FC210` | Derived copy constructor | 1 | Call `0x005FD730`; clear `+0x6C` and `+0x70`; copy `+0x74`, `+0x78`, and `+0x7C`; install derived vtable `0x006495A0` |
| `0x005FC250` | Derived scalar destructor | 0 | Install derived vtable `0x006495A0`; clear `+0x6C` and `+0x70`; tail-transfer to `0x005FD7B0`, leaving base vtable `0x00649804` |

The retail source ordering has two consequences worth noting.

1. `0x005FC250` first installs the derived vtable, but the tail transfer to
   `0x005FD7B0` changes the final observed vtable to the base vtable.
2. The derived constructors overwrite only the five fields from `+0x6C`
   through `+0x7C` after calling a base constructor. They do not reinitialize
   the base identifiers, floats, or text buffer. Those fields are always
   established by `0x005FD640`, `0x005FD6C0`, or `0x005FD730`.

### Base-object and derived-object accessors

The remaining callables are direct field accessors and mutators.

| Address | Operation | Offset |
|---|---|---:|
| `0x005FD7C0` | Return `ConAIObject +0x10` | Text pointer |
| `0x005FD7D0` | Return float at `+0x50` | First float |
| `0x005FD7E0` | Return float at `+0x54` | Second float |
| `0x005FD7F0` | Return float at `+0x58` | Third float |
| `0x005FD800` | Return float at `+0x5C` | Fourth float |
| `0x005FD810` | Return float at `+0x60` | Fifth float |
| `0x005FD820` | Return float at `+0x64` | Sixth float |
| `0x005FD830` | Return integer at `+0x68` | Integer field |
| `0x005FD840` | Store argument at `+0x50` | First float |
| `0x005FC270` | Compare `+0x50` and `+0x54` | Two float fields |
| `0x005FC2A0` | Return `+0x7C` | Derived field |
| `0x005FC2B0` | Store argument at `+0x74` | Derived field |
| `0x005FC2C0` | Store argument at `+0x78` | Derived field |
| `0x005FC2D0` | Increment `+0x7C` | Derived field |
| `0x005FC2E0` | Decrement `+0x7C`, clamping a negative result to zero | Derived field |
| `0x005FC300` | Store argument at `+0x7C` | Derived field |

The equality helper `0x005FC270` performs two ordered float comparisons. It
returns true only when both compare equal. It does not compare any other field.

## Base range `0x005FD640 .. 0x005FD84F`

The 528-byte range contains 288 x86 instructions and SHA-256
`596078372C11DCA4D5AEE664F25E839A902DC1DE3E97EF402554695749A2D638`.

The base object occupies the first `0x70` bytes of `ConAIObject`. The retail
layout inferred from these callables is:

| Offset | Width | Meaning |
|---:|---:|---|
| `+0x00` | 4 | Vtable pointer |
| `+0x04` | 4 | Identifier one |
| `+0x08` | 4 | Identifier two |
| `+0x0C` | 4 | Identifier three |
| `+0x10` | 64 | NUL-terminated text buffer |
| `+0x50` | 4 | Float one |
| `+0x54` | 4 | Float two |
| `+0x58` | 4 | Float three |
| `+0x5C` | 4 | Float four |
| `+0x60` | 4 | Float five |
| `+0x64` | 4 | Float six |
| `+0x68` | 4 | Integer field |

The remaining derived fields at `+0x6C`, `+0x70`, `+0x74`, `+0x78`, and
`+0x7C` are not initialized by the base constructors. They belong to
`ConAIObject`, not to the base-object-only range.

The default constructor stores `-1` in all three identifier fields, clears all
six floats and the integer field, installs base vtable `0x00649804`, and stores
only the terminating byte at `+0x10`. It therefore leaves 63 of the 64 text
bytes unchanged.

The parameterized constructor receives ten arguments in this order:

1. Identifier one.
2. Identifier two.
3. Identifier three.
4. Text pointer.
5. Float one.
6. Float two.
7. Float three.
8. Float four.
9. Float five.
10. Float six.

It uses bounded-text helper `0x00614D60` with count `0x3F`, clears the integer
field at `+0x68`, and installs base vtable `0x00649804`. Because the count is
`0x3F`, the constructor copies and zero-pads 63 text bytes and leaves the final
text byte at `+0x4F` unchanged. This matches the behavior of the shared AI
embedded constructor at `0x005F6100`.

The copy constructor uses `strlen` semantics and copies only the source text
plus its terminating byte. It does not zero-pad the remaining text buffer. It
copies the three identifiers, all six floats, and the integer field, then
installs base vtable `0x00649804`.

`0x005FD7B0` is a scalar destructor that only installs the base vtable. The
deleting destructor at `0x005FD6A0` calls it and then tests only bit zero of
its one stack argument. If that bit is set, it passes the object to
free-memory helper `0x006137BE`; otherwise it leaves the object unchanged.
Every flag bit other than bit zero is ignored.

## Cross-slice relationships

The base and derived object ranges connect directly to the reconstructed
ConAI component and serialized constructor.

- `0x005FC0C0` and `0x005FC110` operate on the two inline objects at
  `ConAIComponent +0xF4` and `+0x178`.
- `0x005FC160` constructs those inline objects.
- The serialized constructor at `0x005FAEC0` allocates each list item through
  `0x006137B0`, constructs it through `0x005FC1B0`, and invokes the helper
  methods at `0x005FC2B0`, `0x005FC2C0`, `0x005FC300`, `0x004392D0`,
  `0x005CA680`, and `0x005FD870`.
- The list-cleanup helpers call the deleting destructor at `0x005FC190`
  indirectly through each object’s first vtable slot.
- The scalar destructor at `0x005FC250` tail-transfers to the base scalar
  destructor at `0x005FD7B0`.
- The parameterized derived constructor at `0x005FC1B0` calls the base
  parameterized constructor at `0x005FD6C0`.
- The copy constructor at `0x005FC210` calls the base copy constructor at
  `0x005FD730`.

These relationships remove the earlier ambiguity about the relationship between
the two helper ranges. They are parts of one reconstructed object family, not
two independent helper sets.

## Reconstruction and verification

The promoted production source is
[`src/pc/ai/conai_object_helpers_005fc0c0_005fc30f_005fd640_005fd84f.cpp`](../src/pc/ai/conai_object_helpers_005fc0c0_005fc30f_005fd640_005fd84f.cpp).
The expanded native behavior test is
[`src/pc/ai/pc_conai_object_helpers_test.cpp`](../src/pc/ai/pc_conai_object_helpers_test.cpp).
CMake registers this executable as
`aoe2_pc_conai_object_helpers_tests`, and the Windows build script runs it
alongside `aoe2_pc_ai_object_identity_tests`.

The new helper test checks:

- The exact `0x70`-byte base-object prefix and `0x80`-byte derived-object size.
- The three identifier fields.
- The 64-byte text buffer and the distinction between the default
  constructor’s single terminator, the parameterized constructor’s bounded
  63-byte zero-padding copy, and the copy constructor’s exact
  `strlen`-inclusive copy.
- The six float fields and the integer field at `+0x68`.
- The two deleting-destructor flag paths for both base and derived objects.
- The exact base, derived, and final-vtable states of the scalar destructors.
- The accessors for text, all six floats, and the integer field.
- The equality predicate’s ordered comparison of `+0x50` and `+0x54`.
- The derived fields at `+0x74`, `+0x78`, and `+0x7C`, including increment,
  decrement, and clamp-to-zero behavior.
- Three-node first and second lists, verifying the exact oldest-to-newest
  traversal order, the flags value of one, the sentinel-link reset, the
  zero-count special case in the second list, and the behavior for both lists.

An incremental MSVC x86 build linked the new production source and passed all
15 registered PC-native CTest executables plus both retail-data checks. The
clean build count after this slice is recorded in
[`PC_TARGET_ANALYSIS.md`](PC_TARGET_ANALYSIS.md).

## Limits

- `ConAIObject`, `ConAIComponent`, and all positional field names remain
  observational. The retail image provides no usable RTTI or exported C++
  symbol for this family.
- The exact higher-level meanings of the three identifier fields, the six float
  fields, the integer field at `+0x68`, and the three derived fields at
  `+0x74` through `+0x7C` remain unknown.
- The base parameterized constructor uses a bounded-text helper that copies
  exactly 63 bytes. It leaves the final text byte at `+0x4F` unchanged. This
  behavior is copied from the retail machine code.
- The base copy constructor trusts that its source text is NUL-terminated. It
  does not bound the copy length.
- The list cleanup helpers trust the linked-list invariants. They detect null
  and sentinel termination, but they do not protect against cycles.
- `0x005FC110` treats any nonzero count as nonempty, including a negative
  count. Zero is the only empty-list special case.
- Final linked-image placement and byte equivalence remain pending.
