# j4th

**WARNING! This is a work in progress. Anything can change at any moment.**

`j4th` is a small Forth for PCs and microcontrollers. Its goal is to provide an
easy-to-port programming environment that can run on a multitude of systems and
even be interactive on a large number of them.

Milestones:

- [x] Interactive prompt on the desktop
- [x] Running source files
- [x] Arithmetic, stack and logic words
- [x] Memory access
- [x] User-defined words
- [x] Comparison
- [ ] Control flow
- [ ] Strings
- [ ] Running on a microcontroller
- [ ] Networking

## Quick Start

```console
$ make j4th
$ ./j4th
3 10 20 + * .
90  ok
```

Run the tests with `make test`. Building needs `gcc` and `make`.

## What's a Forth?

A stack-based programming language. The program above, in Python:

```python
stack = []

def push(n):
    stack.append(n)

def pop():
    return stack.pop()

def add():
    b = pop()
    a = pop()
    push(a + b)

def mul():
    b = pop()
    a = pop()
    push(a * b)

def dot():
    print(pop())

push(3)     # 3
push(10)    # 10
push(20)    # 20
add()       # +
mul()       # *
dot()       # .
```

Forth calls its functions *words*. `+`, `*` and `.` are words, and they do what
`add`, `mul` and `dot` do here. A word has no parameter list: it takes its
arguments from the stack and leaves its results there. Anything that is not a
word must be a number, which is pushed onto the stack. Words and numbers are
separated by spaces and run from left to right.

## Words

These are the built-in functions. The middle column is the signature: the
arguments a word takes from the stack, then `--`, then the results it leaves,
with the top of the stack on the right.

Numbers are 32-bit signed integers. Arithmetic wraps around on overflow. False
is `0`, true is `-1`.

### Stack

| Word   | Stack        | Description           |
| ------ | ------------ | --------------------- |
| `dup`  | `a -- a a`   | copy the top number   |
| `drop` | `a --`       | remove the top number |
| `swap` | `a b -- b a` | exchange the top two  |

### Arithmetic

| Word | Stack            | Description                   |
| ---- | ---------------- | ----------------------------- |
| `+`  | `a b -- [a + b]` | sum                           |
| `-`  | `a b -- [a - b]` | difference                    |
| `*`  | `a b -- [a * b]` | product                       |
| `/`  | `a b -- [a / b]` | quotient, rounded toward zero |

### Comparison

| Word | Stack             | Description      |
| ---- | ----------------- | ---------------- |
| `=`  | `a b -- [a == b]` | equal            |
| `<>` | `a b -- [a != b]` | not equal        |
| `<`  | `a b -- [a < b]`  | less             |
| `>`  | `a b -- [a > b]`  | greater          |
| `<=` | `a b -- [a <= b]` | less or equal    |
| `>=` | `a b -- [a >= b]` | greater or equal |
| `0=` | `a -- [a == 0]`   | zero             |
| `0<` | `a -- [a < 0]`    | negative         |
| `0>` | `a -- [a > 0]`    | positive         |

### Bits

| Word | Stack             | Description          |
| ---- | ----------------- | -------------------- |
| `&`  | `a b -- [a & b]`  | bitwise and          |
| `\|` | `a b -- [a \| b]` | bitwise or           |
| `^`  | `a b -- [a ^ b]`  | bitwise exclusive or |
| `~`  | `a -- [~a]`       | flip every bit       |

### Memory

Addresses count bytes, starting at `0`. A number takes up four of them. Only
negative addresses are caught as errors.

| Word | Stack       | Description                      |
| ---- | ----------- | -------------------------------- |
| `@`  | `addr -- a` | read the number stored at `addr` |
| `!`  | `a addr --` | store `a` at `addr`              |

### Output

| Word   | Stack  | Description                                       |
| ------ | ------ | ------------------------------------------------- |
| `.`    | `a --` | remove the top number and print it                |
| `.s`   | `--`   | print the whole stack without changing it         |
| `emit` | `a --` | remove the top number and print it as a character |

`.s` prints the number of entries first:

```console
1 2 3 .s
<3> 1 2 3  ok
```

### Definitions

| Word   | Stack       | Description                                 |
| ------ | ----------- | ------------------------------------------- |
| `:`    | `"name" --` | start defining the word `name`              |
| `;`    | `--`        | end the definition                          |
| `exit` | `--`        | return from the current word before its end |

```console
: star 42 emit ;
 ok
: stars star star star ;
 ok
stars
*** ok
```

A name has at most 31 characters. Defining a name again replaces it for
everything that follows; words defined earlier keep using the old one.

### Control Flow

These only work inside a definition.

| Word   | Stack  | Description                                        |
| ------ | ------ | -------------------------------------------------- |
| `if`   | `a --` | continue here if `a` is not `0`                    |
| `else` | `--`   | continue here if it was `0`; this part is optional |
| `then` | `--`   | end of the `if`; both ways continue here           |

```console
: sign dup 0< if drop -1 else 0> if 1 else 0 then then ;
 ok
-5 sign . 0 sign . 9 sign .
-1 0 1  ok
```

### Comments

| Word | Stack | Description                          |
| ---- | ----- | ------------------------------------ |
| `\`  | `--`  | ignore the rest of the line          |
| `(`  | `--`  | ignore everything up to the next `)` |

```forth
: square ( a -- [a * a] ) dup * ; \ works inside definitions, too
```

### System

| Word    | Stack | Description                       |
| ------- | ----- | --------------------------------- |
| `words` | `--`  | print all words, the newest first |
| `bye`   | `--`  | leave `j4th`                      |

## Running Files

`j4th` runs the files it is given in order. `-` stands for the prompt, which is
also what you get without any arguments. Words defined in one file can be used
in the ones after it, and at the prompt.

With this in `squares.fs`:

```forth
: square dup * ;
7 square . 10 emit
```

```console
$ ./j4th squares.fs
49 
$ ./j4th squares.fs -
49 
9 square .
81  ok
```

## Errors

An error names the word that failed, discards an unfinished definition, empties
the stack and returns to the prompt:

```console
1 0 /

ERROR at /
foo

ERROR at foo
```

In a file, an error also prints the file and line, and ends the program with
exit status `1`:

```console
$ ./j4th broken.fs

ERROR at foo
broken.fs:3:
```
