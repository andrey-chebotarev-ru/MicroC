#include <windows.h>
#include <stdio.h>

#include <fstream>
#include <iostream>

#include "vm.h"
#include "tokenizer.h"
#include "parser.h"
#include "op.h"

static bool g_exit = 0;

void VmWrite (vmfile_t* vm, const char* filename)
{
	int import;
	int i;
	FILE* f = fopen(filename, "wb");

	fwrite(&vm->vmem_count, 1, 4, f);
	fwrite(&vm->vmstack_pos, 1, 4, f);
	fwrite(&vm->vmstack_count, 1, 4, f);
	fwrite(&vm->vmcode_count, 1, 4, f);
	fwrite(vm->vmcode.code, 1, vm->vmcode_count, f);

	fwrite(&vm->vmstr_count, 1, 4, f);
	for (i=0;i<vm->vmstr_count;i++)
	{
		int len = strlen(vm->vmstr[i].str);
		fwrite(&len, 1, 4, f);
		fwrite(vm->vmstr[i].str, 1, len, f);
		fwrite(&vm->vmstr[i].address, 1, 4, f);
	}

	fwrite(&vm->vmf_count, 1, 4, f);
	for (i=0;i<vm->vmf_count;i++)
	{
		int len = strlen(vm->vmf[i].name);
		fwrite(&len, 1, 4, f);

		fwrite(vm->vmf[i].name, 1, len, f);
		fwrite(&vm->vmf[i].arg_size, 1, 4, f);
		fwrite(&vm->vmf[i].ret_size, 1, 4, f);

		if (vm->vmf[i].import) import = 1;
		else import = 255;

		fwrite(&import, 1, 4, f);
		if (!vm->vmf[i].import) fwrite(&vm->vmf[i].offset, 4, 1, f);
	}

	fwrite(&vm->vmvar_count, 1, 4, f);
	for (i=0;i<vm->vmvar_count;i++)
	{
		int len = strlen(vm->vmvar[i].name);
		fwrite(&len, 1, 4, f);
		fwrite(vm->vmvar[i].name, 1, len, f);
		fwrite(&vm->vmvar[i].address, 1, 4, f);
	}

	fclose(f);
}



void VmRead (vmfile_t* vm, char* filename)
{
	memset(vm, 0, sizeof(vmfile_t));

	int import;
	int i;
	FILE* f = fopen(filename, "rb");

	fread(&vm->vmem_count, 1, 4, f);
	fread(&vm->vmstack_pos, 1, 4, f);
	fread(&vm->vmstack_count, 1, 4, f);
	fread(&vm->vmcode_count, 1, 4, f);
	vm->vmcode.code = (BYTE*)malloc(vm->vmcode_count);
	fread(vm->vmcode.code, 1, vm->vmcode_count, f);

	vm->vmem = (BYTE*)malloc(vm->vmem_count + vm->vmstack_count);

	fread(&vm->vmstr_count, 1, 4, f);
	for (i=0;i<vm->vmstr_count;i++)
	{
		int len;
		memset(vm->vmstr[i].str, 0, 256);
		fread(&len, 1, 4, f);
		fread(vm->vmstr[i].str, 1, len, f);
		fread(&vm->vmstr[i].address, 1, 4, f);
		memcpy(vm->vmem + vm->vmstr[i].address, vm->vmstr[i].str, len+1);
	}

	fread(&vm->vmf_count, 1, 4, f);
	for (i=0;i<vm->vmf_count;i++)
	{
		int len;
		fread(&len, 1, 4, f);

		fread(vm->vmf[i].name, 1, len, f);
		fread(&vm->vmf[i].arg_size, 1, 4, f);
		fread(&vm->vmf[i].ret_size, 1, 4, f);

		fread(&import, 1, 4, f);

		if (import == 1) vm->vmf[i].import = true;
		else vm->vmf[i].import = false;

		if (!vm->vmf[i].import) fread(&vm->vmf[i].offset, 4, 1, f);
	}

	fread(&vm->vmvar_count, 1, 4, f);
	for (i=0;i<vm->vmvar_count;i++)
	{
		int len;
		fread(&len, 1, 4, f);
		fread(vm->vmvar[i].name, 1, len, f);
		fread(&vm->vmvar[i].address, 1, 4, f);
	}


	fclose(f);
}

bool VmSetImport (vmfile_t* vm, const char* fname, void (*fptr)(vmfile_t*))
{
	for (int i=0;i<vm->vmf_count;i++)
	{
		if (vm->vmf[i].import && !strcmp(fname, vm->vmf[i].name))
		{
			vm->vmf[i].func_ptr = fptr;
			return 1;
		}
	}

	return 0;
}

bool VmSetVar (vmfile_t* vm, char* vname, void** vptr)
{
	for (int i=0;i<vm->vmvar_count;i++)
	{
		if (!strcmp(vm->vmvar[i].name, vname))
		{
			*vptr = (vm->vmem + vm->vmvar[i].address);
			return 1;
		}
	}

	return 0;
}

void VmReset (vmfile_t* vm)
{
	vm->vmcode.pos = 0;
	vm->vmstack_pos = 2048;
}


void VmPopValue (vmfile_t* vm, void* data, int size)
{
	memcpy(data, vm->vmem + vm->vmstack_pos - size, size);
	vm->vmstack_pos -= size;
}

void VmPushValue (vmfile_t* vm, void* data, int size)
{
	memcpy(vm->vmem + vm->vmstack_pos, data, size);
	vm->vmstack_pos += size;
}

BYTE VmGetByte (vmfile_t* vm)
{
	BYTE res;

	memcpy(&res, vm->vmcode.code + vm->vmcode.pos, 1);	
	vm->vmcode.pos++;
	
	return res;
}

int VmGetDigit (vmfile_t* vm)
{
	int res;

	memcpy(&res, vm->vmcode.code + vm->vmcode.pos, 4);	
	vm->vmcode.pos += 4;
	
	return res;
}

float VmGetFloat (vmfile_t* vm)
{
	float res;

	memcpy(&res, vm->vmcode.code + vm->vmcode.pos, 4);	
	vm->vmcode.pos += 4;
	
	return res;
}

bool VmSetFunc (vmfile_t* vm, const char* name)
{
	for(int i=0;i<vm->vmf_count;i++)
	{
		if (!vm->vmf[i].import && !strcmp(name, vm->vmf[i].name))
		{
			vm->vmcode.pos = vm->vmf[i].offset;
			return 1;
		}
	}

	return 0;
}


std::ofstream ofs("log.txt");
bool VmInstr (vmfile_t* vm)
{

	memcpy(vm->vmem + 0, &vm->vmstack_pos, 4);
	
	int a,b,c;
	float fa, fb, fc;
	BYTE ba, bb;
	int instr = (int)VmGetByte(vm);

	switch (instr)
	{

	case op_pushdigit:
		a = VmGetDigit(vm);
		VmPushValue(vm, &a, 4);
		ofs<<"pushdigit "<<a<<std::endl;
	break;

	case op_pushfloat:
		fa = VmGetFloat(vm);
		VmPushValue(vm, &fa, 4);
		ofs<<"pushfloat "<<fa<<std::endl;
	break;

	case op_pushvalue:
		a = VmGetDigit(vm);
		VmPopValue(vm, &b, 4);
		VmPushValue(vm, vm->vmem + (int)b, (int)a);
		ofs<<"pushvalue "<<a<<std::endl;
	break;

	case op_popvalue:
		a = VmGetDigit(vm);
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, vm->vmem + (int)b, (int)a);
		ofs<<"popvalue "<<a<<std::endl;
	break;

	case op_stp:	
		a = VmGetDigit(vm);
		vm->vmstack_pos += (int)a;
		ofs<<"stp "<<a<<std::endl;
	break;

	case op_call:
		a = VmGetDigit(vm);
		b = vm->vmcode.pos;
		VmPushValue(vm, &b, 4);
		vm->vmcode.pos = vm->vmf[(int)a].offset;
		ofs<<"call "<<a<<std::endl;
	break;

	case op_far:
		a = VmGetDigit(vm);
		vm->vmf[(int)a].func_ptr(vm);
		ofs<<"far "<<a<<std::endl;
	break;

	case op_ret:
		VmPopValue(vm, &a, 4);
		if(a == -1) g_exit = 1;
		vm->vmcode.pos = (int)a;
		ofs<<"ret"<<std::endl;
	break;

	case op_jmp:
		a = VmGetDigit(vm);
		vm->vmcode.pos = a;
		ofs<<"jmp "<<a<<std::endl;
	break;

	case op_jz:
		a = VmGetDigit(vm);
		VmPopValue(vm, &ba, 1);
		if (ba == 0) vm->vmcode.pos = a;
		ofs<<"jz "<<a<<std::endl;
	break;

	case op_jnz:
		a = VmGetDigit(vm);
		VmPopValue(vm, &ba, 4);
		if (ba != 0) vm->vmcode.pos = a;
		ofs<<"jnz "<<a<<std::endl;
	break;

	case op_mova:
		a = VmGetDigit(vm);
		b = VmGetDigit(vm);
		c = VmGetDigit(vm);
		memcpy(vm->vmem + (int)a, vm->vmem + (int)b, (int)c);
		ofs<<"mova "<<a<<" "<<b<<" "<<c<<std::endl;
	break;

	case op_movs:
		BYTE tmp[64];
		a = VmGetDigit(vm);
		VmPopValue(vm, &tmp, (int)a);
		VmPopValue(vm, &b, 4);
		memcpy(vm->vmem + (int)b, tmp, (int)a);
		VmPushValue(vm, &tmp, (int)a);
		ofs<<"movs "<<a<<std::endl;
	break;

	case op_add:
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, &a, 4);
		a = a + b;
		VmPushValue(vm, &a, 4);
		ofs<<"add"<<std::endl;
	break;

	case op_sub:
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, &a, 4);
		a = a - b;
		VmPushValue(vm, &a, 4);
		ofs<<"sub "<<std::endl;
	break;

	case op_mul:
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, &a, 4);
		a = a * b;
		VmPushValue(vm, &a, 4);
		ofs<<"mul "<<std::endl;
	break;

	case op_div:
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, &a, 4);
		a = a / b;
		VmPushValue(vm, &a, 4);
		ofs<<"div "<<std::endl;
	break;

	case op_mod:
		VmPopValue(vm, &b, 4);
		VmPopValue(vm, &a, 4);
		a = (int)a % (int)b;
		VmPushValue(vm, &a, 4);
		ofs<<"mod "<<std::endl;
	break;

	case op_fadd:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		fa = fa + fb;
		VmPushValue(vm, &fa, 4);
		ofs<<"add"<<std::endl;
	break;

	case op_fsub:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		fa = fa - fb;
		VmPushValue(vm, &fa, 4);
		ofs<<"sub "<<std::endl;
	break;

	case op_fmul:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		fa = fa * fb;
		VmPushValue(vm, &fa, 4);
		ofs<<"mul "<<std::endl;
	break;

	case op_fdiv:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		fa = fa / fb;
		VmPushValue(vm, &fa, 4);
		ofs<<"div "<<std::endl;
	break;

	case op_big:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa > fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_les:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa < fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_bge:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa >= fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_lse:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa <= fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_eql:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa == fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_neq:
		VmPopValue(vm, &fb, 4);
		VmPopValue(vm, &fa, 4);
		ba = fa != fb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_and:
		VmPopValue(vm, &bb, 1);
		VmPopValue(vm, &ba, 1);
		ba = ba && bb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_or:
		VmPopValue(vm, &bb, 1);
		VmPopValue(vm, &ba, 1);
		ba = ba || bb;
		VmPushValue(vm, &ba, 1);
	break;

	case op_incr:
		VmPopValue(vm, &a, 4);
		memcpy(&b, vm->vmem + (int)a, 4);
		VmPushValue(vm, &b, 4);
		b ++;
		memcpy(vm->vmem + (int)a, &b, 4);
		ofs<<"incr"<<std::endl;
	break;

	case op_decr:
		VmPopValue(vm, &a, 4);
		memcpy(&b, vm->vmem + (int)a, 4);
		VmPushValue(vm, &b, 4);
		b --;
		memcpy(vm->vmem + (int)a, &b, 4);
		ofs<<"decr"<<std::endl;
	break;

	case op_fincr:
		VmPopValue(vm, &a, 4);
		memcpy(&fb, vm->vmem + (int)a, 4);
		VmPushValue(vm, &fb, 4);
		fb ++;
		memcpy(vm->vmem + (int)a, &fb, 4);
		ofs<<"incr"<<std::endl;
	break;

	case op_fdecr:
		VmPopValue(vm, &a, 4);
		memcpy(&fb, vm->vmem + (int)a, 4);
		VmPushValue(vm, &fb, 4);
		fb --;
		memcpy(vm->vmem + (int)a, &fb, 4);
		ofs<<"incr"<<std::endl;
	break;

	case op_bti:
		VmPopValue(vm, &ba, 1);
		a = (int)ba;
		VmPushValue(vm, &a, 4);
		ofs<<"bti"<<std::endl;
	break;

	case op_btf:
		VmPopValue(vm, &ba, 1);
		fa = (float)ba;
		VmPushValue(vm, &fa, 4);
		ofs<<"btf"<<std::endl;
	break;

	case op_itb:
		VmPopValue(vm, &a, 4);
		ba = (BYTE)a;
		VmPushValue(vm, &ba, 1);
		ofs<<"itb"<<std::endl;
	break;

	case op_itf:
		VmPopValue(vm, &a, 4);
		fa = (float)a;
		VmPushValue(vm, &fa, 4);
		ofs<<"itf"<<std::endl;
	break;

	case op_ftb:
		VmPopValue(vm, &fa, 4);
		ba = (BYTE)fa;
		VmPushValue(vm, &ba, 1);
		ofs<<"ftb"<<std::endl;
	break;

	case op_fti:
		VmPopValue(vm, &fa, 4);
		a = (int)fa;
		VmPushValue(vm, &a, 4);
		ofs<<"fti"<<std::endl;
	break;

	}

	//int st1,st2;
	//memcpy(&st1, vm->vmem + vm->vmstack_pos-4, 4);
	//printf("STACK: %i\n", (int)st1);


	
	if(g_exit)
	{
		g_exit = 0;
		return 0;
	}
	else return 1;
}
