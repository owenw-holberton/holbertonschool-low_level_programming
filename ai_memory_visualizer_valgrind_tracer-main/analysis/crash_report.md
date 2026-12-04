# Crash Report: `crash_example` (Task 2)

## 1. Description
`crash_example` prints its banner and then terminates with SIGSEGV (shell exit status 139 = 128 + 11), and the `nums[0]=` line is never reached. 

Note: the `printf` output may not appear when stdout is not a terminal. Output is buffered and lost when the process is killed by the signal, so when the output was captured by a script, nothing was printed at all. The crash location should therefore come from the source and Valgrind, not from the last printed line.

## 2. The invalid memory access
Line 32, `crash_example.c`:

```c
nums = allocate_numbers(n);   /* line 30 */
nums[0] = 42;                 /* line 32: write of 4 bytes to address 0x0 */
```

Valgrind: `Invalid write of size 4 at main (crash_example.c:32)`, `Address 0x0 is not stack'd, malloc'd or (recently) free'd`, `Access not within mapped region at address 0x0`.

## 3. Root cause (causal chain)
1. `main` sets `n = 0` (line 25).
2. `allocate_numbers(0)` hits `if (n <= 0) return NULL;`, so it returns **NULL** before any `malloc`. Valgrind confirms this: 0 allocations.
3. `nums` in `main` is therefore the NULL pointer (value 0).
4. `main` never checks the result. It runs `nums[0] = 42`, which is `*(nums + 0) = 42`, a 4-byte store to address 0.
5. Address 0 belongs to no stack frame, no heap block and no mapped page. The OS deliberately leaves the first page unmapped to catch this mistake. The MMU raises a fault and the kernel delivers SIGSEGV.

**Root cause:** the failure value (NULL) from `allocate_numbers` was never checked before use. The function treats `n <= 0` as an error and signals it with NULL, but the caller ignores that signal and the program's own input (`n = 0`) triggers the error path.

## 4. Why the access is invalid
- It is a dereference of a pointer that does not point to any object, with no lifetime or storage at all.
- **Memory region:** neither stack nor heap. `nums` itself is a stack variable (valid, holds 0). The *target* of the pointer does not exist. No `malloc` ever happened, so heap memory is not involved either.
- **Category of undefined behaviour:** **NULL pointer dereference** (an invalid-pointer access). It is not a buffer overflow (no array bounds were exceeded) and not a use-after-free (nothing was ever allocated or freed).
- The C standard says dereferencing NULL is undefined behaviour. The segfault is what typical hardware and operating systems do with it, and it is not guaranteed. The same bug on a system that maps page 0 could silently corrupt memory.

## 5. Suggested fix (optional, not applied)
In `main`, check `if (!nums) { ... return 1; }` before using it. A separate decision is whether `n = 0` should be an error or should be allowed (for instance by always allocating at least one element).

## 6. Critique of AI-provided explanations

**How this section was produced.** Below are claims by AI explaining how the program crashes, some explanation are partially true or completely wrong

### Possible causes proposed

| AI statement | Verdict | Reason |
| --- | --- | --- |
| "`nums` is NULL, so `nums[0] = 42` dereferences NULL." | **Correct** | Matches the source and Valgrind (`Address 0x0`). |
| "The program has a buffer overflow because the array is too small." | **Incorrect** | There is no buffer. `n = 0` means `malloc` is never called (0 allocs), so there is nothing to overflow. |
| "`malloc` failed and returned NULL." | **Incorrect** | The NULL comes from the `if (n <= 0) return NULL;` early return, not from an allocation failure. |
| "It is a use-after-free." | **Incorrect** | Nothing was allocated, so nothing was freed. |
| "It crashes because of a segmentation fault." | **Circular** | A segfault is just the indicator. The real cause is the unchecked NULL return. |
| "Stack corruption or a stack overflow." | **Incorrect** | `nums` lives in a valid stack slot and holds `0x0`. The faulting address `0x0` is not near the stack. Valgrind's stack-overflow hint is generic, and the main stack is nowhere near its 8 MiB limit. |

### Possible fixes proposed

| AI statement | Verdict | Reason |
| --- | --- | --- |
| "Check `nums` for NULL before using it." | **Correct** | Handles the actual failure. The check belongs in the caller (`main`), at the point where the return value is used. |
| "Change `n` to a positive value." | **Speculative** | Makes this run pass but leaves the missing check for any other caller that passes `n <= 0`. |
| "Initialise `nums` to a valid address." | **Incorrect** | `nums` is overwritten by the call on line 30 anyway, and an invented address would not point to owned memory. |
| "Add `free(nums)` before the write." | **Incorrect** | `free(NULL)` is harmless, and it does not make a store through NULL valid. |
