#include <windows.h>
#include <stdio.h>

#include "op.h"
#include "tokenizer.h"
#include "vm.h"
#include "parser.h"
#include "p_base.h"
#include "p_expression.h"

#include "p_declare.h"
void d_Enum (code_t* code, var_t* var, bool local);
void d_Initialize (code_t*, var_t*, bool);


//mode: 0 - global, 1 - local, 2 - struct
void d_Declare (code_t* code, var_t* struct_table, int* struct_current_address, int* struct_current_count, int type, int mode)
{

	int* current_address;
	int* current_count;
	var_t* current_table;

	int arr_count;
	char name [64];
	bool pointer;
	bool import;
	bool redef;

	//Определим начальный адрес в зависимости от типа обьявления
	switch (mode)
	{
	case 0: 
		current_address = &vtab_address;
		current_count = &vtab_count;
		current_table = vtab;
		break;

	case 1: 
		current_address = &loctab_address;
		current_count = &loctab_count;
		current_table = loctab;
		break;

	default:
		current_address = struct_current_address;
		current_count = struct_current_count;
		current_table = struct_table;
	};

	//Цикл по всем идентификаторам через запятую
	while (1)
	{

		//Определим, является ли функция внешней
		if (token == "import" && mode == 0) 
		{
			import = true;
			Next();
		}
		else import = false;

		//Определим, является ли очередная переменная указателем
		if (token == "*")
		{
			pointer = true;
			Next();
		}
		else pointer = false;

		//Проверим идентификатор на корректность
		if (token.type != NAME ||
			b_FindType() != -1 ||
			token == "do" ||
			token == "while" ||
			token == "if" ||
			token == "else" ||
			token == "for" ||
			token == "true" ||
			token == "false") 
		{
			b_error("def");
			return;
		}

		//Скопируем имя во временную переменную
		strcpy(name, token.cur);

		Next();

		//Функция
		if (token == "(" && mode == 0)
		{
			var_t args[64];
			int arg_count;
			int index;

			//Определим, определение новой функции или переопределение старой
			if ((index = b_FindFunc(name)) != -1) 
			{
				if (ftab[index].body)
				{
					b_error("redefinition '%s': body already exist", ftab[index].name); 
					return;
				}
				redef = true;
			}
			else
			{
				index = ftab_count;
				redef = false;
			}

			//Копирование ID
			strcpy(ftab[index].name, name);
			ftab[index].ret_pointer = pointer;

			Next();

			ftab[index].arg_count = Args(ftab[index].args); //Получаем формальные параметры
			if (g_err) return;
				
			if (token != ")")
			{
				b_error("missing ')'"); 
				return;
			}

			//Копируем тип возвращаемого значения и спецификатор
			ftab[index].ret_type = type;
			ftab[index].ret_pointer = pointer;
			ftab[index].import = import;

			if (!redef) ftab[index].use = false;
	
			Next();

			if (token == ";") //Обьявление прототипа без тела				
			{
				ftab[index].body = 0;
				if (!redef) ftab_count++;
				Next();
				return;
			}
			//Вместе с телом
				
			//Ошибка: внешние функции не могут иметь тело
			if (import)
			{
				b_error("'%s': import function with body", ftab[index].name);
				return;
			}

			ftab[index].body = 1;
			if (!redef) ftab_count++; //Добавляем функцию перед ее реализацией для возможности рекурсии
					
			if (!redef)CreateFunction(code, ftab_count - 1);
			else CreateFunction(code, index);
			return;
		}

		//Если не функция
		//Определим, является ли переменная массивом
		if (token == "[")
		{
			Next();

			if (token.type != DIGIT) 
			{
				b_error("'%s': not constant", token.cur);
				return;
			}		
			if ((arr_count = atoi(token.cur)) <= 1) 
			{
				b_error("'%s': illegal array size", token.cur);
				return;
			}
				
			Next();
		
			if (token != "]") 
			{
				b_error("missing ']'");
				return;
			}	
				
			Next();
		}
		else arr_count = 1;

		//Создадим переменную
		strcpy(current_table[*current_count].name, name);
		current_table[*current_count].address = *current_address;
		current_table[*current_count].arr_count = arr_count;
		current_table[*current_count].pointer = pointer;
		current_table[*current_count].type = type;

		//Для локальных переменных требуется выделение памяти в стеке
		if (mode == 1)
		{
			b_AddStp(code, b_VarSize(&current_table[*current_count]));
			loctab_size += b_VarSize(&current_table[*current_count]);
		}

		//Инкрементируем адрес и счетчик
		*current_address = *current_address + b_VarSize(&current_table[*current_count]);
		*current_count = *current_count + 1;

		if (token == "=")
		{
			Next();
			if (mode == 0) d_Initialize(&entry, &current_table[*current_count - 1], 0);
			if (mode == 1) d_Initialize(code, &current_table[*current_count - 1], 1);
			if (g_err) return;

			if (mode == 2) 
			{
				b_error("initialization in struct declaration");
				return;
			}
		}
		
		//Если дальше нет запятой - конец
		if (token != ",") break;

		Next();
	}
	
	if (token != ";")
	{
		b_error("missing ';'");
		return;
	}
	Next();
}

void d_Initialize (code_t* code, var_t* var, bool local)
{
	if (token == "{")
	{
		Next();
		d_Enum(code, var, local);
		return;
	}

	if (local)
	{
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, stack_frame);
		b_AddByte(code, op_pushvalue);
		b_AddInt(code, 4);
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, var->address);
		b_AddByte(code, op_add);
	}
	else
	{
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, var->address);
	}

	exp_t res = e_Expression(code);
	if (g_err) return;

	if (res.pointer != var->pointer)
	{
		b_error("initialization: pointer types mismatch");
		return;
	}

	if (res.type != var->type && !var->pointer)
		e_TypeCast(code, res, var->type, true);

	b_AddByte(code, op_movs);
	b_AddInt(code, b_VarSize(var));

	//Не забудем очистить стек
	b_AddStp(code, -b_VarSize(var));
}

//Комплексная инициализация

void d_Enum (code_t* code, var_t* var, bool local)
{
	if (var->pointer && var->type != 2) 
	{
		b_error("could not initialize pointer type");
		return;
	}

	int array_pos = 0;
	int member_pos = 0;

	while (1)
	{
		//Если переменная - массив, то перебираем элементы массива (тот-же тип)
		if (var->arr_count > 1)
		{
			if (array_pos == var->arr_count)
			{
				b_error("too many initializations");
				return;
			}
			//Готовим элемент массива
			var_t element;
			
			element = *var;
			element.arr_count = 1;
			element.address += array_pos * b_VarSize(&element);

			//Если далее идет '{' то запускаем перебор членов элемента
			if (token == "{")
			{
				Next();
				d_Enum(code, &element, local);
				if (g_err) return;
			}
			//В противном случае вычисляем выражение и приравниваем элементу
			else
			{
				if (local)
				{
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, stack_frame);
					b_AddByte(code, op_pushvalue);
					b_AddInt(code, 4);
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, element.address);
					b_AddByte(code, op_add);
				}
				else
				{
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, element.address);
				}

				exp_t res = e_Expression(code);

				if (res.pointer != element.pointer)
				{
					b_error("enum init: pointer types mismatch");
					return;
				}

				if (res.type != element.type && !element.pointer) 
					e_TypeCast(code, res, element.type, true);

				if (g_err) return;

				b_AddByte(code, op_movs);
				b_AddInt(code, b_VarSize(&element));
				
				//Не забудем очистить стек
				b_AddStp(code, -b_VarSize(&element));
			}

			array_pos++;

		}
		//Перебор членов
		else
		{
			if (member_pos == ttab[var->type].field_count)
			{
				b_error("too many initializations");
				return;
			}

			var_t member;

			member = ttab[var->type].fields[member_pos];
			member.address += var->address;

			//Если далее идет '{' то запускаем перебор члена
			if (token == "{")
			{
				Next();
				d_Enum(code, &member, local);
				if (g_err) return;
				Next();
			}
			//В противном случае вычисляем выражение и приравниваем члену
			else
			{
				if (local)
				{
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, stack_frame);
					b_AddByte(code, op_pushvalue);
					b_AddInt(code, 4);
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, member.address);
					b_AddByte(code, op_add);
				}
				else
				{
					b_AddByte(code, op_pushdigit);
					b_AddInt(code, member.address);
				}

				exp_t res = e_Expression(code);
				if (g_err) return;

				if (res.pointer !=member.pointer)
				{
					b_error("enum init: pointer types mismatch");
					return;
				}

				if (res.type != member.type && !member.pointer) 
					e_TypeCast(code, res, member.type, true);

				b_AddByte(code, op_movs);
				b_AddInt(code, b_VarSize(&member));
				
				//Не забудем очистить стек
				b_AddStp(code, -b_VarSize(&member));
			}

			member_pos++;
		}

		if (token != ",") break;
		Next();
	}
	
	if (token != "}") 
	{
		b_error("missing ';'");
		return;
	}
	Next();
}