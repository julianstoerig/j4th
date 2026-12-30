#pragma once

#include "base.h"
#include <stdio.h>
#include <string.h>

enum {
	PLATFORM_MEMORY = 1 * 1024 * 1024,
	PLATFORM_LINE_SIZE = 4096,
};

void platform_init(i32 argc, char **argv);

void platform_write(void *ctx, Str bytes);

bool platform_read_line(Str *line);

#ifdef  PLATFORM_IMPLEMENTATION

void platform_init(i32 argc, char **argv)
{
	UNUSED(argc);
	UNUSED(argv);
}

void platform_write(void *ctx, Str bytes)
{
	UNUSED(ctx);
	fwrite(bytes.val, sizeof(bytes.val[0]), bytes.len, stdout);
}

bool platform_read_line(Str *line)
{
	static u08 line_buf[PLATFORM_LINE_SIZE] = {0};
	bool ok = (bool)fgets((char *)line_buf, PLATFORM_LINE_SIZE, stdin);

	if (!ok) return false;

	line->val = line_buf;
	line->len = strlen((const char *)line_buf);

	// If the user supplies a line longer than PLATFORM_LINE_SIZE we must
	// identify it here by checking if the given string ends on a newline.
	// If it does not, the line is overlong and its rest is discarded.
	bool is_new_line = line->len==0 || line_buf[line->len-1] == '\n';
	if (!is_new_line)
	{
		int c = 0;
		do
		{
			c = fgetc(stdin);
		}
		while (c != '\n' && c != EOF);
	}

	return true;
}

#endif//PLATFORM_IMPLEMENTATION
