#include <windows.h>
#include <stdio.h>
#include "op.h"
#include "vm.h"
#include "tokenizer.h"

#include "parser.h"
#include "p_base.h"

#include "p_Expression.h"

exp_t e_Operator (code_t* code, int mode);

exp_t e_Expression (code_t* code)
{
	return e_Operator(code, 0);
}


void e_TypeCast (code_t* code, exp_t src, int t, bool side)
{
	exp_t target;

	target.access = RVALUE;
	target.array = false;
	target.pointer = false;
	target.type = t;

	if ((src.type != 0 && src.type != 1 && src.type != 2) || src.pointer || src.array) 
	{
		char ptr[2] = {0};
		char arr[4] = {0};

		if (src.pointer) sprintf(ptr, "*");
		if (src.array) sprintf(arr, " []");

		b_error("<typecast>: could not convert from '%s%s%s' to '%s'", ttab[src.type].name, ptr, arr, ttab[t].name);
		return;
	}

	//Т.к. левый операнд лежит над правым, то для его снятия нужно снять правый
	if (!side)
	{
		//Выкидываем правый (самый верхний) операнд во временный регистр reg_0
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, reg_0);
		b_AddByte(code, op_popvalue);
		if (t == 2) b_AddInt(code, 1);
		else b_AddInt(code, 4);
	}

	switch (t)
	{
	case 0:
		if (src.type == 0) break;
		if (src.type == 1) {b_AddByte(code, op_fti); break;}
		if (src.type == 2) {b_AddByte(code, op_bti); break;}

	case 1:
		if (src.type == 0) {b_AddByte(code, op_itf); break;}
		if (src.type == 1) break;
		if (src.type == 2) {b_AddByte(code, op_btf); break;}

	case 2:
		if (src.type == 0) {b_AddByte(code, op_itb); break;}
		if (src.type == 1) {b_AddByte(code, op_ftb); break;}
		if (src.type == 2) break;
	}

	if (!side)
	{
		//И закидываем обратно
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, reg_0);
		b_AddByte(code, op_pushvalue);
		if (t == 2) b_AddInt(code, 1);
		else b_AddInt(code, 4);
	}
}

exp_t e_Operator (code_t* code, int mode)
{
	token_t op;
	exp_t left{}, right{}, res{};

	switch (mode)
	{
	case 0: //=
		left = e_Operator(code, 1);
		if (g_err) return res;
		res = left;
		while (token == "=")
		{
			op = token;
			Next();
			right = e_Operator(code, 0);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 1: // ||
		left = e_Operator(code, 2);
		if (g_err) return res;
		res = left;
		while (token == "||")
		{
			op = token;
			Next();
			right = e_Operator(code, 2);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 2:
		left = e_Operator(code, 3);
		if (g_err) return res;
		res = left;
		while (token == "&&")
		{
			op = token;
			Next();
			right = e_Operator(code, 3);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 3:
		left = e_Operator(code, 4);
		if (g_err) return res;
		res = left;
		while (token == "==" || token == "!=")
		{
			op = token;
			Next();
			right = e_Operator(code, 4);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 4:
		left = e_Operator(code, 5);
		if (g_err) return res;
		res = left;
		while (token == ">=" || token == "<=" || token == ">" || token == "<")
		{
			op = token;
			Next();
			right = e_Operator(code, 5);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 5:
		left = e_Operator(code, 6);
		if (g_err) return res;
		res = left;
		while (token == "+" || token == "-" || token == "%")
		{
			op = token;
			Next();
			right = e_Operator(code, 6);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 6:
		left = e_Operator(code, 7);
		if (g_err) return res;
		res = left;
		while (token == "*" || token == "/")
		{
			op = token;
			Next();
			right = e_Operator(code, 7);
			if (g_err) return res;
			res = e_CreateOperand(code, op, left, right);
		}
		return res;

	case 7:
		if (token == "+" || token == "-")
		{
			op = token;
			Next();
			b_AddByte(code, op_pushdigit);
			b_AddInt(code, 0);
			right = e_Operator(code, 7);
			if (g_err) return res;
			token_t tok;
			strcpy(tok.cur, "-u");
			return e_CreateOperand(code, tok, left, right);
		}
		return e_Operator(code, 8);

	case 8:
		left = e_Access(code);
		if (g_err) return res;

		if (token == "++" || token == "--")
		{
			op = token;
			Next();
			token_t tok;
			if (op == "++") strcpy(tok.cur, "u++");
			else strcpy(tok.cur, "u--");

			return e_CreateOperand(code, tok, left, right);
		}
		return left;
	}
}

//Операторы доступа
exp_t e_Access (code_t* code)
{
	int access = 0; //0-доступ по ссылке 1-по адресу 2 - по значению указателя
	exp_t res{};
	token_t op;
	

	//Оператора захвата адреса и разыменования
	if (token == "&" || token == "*")
	{
		if (token == "&") access = 1;
		else access = 2;

		Next();
	}


	//Сначала получить операнд
	exp_t left = e_GetOperand(code);
	if (g_err) return res;

	while (token == "[" || token == "." || token == "->")
	{
		op = token;

		Next();

		if (op == "[")
		{

			//Если обьект - указатель, то при доступе к элементу массива, на который он ссылается 
			//нужно закинуть адрес этого обьекта (значение указателя)
			if (left.pointer && !left.array)
			{
				//Закидываем адрес на кот. ссылается указатель (значение указателя)
				b_AddByte(code, op_pushvalue);
				b_AddInt(code, 4);
			}

			//Транслируем выражение в квадратных скобках
			exp_t inner = e_Expression(code);
			if (g_err) return res;

			if (token != "]")
			{
				b_error("missing ']'");
				return res;
			}
			
			if (inner.array)
			{
				b_error("array: inner expression an array type");
				return res;
				
			}

			if (left.access != LVALUE)
			{
				b_error("array: left side must be l-value");
				return res;
			}
			
			if (!left.array && !left.pointer)
			{
				b_error("array: illegal left side");
				return res;
			}

			if (inner.type != 0) e_TypeCast(code, inner, 0, 1);
			if (g_err) return res;

			if (left.array)
			{
				//Сдвинем начальный аддрес переменной
				//res_address = object_address + index * size 
				b_AddByte(code, op_pushdigit);
				if (left.pointer) b_AddInt(code, 4);
				else b_AddInt(code, ttab[left.type].size);

				b_AddByte(code, op_mul);
				b_AddByte(code, op_add);

				//Теперь переменная не массив
				left.array = false;

				Next();

				continue;
			}

			//Затем разрешается доступ к элементам по указателю
			if (left.pointer)
			{
				//Сдвинем начальный адрес значения указателя, который закинули раннее
				b_AddByte(code, op_pushdigit);
				b_AddInt(code, ttab[left.type].size);

				b_AddByte(code, op_mul);
				b_AddByte(code, op_add);

				//Теперь переменная не указатель
				left.pointer = false;

				Next();

				continue;
			}

		
		}

		if (op == ".")
		{
			int index;

			if (left.access != LVALUE || left.array || left.pointer) 
			{
				b_error("'%s': illegal access", token.cur);
				return res;
			}

			if ((index = b_FindMember(left.type)) == -1) 
			{
				b_error("'%s' not a member of '%s'", token.cur, ttab[left.type].name);
				return res;
			}

			b_AddByte(code, op_pushdigit);
			b_AddInt(code, ttab[left.type].fields[index].address);
			b_AddByte(code, op_add);

			left.access = LVALUE;
			left.array = (ttab[left.type].fields[index].arr_count > 1);
			left.pointer = ttab[left.type].fields[index].pointer;
			left.type = ttab[left.type].fields[index].type;

			Next();

			continue;
		}

		if (op == "->")
		{
			int index;

			if (left.access != LVALUE || left.array || !left.pointer) 
			{
				b_error("'%s': illegal access", token.cur);
				return res;
			}

			if ((index = b_FindMember(left.type)) == -1) 
			{
				b_error("'%s' not a member of '%s'", token.cur, ttab[left.type].name);
				return res;
			}

			//Получаем адрес переменной по указателю
			b_AddByte(code, op_pushvalue);
			b_AddInt(code, 4);

			b_AddByte(code, op_pushdigit);
			b_AddInt(code, ttab[left.type].fields[index].address);
			b_AddByte(code, op_add);

			left.access = LVALUE;
			left.array = (ttab[left.type].fields[index].arr_count > 1);
			left.pointer = ttab[left.type].fields[index].pointer;
			left.type = ttab[left.type].fields[index].type;

			Next();

			continue;

		}
	}

	//Доступ по ссылке
	if (access == 0)
	{
		//Если конечная переменная - массив, то превратим ее в указатель с доступом Readable
		if (left.array && !left.pointer && (token != "=" && token != "++" && token != "--"))
		{
			left.access = RVALUE;
			left.array = false;
			left.pointer = true;

			return left;
		}
		//Если дальше не идет присваивание, то кидаем значение переменной (если это переменная)
		if (token != "=" && token != "++" && token != "--" && left.access == LVALUE)
		{
			b_AddByte(code, op_pushvalue);
			
			if(left.pointer) b_AddInt(code, 4);
			else b_AddInt(code, ttab[left.type].size);

			left.access = RVALUE; //Теперь на вершине стека значение и присвоение к ней невозможно
			return left;
		}
		else
		{
			left.access = LVALUE;
			return left;
		}
		
	}

	if (access == 1)
	{
		//Захват адреса можно производить только с переменных - не указателей
		if (left.access != LVALUE || left.pointer) 
		{
			b_error("illegal indirection");
			return res;
		}

		//Теперь переменная стала своеобразным указателем
		left.pointer = true;

		return left;
	}

	if (access == 2)
	{
		//Разыменование можно производить только с переменных - указателей
		if (left.access != LVALUE || !left.pointer) 
		{
			b_error("illegal indirection");
			return res;
		}

		//Закидываем адрес на кот. ссылается указатель (значение указателя)
		b_AddByte(code, op_pushvalue);
		b_AddInt(code, 4);

		if (token != "=")
		{
			b_AddByte(code, op_pushvalue);
			b_AddInt(code, ttab[left.type].size);
			left.access = RVALUE;
		}

		//После разыменования переменная не является указателем
		left.pointer = false;
	}

	return left;
}

//Получить операнд
exp_t e_GetOperand (code_t* code)
{
	exp_t res;

	if (token.type == DIGIT)
	{	
		res.access = RVALUE;
		res.array = false;
		res.type = 1;
		res.pointer = false;
		
		b_AddByte(code, op_pushfloat);
		b_AddFloat(code, atof(token.cur));

		Next();
		return res;
	}

	if (token.type == STRING)
	{
		strcpy(strtab[strtab_count].str, token.cur);

		strtab[strtab_count].address = vtab_address;
		vtab_address += strlen(token.cur) + 1;

		res.access = RVALUE;
		res.array = false;
		res.pointer = true;
		res.type = 2;

		b_AddByte(code, op_pushdigit);
		b_AddInt(code, strtab[strtab_count].address);

		strtab_count++;

		Next();

		return res;
	}

	if (token.type == NAME)
	{ 
		int index;

		//Если это функция
		if ((index = b_FindFunc(token.cur)) != -1)
		{

			if(!ftab[index].import)
			{
				
				//Выделим память под возвращаемое значение
				if (ftab[index].ret_pointer) b_AddStp(code, 4);
				else
					b_AddStp(code, ttab[ftab[index].ret_type].size);

				//Сохраним текущее значение ret_address'а
				b_AddByte(code, op_pushdigit);
				b_AddInt(code, ret_address);
				b_AddByte(code, op_pushvalue);
				b_AddInt(code, 4);
				
				
				//ret_address = stack_pos - size
				//size = Сохр.значение ret_address'а + выделенная память + загруженные операнды на момент сохр. stack_pos

				/*
				push stack_pos
				push size
				sub
				pop ret_address
				*/

				b_AddByte(code, op_pushdigit);
				b_AddInt(code, stack_pos);

				b_AddByte(code, op_pushvalue);
				b_AddInt(code, 4);

				b_AddByte(code, op_pushdigit);
				b_AddInt(code, 8 + ttab[ftab[index].ret_type].size);

				b_AddByte(code, op_sub);

				b_AddByte(code, op_pushdigit);
				b_AddInt(code, ret_address);

				b_AddByte(code, op_popvalue);
				b_AddInt(code, 4);
				
			}

			Next();
			
			//Ошибка: отсутствие '('
			if (token != "(")
			{
				b_error("missing '('");
				return res;
			}

			Next();

			CreateArgs(code, index);
			if (g_err) return res;

			//Ошибка: отсутствие ')'
			if (token != ")")
			{
				b_error("missing ')'");
				return res;
			}

			ftab[index].use = true;

			if (ftab[index].import)
			{
				b_AddByte(code, op_far);
				b_AddInt(code, index);
			}
			else 
			{
				
				//Вызов функции
				b_AddByte(code, op_call);
				b_AddInt(code, index);

				int arg_size = 0;

				//Считаем размер аргументов
				for (int i=0;i<ftab[index].arg_count;i++) arg_size += b_VarSize(&ftab[index].args[i]);

				//Чистим от них стек после вызова
				b_AddStp(code, -arg_size);

				//Восстановим сохраненное значение ret_address'а
				b_AddByte(code, op_pushdigit);
				b_AddInt(code, ret_address);
				b_AddByte(code, op_popvalue);
				b_AddInt(code, 4);
				
			}

			res.access = RVALUE;
			res.array = false;
			res.type = ftab[index].ret_type;
			res.pointer = ftab[index].ret_pointer;

			Next();
			return res;
		}

		//Если не найдена локальная переменная
		if ((index = b_FindLocVar()) == -1) 
		{
			//Поиск в глобальной таблице
			if ((index = b_FindVar()) == -1)
			{
				b_error("'%s': undeclared variable/function", token.cur);
				return res;
			}		
			//Найдена глобальная переменная
			else
			{
				res.type = vtab[index].type;
				res.pointer = vtab[index].pointer;
				res.access = LVALUE;

				res.array = (vtab[index].arr_count > 1);

				//Кладем в стек адрес переменной
				b_AddByte(code, op_pushdigit); //Закидываем адрес глоб. идентиф.
				b_AddInt(code, vtab[index].address);
				
				Next();
				return res;
			}
		}
		//Найдена локальная переменная
		else
		{
			res.type = loctab[index].type;
			res.pointer = loctab[index].pointer;
			res.access = LVALUE;
			
			res.array = (loctab[index].arr_count > 1);

			//Кладем в стек адрес переменной stack_frame + var_offset
			b_AddByte(code, op_pushdigit);
			b_AddInt(code, stack_frame);
			b_AddByte(code, op_pushvalue);
			b_AddInt(code, 4);

			b_AddByte(code, op_pushdigit);
			b_AddInt(code, loctab[index].address);

			b_AddByte(code, op_add);
			
			Next();
			return res;
		}
	}

	//Выражение в скобках
	if (token == "(")
	{
		Next();
		exp_t res = e_Expression(code);
		if (g_err) return res;

		//Ошибка: отсутствие ')'
		if (token != ")")
		{
			b_error("missing ')'");
			return res;
		}
		
		Next();
		return res;
	}

	b_error("'%s': unexcepted token in expression");
	return res;
}


exp_t e_CreateOperand (code_t* code, token_t op, exp_t left, exp_t right)
{
	exp_t res;

	//(унарные) -
	if (op == "-u")
	{
		bool f;
		
		if (right.type == 1)
		{
			b_AddByte(code, op_fsub);
		}
		else
		{
			e_TypeCast(code, right, 0, true);
			if (g_err) return res;
			right.type = 0;
			b_AddByte(code, op_sub);
		}

		res.access = RVALUE;
		res.array = false;
		res.pointer = false;
		res.type = right.type;

		return res;
	}

	if (op == "u++" || op == "u--")
	{
		if (left.access != LVALUE)
		{
			b_error("left side must be l-value");
			return res;
		}

		if (left.type != 0 && left.type != 1)
		{
			b_error("illegal left side");
			return res;
		}

		if (op == "u++")
		{
			if (left.type == 1)
			{
				b_AddByte(code, op_fincr);
			} else b_AddByte(code, op_incr);
		}
		else 
		{
			if (left.type == 1)
			{
				b_AddByte(code, op_fdecr);
			} else b_AddByte(code, op_decr);
		}

		res.access = RVALUE;
		res.array = false;
		res.pointer = false;
		res.type = left.type;

		return res;
	}

	//(присвоение) =
	if (op == "=")
	{
		
		if (left.array)
		{
			b_error("assign: left side an array type");
			return res;
		}

		if (right.array)
		{
			b_error("assign: right side an array type");
			return res;
		}

		if (left.pointer != right.pointer)
		{
			b_error("assign: pointer types mismatch");
			return res;
		}

		if (left.type != right.type && !left.pointer)
		{
			e_TypeCast(code, right, left.type, true);
			if (g_err) return res;
		}
		
		b_AddByte(code, op_movs);

		if (left.pointer) b_AddInt(code, 4);
		else
			 b_AddInt(code, ttab[left.type].size);

		res.access = RVALUE;
		res.array = false;
		res.pointer = left.pointer;
		res.type = left.type;
		

		return res;
	}
	//(бинарные) * / + - % < > <= >= == != && ||
	if (op == "+" ||
		op == "-" ||
		op == "*" ||
		op == "/" ||
		op == "%"
		)
	{
		
		bool f;

		if (left.pointer && !left.array && op == "+")
		{



		}
		
		if (left.type == 1 || right.type == 1)
		{
			e_TypeCast(code, right, 1, true);
			e_TypeCast(code, left, 1, false);
			if (g_err) return res; 
			f = true;
		}
		else
		{
			e_TypeCast(code, right, 0, true);
			e_TypeCast(code, left, 0, false);
			if (g_err) return res;
			f = false;
		}


		if (op == "+") if (f) b_AddByte(code, op_fadd); else b_AddByte(code, op_add);
		if (op == "-") if (f) b_AddByte(code, op_fsub); else b_AddByte(code, op_sub);
		if (op == "*") if (f) b_AddByte(code, op_fmul); else b_AddByte(code, op_mul);
		if (op == "/") if (f) b_AddByte(code, op_fdiv); else b_AddByte(code, op_div);

		if (f) res.type = 1; else res.type = 0;
		res.access = RVALUE;
		res.array = false;
		res.pointer = false;

		return res;
	}

	if (op == "<" ||
		op == "<=" ||
		op == ">"  ||
		op == ">=" ||
		op == "==" ||
		op == "!="
		)
	{

		if (left.type != 1 || right.type != 1)
		{
			e_TypeCast(code, right, 1, true);
			e_TypeCast(code, left, 1, false);
			if (g_err) return res;
		}

		if (op == ">") b_AddByte(code, op_big);
		if (op == ">=") b_AddByte(code, op_bge);
		if (op == "<") b_AddByte(code, op_les);
		if (op == "<=") b_AddByte(code, op_lse);
		if (op == "==") b_AddByte(code, op_eql);
		if (op == "!=") b_AddByte(code, op_neq);

		res.access = RVALUE;
		res.array = false;
		res.pointer = false;
		res.type = 2;

		return res;
	}

	if (op == "||" ||
		op == "&&")
	{

		if (left.type != 2 || right.type != 2)
		{
			e_TypeCast(code, right, 2, true);
			e_TypeCast(code, left, 2, false);
		}

		if (op == "||") b_AddByte(code, op_or);
		if (op == "&&") b_AddByte(code, op_and);

		res.access = RVALUE;
		res.array = false;
		res.pointer = false;
		res.type = 2;

		return res;
	}
}