# j4th

**WARNING! This is a work in progress. Anything can change at any moment.**

`j4th` is a small Forth for PCs and microcontrollers. Its goal is to provide an
easy-to-port programming environment that can run on a multitude of systems and
even be interactive on a large number of them.

Milestones:

- [x] Interactive prompt on the desktop
- [x] Arithmetic, stack, comparison and logic words
- [ ] Memory access
- [ ] User-defined words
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

| Word   | Stack            | Description                        |
| ------ | ---------------- | ---------------------------------- |
| `dup`  | `a -- a a`       | copy the top number                |
| `drop` | `a --`           | remove the top number              |
| `swap` | `a b -- b a`     | exchange the top two               |
| `over` | `a b -- a b a`   | copy the second number to the top  |
| `rot`  | `a b c -- b c a` | move the third number to the top   |
| `-rot` | `a b c -- c a b` | move the top number to third place |

### Arithmetic

| Word  | Stack            | Description                     |
| ----- | ---------------- | ------------------------------- |
| `+`   | `a b -- [a + b]` | sum                             |
| `-`   | `a b -- [a - b]` | difference                      |
| `*`   | `a b -- [a * b]` | product                         |
| `/`   | `a b -- [a / b]` | quotient, rounded toward zero   |
| `mod` | `a b -- [a % b]` | remainder, with the sign of `a` |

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

| Word     | Stack             | Description                        |
| -------- | ----------------- | ---------------------------------- |
| `and`    | `a b -- [a & b]`  | bitwise and                        |
| `or`     | `a b -- [a \| b]` | bitwise or                         |
| `xor`    | `a b -- [a ^ b]`  | bitwise exclusive or               |
| `invert` | `a -- [~a]`       | flip every bit                     |
| `lshift` | `a n -- [a << n]` | shift left by `n` bits             |
| `rshift` | `a n -- [a >> n]` | shift right by `n` bits, zero fill |

### Output

| Word | Stack  | Description                               |
| ---- | ------ | ----------------------------------------- |
| `.`  | `a --` | remove the top number and print it        |
| `.s` | `--`   | print the whole stack without changing it |

### Testing

| Word | Stack              | Description                                |
| ---- | ------------------ | ------------------------------------------ |
|`T{`  | `[any] -- [empty]` | Empties the stack to prepare for the test  |
|`->`  | `[any] -- [empty]` | Create a copy of the stack and reset it    |
|`}T`  | `[any] -- [empty]` | Compare copy to expected stack, print both |

## Errors

An error names the word that failed, empties the stack and returns to the
prompt:

```console
1 0 /
/ ? division by zero
foo
foo ? undefined word
```
