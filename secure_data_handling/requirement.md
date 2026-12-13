## Introduction and Context
Many real-world security vulnerabilities do not come from obvious buffer overflows, but from incorrect handling of dynamically allocated data inside data structures.

Common problems include:
* memory that is freed while still referenced,
* memory that is never freed,
* ownership rules that are unclear or inconsistent,
* cleanup code that works only in the “happy path”.

In this lab, you will work with a small C codebase that implements an in-memory data store using dynamic data structures. The program appears to work correctly, but it contains security-relevant memory management flaws.

Your task is to identify and fix these issues by correcting how memory ownership, lifetime, and cleanup are handled.

The final result must be a secure, memory-safe implementation.

## Requirements and Constraints

### General Rules
* You must not change the public API (function names, signatures).
* You must not change the CLI behavior.
* Your fixes must be done in:
    * session.c
    * store.c
* You may update headers only if strictly necessary for correctness.

### Build Requirements
Your code must compile cleanly with:

gcc -std=gnu89 -Wall -Wextra -Werror -pedantic

Compilation warnings are treated as errors.

### Functional Requirements
After your fixes:

* All existing CLI commands must continue to work as expected.
* The program must behave correctly under:
    * normal usage,
    * repeated insertions and deletions,
    * clearing the store,
    * program exit.

### Memory Safety Requirements
Your final implementation must satisfy all of the following:

* No memory leaks.
* No use-after-free.
* No double free.
* No lost pointers.
* All dynamically allocated memory must have a clear owner.
* All owned memory must be freed exactly once.
These properties will be validated automatically using dynamic analysis tools.

### Final Deliverable
Your submission must include only the corrected source code.

No written report or explanation is required.

Your grade depends entirely on whether your code:
* compiles correctly,
* behaves correctly,
* and is memory-safe under dynamic analysis.

