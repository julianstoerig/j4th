#define BASE_IMPLEMENTATION
#define FORTH_IMPLEMENTATION
#define PLATFORM_IMPLEMENTATION
#include "base.h"
#include "forth.h"
#include "platform_pc.h"

static u08 memory[PLATFORM_MEMORY];

void usage(const char *program_name)
{
	printf("%s [file | -] ...\n", program_name);
}

int load(Forth *f, const char *path)
{
	bool is_stdin = !strcmp(path, "-");
	if (!platform_open(path)) {
		printf("ERROR: %s: cannot open\n", path);
		return 1;
	}

	Str line = {0};
	isz lines_read = 0;
	while (!f->done && platform_read_line(&line))
	{
		++lines_read;
		bool ok = forth_eval(f, line);

		if (ok && is_stdin && !f->done)
		{
			platform_write(NULL, STR_LIT(" ok\n"));
		}
		else if (!ok && !is_stdin)
		{
			printf("%s:" ISZ_FMT ":\n", path, lines_read);
			platform_close();
			return 1;
		}
	}
	platform_close();
	return 0;
}

int main(int argc, char **argv)
{
	Forth f = {0};
	platform_init(argc, argv);
	forth_init(&f, memory, platform_write, NULL);

	const char *program_name = shift(&argc, &argv);
	if (!argc)
		return load(&f, "-");

	const char *input;

	int return_code = 0;
	while (!return_code && (input = shift(&argc, &argv)))
	{
		if (input[0] == '-' && input[1] != '\0')
		{
			usage(program_name);
			return 1;
		}
		return_code = load(&f, input);
	}
	return return_code;
}
