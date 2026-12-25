//Основной код парсера выражений и BUILT-IN конструкций
//Чеботарев А.

#include <windows.h>
#include <conio.h>
#include <stdio.h>

#include "tokenizer.h"
#include "op.h"
#include "vm.h"

#include "parser.h"
#include "p_base.h"
#include "p_expression.h"
#include "p_statements.h"
#include "p_declare.h"
#include "lexer.h"
#include "builtin.h"




//Таблица типов
int ttab_count = 4;
type_t ttab [256];

var_t vtab [1024];
int vtab_address = 20;
int vtab_count = 0;

var_t loctab [512];
int loctab_address =0;
int loctab_count = 0;
int loctab_size = 0;
int loctab_pos = 0;

int ftab_count = 0;
func_t ftab [1024];

token_t token, next;

char firsterror[256];

int ftab_current;

int strtab_count = 0;
str_t strtab[256];

int exp_size = 0;

bool g_err = false;
int curline = 1;

code_t entry;
code_t code;

FILE* curfile;
char curfile_name [256];

int deftab_count = 0;
def_t deftab [512];

int nextline;
void Begin ()
{
	token = l_Next(curfile, &curline);
	nextline = curline;
	next = l_Next(curfile, &nextline);
	
}

void Next ()
{
	token = next;
	curline = nextline;

	next = l_Next(curfile, &nextline);
}


void CreateFunction (code_t* code, int index)
{
	//Смещение к коду функции
	ftab[index].offset = code->pos;

	ftab_current = index;

	//Копируем аргументы в таблицу локальных переменных
	for(int i=0;i<ftab[index].arg_count;i++)
	{
		loctab[loctab_count] = ftab[index].args[i];
		loctab[loctab_count].address -= 12; //После параметра идет ret_address и stack_frame
		loctab_count++;
	}

	//Сохраним текущее значение стекового кадра
	
	b_AddByte(code, op_pushdigit);
	b_AddInt(code, stack_frame);

	b_AddByte(code, op_pushvalue);
	b_AddInt(code, 4);

	//Приравняем значению стекового кадра текущую позицию в стеке

	b_AddByte(code, op_mova);
	b_AddInt(code, stack_frame);
	b_AddInt(code, stack_pos);
	b_AddInt(code, 4);
	
	Block(code, ftab[index].arg_count);

	//Восстановим предыдущее значение стекового кадра

	b_AddByte(code, op_pushdigit);
	b_AddInt(code, stack_frame);

	b_AddByte(code, op_popvalue);
	b_AddInt(code, 4);
	
	//RETURN
	b_AddByte(code, op_ret);
}

void CreateArgs (code_t* code, int index)
{
	int pos = 0;
	while (1)
	{
		if (token == ")")
		{
			if (pos != ftab[index].arg_count)
			{
				b_error("'%s': function does not take %i parameters", ftab[index].name, pos);
				return;
			}	
			break;
		}

		exp_t res = e_Expression(code);
		if (g_err) return;

		if (res.array)
		{
			b_error("'%s': parameter %i: array type", ftab[index].name, pos);
			return;
		}

		if (res.pointer != ftab[index].args[pos].pointer)
		{
			b_error("'%s': parameter %i: pointer types mismatch", ftab[index].name, pos);
			return;
		}

		if (res.type != ftab[index].args[pos].type && !ftab[index].args[pos].pointer) 
			e_TypeCast(code, res, ftab[index].args[pos].type, true);		

		if (g_err) return;

		if (token == ",") Next();
		
		pos++;
	}
	return;
}

int Args (var_t* args)
{
	int count = 0;
	int type;
	int arg_offset = 0;
	bool pointer;

	while (1)
	{

		if (token == ")") break;
		if ((type = b_FindType()) == -1)
		{
			b_error("'%s': undeclared type", token.cur);
			return 0;
		}
			
		//Копируем тип
		args[count].type = type;
		args[count].arr_count = 1;

		Next();

		//Указатель
		if (token == "*")
		{
			pointer = true;
			Next();
		}
		else pointer = false;

		args[count].pointer = pointer;
		
		if (token == "," || token == ")") strcpy(args[count].name, "");	
		else
		{
			//Если уже имеется переменная в локальной таблице
			b_CheckIdent(args, 0, count);
			if (g_err) return 0;
			//Получаем и копируем идентификатор
			strcpy(args[count].name, token.cur);

			Next();
		}

		count++;

		if (token != ",") break;

		Next();
	}

	//Обсчет смещений
	//первый аргумент будет иметь наибольшее смещение

	int offset = 0;
	for (int i=count-1;i>=0;i--)
	{
		args[i].address = - offset;
		offset += b_VarSize(&args[i]);
	}

	return count;
}






void Stmts (code_t* code)
{
	while (1)
	{
		if (token.type == 0 || next.type == 0) break;
		s_GlobStm(code);
		if (g_err) break;

	}

}

void Block(code_t* code, int localsize)
{
	
	//Сохраним текущее кол-во и позицию локальной таблицы
	int cur_count = loctab_count;
	int cur_pos = loctab_pos;
	int cur_size = loctab_size;
	int cur_address = loctab_address;

	//Сдвинем позицию в конец
	loctab_pos = loctab_count-localsize;
	
	if (token == "{")
	{
		Next();
		while (1)
		{
			if (token == "}")
			{
					

				//Восстановим в первоначальный вид
				loctab_count = cur_count;
				loctab_pos = cur_pos;
				loctab_address = cur_address;
				

				//Освободим стек от локальных переменных в конце работы блока
				b_AddStp(code, -(loctab_size - cur_size));

				loctab_size = cur_size;
				
				Next();
				break;
			}
			s_LocStm(code);
			if (g_err) break;
			
		}
	}
	else s_LocStm(code);

	s_Stp(code);
}



void Parse (char* fname, vmfile_t* res)
{
	int i;

	memset(res, 0, sizeof(vmfile_t));
	
	Begin();
	Stmts(&code);

	res->vmf_count = ftab_count;
	for (i=0;i<ftab_count;i++)
	{
		if (ftab[i].use && !ftab[i].body && !ftab[i].import)
		{
			b_error("'%s': using function without body", ftab[i].name);
			return;
		}

		strcpy(res->vmf[i].name, ftab[i].name);

		if (ftab[i].ret_pointer) res->vmf[i].ret_size = 4;
		else res->vmf[i].ret_size = ttab[ftab[i].ret_type].size;

		int arg_size = 0;
		for (int j=0;j<ftab[i].arg_count;j++)
			arg_size += b_VarSize(&ftab[i].args[j]);

		res->vmf[i].arg_size = arg_size;

		res->vmf[i].import = ftab[i].import;
		if (!ftab[i].import) res->vmf[i].offset = ftab[i].offset;
	}

	//Добавим выход в entry point
	b_AddByte(&entry, op_ret);

	//И создадим эту функцию
	strcpy(res->vmf[res->vmf_count].name, "!__entry");
	res->vmf[res->vmf_count].func_ptr = NULL;
	res->vmf[res->vmf_count].import = false;
	res->vmf[res->vmf_count].offset = code.pos;
	res->vmf_count++;

	res->vmcode_count = code.pos + entry.pos;
	res->vmcode.code = (BYTE*)malloc(res->vmcode_count);

	memcpy(res->vmcode.code, code.code, code.pos);
	memcpy(res->vmcode.code + code.pos, entry.code, entry.pos);

	res->vmem_count = vtab_address;
	res->vmstack_pos = vtab_address;
	res->vmstack_count = 32768;

	res->vmem = (BYTE*)malloc(res->vmem_count + res->vmstack_count);

	res->vmvar_count = vtab_count;
	for (i=0;i<vtab_count;i++)
	{
		strcpy(res->vmvar[i].name, vtab[i].name);
		res->vmvar[i].address = vtab[i].address;
	}

	res->vmstr_count = strtab_count;
	for(i=0;i<strtab_count;i++)
	{
		strcpy(res->vmstr[i].str, strtab[i].str);
		res->vmstr[i].address = strtab[i].address;
		memcpy(res->vmem + strtab[i].address, strtab[i].str, strlen(strtab[i].str)+1);
	}
}

void VmFree (vmfile_t* vm)
{
	if (vm->vmcode.code) free(vm->vmcode.code);
	if (vm->vmem) free(vm->vmem);
}

bool McInit ()
{
	ttab_count = 4;

	strcpy(ttab[0].name, "int");
	ttab[0].size = 4;
	ttab[0].field_count = 0;

	strcpy(ttab[1].name, "float");
	ttab[1].size = 4;
	ttab[1].field_count = 0;

	strcpy(ttab[2].name, "char");
	ttab[2].size = 1;
	ttab[2].field_count = 0;

	strcpy(ttab[3].name, "void");
	ttab[3].size = 0;
	ttab[3].field_count = 0;

	code.code = (BYTE*)malloc(131072);
	memset(code.code, 0, 131072);
	code.pos = 0;

	entry.code = (BYTE*)malloc(32768);
	memset(entry.code, 0, 32768);
	entry.pos = 0;

	if (!code.code || !entry.code) return 0;
	return 1;
}

void McFree ()
{
	if (code.code) free(code.code);
	if (entry.code) free(entry.code);
}

void VmSetStd (vmfile_t* vm)
{
	VmSetImport(vm, "scan", bn_scan); 
	VmSetImport(vm, "print", bn_print);
	VmSetImport(vm, "atoi", bn_atoi); 
	VmSetImport(vm, "itoa", bn_itoa); 
	VmSetImport(vm, "ftoa", bn_ftoa); 
	VmSetImport(vm, "atof", bn_atof);
	VmSetImport(vm, "strcpy", bn_strcpy);
	VmSetImport(vm, "memcpy", bn_memcpy);
	VmSetImport(vm, "GetCursorPos", bn_GetCursorPos);
	VmSetImport(vm, "newline", bn_newline);
	VmSetImport(vm, "GetAsyncKeyState", bn_GetAsyncKeyState);
	VmSetImport(vm, "fopen", bn_fopen);
	VmSetImport(vm, "fwrite", bn_fwrite);
	VmSetImport(vm, "fread", bn_fread);
	VmSetImport(vm, "fclose", bn_fclose);
	VmSetImport(vm, "fsize", bn_fsize);
	VmSetImport(vm, "fseek", bn_fseek);
	VmSetImport(vm, "feof", bn_feof);
	VmSetImport(vm, "getchar", bn_getchar);
}

void VmEntry (vmfile_t* vm)
{
	int ret = -1;
	VmSetFunc(vm, "!__entry");
	VmPushValue(vm, &ret, 4);	

	while(1)
	{
		if (!VmInstr(vm)) break;
	}
}


bool VmCall (vmfile_t* vm, void* res, const char* fname,...)
{
	int ret = -1;
	int index;
	
	for(int i=0;i<vm->vmf_count;i++)
	{
		if (!vm->vmf[i].import && !strcmp(fname, vm->vmf[i].name))
		{
			index = i;
			break;
		}
	}

	int ret_val = vm->vmstack_pos;

	//Выделим память под возвращаемое значение
	vm->vmstack_pos += vm->vmf[index].ret_size;

	//Перенесем ret_address
	memcpy(vm->vmem + ret_address, &ret_val, 4);

	char** arg_ptr = (char**)&fname;
	VmPushValue(vm, arg_ptr+1, vm->vmf[index].arg_size);


	vm->vmcode.pos = vm->vmf[index].offset;

	VmPushValue(vm, &ret, 4);
	while(1)
	{
		if (!VmInstr(vm)) break;
	}

	vm->vmstack_pos -= vm->vmf[index].arg_size;
	
	VmPopValue(vm, res, vm->vmf[index].ret_size);
	return 1;
}
 
struct ppp
{
	float x;
	float y;
};

void main ()
{

	vmfile_t vm;

	char path[32];
	scanf("%s", path);
	
	strcpy(curfile_name, path);
	curfile = fopen(path, "r");


	McInit();
	Parse(path, &vm);
	if (g_err) return;
	
	

	VmWrite(&vm, "nat.txt");

	
	VmSetStd(&vm);
	VmEntry(&vm);

	VmCall(&vm, NULL, "main");
	VmFree(&vm);


	McFree();
	
	_getch();


	
}