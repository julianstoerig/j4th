CFLAGS = -std=c11 -g3 -Wall -Wextra -Wconversion -Wno-sign-conversion
SAN    = -fsanitize=address,undefined
CORE   = -ffreestanding -nostdlib -DBASE_IMPLEMENTATION -DFORTH_IMPLEMENTATION

j4th: main.c forth.h base.h Makefile
	gcc $(CFLAGS) $(SAN) -o $@ main.c

test: j4th                  # run every transcript
	./test.sh

check: core.o               # the core may need no outside symbols
	! nm -u core.o | grep .

core.o: forth.h base.h
	gcc $(CFLAGS) $(CORE) -include ./forth.h -x c -c /dev/null -o $@

clean:
	rm -f j4th core.o

.PHONY: test check clean
.INTERMEDIATE: core.o
