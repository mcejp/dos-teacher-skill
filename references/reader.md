# Lesson reader (opt-in)

The reader is a typeset PDF of the lesson: the theory, tables, diagrams and exercise specs. The student can read and navigate it alongside the conversation. It's produced once, after the outline is approved, by a subagent, so that the LaTeX source and compile loop stay out of the teaching conversation.

## Contents
1. Prerequisites
2. Handing off to the subagent
3. Instructions for the subagent
4. Teaching with the reader

---

## 1. Prerequisites

Check first:

```bash
which latexmk lualatex pdftoppm
```

If `latexmk` or `lualatex` is missing, tell the student. Let them choose between installing TeX Live (they run the command, which needs sudo) and continuing without a reader. On Ubuntu 26.04 (TeX Live 2025), verified 2026-12:

```bash
sudo apt install latexmk texlive-luatex texlive-latex-recommended \
                 texlive-latex-extra texlive-pictures texlive-science \
                 texlive-fonts-recommended
```

| apt package | needed for |
|---|---|
| `latexmk` | build driver |
| `texlive-luatex` | `lualatex` |
| `texlive-latex-recommended` | `fontspec`, `unicode-math`, `microtype`, `booktabs`, `listings`, `fancyhdr` |
| `texlive-latex-extra` | `tcolorbox`, `enumitem`, `titlesec`, `cleveref` |
| `texlive-pictures` | TikZ/PGF |
| `texlive-science` | `bytefield`. It's not in `-latex-extra` |
| `texlive-fonts-recommended` | TeX Gyre Pagella/Heros, Latin Modern |

`texlive-full` also works (several GB). On other distributions, map the packages above to their TeX Live bundles, or use `tlmgr`.

`pdftoppm` (`poppler-utils`) is used to check the rendered pages visually. Without it the subagent can still build the reader, but it can't check the figures.

## 2. Handing off to the subagent

Once `LESSON.md` exists and the prerequisites are met, start a general-purpose subagent (Agent tool) with a brief like this, filling in the paths:

```
Write and build the lesson reader for a DOS programming lesson.

- Skill directory: <absolute path of this skill>
- Lesson file: <absolute path>/LESSON.md (choices, outline, exercise list)
- Output: <absolute path>/<topic-slug>/reader/reader.tex and reader.pdf

First read <skill dir>/references/reader.md, section 3 "Instructions for the
subagent", and follow it. Report back in a few lines: whether it built, the
page count, the section number for each outline step, and any facts you were
unsure of. Do not paste the LaTeX source.
```

While it runs, you can carry on with the student, e.g. scaffold the first exercise or answer questions. When it reports back, give the student the PDF path. Note `Reader: <topic-slug>/reader/reader.pdf` in LESSON.md.

## 3. Instructions for the subagent

**Setup**
1. Read `LESSON.md` for the choices (mode, CPU, language, toolchain) and the outline.
2. Copy `<skill dir>/assets/reader/dosreader.sty` and `reader.tex` into the output folder. Read `<skill dir>/assets/reader/example.tex`; it shows every element in use (figure, table, bytefield, listings, boxes, hints).
3. Read `<skill dir>/references/pitfalls.md` for the sections that apply to this lesson's mode and language, and `references/toolchains.md` if the lesson covers toolchain details.

**Content**
- **Structure.** One `\section` per outline step, in the same order and with the same titles, so "Section 3" in the reader is step 3 in LESSON.md. Label each `sec:stepN`. Put hints and references in the appendix.
- **Theory sections.** Concise and concrete, about 1–3 pages each. Tie every concept to the actual mechanism: ports, vectors, register bits, memory addresses. Say *why* it works that way. Use the student's toolchain and language in all code. Short illustrative snippets are fine; complete exercise solutions are not.
- **Exercise sections.** Use the `exercise` box with `\exgoal`, `\exproject` (the project folder and file to edit, `make` / `make run`), `\exverify` (what the student will observe), and `\exhints{hint:NN}`. **No solutions anywhere in the reader**, since the teacher gives hints and feedback in conversation.
- **Hints appendix.** For each exercise, 2–3 hints from general to specific. The last hint points at the mechanism or API; it never gives the finished code.
- **Pitfall boxes.** Where the theory introduces a mechanism with a classic trap, add a `pitfall` box from pitfalls.md (missing EOI, DOS reentrancy, unlocked memory under DPMI, …).
- **Use the typesetting.** Use tables for ports, registers, function numbers and memory maps, `bytefield` for bit layouts, and TikZ for data flow, memory layout and timing. Use figures where they help understanding; they don't have to appear in every section.
- **References.** Cite the primary sources the lesson relies on (RBIL entries, data sheets, Intel manuals, the DJGPP FAQ, the Open Watcom library reference) by name. Only include URLs you are sure of.
- **Accuracy.** A reader carries more authority than chat, so double-check port numbers, bit positions, vector numbers and function numbers. List anything you are unsure of in your report instead of guessing silently.

**LaTeX conventions**
- Use only the packages loaded by `dosreader.sty`. Don't add packages; the prerequisites list is fixed.
- Code goes in `ccode` / `cppcode` / `asmcode` / `shellcode` environments, ASCII only (listings mishandles UTF-8). Inline code uses `\texttt{}`, which needs escaping for `_` and `#`. Use the markup macros: `\reg{AX}`, `\port{60h}`, `\hex{0A000h}`, `\intr{21h}{09h}`, `\file{}`, `\cmd{}`, `\kbd{}`.
- Use `\cref` for cross-references.

**Build and check**
1. `latexmk -lualatex -interaction=nonstopmode -halt-on-error reader.tex` in the output folder. Fix errors until it builds.
2. Check the log for undefined references and for overfull boxes wider than ~5pt (`grep -n 'Overfull\|undefined' reader.log`), and fix them.
3. Render the pages with figures and tables (`pdftoppm -r 70 -png -f N -l N reader.pdf page`) and look at the PNGs. Fix overlapping labels, misplaced arrows, and tables running into the margin. A figure that compiles is not necessarily correct.
4. Remove the build clutter (`latexmk -c`), keeping `reader.tex`, `dosreader.sty` and `reader.pdf`.

## 4. Teaching with the reader

- For theory steps, point the student to the section ("read Section 3, then tell me what's unclear") and discuss it, instead of repeating the theory in chat. Add depth in conversation where the student needs it.
- For exercise steps, the spec is in the reader. In chat, scaffold the project and handle questions and review as usual.
- If the student asks for the reader to be updated (e.g. after the lesson changed course), hand the subagent the updated LESSON.md and the existing `reader.tex`. Ask it to revise only the affected sections and bump the version on the title page.
