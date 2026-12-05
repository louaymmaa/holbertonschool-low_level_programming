# Valgrind and AI Memory Tracer

## 1. Methodology

The programs were compiled using:

```text
-Wall -Wextra -Werror -pedantic -std=gnu89 -g
```

Valgrind version: 3.18.1

Commands executed:

```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./heap_example

valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./aliasing_example
```

The original source code was not modified.

## 2. Heap Example

### Observed results

```text
HEAP SUMMARY:
    in use at exit: 6 bytes in 1 blocks
  total heap usage: 5 allocs, 4 frees, 1,066 bytes allocated

6 bytes in 1 blocks are definitely lost

LEAK SUMMARY:
   definitely lost: 6 bytes in 1 blocks
   indirectly lost: 0 bytes in 0 blocks
     possibly lost: 0 bytes in 0 blocks
   still reachable: 0 bytes in 0 blocks
        suppressed: 0 bytes in 0 blocks

ERROR SUMMARY: 1 errors from 1 contexts
```

### Classification

Memory leak due to lost ownership.

Valgrind classifies the allocation as definitely lost because
no usable pointer to the allocated block remains at program exit.

### Allocation origin

Valgrind identifies:

- heap_example.c:21, inside person_new.
- heap_example.c:51, inside main.

Line 21 allocates memory for the copied name.

Line 51 creates Alice.

Alice's name requires six bytes:

```text
A l i c e \0
```

### Root cause

At line 69, main calls person_free_partial(alice).

At line 41, person_free_partial releases only the Person
structure.

The structure contains the pointer to Alice's separately
allocated name.

Releasing the structure does not recursively release allocations
referenced by its members.

Consequently, the six-byte name allocation remains allocated
while the program loses access to it.

Bob's name and structure are correctly released at lines 66-67.

The source contains four explicit successful allocations.
Valgrind reports five total allocations because its process-wide
accounting also includes library-managed allocations.

## 3. Aliasing Example

### Observed results

```text
Invalid read of size 4
    main (aliasing_example.c:42)

Invalid write of size 4
    main (aliasing_example.c:44)

Invalid read of size 4
    main (aliasing_example.c:45)

HEAP SUMMARY:
    in use at exit: 0 bytes in 0 blocks
  total heap usage: 2 allocs, 2 frees, 1,044 bytes allocated

All heap blocks were freed -- no leaks are possible

ERROR SUMMARY: 3 errors from 3 contexts
```

### Allocation and deallocation history

The array was allocated at line 12 in make_numbers.

The function was called from line 30 in main.

The allocation contained five integers and occupied 20 bytes
in the observed environment.

Valgrind reported the allocation's starting address as:

```text
0x4a8d480
```

At line 34, b receives the same pointer value as a.

At line 38, free(a) ends the lifetime of the allocation.

### Error 1: Invalid read at line 42

```c
printf("  reading b[2]=%d\n", b[2]);
```

Valgrind reports:

```text
Invalid read of size 4
Address 0x4a8d488 is 8 bytes inside a block of size 20 free'd
```

The index is 2 and sizeof(int) is 4 in this environment.

The byte offset is therefore 2 * 4 = 8.

Although the offset was within the original allocation,
the allocation no longer exists as a live object.

Classification: use-after-free read.

### Error 2: Invalid write at line 44

```c
b[3] = 1234;
```

Valgrind reports:

```text
Invalid write of size 4
Address 0x4a8d48c is 12 bytes inside a block of size 20 free'd
```

The byte offset is 3 * 4 = 12.

The program attempts to modify storage after its allocated
object lifetime has ended.

Classification: use-after-free write.

### Error 3: Invalid read at line 45

```c
printf("  wrote b[3]=%d\n", b[3]);
```

Valgrind reports another invalid read of size 4 at the same
12-byte offset.

The previous invalid write does not restore the allocation
or make the subsequent read valid.

Classification: use-after-free read.

### Leak and initialization analysis

Valgrind reports zero bytes remaining allocated at exit.

Therefore, no memory leak was reported for this execution.

However, the absence of leaks does not establish memory safety.

No uninitialized-memory errors were reported in either
of the two recorded Valgrind executions.

## 4. Normal Execution vs Valgrind

During normal execution, the invalid read of b[2] printed:

```text
-1001941505
```

During Valgrind execution, it printed:

```text
22
```

The different values are consistent with undefined behavior.

Valgrind changes the execution environment and allocation
handling. The original contents may remain observable even
after the allocation has been freed.

Neither result makes the access valid.

## 5. AI Usage and Critical Review

AI was used to classify the diagnostics and connect them
to the allocation, aliasing and deallocation history.

A misleading interpretation would be that the invalid reads
and writes are caused by array indices exceeding the original
array bounds.

The Valgrind evidence contradicts this interpretation:

- The original allocation was 20 bytes.
- The reported offsets were 8 and 12 bytes.
- Both accesses were inside the original allocation's bounds.
- Valgrind explicitly identifies the block as freed.

The corrected classification is use-after-free, not an
out-of-bounds array access.

Another misleading interpretation would be that zero leaked
bytes means the program is memory-safe.

The aliasing example has zero leaks but three reported
invalid memory accesses.

Leak detection and access-validity checking identify different
categories of memory misuse.

The AI-assisted interpretation must be independently verified
against the source code and recorded Valgrind diagnostics.
