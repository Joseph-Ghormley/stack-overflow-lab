# Technical Write-up — Buffer & Stack Overflow

> Student ID redacted for public posting. Buffer sizes below are the values
> produced by the assignment's personalization formulas.

## 1. Buffer size computations

**`buffer.c` — `SIZE`**
Formula: `10 + (last digit of student ID)` → **`SIZE = 18`**.

**`stack2.c` / `stack3.c` — `fx1`/`fx2`/`fx3`**
Formula: `(100 + last three digits of student ID) mod 200` → **`38`**.

## 2. Part 5.1 — `buffer.c` (strncmp bypass)

The check is `strncmp(buf1, buf2, SIZE) == 0`, which only compares the first
`SIZE` bytes.

- **(a) Longer than `SIZE`, non-identical, no crash:** give both inputs the
  same `SIZE`-length prefix and let them differ only *after* byte `SIZE`. The
  comparison passes because it never looks past the prefix.
- **(b) Shorter than `SIZE`, non-identical, no crash:** use an embedded NUL
  byte. `scanf("%s")` stops at whitespace, not at NUL, so a NUL can be stored
  mid-buffer; `strncmp` then treats it as end-of-string and compares only up to
  it. Inputs that match up to the first NUL compare equal.
- **(c) Comparison passes, then crashes:** overflow one of the small buffers
  with a long input. The comparison can still succeed on the prefix, but the
  overflow corrupts the stack and triggers `*** stack smashing detected ***`
  (the canary the surrounding toolchain still had enabled for `buffer.c`).

## 3. Part 5.2 — stack layout and manual corruption

Call chain: `main() → joseph() → ghormley() → vulnerable()`
(`foo`/`bar` renamed to first/last name per the assignment; `vulnerable()` is
the third function, returning `3`).

ASLR disabled for stable addresses:

```bash
sudo sysctl -w kernel.randomize_va_space=0
gcc -g -o stack2 -z execstack -fno-stack-protector stack2.c
```

Registers and addresses recorded in `gdb` with breakpoints at each function
(stack2 binary):

| Function   | %rbp           | %rsp           | buffer addr          | &n             |
|------------|----------------|----------------|----------------------|----------------|
| joseph     | 0x7fffffffdf80 | 0x7fffffffdf40 | 0x7fffffffdf50 (fx1) | 0x7fffffffdf7c |
| ghormley   | 0x7fffffffdf30 | 0x7fffffffdef0 | 0x7fffffffdf00 (fx2) | 0x7fffffffdf2c |
| vulnerable | 0x7fffffffdee0 | 0x7fffffffdea0 | 0x7fffffffdeb0 (fx3) | 0x7fffffffdedc |

**Manual corruption (5.2.2).** Stopped inside `vulnerable()` and copied
`joseph()`'s saved base pointer and return address directly into
`vulnerable()`'s own slots, rather than retyping hex (which caused a real
transcription error on the first attempt):

```gdb
set *(long*)0x7fffffffdee0 = *(long*)0x7fffffffdf80   # saved rbp
set *(long*)0x7fffffffdee8 = *(long*)0x7fffffffdf88   # return address
set var n = 1                                          # force correct return value
```

Result: `vulnerable()`'s `leave; ret` returned straight into `main()`, skipping
`ghormley()` and `joseph()`. Output `vulnerable` / `Returned properly` matches
the expected corrupted-execution behavior.

## 4. Part 5.2.3 — corruption from an external file

`stack3.c` reads `badfile` into `fx3` with `fread`, automating the manual step.
`genbadfile.c` writes an 80-byte file:

| Bytes | Purpose |
|-------|---------|
| 0–59  | `'A'` padding |
| 60–63 | integer `1` intended to override `n` before `return n;` |
| 64–71 | corrupted saved base pointer (copy of `joseph()`'s `%rbp`) |
| 72–79 | corrupted return address (into `main()`) |

`fclose(fd)` is omitted on purpose: after the overflow the `fd` handle may be
corrupted, so closing it is unsafe (matches the reference `stack3.c`).

## 5. Known limitations (honest assessment)

**The `n`-override offset is wrong.** The grader noted that `genbadfile.c` does
not correctly modify `vulnerable()`'s return value. The data above explains why:

- `genbadfile.c` writes the `n` override at **offset 60** from the start of the
  buffer.
- But the measured location of `n` relative to the buffer is
  `&n − &fx3 = 0x7fffffffdedc − 0x7fffffffdeb0 = 0x2c = 44` bytes (from the
  stack2 table above).

So the 4-byte override lands ~16 bytes past `n` and never changes it; `n` stays
`3`. **Fix:** re-measure `(&n − &fx3)` in `gdb` *against the `stack3` binary
specifically* — `stack3`'s `vulnerable()` has an extra `FILE *fd` local, which
can shift the layout again — and write the override at that measured offset
instead of the hardcoded 60. This is the same "offsets are binary-specific"
lesson that the rest of the lab demonstrates, applied to my own code.

**Standalone (non-`gdb`) run is partial.** `gdb`-derived addresses do not
transfer to standalone execution, because environment variables and `argv`
length change where the stack begins. The corruption *mechanism* was shown to
work standalone, but a fully reliable standalone return address was not
finalized. During that attempt, adding debug `printf`/`__builtin_*` calls
changed the functions' frame sizes and invalidated the measured offsets,
producing intermittent infinite loops (`joseph()` recursing until stack
exhaustion) until the debug lines were removed.

## 6. Lessons

- Memory-corruption bugs are concrete once you watch, byte by byte, which bytes
  decide control flow.
- Exploit offsets are tied to a specific compiled function; even a debug
  `printf` can move them.
- ASLR off is not "deterministic everywhere" — `gdb` vs shell, and even
  separate `gdb` sessions, differ. Real exploit development is fragile and
  environment-specific, which is exactly why canaries and ASLR raise the bar
  even when individually defeatable.
- Practical `gdb`: breakpoints across a call chain, inspecting registers and
  memory with `p` / `x`, and editing memory live with `set` — including copying
  memory directly instead of retyping hex.

## 7. References

- Course lecture material on buffer and stack overflow.
- *Computer Security: Principles and Practice*, Stallings & Brown — Ch. 10.
- *Computer Systems: A Programmer's Perspective*, Bryant & O'Hallaron.
- GNU Debugger (`gdb`) documentation.
- An AI assistant was used for `gdb` syntax help and debugging guidance,
  consistent with the course's AI-use policy (AI permitted for
  debugging/troubleshooting; the exercise itself done manually).
