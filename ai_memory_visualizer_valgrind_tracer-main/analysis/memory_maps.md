# Memory Maps (Task 0)

Programs analysed: `stack_example`, `heap_example`, `aliasing_example` (`crash_example` is covered in `crash_report.md`).

## 1. `stack_example` (recursion and stack frames)

`main` calls `walk_stack(0, 3)`, each `walk_stack(d)` calls `dump_frame("enter", d)` recursively then calls `dump_frame("exit", d)`. No heap memory is used.

### Frame contents

| Function | Variable | Lifetime |
| --- | --- | --- |
| `walk_stack(d)` | `depth`, `max_depth`, `marker = depth*10` | from entry to return of that call |
| `dump_frame(label, d)` | `local_int = 100+d`, `local_buf[16]`, `p_local = &local_int` | only during that one call |

### Step-by-step (STACK only; lower address = newer frame)

| Step | Event | Stack (newest at top) |
| --- | --- | --- |
| 1 | `main` calls `walk_stack(0,3)` | `walk_stack#0` (`marker`=0 at `0x16d656cb4`) |
| 2 | `dump_frame("enter",0)` | `dump_frame` (`local_int`=100 at `0x16d656c58`, `p_local`=`0x16d656c58`), `walk_stack#0` |
| 3 | `dump_frame` returns | its frame is gone. `local_int` and `local_buf` no longer exist |
| 4 | `walk_stack(1,3)` called | `walk_stack#1` (`marker`=10 at `0x16d656c74`), `walk_stack#0` |
| 5 | same for depth 2 (`marker`=20 at `0x16d656c34`) and depth 3 (`marker`=30 at `0x16d656bf4`) | four `walk_stack` frames stacked |
| 6 | depth 3 is not `< 3`, so recursion stops. `dump_frame("exit",3)` runs | a new `dump_frame` frame appears at the same depth, so `local_int` is again at `0x16d656b98` (its enter-phase address for depth 3) |
| 7 | `walk_stack#3` returns, then #2, #1, #0 | frames are popped in the reverse order they were pushed |

### Observation
- The `marker` addresses are `0x16d656cb4` → `0x16d656c74` → `0x16d656c34` → `0x16d656bf4`. Each deeper call is **0x40 (64) bytes lower**, showing the stack **grows downward**.
- The `local_int` addresses in `dump_frame` follow the same pattern: `0x16d656c58` (depth 0), `0x16d656c18` (1), `0x16d656bd8` (2), `0x16d656b98` (3).
- Each recursion level has its **own** `marker`. They are four separate variables that share a name. They are not one variable.
- `p_local` equals `&local_int` at every depth. It is a pointer to a variable in the *same* frame, so it is valid exactly as long as that frame lives.
- The exit-phase `dump_frame("exit", d)` prints the same `local_int` address as the enter-phase one for the same `d`. That is not because the old variable survived. The new `dump_frame` frame was simply placed at the same depth. The *value* is recomputed (`100 + d`).
- `local_buf` holds `'A'+d` followed by `'\0'`. Bytes 2 to 15 are never written, so they are **indeterminate** (uninitialised). The program never reads them, so no bug results.

---

## 2. `heap_example` (allocation, ownership and a leak)

`Person` is `{ char *name; int age; }`, hence it is 16 bytes (8-byte pointer, 4-byte int, 4 bytes of padding).

### Variables

| Variable | Where | Lifetime |
| --- | --- | --- |
| `alice`, `bob` (pointers in `main`) | STACK | until `main` returns |
| `*alice`, `*bob` (16-byte `Person` structs) | HEAP | `malloc` in `person_new` until `free` |
| `alice->name` (6 bytes), `bob->name` (4 bytes) | HEAP | `malloc` in `person_new` until `free` |
| `p`, `i`, `len` inside `person_new` | STACK | only until `person_new` returns |

### Block addresses (from the native macOS run)

| Block | What it is | Address |
| --- | --- | --- |
| A | `*alice`, the `Person` struct (16 bytes) | `0x600000a68030` |
| B | `alice->name`, `"Alice"` (6 bytes) | `0x600000a68040` |
| C | `*bob`, the `Person` struct (16 bytes) | `0x600000a68050` |
| D | `bob->name`, `"Bob"` (4 bytes) | `0x600000a68060` |

(Under Valgrind in Docker the same blocks sit at different addresses, e.g. `alice` = `0x4936040` and `alice->name` = `0x4936090`. Only the structure matters.)

### Step-by-step

| Step | Line | Event | Stack | Heap |
| --- | --- | --- | --- | --- |
| 1 | 46-47 | `alice = NULL; bob = NULL` | `alice`=NULL, `bob`=NULL | empty |
| 2 | 51 (inside `person_new`, line 14) | `malloc(sizeof(Person))` | `p` → block A | **A** (16 B, struct) |
| 3 | 21 | `malloc(len+1)` with `len`=5, so 6 bytes | `p` → A | A, **B** (6 B, `"Alice"`) and `A.name` → B |
| 4 | 51 | return `p`, so `alice` = A | `alice` → A. The `person_new` frame (`p`, `i`, `len`) is gone | A, B (the heap blocks outlive the function) |
| 5 | 52 | `bob = person_new("Bob",41)` | `bob` → C | A, B, **C** (struct), **D** (4 B, `"Bob"`) |
| 6 | 66 | `free(bob->name)` | `bob` → C | A, B, C, ~~D~~ freed |
| 7 | 67 | `free(bob)` | `bob` → C (**dangling**, never used again) | A, B, ~~C~~, ~~D~~ |
| 8 | 69 | `person_free_partial(alice)` then `free(p)` (A) | `alice` → A (**dangling**) | ~~A~~, **B still allocated** |
| 9 | 71 | `main` returns | all stack variables are gone | **B (6 bytes) is still allocated, and nothing points to it** |

### Ownership and the leak
- Each `Person` owns **two** heap blocks: the struct and its `name` buffer. Freeing a `Person` correctly needs **two** `free` calls, and the name must be freed *before* the struct (once the struct is freed, `->name` can't be read safely).
- `bob` is freed correctly (lines 66-67). `alice` goes through `person_free_partial`, which frees only the struct (line 41).
- After step 8, the only pointer to B was `A.name`, which lived inside A, and A has just been freed. **Block B is unreachable. The program lost ownership of it.** This is a leak of exactly 6 bytes (`"Alice"` = 5 characters + `'\0'`).
- Allocation count: 4 `malloc` calls and 3 `free` calls, so one block is left.

---

## 3. `aliasing_example` (two names for one block, then use-after-free)

### Variables

| Variable | Where | Lifetime |
| --- | --- | --- |
| `a`, `b`, `n` in `main` | STACK | until `main` returns |
| `arr`, `i` in `make_numbers` | STACK | until `make_numbers` returns |
| the `int[5]` array (20 bytes, values 0, 11, 22, 33, 44) | HEAP | `malloc` at line 12 until `free(a)` at line 38 |

### Block address

Block X is at `0x6000005091e0` in the native macOS run (and at `0x4936040` under Valgrind in Docker). `a` and `b` both hold that value.

### Step-by-step

| Step | Line | Event | Stack | Heap |
| --- | --- | --- | --- | --- |
| 1 | 30 | `a = make_numbers(5)` | inside the call `arr` → X, then returns | **X** = `{0,11,22,33,44}` |
| 2 | 30 | return | `a` → X. The `make_numbers` frame (`arr`, `i`) is gone | X (still alive) |
| 3 | 34 | `b = a` | `a` → X, `b` → X (**alias**: same address, one block) | X |
| 4 | 36 | print | `a == b`, and `a[2]` and `b[2]` are both 22 | X |
| 5 | 38 | `free(a)` | `a` → X (**dangling**), `b` → X (**dangling**) | ~~X~~ freed |
| 6 | 40 | print `b` | `b` still holds the old address. Its value didn't change | X is freed |
| 7 | 42 | `b[2]` read | **use-after-free (read)** | X is freed |
| 8 | 44 | `b[3] = 1234` | **use-after-free (write)** | X is freed |
| 9 | 45 | `b[3]` read | **use-after-free (read)** | X is freed |

### Aliasing rules shown here
- `free(a)` frees **the block**, not the variable `a`. It does not set `a` to NULL and it does not touch `b`. Both pointers keep their old address.
- **Freeing through one alias invalidates every alias.** `b` was never passed to `free`, but it became dangling at line 38.
- The block's lifetime ended at line 38. The variable `b`'s lifetime continues until `main` returns. This mismatch is the bug.

### Native result differs from the logical one
On macOS the read at line 42 printed `2043`, not `22`. After `free`, the allocator reused the first bytes of the block for its own bookkeeping. Under Valgrind the same read printed `22`, because Valgrind keeps freed blocks untouched so it can report them. The program has the same undefined behaviour in both cases, but the symptom depends on the allocator. The bug can look harmless and still be a bug.

---

## 4. Review of AI-generated explanations

**How this section was produced.** Statements below are claim that AI tool makes when asked for memory maps of these programs.

### Example 1: dangling pointer after `free` (misleading)

AI output: *"After `free(a)`, `b` becomes NULL or invalid, so `b[2]` will fail or return garbage."*

**Why it is wrong or misleading:**
- `free(a)` gives the block back to the allocator. It does not change any pointer variable. The program prints `b` at line 40 and it is still `0x6000005091e0` (native run), identical to `a`. Neither is set to NULL.
- "Will fail" is false: the program does not crash. "Return garbage" is only sometimes true. Native macOS printed `b[2]=2043`, but under Valgrind `b[2]` was still `22`.
- The real situation is undefined behaviour whose symptom depends on the allocator, so the same bug can look harmless.

**Corrected statement:** `a` and `b` are two dangling pointers that still hold the old address. The block X at that address belongs to the allocator, and reading or writing it is a use-after-free.

### Example 2: which block leaks (incorrect)

AI output: *"`heap_example` leaks `alice` because the struct is never freed."*

**Why it is wrong:** 
The struct *is* freed, because `person_free_partial(alice)` calls `free(p)` at line 41. The leaked block is `alice->name` (block B, `0x600000a68040`), 6 bytes. Valgrind agrees: the allocation stack ends at `heap_example.c:21` (the name `malloc`), not line 14 (the struct `malloc`), and the size is 6, not 16.

### Example 3: stack frames (incomplete)

AI output: *"The `local_int` address printed in the exit phase is the same as in the enter phase because the variable is still alive."*

**Why it is wrong:** 
The enter-phase `dump_frame` frame was destroyed when that call returned. The exit-phase call builds a new frame in the same stack slot, since the stack depth is the same, and the value is recomputed (`100 + depth`). Same address, different variable instance.