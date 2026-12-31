CFLAGS = -std=c99 -ggdb -Wall -Wextra -Wconversion -Wno-sign-conversion
SAN    = -fsanitize=address,undefined
CORE   = -ffreestanding -nostdlib -DBASE_IMPLEMENTATION -DVM_IMPLEMENTATION -DFORTH_IMPLEMENTATION

j4th: main.c platform_pc.h forth.h vm.h base.h Makefile
	gcc $(CFLAGS) $(SAN) -o $@ main.c

test_base: test_base.c base.h Makefile
	gcc $(CFLAGS) $(SAN) -o $@ test_base.c

test: j4th test_base        # run every transcript
	./test.sh
	./test_base

check: core.o               # the core may need no outside symbols
	! nm -u core.o | grep .
	! grep -nE 'vm(\.|->)' forth.h | grep -v include
	! grep -n '#include' base.h vm.h  forth.h | grep -vE '"(base|vm)\.h"|<std(bool|def|int)\.h>'

core.o: vm.h forth.h base.h
	gcc $(CFLAGS) $(CORE) -include ./forth.h -x c -c /dev/null -o $@

clean:
	rm -f j4th core.o test_base
  
.PHONY: test check clean
.INTERMEDIATE: core.o
