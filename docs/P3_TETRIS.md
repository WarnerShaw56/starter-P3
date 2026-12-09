# Project 3 — Tetris

**Weight:** 35% of your final grade. **Team work:** teams of up to three,
chosen by you in the week 11 lab. **Due:** end of week 15. **AI phase:** full
agent (weeks 11–16): an assistant may write all of the code, `AI_LOG.md` is
graded, and what is assessed is whether **you own the architecture** — see §4
and §7. Submission is `git push` to your team's repository.

Tetris is a falling-block game: pieces of four squares fall into a ten-wide
well, you slide and turn them, and every row you complete disappears. In P1
and P2 the specification told you which functions to write. Here it does not:
the rules of the game in §1 and the checklist in §3 are fixed, and **the
design is yours**. P3 is built week by week across the second half of the
course; the lecture material of weeks 11 to 14 (classes, the Rule of Three,
operators, a hand-written linked list, inheritance, file streams) is what the
checklist asks you to use.

---

## Before you start

Read this whole document once, then read §3 again at the end of every week. The
labs of weeks 11 and 12 build a small start (a `Piece` class and a `Board` class,
then the Rule of Three and a real-time loop). The instructor's start is a
suggestion, not a requirement: any design that meets §1 and §3 is acceptable, and
you will be asked to defend yours.

**Constraints, on top of the course-wide ones in `AI_RULES.md`** (these have not
changed since P2):

- C++14 only. **No STL containers** (`std::vector`, `std::array`, `std::map`, ...),
  **no smart pointers**, **no `<algorithm>`**, no exceptions, no lambdas unless you
  decide you want one. `std::string` is fine.
- Memory is yours: `new`/`new[]` and `delete`/`delete[]`, never `malloc`/`free`.
  A class that owns memory obeys the Rule of Three.
- Declarations are `int *p` and `int &r`, one variable per line; `snake_case`
  functions and variables, `PascalCase` types, a trailing underscore on private
  members; every header has an include guard.
- Zero leaks and no sanitizer reports: the debug build must run a whole game,
  including a restart and a quit, and exit without one AddressSanitizer or
  LeakSanitizer line.
- Keyboard and screen go through `platform.h` (`RawMode`, `key_pressed()`,
  `read_key()`, `cursor_home()`), as in Lab 0, P1 and P2.

---

## 1. The game, exactly

- **The well:** 10 columns wide and 20 rows tall. Empty cells and locked cells.
- **The pieces:** the seven tetrominoes I, O, T, S, Z, J and L. A new piece appears
  at the top, centred. Which piece comes next is random (any method you like; the same
  kind twice in a row is allowed).
- **Gravity:** the current piece falls one row at a time by itself. At level 1 it
  falls about twice a second; every level is faster than the one before.
- **Moves:** left, right, rotate clockwise, soft drop (one row down on request) and
  hard drop (straight to the bottom). A move that would put a cell outside the well
  or on a locked cell is refused and changes nothing. You do not need "wall kicks":
  a turn that does not fit is simply refused.
- **Locking:** when a piece cannot fall further it locks: its four cells become
  part of the well. Then every full row is removed and the rows above it fall. Then
  the next piece appears.
- **Game over:** when a new piece has no room to appear.
- **Score:** clearing 1, 2, 3 or 4 rows at once scores 100, 300, 500 or 800 times the
  current level. **Level** is 1 plus the number of rows cleared so far divided by 10.
- **Next piece:** the screen always shows which piece comes next.
- **Pause:** `p` stops the game and `p` again resumes it. Nothing falls while it is
  paused.
- **High scores:** the five best scores survive between runs, in a file (§3, item 6).

---

## 2. Controls and what the screen shows

| Key | Action |
|---|---|
| Left / right arrow, `a` / `d` | Move the piece left / right. |
| Up arrow or `w` | Rotate clockwise. |
| Down arrow or `s` | Soft drop: one row down. |
| Space | Hard drop. |
| `p` | Pause / resume. |
| `r` | New game (after game over, or any time). |
| `q` / `Esc` | Quit: restore the terminal and print the final score. |
| anything else | Ignored. |

The screen shows the well with its walls, the falling piece, the next piece, the
score, the number of rows cleared, the level, and a message when the game is over or
paused. The layout and the characters are your choice. Real-time play (the piece
falls while you are not pressing anything) is built on `platform::RawMode`, a loop
that sleeps a few milliseconds and polls the keyboard, and a frame counter or a
clock for gravity; week 12 Lecture 2 shows the shape of that loop.

---

## 3. What every team must show

These are checked in the code, in the tests and in your documents. Items 2 to 8 are
the course's learning outcomes; none of them dictates a design.

1. **You own the architecture.** `ARCHITECTURE.md` (template:
   `docs/ARCHITECTURE_TEMPLATE.md`) says which modules the program has, what each
   one is responsible for, who owns each piece of heap memory, and which decisions
   you considered and rejected. Every member can explain any module, including the
   ones an assistant wrote.
2. **At least four header/source pairs**, each with one clear job (for example the
   pieces, the well, the game rules, the screen and keyboard), plus `main.cpp`.
3. **A class that owns heap memory, with a correct Rule of Three** (destructor, copy
   constructor, copy assignment that is safe for `a = a`), and **tests that fail** when
   any of the three is wrong: copy independence, assignment between different sizes,
   self-assignment, a copy passed and returned by value.
4. **No leaks and no sanitizer reports** in a debug-build game that includes a restart
   and a quit, and in every test.
5. **2-D data accessed by index arithmetic or pointer arithmetic** at least once (the
   well is the natural place).
6. **A file read and written**: the high-score table. Use `<fstream>` (week 14) or
   `<cstdio>`, check every call, and **treat the file as untrusted**: junk, a
   negative number, a number too large, too many lines, lines out of order. It must
   never crash the game or write past the end of an array.
7. **At least three features from the approved C++11 list** (`nullptr`, `auto` for
   obvious types, range-based `for` over an array, `enum class`, `constexpr`,
   `static_assert`, `std::to_string`, `long long`, `<cstdint>` types, raw string
   literals), used where they help, and each explained in `ARCHITECTURE.md`.
8. **Your own tests**, written with `tiny_test.h`, registered with `course_add_test`,
   and passing under `ctest --preset strict`: the pieces and their rotations, the well
   (fits, lock, clearing one and several rows), the score and level rules, and the
   Rule of Three of your owning class. Name every test as a sentence.

The week 13 and 14 lectures give you tools for the rest of the design (operators for
comparing wells, a hand-written linked list for the queue of next pieces, a class
hierarchy where behaviour differs (the week 14 lab uses one for where the next piece
comes from), file streams for the scores). They are offered, not required: a
team that does everything with arrays and plain classes and defends it well is fine.
The labs of weeks 13 and 14 do ask you to try them; what you keep in your final
design, and why, is yours to explain in `ARCHITECTURE.md`.

**Extras that earn nothing by themselves** but are fun: a hold piece, a ghost piece
showing where the piece will land, a bag of seven that deals every kind once, colours,
sound. **The optional GUI is the only extra credit:** a team that builds a graphical
version on top of a working text version, using the self-study handout, earns extra
credit; the text version stays the required baseline.

---

## 4. Working as a team

- **Teams of up to three students**, self-selected. At formation each team **elects a
  leader** by agreement; if the three cannot agree, the instructor assigns one. The
  leader keeps the team's `TEAM.md` (template: `docs/TEAM_TEMPLATE.md`) and runs the
  contribution discussion below.
- **One repository per team**, created by the instructor from this starter. Every
  member commits **under their own name** from their own machine; the history is
  part of the evidence of who did what. Work on branches, merge into `main` by
  agreement, never force-push `main`; `docs/GIT_BASICS.md` has the branch and
  merge-conflict walkthrough.
- **Contribution percentages.** At the end the team agrees, in an open discussion
  among its members, how the work was shared; the percentages must add up to 100.
  The leader makes the final call on the consensus that emerges. If no consensus
  emerges the split is equal. **Your TA decides each member's individual score** from
  the team's score, using this split, the git history and what the team says about how it
  worked; **there is no fixed formula**. (An oral defense, if you are invited to one, can
  only add extra credit: §7.)
- **`AI_LOG.md`** is one file for the team. Every entry starts with the name of the
  member who gave the prompt. It is the log of key prompts and responses described in
  `docs/AI_LOG_TEMPLATE.md`, and a log that claims the assistant never erred earns
  nothing.

---

## 5. A week-by-week guide (not graded week by week)

| Week | A sensible place to be by Friday |
|---|---|
| 11 | Team formed, leader elected, repository cloned by all three, `TEAM.md` committed; `ARCHITECTURE.md` begun; the piece and the well designed; first tests |
| 12 | The well obeys the Rule of Three and is tested; a falling piece in a real-time loop with `RawMode` |
| 13 | Rows clear and score; next-piece preview, perhaps from a hand-written linked list |
| 14 | High scores through file streams; a class hierarchy where it fits (the lab: where the next piece comes from) |
| 15 | **The deadline is the end of this week.** No new lecture; the lab is the final session: the rules all work, the tests and `ARCHITECTURE.md` are up to date, `AI_LOG.md`, the contribution split, a game with a restart and a quit is clean in the debug build, a fresh clone builds |
| 16 | After the deadline: the checker's result, and (for the students the TAs invite) the oral defense |

---

## 6. Tests

Run by `ctest --preset debug` and `ctest --preset strict`. Test the **rules**, not the
screen: put the game's logic in classes that never print and never read a key, and the
tests need no terminal. The instructor's start for week 12 tests the pieces, the
well, the Rule of Three and the scoring this way. Include a normal case, an edge, a
refusal and a "nothing happens" case for each module, as in weeks 9 and 10.

---

## 7. Submission and the oral defense

Push to your team's repository (`git push`) and check on Gitea that the last commit is
there. **A push after the deadline is ignored:** the commit that is graded is the last one pushed to `main` before the deadline (Saturday midnight, UTC+8, of the week it is due). Before you submit:

```bash
cmake --preset strict && cmake --build --preset strict   # zero warnings
ctest --preset strict                                    # every test passes
cmake --preset debug && cmake --build --preset debug
./build/debug/bin/game      # play, restart, quit: no sanitizer report
```

Also required: **`AI_LOG.md`**, **`ARCHITECTURE.md`**, **`TEAM.md`** with the agreed
contribution percentages, and no build output, scores file or editor files committed.

**The oral code defense (P3 only), for extra credit.** After the deadline the TAs choose
some students and invite them to a defense, each invited member separately. **If you are
invited you must attend; you cannot decline.** The TA picks about twenty random lines of
the submission, **including lines an assistant wrote**, and you explain them, and then
asks a few questions about `ARCHITECTURE.md`: why a module exists, who owns a block of
memory, what would break if a destructor were removed. Nothing is taken off your score for
a poor defense or for not being invited; a good defense adds extra credit, **up to 10
points** on your P3 score. P1 and P2 have no oral defense.
`docs/P3_DEFENSE.md` says what to expect and how to prepare; §9 says how the project is
graded and §10 what the course checker looks at.

---

## 8. Setting up your repository (the first hour)

1. Your instructor creates **one repository per team** from this starter. Every member clones it and, before
   writing any code, checks that the starter builds on their own machine:
   `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`.
2. Copy `docs/TEAM_TEMPLATE.md` to `TEAM.md`, `docs/ARCHITECTURE_TEMPLATE.md` to `ARCHITECTURE.md` and
   `docs/AI_LOG_TEMPLATE.md` to `AI_LOG.md`, in the **root** of the repository, and commit them. They are
   graded; start them now and keep them true.
3. **Every new `.cpp` file goes into `COURSE_CORE_SOURCES` in `CMakeLists.txt`** (the game itself is built from
   `src/main.cpp`), and **every new test file is registered with `course_add_test(name)` in
   `tests/CMakeLists.txt`**. A file you forgot to add builds on the machine where you wrote it and nowhere else;
   a test you forgot to register never runs.
4. The scores file your game writes must not be committed: add its name to `.gitignore` (`build/` is already
   there).
5. Work on branches (one per feature), merge into `main` by agreement, never force-push `main`
   (`docs/GIT_BASICS.md` has the walkthrough). Before anyone merges: the strict build, `ctest --preset strict`,
   and a game in the debug build with a restart and a quit.

---

## 9. How P3 is graded

P3 is **35% of your final grade**, a team score out of 100 (these weights are the course's current plan; if they
change, your instructor will announce it). Each member's own score is then set by the TA, who starts from the team's score and uses
the contribution split in `TEAM.md`, the git history and the team's own account (no fixed formula); an oral defense, if you are invited to one, can only add extra credit, up to 10 points (§7).

| Part | Points | Who awards it |
|---|---|---|
| The game plays by the rules of §1 and §2 | 20 | the checker's scripted game (9) and a TA who plays it (11) |
| Architecture, modules and ownership (checklist 1, 2) | 14 | the checker (modules, `ARCHITECTURE.md` filled in and matching your files, no file that does everything: 9) and a TA who reads it against your code (5) |
| The Rule of Three (checklist 3) | 10 | the checker, which also breaks your class on purpose in a copy of your repository and sees whether your tests notice (9), and a TA (1) |
| Memory safety and a clean build (checklist 4) | 10 | the checker |
| Index or pointer arithmetic (checklist 5) | 3 | the checker |
| A file read and written, treated as untrusted (checklist 6) | 10 | the checker plays with damaged files (8) and a TA reads your loader (2) |
| Approved C++11 features, each explained (checklist 7) | 6 | the checker (4) and a TA (2) |
| Your own tests (checklist 8) | 13 | the checker (9) and a TA who looks for the bugs your tests would miss (4) |
| Constraints and code quality | 6 | the checker (4) and a TA (2) |
| Team documents and process: `AI_LOG.md`, `TEAM.md`, the history | 8 | the checker (5) and a TA (3) |

The checker awards **70 of the 100 points**; a TA awards the other 30 and can correct any of the checker's. (There
is no code review in the course: the plan had one in week 15 and it was cancelled.)

The checker cannot tell whether your rules are right (a full row clears, the score is correct) or whether your
documents are true: a person plays your game and reads your code. **Nothing here asks for a particular design.** A
team that does everything with arrays and plain classes, and can defend it, loses nothing for having no linked
list and no class hierarchy.

---

## 10. The course checker

Your TA runs the course's checker on your team's repository, at least at the deadline and sometimes earlier. You
set nothing up. It looks at the last commit you pushed to `main`, and a ✓ or ✗ with a short message appears next
to that commit on Gitea. Because you design the program, **it has no tests of its own that link against your
code**. Instead it:

1. builds your project with the `strict` preset (every warning is an error);
2. runs **your** tests (`ctest --preset strict`), which must include at least one test file of your own;
3. plays your game with a script of key presses under the sanitizers: moves, rotations and drops, a game to the
   top, `r`, a second game, `r`, `q`, arrow keys and unknown keys, Esc, a pause, and a game in a folder it cannot write
   to; it also damages your scores file six ways (junk, one enormous line, thousands of lines, random bytes, empty, a
   folder with the file's name) and starts the game;
4. reads your source for the structure of §3 (header/source pairs, the Rule of Three, index arithmetic, a file
   stream, approved C++11 features, banned constructs, declaration style, the size of your files), your tests'
   names, your documents (does `ARCHITECTURE.md` name files that exist?) and the `git log`;
5. **breaks your Rule-of-Three class on purpose**, in a copy of your repository and one change at a time: it removes
   the `delete` in the destructor, makes the copy constructor share the pointer instead of copying the memory, and
   makes the assignment free the old block first with no self-check. Your own tests must fail (or a sanitizer must
   speak) for each change; if nothing notices, you lose that part of the points and the TA is told which test is
   missing. Your files are never touched.

| Next to your commit | What it means |
|---|---|
| ✓ build clean, own tests pass, scripted play clean | The checker found nothing wrong. It says nothing about whether your game follows the rules. |
| ✗ build failed: main.cpp:42: unused variable 'x' | The `strict` build failed. Run `cmake --preset strict && cmake --build --preset strict` yourself. |
| ✗ missing file(s): src/main.cpp | The game is built from `src/main.cpp`; it is not in the commit you pushed. `git status`, `git add`, commit, push. |
| ✗ ctest ran no test of your own (only test_grid): … | You have no test file, or it is not registered with `course_add_test` (§8). |
| ✗ your own tests fail: test_board | Run `ctest --preset strict` and read the failure. |
| ✗ memory error while your own tests ran: memory leak | A sanitizer report in your tests. Run them in the `debug` preset for line numbers. |
| ✗ playing the game with keys ('game_over_restart_quit'): sanitizer: … | A crash, a hang or a sanitizer line while the checker played. Play the same way in the `debug` preset: a game to the top, `r`, `q`. |
| ✗ playing the game with keys ('hostile_file_junk'): … | Your game crashed or hung on a damaged scores file (§3, item 6). The file is untrusted. |
| ✗ the checker could not finish; tell your TA | Something on the checker's side went wrong. It is not your code. |
| (nothing) | The checker has not been run on this commit. That is normal. |

It is a safety net, not your grade. Some of its checks are guesses about your program (does the screen change by
itself, does it say "score" and "next"): a miss is not a ✗, it just goes to the TA's list. The checker never
changes your files and only reads what you pushed.
