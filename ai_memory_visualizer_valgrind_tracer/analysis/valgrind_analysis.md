# Valgrind Analysis (Task 1)

Command to run: 
```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./<program>
```

## Summary

| # | Program | Valgrind message | Classification | Memory object | Source line |
| --- | --- | --- | --- | --- | --- |
| 1 | `heap_example` | 6 bytes in 1 block definitely lost | **Memory leak due to lost ownership** | `alice`'s name buffer (`"Alice"` + NUL) | allocated at `heap_example.c:21`, leaked by the free at line 69 |
| 2 | `aliasing_example` | Invalid read of size 4 | **Use-after-free (read)** | the freed `int[5]` block, `b[2]` | `aliasing_example.c:42` |
| 3 | `aliasing_example` | Invalid write of size 4 | **Use-after-free (write)** | the same block, `b[3]` | `aliasing_example.c:44` |
| 4 | `aliasing_example` | Invalid read of size 4 | **Use-after-free (read)** | the same block, `b[3]` | `aliasing_example.c:45` |
| 5 | `crash_example` | Invalid write of size 4, "Address 0x0 is not stack'd, malloc'd or (recently) free'd" | **NULL pointer dereference (write)** | no object (address 0 is never mapped) | `crash_example.c:32` |

**Uninitialized memory:** Memcheck reported no "conditional jump depends on uninitialised value" or "use of uninitialised value" in any program, so there is nothing to classify in that category. (`stack_example`'s `local_buf` has uninitialised bytes, but the program never reads them.)

---

## 1. `heap_example`: leak due to lost ownership

```
6 bytes in 1 blocks are definitely lost in loss record 1 of 1
   at malloc (vg_replace_malloc.c:446)
   by person_new (heap_example.c:21)
   by main (heap_example.c:51)
HEAP SUMMARY: total heap usage: 4 allocs, 3 frees, 42 bytes allocated
```

- **Type:** memory leak, "definitely lost". This means no pointer to the block remained at exit.
- **Object:** the name buffer `malloc(len + 1)` for `"Alice"`, at `0x4936090` in this Valgrind run (`alice` itself, the struct, was at `0x4936040`). That is 5 characters + NUL = 6 bytes. The call chain `person_new → main:51` identifies it as `alice`'s, not `bob`'s.
- **Lifetime violation:** the block's lifetime should have ended with `alice`'s. `person_free_partial` (line 41) frees only the struct. The only pointer to the name buffer was the field `alice->name` inside the struct. Once the struct was freed, that last pointer ceased to exist. The buffer was still allocated but unreachable.
- **Why it is not "indirectly lost":** the struct itself was freed, so Valgrind has no live block holding the pointer. The buffer is the root of its own loss.
- **Counts check out:** 4 `malloc` (2 structs, 2 names) − 3 `free` (`bob->name`, `bob`, `alice`) = 1 block left. The 42 bytes are 2×16 (structs, 8-byte pointer + 4-byte int + 4 padding) + 6 + 4.
- **Correct pattern (not required):** free `p->name` before `p`.

## 2 to 4. `aliasing_example`: use-after-free through an alias

Every report has the same shape:

```
Invalid read of size 4  at main (aliasing_example.c:42)
 Address 0x4936048 is 8 bytes inside a block of size 20 free'd
   at free (...)  by main (aliasing_example.c:38)
 Block was alloc'd at
   at malloc (...) by make_numbers (aliasing_example.c:12) by main (aliasing_example.c:30)
```

| Report | Access | Address reported | Offset in block | Index |
| --- | --- | --- | --- | --- |
| line 42 | read `b[2]` | `0x4936048` | +8 | 2 (8 ÷ 4) |
| line 44 | write `b[3] = 1234` | `0x493604c` | +12 | 3 |
| line 45 | read `b[3]` | `0x493604c` | +12 | 3 |
(block start = `0x4936040`, size 20 bytes, so it spans `0x4936040` to `0x4936053`)

- **Type:** use-after-free. Reads (lines 42, 45) and a write (line 44).
- **Object:** one 20-byte heap block (`int[5]`), allocated at line 12 inside `make_numbers`, called from line 30, and freed at line 38 via `free(a)`.
- **Lifetime violation:** the block's lifetime ended at line 38. `b = a` (line 34) made `b` an alias of the same block, so `free(a)` also invalidated `b`. The program kept using `b` afterwards. The pointer variable `b` outlived the object it pointed to (a dangling pointer).
- **The line 40 `printf` of `b` is not reported.** Printing the pointer *value* does not touch the freed memory, so it is legal. Only dereferences (`b[i]`) are errors.
- **Not a leak:** 1 alloc and 1 free, so "All heap blocks were freed". The block was freed too *early*, not forgotten.
- **Write is the most dangerous:** line 44 can corrupt allocator metadata or another object that has since been given the same memory.
- **Native vs Valgrind:** natively on macOS `b[2]` printed `2043`. Under Valgrind it printed `22`. Same bug, different symptom, since reading freed memory is undefined behaviour. Valgrind finds it regardless of what the value is.

## 5. `crash_example`: NULL dereference

```
Invalid write of size 4  at main (crash_example.c:32)
 Address 0x0 is not stack'd, malloc'd or (recently) free'd
Process terminating with default action of signal 11 (SIGSEGV)
 Access not within mapped region at address 0x0
```

- **Type:** invalid write through a NULL pointer. The program then received SIGSEGV.
- **Object:** none. Address 0 belongs to no allocation, which is why Valgrind says it is not stack, malloc'd or freed. The heap summary shows "0 allocs": `allocate_numbers(0)` returned NULL without calling `malloc`.
- **Cause:** `n = 0` leads to `return NULL`, and line 32 writes `nums[0] = 42` with no NULL check. See `crash_report.md` for the full chain.

---

## AI explanation review

**How this section was produced.** Statement below are what AI generate when asked to interpret this Valgrind output. 

### Example 1: identity wrong block for the leak (incorrect)

AI output: *"The leak in `heap_example` is `alice` itself. The `Person` struct was never freed."*

**Why it is wrong:** the struct is freed. `person_free_partial(alice)` runs at line 69 and calls `free(p)` at line 41. Valgrind's allocation stack ends at `heap_example.c:21`, which is the `malloc(len + 1)` for the **name** (`0x4936090`), not the `malloc(sizeof(Person))` at line 14. We can also verify when looking at the size of the variable and struct: 6 bytes is `"Alice"` plus NUL, while a `Person` is 16 bytes.

**How to verified:** (1) the line number in the report (21 vs 14), (2) the byte count (6 vs 16), (3) counting `malloc` and `free` calls in the code (4 vs 3).

### Example 2: a leak is claimed where there is none (incorrect)

AI ouput: *"`aliasing_example` leaks memory and also uses it illegally."*

**Why it is wrong:** Valgrind reports `All heap blocks were freed -- no leaks are possible` (1 alloc, 1 free). The problem is the opposite of a leak: the block at `0x4936040` was freed too early, then used.

### Example 3: reading a pointer is mistaken for dereferencing it (incorrect)

AI output: *"Line 40 is also an invalid read."*

**Why it is wrong:** line 40 prints the pointer *value* `b` (`0x4936040`). It never reads the block, so it is legal. Valgrind reports only lines 42, 44 and 45, where `b[i]` is dereferenced.