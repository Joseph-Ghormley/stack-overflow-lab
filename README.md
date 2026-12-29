# Stack Buffer Overflow & Return-Address Hijacking (x86-64)

A hands-on systems-security lab exploring how buffer overflows corrupt the
call stack and redirect a program's control flow — and why modern defenses
(stack canaries, ASLR, NX) exist. Built and analyzed on x86-64 Linux with
`gcc` and `gdb`.

> **Context:** completed as coursework for an undergraduate computer-security
> course. The target programs are small, deliberately vulnerable toy programs
> that I wrote and compiled *with protections turned off on purpose*. Nothing
> here targets real software or real systems.

---

## 🎥 Walkthrough video

_A short screen recording walking through the exploit — coming soon._

<!--
  TO ADD THE VIDEO LATER (on github.com, no git needed):
  1. Open this README in the browser and click the pencil (Edit) icon.
  2. Drag your .mp4 straight into the editor here — GitHub uploads it and
     embeds a player automatically. Then Commit.
  OR link a YouTube video with a clickable thumbnail:
  [![Watch the walkthrough](assets/video-thumbnail.png)](https://youtu.be/YOUR_VIDEO_ID)
-->

---

## How the attack works

Overflowing the small `fx3[38]` buffer writes past its end, over the saved base
pointer and the function's return address. When the function executes `ret`, the
CPU jumps to the address now sitting in that slot:

![Buffer overflow overwriting the saved return address](assets/stack-smash.svg)

The result is a hijacked return: `vulnerable()` returns directly into `main()`,
skipping the two functions that actually called it.

![Control-flow hijack skipping two stack frames](assets/control-flow.svg)

---

## What this demonstrates

- **Bypassing `strncmp` length-limited comparison** — two different inputs
  reporting a "successful" match by sharing a prefix, or by using an embedded
  NUL byte. A real class of input-validation bug.
- **How C string functions disagree about NUL bytes** — `scanf("%s", ...)`
  stops at whitespace and stores a NUL *inside* a buffer, while
  `strcpy`/`strncmp` treat that same byte as end-of-string.
- **Stack layout** — how local variables, the saved base pointer, and the
  return address sit on the stack, and how one small buffer reaches them all.
- **Return-address hijacking** — manually in `gdb`, then **automatically** by
  feeding a crafted input file to a program that reads it with `fread`.
- **Why real exploitation is fragile** — offsets are tied to the exact compiled
  binary, and addresses shift between `gdb` and standalone runs even with ASLR
  disabled.

---

## Demonstration

**Manual stack corruption in `gdb`** — copying the caller's saved frame into
`vulnerable()`'s slots, so it returns past its callers:

![gdb session performing manual stack corruption](docs/screenshots/05-stack2-gdb-manual-corruption.png)

**Automated corruption from a crafted file** — `stack3` run in `gdb` returns
straight to `main()` using only the bytes in `badfile`:

![stack3 corrupted via badfile](docs/screenshots/06-stack3-badfile-corruption.png)

**`strncmp` bypass** — non-identical inputs still report success:

![buffer.c prefix bypass](docs/screenshots/01-buffer-5.1a-prefix-bypass.png)

More screenshots (NUL-byte trick, the intentional crash, normal execution) are
in [`docs/screenshots/`](docs/screenshots/).

---

## Repository layout

```
.
├── src/
│   ├── buffer.c       # strncmp-bypass exercises
│   ├── stack2.c       # 3-function call chain for stack inspection
│   ├── stack3.c       # reads crafted input from "badfile" to corrupt the stack
│   └── genbadfile.c   # builds the crafted "badfile"
├── docs/
│   ├── WRITEUP.md     # detailed technical write-up, gdb measurements, lessons
│   └── screenshots/   # gdb sessions and program output
├── assets/            # diagrams used in this README
├── Makefile
└── .gitignore
```

## Building and running (throwaway VM only)

These programs are compiled **with stack protection and NX disabled** so the
overflow is observable. Build and run them only in a disposable VM.

```bash
# Disable ASLR so addresses are stable across runs (lab setting):
sudo sysctl -w kernel.randomize_va_space=0

make                 # builds buffer, stack2, stack3, genbadfile
make badfile         # generates the crafted input used by stack3
```

Full reproduction steps, the `gdb` register/address measurements, and the
reasoning behind every offset are in **[docs/WRITEUP.md](docs/WRITEUP.md)**.

---

## Key takeaways

- Seeing, byte by byte in `gdb`, exactly which memory decides where a function
  resumes made return-address hijacking concrete in a way reading about it
  never did.
- Exploit-relevant offsets belong to a *specific compiled function*. Adding
  even a debug `printf` changed a frame's layout enough to invalidate
  previously-measured offsets and produce confusing crashes and infinite loops.
- Addresses differ between `gdb` and standalone execution (and between `gdb`
  sessions) because environment variables and `argv` length shift where the
  stack starts — a concrete reason real exploits are environment-specific.

## Defensive perspective

The whole exercise is an argument *for* the mitigations it disables:

| Defense | What it would have stopped here |
|---|---|
| **Stack canary** (`-fstack-protector`) | Detects the overwrite before `ret` and aborts (`*** stack smashing detected ***`). |
| **ASLR** (`randomize_va_space`) | Randomizes addresses so hardcoded targets no longer work. |
| **NX / `-z noexecstack`** | Marks the stack non-executable, blocking classic shellcode-on-stack. |
| **Safe APIs** | `strncpy`/`snprintf`/bounds checks instead of `strcpy`/`scanf("%s")` remove the overflow at the source. |

## Known limitations

This was graded coursework, kept honest rather than retouched. The automated
`genbadfile.c` does not reliably set the target function's *return value*: the
offset used for that override doesn't match the measured location of the
variable in the `stack3` binary. The diagnosis and the fix I'd apply are in
[docs/WRITEUP.md → Known limitations](docs/WRITEUP.md). I left the original in
place because "here is the subtle offset bug and how I'd fix it" is more useful
than a silently-patched file.

## Disclaimer

Educational material only. Every target is a toy program I wrote, compiled with
protections intentionally disabled, and run in an isolated VM. Do not use these
techniques against any system you do not own and have explicit permission to
test.

## Attribution

The original assignment and the reference `stack2.c`/`stack3.c` structure were
provided by the course. The implementations, measurements, write-up, and
analysis in this repository are my own.
