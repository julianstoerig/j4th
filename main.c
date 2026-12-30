#define BASE_IMPLEMENTATION
#define VM_IMPLEMENTATION
#define FORTH_IMPLEMENTATION
#define PLATFORM_IMPLEMENTATION
#include "base.h"
#include "vm.h"
#include "forth.h"
#include "platform_pc.h"

static u08 memory[PLATFORM_MEMORY];

int main(int argc, char **argv)
{
	Forth f = {0};
	platform_init(argc, argv);
	forth_init(&f, memory, PLATFORM_MEMORY, platform_write, NULL);

	Str line = {0};
	while (platform_read_line(&line))
	{
		bool ok = forth_eval(&f, line);
		if (ok)
		{
			platform_write(NULL, STR_LIT(" ok\n"));
		}
	}
}
