# AI Memory Visualizer

## 1. Stack Example

### Function entry

The main function calls walk_stack(0, 3).

Each recursive invocation of walk_stack has its own automatic
variables and parameters, including depth, max_depth and marker.

The marker variable remains alive until its corresponding
walk_stack invocation returns.

### Recursive execution

At maximum recursion depth, the active call stack is:

```text
main()
  |
  +-- walk_stack(depth=0, marker=0)
       |
       +-- walk_stack(depth=1, marker=10)
            |
            +-- walk_stack(depth=2, marker=20)
                 |
                 +-- walk_stack(depth=3, marker=30)
```

Each invocation owns a separate marker object.

The observed addresses were:

| Depth | Marker value | Marker address |
|-------|--------------|----------------|
| 0 | 0 | 0x7ffd6c9b74c4 |
| 1 | 10 | 0x7ffd6c9b7494 |
| 2 | 20 | 0x7ffd6c9b7464 |
| 3 | 30 | 0x7ffd6c9b7434 |

These addresses demonstrate separate storage for the active
recursive invocations in this particular execution.

### Temporary dump_frame calls

Each call to dump_frame creates its own automatic objects:

- local_int
- local_buf[16]
- p_local
- Function parameters

At depth 0:

```text
Stack: dump_frame("enter", 0)

local_int = 100
Address: 0x7ffd6c9b7474

p_local -----------------> local_int

local_buf = ['A', '\0', ...]
Address: 0x7ffd6c9b7480
```

The remaining elements of local_buf are not initialized.

p_local contains the address of local_int. It does not own
a separate dynamically allocated integer.

When dump_frame returns, the lifetimes of its automatic
objects end. The surrounding walk_stack invocation remains active.

The dump_frame invocation has already returned before the
next recursive walk_stack call begins.

### Recursive unwinding

The recursive invocations return in this order:

```text
depth 3 -> depth 2 -> depth 1 -> depth 0 -> main
```

Each invocation calls dump_frame again before returning.

The enter and exit calls at the same depth reused the same
addresses in the observed execution.

However, these are distinct object lifetimes.

No explicit heap allocations are performed by this program.

## 2. Aliasing Example

### Initial state

main contains three automatic variables:

```text
Stack:
a = NULL
b = NULL
n = 5
```

### Heap allocation

At line 30, main calls make_numbers(n).

At line 12, make_numbers allocates storage for five integers.

The observed allocation size is 20 bytes.

The array is initialized at lines 16-17:

```text
Heap allocation:
[0] [11] [22] [33] [44]
```

The local pointer arr has automatic storage duration.

When make_numbers returns, arr's lifetime ends, but the
allocated heap object remains alive.

The returned pointer is stored in a.

### Pointer aliasing

At line 34:

```c
b = a;
```

Both pointers refer to the same heap allocation.

Observed normal execution:

```text
Stack                         Heap

a = 0x5a43048876b0 ------+
                          +--> [0, 11, 22, 33, 44]
b = 0x5a43048876b0 ------+
```

No array is copied by the assignment.

The program uses a as the pointer responsible for deallocation.
b is an alias and must not independently free the same allocation.

### Deallocation

At line 38:

```c
free(a);
```

The lifetime of the heap allocation ends.

```text
Stack                         Heap

a: dangling -----------+
                         +--> Deallocated storage
b: dangling -----------+
```

The pointer variables themselves remain alive until main returns.
However, neither can validly access the former allocation.

### Invalid accesses

Line 42 reads b[2] after deallocation.

Line 44 writes to b[3] after deallocation.

Line 45 reads b[3] after deallocation.

All three operations constitute use-after-free and undefined
behavior.

The normal execution printed -1001941505 when reading b[2].

This value is not reliable and does not establish what future
executions will produce.

The subsequent write and read printed 1234, but this does not
make the accesses valid.

## 3. Heap Example

The Person structure contains a pointer to a separately
allocated name and an integer age.

### Successful allocation

```text
Stack                Heap structures       Heap strings

alice -------------> Person
                     age = 30
                     name ----------------> "Alice\0"

bob ---------------> Person
                     age = 41
                     name ----------------> "Bob\0"
```

Four explicit allocations occur:

- Alice's Person structure.
- Alice's name: 6 bytes.
- Bob's Person structure.
- Bob's name: 4 bytes.

The string literals passed to person_new have static storage
duration. The allocated names are separate copies.

The local pointer p in person_new ceases to exist when the
function returns, but its heap allocations remain alive.

main receives responsibility for releasing both allocations
associated with each Person.

### Bob's deallocation

Line 66 frees bob->name.

Line 67 frees bob.

Both allocations are released.

### Alice's partial deallocation

Line 69 calls person_free_partial(alice).

Line 41 frees only the Person structure.

The separately allocated name is not released.

```text
alice ---> Deallocated Person

           Unreachable allocation:
           "Alice\0" (6 bytes)
```

The program loses access to the name allocation, resulting
in a memory leak.

## 4. AI Usage and Critical Review

AI was used to generate memory maps and propose explanations
of object lifetimes, pointer relationships and ownership.

An important limitation of an address-based memory map is
that it can suggest that objects remain alive when their
addresses appear again.

The observed enter and exit dump_frame calls reused the same
addresses. However, equal addresses do not establish continuous
object lifetime.

The corrected interpretation is that each dump_frame invocation
creates new automatic objects, whose lifetimes end when that
invocation returns.

Another misleading interpretation would be that freeing a
invalidates only a while b remains valid.

Both pointers refer to the same allocation. Deallocation ends
the lifetime of that allocation, regardless of which alias
was passed to free.

The memory maps therefore distinguish pointer-variable lifetime
from the lifetime of the referenced object.

These AI-assisted explanations must be independently reviewed
against the source code and observed execution.
