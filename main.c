#define BASE_IMPLEMENTATION
#include "base.h"
#define FORTH_IMPLEMENTATION
#include "forth.h"
#define PLATFORM_IMPLEMENTATION
#include "platform_pc.h"

static u08 memory[PLATFORM_MEMORY];

int main(int argc, char **argv)
{
	Forth f = {0};
	forth_init(&f, memory, PLATFORM_MEMORY, platform_write, NULL);
	platform_init(argc, argv);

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
