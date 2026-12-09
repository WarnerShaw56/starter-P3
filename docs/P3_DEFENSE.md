# The oral code defense — what it is and how to prepare

The oral defense is **extra credit, and it belongs to P3 only** (P1 and P2 have none). After the deadline the TAs
**invite** some students to one (they choose whom; you cannot sign up for it, and not being invited costs you
nothing). **If you are invited you must attend: you cannot decline.** A defense **never lowers your score**: a good
one adds extra credit, **up to 10 points** on your P3 score (`docs/P3_TETRIS.md` §7, §9). Each member of a team is
invited and heard separately.

It is not a presentation and it is not a quiz on trivia. The TA takes **about twenty random lines of your
submission, including lines an assistant wrote**, and asks you to explain them; then asks a few questions about
`ARCHITECTURE.md`. The point is the one the whole project has: **you own the architecture, whoever or whatever
typed it.**

## What happens

1. You get a list of lines, each with its file and line number. Nobody picks the lines you wrote yourself.
2. For each line you are asked, in some order: **What does it do? Why is it there? Who wrote it** (you, a
   teammate, the assistant)? **What would break if it were removed or changed?**
3. Then a few questions on `ARCHITECTURE.md`: why a module exists, who owns a block of memory, what would break
   if a destructor were removed, which decision you rejected and why.
4. "The assistant wrote it" is an honest answer to *who*, never to *what it does* or *what would break*.
5. The TA gives the extra credit from 0 to 10 for how much of it you could explain: the more lines you explain
   well, the more points. Nothing is subtracted.

## What a good answer sounds like

It says **where** the code is, what it does **in the order it does it**, and **what breaks without it**:
"This frees the block when a `Board` goes away. Without it every board leaks, and LeakSanitizer reports it when
the program exits. It also has to be here because the compiler's copy would give two boards one block." A weak
answer is "that is how it is usually done", "the assistant generated it", or reading the line aloud.

## How to prepare (an hour with your team, in week 15, before the deadline)

Worth doing whether or not you are invited: you cannot know beforehand, and it is the best way to find the holes in your own understanding.

1. In your repository, print twenty random lines with their file and line number (lines with some letters in
   them; blank lines and lone braces are left out):

   ```bash
   grep -n -E '[A-Za-z_]{3,}' src/*.cpp src/*.h | shuf -n 20
   ```

2. Give the list to a teammate. For each line, say aloud the four answers above. A line you cannot explain is a
   line to read now, to ask the teammate who wrote it, or to ask your assistant to explain (and then **check what it
   said by reading the code**).
3. Include lines from modules you did **not** write. Your team's working agreement (`TEAM.md`) says every member can
   explain any module.
4. Then answer the questions in the box below without looking.

## Questions to answer without looking

- Who owns each block of heap memory in your program? On which paths is it given back (restart, quit, a copy)?
- What does your destructor free? What happens if it is removed?
- What does your copy constructor do that the compiler's would not? What does your assignment do about the old
  block, and about `a = a`? Which of your tests fails if each is wrong?
- Where is the cell at row 5, column 3 in memory?
- How does the piece fall without a key? What changes at level 5?
- What can be in your scores file? What does your load do with `abc`, `-5`, a thousand lines, `99999999999`, an empty
  file? What happens if the folder is not writable?
- Which line, if changed, would make this test fail? Which test of yours cannot fail?
- Which part did an assistant write? What did it get wrong, and how did you find out? Show the entry in `AI_LOG.md`.
- Why does this module exist? What did you reject, and why?

## If you did not write a module

Read it. Run its tests. Break a line and see which test fails. Ask its author to walk you through one function and
explain it back. Twenty random lines can land anywhere.
