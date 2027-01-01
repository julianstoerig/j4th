#define BASE_IMPLEMENTATION
#define FORTH_IMPLEMENTATION
#define PLATFORM_IMPLEMENTATION
#include "base.h"
#include "forth.h"
#include "platform_pc.h"

static u08 memory[PLATFORM_MEMORY];

int main(int argc, char **argv)
{
	Forth f = {0};
	platform_init(argc, argv);
	forth_init(&f, memory, platform_write, NULL);

	Str line = {0};
	while (platform_read_line(&line))
	{
		forth_eval(&f, line);
		platform_write(NULL, STR_LIT(" ok\n"));
	}
}
