# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

A small lab bundle of four standalone C programs in `programs/`, each demonstrating one memory behavior to be analyzed with Valgrind. There is no shared code and no test suite; each `.c` file builds into its own binary. `analysis/` is an empty placeholder (`.gitkeep`) for write-ups and traces.

| Program | Demonstrates |
| --- | --- |
| `stack_example` | stack frames, local addresses across recursive calls |
| `heap_example` | `malloc`/`free` of a struct with a heap-allocated field |
| `aliasing_example` | pointer aliasing and a **deliberate use-after-free** (Valgrind should report it) |
| `crash_example` | **deliberate** NULL dereference (segfault) |

The bugs in `aliasing_example` and `crash_example` are intentional. Don't "fix" them unless asked.

## Build and run

```bash
cd programs
make              # builds all four; make clean / make re also work
make heap_example # build a single program
./heap_example
```

Flags are `-Wall -Wextra -Werror -pedantic -std=gnu89 -g`. Because of `-Werror` and C89, new code needs declarations at the top of blocks, no `//` comments in strict style, and no unused variables.

Notes:
- `make clean` removes only the four named binaries. The stray `programs/a.out` is not covered by it.
- `crash_example` is expected to exit with a segfault.
- valgrind does not run on macOS. Use the `Dockerfile` in the parent `~/Desktop/hbtn/` directory (alpine with gcc and valgrind), then run `valgrind --leak-check=full ./heap_example` inside the container.

## Workspace conventions

The parent `~/Desktop/hbtn/CLAUDE.md` applies here, including its **Learning Mode** (act as a tutor: give hints rather than full solutions unless I explicitly ask for the answer).

## Project AI Memory Visualizer + Valgrind Tracer

### Task 0. AI Memory Visualizer

#### Instructions
1. Navigate to the programs/ directory and identify the programs intended for analysis in this task.
2. For each program:
- Compile it using the provided Makefile.
- Run it normally (without Valgrind).
- Identify key execution points where memory state changes, such as:
3. Function entry and exit
- Recursive calls
- Heap allocation and deallocation
- Pointer assignments and reassignments
- Use an AI tool to generate step-by-step memory maps that describe:
4. Stack frames and local variables
- Heap allocations
- Pointer values and aliases
- Object lifetimes
5. Review the AI-generated explanations carefully and do not assume they are correct.
6. Manually correct any inaccuracies, missing details, or incorrect assumptions.
7. Write the final, corrected analysis in analysis/memory_maps.md.

#### Expected Outcome
Your memory_maps.md file must:
- Clearly distinguish stack memory from heap memory.
- Explicitly describe variable lifetimes.
- Track pointer aliasing accurately.
- Include at least one documented example where:
- The AI explanation was incorrect, incomplete, or misleading.
- You explain why it was wrong and how you corrected it.
- Vague descriptions such as “the pointer points somewhere invalid” are not acceptable.

### Task 1. Valgrind & AI Memory Tracer

#### Instructions
1. Run Valgrind on the relevant programs using appropriate flags.
2. Capture all reported issues, including:
    - Memory leaks
    - Invalid reads or writes
    - Use of uninitialized memory
3. For each reported issue:
    - Identify the type of error.
    - Identify which memory object is involved.
    - Explain the lifetime violation or misuse that caused it.
4. Use AI tools to help interpret Valgrind output only as a starting point.
5. Independently verify all AI explanations against:
    - Your code
    - Your memory maps from Task 1
6. Document your analysis in analysis/valgrind_analysis.md.
You are not required to fix the code unless explicitly stated. Analysis is the priority.

#### Expected Outcome
Your valgrind_analysis.md must:
- Correctly classify each Valgrind warning.
- Map each warning to a specific memory misuse.
- Use precise terminology (e.g., “use-after-free”, “leak due to lost ownership”).
- Include at least one instance where:
    - An AI explanation was partially or fully incorrect.
    - You explain why it is incorrect.
Copying Valgrind output without explanation is insufficient.

### Task 2. AI Assisted Crash Report

#### Instructions
1. Run the crashing program and confirm the segmentation fault.
2. Without modifying the code:
    - Identify the invalid memory access that caused the crash.
    - Determine whether it involves stack memory, heap memory, or both.
3. Use an AI tool to propose:
    - Possible causes
    - Possible fixes
4. Critically evaluate those suggestions:
    - Which explanations are correct?
    - Which are speculative or incorrect?
5. Write a structured crash report in analysis/crash_report.md that includes:
    - Description of the crash
    - Root cause analysis
    - Explanation of why the memory access is invalid
    - (Optional) Suggested fix, clearly labeled as such
Do not write “the program crashes because of a segmentation fault.” That is circular and meaningless.

#### Expected Outcome
Your crash_report.md must:
- Clearly identify the root cause of the crash.
- Explain the full causal chain from code to invalid memory access.
- Correctly identify the category of undefined behavior involved.
- Explicitly critique AI-provided explanations.
If your explanation depends on running the program again, it is incomplete.

