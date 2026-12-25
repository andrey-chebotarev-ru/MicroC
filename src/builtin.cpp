#include <windows.h>
#include <conio.h>
#include <stdio.h>

#include "vm.h"

static FILE* fl[256];

void bn_fopen (vmfile_t* vm)
{
	int index;
	int f_mode;
	int f_name;

	VmPopValue(vm, &index, 4);
	VmPopValue(vm, &f_mode, 4);
	VmPopValue(vm, &f_name, 4);

	fl[index] = fopen((char*)(vm->vmem + f_name), (char*)(vm->vmem + f_mode));
}

void bn_feof (vmfile_t* vm)
{
	int index;
	VmPopValue(vm, &index, 4);
	char c;
	c = feof(fl[index]);
	VmPushValue(vm, &c, 1);

}

void bn_fclose (vmfile_t* vm)
{
	int index;
	VmPopValue(vm, &index, 4);
	fclose(fl[index]);
}

void bn_fsize (vmfile_t* vm)
{
	int tmp;
	int res;
	int index;
	VmPopValue(vm, &index, 4);

	tmp = ftell(fl[index]);
	fseek(fl[index], 0, SEEK_END);
	res = ftell(fl[index]);
	fseek(fl[index], tmp, SEEK_SET);

	VmPushValue(vm, &res, 4);

}

void bn_fseek (vmfile_t* vm)
{
	int s;
	int index;

	VmPopValue(vm, &index, 4);
	VmPopValue(vm, &s, 4);
	
	fseek(fl[index], s, SEEK_SET);

}

void bn_fwrite (vmfile_t* vm)
{
	int index;
	int f_count;
	int f_size;
	int f_data;

	VmPopValue(vm, &index, 4);
	VmPopValue(vm, &f_count, 4);
	VmPopValue(vm, &f_size, 4);
	VmPopValue(vm, &f_data, 4);

	fwrite(vm->vmem + f_data, f_size, f_count, fl[index]);
}

void bn_fread (vmfile_t* vm)
{
	int index;
	int f_count;
	int f_size;
	int f_data;

	VmPopValue(vm, &index, 4);
	VmPopValue(vm, &f_count, 4);
	VmPopValue(vm, &f_size, 4);
	VmPopValue(vm, &f_data, 4);

	fread(vm->vmem + f_data, f_size, f_count, fl[index]);
}


void bn_scan (vmfile_t* vm)
{
	int address;
	VmPopValue(vm, &address, 4);
	char* ptr;

	ptr = (char*)(vm->vmem + (int)address);

	scanf("%s", ptr);
}

void bn_print (vmfile_t* vm)
{
	int address;
	VmPopValue(vm, &address, 4);
	char* ptr;

	ptr = (char*)(vm->vmem + (int)address);

	printf("%s", ptr);
}

void bn_newline (vmfile_t*)
{
	printf("\n");
}

void bn_atoi (vmfile_t* vm)
{
	int address;
	VmPopValue(vm, &address, 4);
	char* ptr;

	ptr = (char*)(vm->vmem + (int)address);

	int res = atoi(ptr);

	VmPushValue(vm, &res, 4);
}

void bn_itoa (vmfile_t* vm)
{
	int i;
	int address;

	VmPopValue(vm, &i, 4);
	VmPopValue(vm, &address, 4);
	

	char* ptr;
	ptr = (char*)(vm->vmem + (int)address);

	sprintf(ptr, "%i", i);

}

void bn_atof (vmfile_t* vm)
{
	int address;
	VmPopValue(vm, &address, 4);
	char* ptr;

	ptr = (char*)(vm->vmem + (int)address);

	float res = atof(ptr);

	VmPushValue(vm, &res, 4);
}

void bn_ftoa (vmfile_t* vm)
{
	float i;
	int address;

	VmPopValue(vm, &i, 4);
	VmPopValue(vm, &address, 4);
	

	char* ptr;
	ptr = (char*)(vm->vmem + (int)address);

	sprintf(ptr, "%f", i);
}

void bn_memcpy (vmfile_t* vm)
{
	int dst_address;
	int src_address;
	int size;

	VmPopValue(vm, &size, 4);
	VmPopValue(vm, &src_address, 4);
	VmPopValue(vm, &dst_address, 4);

	memcpy(vm->vmem + dst_address, vm->vmem + src_address, size);

}

void bn_strcpy (vmfile_t* vm)
{
	int dst;
	int src;

	VmPopValue(vm, &src, 4);
	VmPopValue(vm, &dst, 4);

	strcpy((char*)(vm->vmem + dst), (char*)(vm->vmem + src));
}

void bn_GetCursorPos (vmfile_t* vm)
{
	int address;
	POINT p;
	GetCursorPos(&p);

	VmPopValue(vm, &address, 4);

	memcpy(vm->vmem + address, &p, sizeof(POINT));
}

void bn_GetAsyncKeyState (vmfile_t* vm)
{
	char key;
	char result;

	VmPopValue(vm, &key, 1);

	result = GetAsyncKeyState(key);

	VmPushValue(vm, &result, 1);
}

void bn_getchar (vmfile_t* vm)
{
	char c;

	c = _getch();

	VmPushValue(vm, &c, 1);
}