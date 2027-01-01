CFLAGS = -std=c99 -ggdb -Wall -Wextra -Wconversion -Wno-sign-conversion
SAN    = -fsanitize=address,undefined
CORE   = -ffreestanding -nostdlib -DBASE_IMPLEMENTATION -DFORTH_IMPLEMENTATION

j4th: main.c platform_pc.h forth.h base.h Makefile
	gcc $(CFLAGS) $(SAN) -o $@ main.c

test_base: test_base.c base.h Makefile
	gcc $(CFLAGS) $(SAN) -o $@ test_base.c

test: j4th test_base        # run every transcript
	./test.sh
	./test_base

check: core.o               # the core may need no outside symbols
	! nm -u core.o | grep .
	! grep -n '#include' base.h forth.h | grep -vE '"base\.h"|<std(bool|def|int)\.h>'

core.o: forth.h base.h
	gcc $(CFLAGS) $(CORE) -include ./forth.h -x c -c /dev/null -o $@

clean:
	rm -f j4th core.o test_base
  
.PHONY: test check clean
.INTERMEDIATE: core.o
