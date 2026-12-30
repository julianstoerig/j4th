#pragma once
#include "base.h"

enum {
	STACK_SIZE  = 64,
};

typedef i32 Cell;
typedef u32 UCell;

typedef struct {
	Cell stack[STACK_SIZE];
	isz depth;
	Str error;
} VM;

typedef void (*VM_Extern)(void *ctx, Cell op);

void vm_init(VM *vm, u08 *mem, Cell size, Cell dict_start, VM_Extern ext, void *ctx);

void vm_push(VM *vm, Cell c);

Cell vm_pop(VM *vm);

isz vm_depth(const VM *vm);

Cell vm_cell(const VM *vm, isz idx);

void vm_fail(VM *vm, Str msg);

Str vm_error(const VM *vm);

void vm_clear(VM *vm);

#ifdef  VM_IMPLEMENTATION

void vm_init(VM *vm, u08 *mem, Cell size, Cell dict_start, VM_Extern ext, void *ctx)
{
	UNUSED(mem);
	UNUSED(size);
	UNUSED(dict_start);
	UNUSED(ext);
	UNUSED(ctx);
	for (isz i=0; i<STACK_SIZE; ++i)
		vm->stack[i] = 0;
	vm->depth = 0;
	vm->error = (Str){0};
}

void vm_push(VM *vm, Cell c)
{
	if (vm->depth >= STACK_SIZE)
	{
		vm_fail(vm, STR_LIT("stack overflow"));
		return;
	}
	vm->stack[vm->depth++] = c;
}

Cell vm_pop(VM *vm)
{
	if (!vm->depth)
	{
		vm_fail(vm, STR_LIT("stack underflow"));
		return 0;
	}
	return vm->stack[--vm->depth];
}

isz vm_depth(const VM *vm)
{
	return vm->depth;
}

Cell vm_cell(const VM *vm, isz idx)
{
	assert(idx < vm->depth);
	assert(0 <= idx && idx < vm->depth);
	Cell cell = vm->stack[idx];
	return cell;
}

void vm_fail(VM *vm, Str msg)
{
	if (vm->error.len) return;
	vm->error = msg;
}

Str vm_error(const VM *vm)
{
	return vm->error;
}

void vm_clear(VM *vm)
{
	vm->depth = 0;
	vm->error = (Str){0};
}

#endif//VM_IMPLEMENTATION
