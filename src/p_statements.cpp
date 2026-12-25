#include <windows.h>
#include <stdio.h>

#include "op.h"
#include "tokenizer.h"
#include "vm.h"
#include "lexer.h"
#include "parser.h"
#include "p_base.h"
#include "p_expression.h"
#include "p_declare.h"

void s_Comments ()
{
	if (token == "//")
	{
		int s_line = curline;
		
		do
		{
			Next();
		} while(s_line == curline && token.type != 0);

	}

	if (token == "/*")
	{
		while (token != "*/")
		{
			Next();
		} 
		Next();
	}
}
void s_GlobStm (code_t* code)
{
	int f;

	if (token == "//" || token == "/*")
	{
		s_Comments();
		return;
	}
	

	if (token == "#")
	{
		Next();
		if (token == "include")
		{
			char fname [64];
			int fline;

			//Переменные для сохранения текущего состояния
			char s_name[256];
			token_t s_token;
			token_t s_next;
			int s_line;
			int s_nextline;
			FILE* s_file;

			Next();

			strcpy(fname, token.cur);
			fline = curline;

			Next();

			//Сохраним текущее состояние
			strcpy(s_name, curfile_name);
			s_token = token;
			s_next = next;
			s_line = curline;
			s_nextline = nextline;
			s_file = curfile;

			//Откроем новый файл
			curfile = fopen(fname, "r");
			if (!curfile)
			{
				curline = fline;
				b_error("could not open '%s'", fname);
				return;
			}

			//Обновим состояние для импортируемого файла
			strcpy(curfile_name, fname);
			curline = 1;
		
			//Транслируем файл
			Begin();
			Stmts(code);
			if (g_err) return;

			//Восстоновим состояние
			strcpy(curfile_name, s_name);
			curline = s_line;
			nextline = s_nextline;
			curfile = s_file;
			token = s_token;
			next = s_next;

			return;
		}

		if (token == "define")
		{
			Next();
			deftab[deftab_count].key = token;
			Next();
			deftab[deftab_count].value = token;
			Next();
			deftab_count++;
			return;
		}

		b_error("'%s': illegal directive", token.cur);
		return;
	}
	if (token == "struct")
	{
		Next();

		int fcount = 0;
		int faddress = 0;

		b_CheckIdent(vtab, 0, vtab_count);
		if (g_err) return;

		//Копируем id
		strcpy(ttab[ttab_count].name, token.cur);

		Next();

		if (token != "{")
		{
			b_error("missing '{'");
			return;
		}

		Next();

		//Цикл по всем обьявлениям
		while (1)
		{
			int type;

			//Определим тип очередного поля(полей)
			if ((type = b_FindType()) == -1)
			{
				b_error("'%s': undeclared type", token.cur);
				return;
			}

			Next();

			d_Declare(NULL, ttab[ttab_count].fields, &faddress, &fcount, type, 2);
			if (g_err) return;

			if (token == "}") break;
		}

		ttab[ttab_count].field_count = fcount;
		ttab[ttab_count].size = faddress;
		ttab_count++;

		Next();

		if (token != ";")
		{
			b_error("missing ';'");
			return;
		}

		Next();
		return;
	}
	f=b_FindType();
	if(f!=-1)
	{
		Next(); 
		d_Declare(code, NULL, NULL, NULL, f, 0);
		if (g_err) return;
	}
	else 
	{
		b_error("unexpected: '%s'", token.cur);
	}

	return;

}

void s_Stp (code_t* code)
{
	b_AddStp(code, -exp_size);
	exp_size = 0;
}

void s_LocStm (code_t* code)
{

	if (token == "//" || token == "/*") 
	{
		s_Comments();
		return;
	}

	//return; | return exp;
	if (token == "return")
	{
		s_Stp(code);

		Next();

		//Возврат значения (не void-функция)
		if(ftab[ftab_current].ret_type != 3)
		{
			
			exp_t res = e_Expression(code);
			if (g_err) return;

			if (res.type != ftab[ftab_current].ret_type && !ftab[ftab_current].ret_pointer) 
				e_TypeCast(code, res, ftab[ftab_current].ret_type, true);

			if (g_err) return;

			//Закидываем по адресу ret_address возвращаемое значение, которое в данный момент на его вершине 
			
			/*
			pop *ret_address
			*/

			b_AddByte(code, op_pushdigit);
			b_AddInt(code, ret_address);
			b_AddByte(code, op_pushvalue);
			b_AddInt(code, 4);

			b_AddByte(code, op_popvalue);
			if (ftab[ftab_current].ret_pointer) b_AddInt(code, 4);
			else
				b_AddInt(code, ttab[ftab[ftab_current].ret_type].size);	
		}

		if (token != ";")
		{
			b_error("'return': missing ';'");
			return;
		}

		Next();

		//Освобождаем стек от локальных переменных
		b_AddStp(code, -loctab_size);

		//Восстановим сохраненное значение стекового кадра
		b_AddByte(code, op_pushdigit);
		b_AddInt(code, stack_frame);
		b_AddByte(code, op_popvalue);
		b_AddInt(code, 4);

		//Вернемся по текущему адресу возврата
		b_AddByte(code, op_ret);
		
		return;
	}

	//do block while(exp);
	if (token == "do")
	{
		s_Stp(code);

		int pos = code->pos;

		Next();

		Block(code, 0);
		if (g_err) return;

		if (token != "while")
		{
			b_error("'do' without 'while'");
			return;
		}

		Next();

		if (token != "(")
		{
			b_error("'while': missing '('");
			return;
		}

		Next();

		exp_t res = e_Expression(code);
		if (g_err) return;

		if(res.type != 2) e_TypeCast(code, res, 2, true);
		if (g_err) return;

		if (token != ")")
		{
			b_error("'while': missing ')'");
			return;
		}

		Next();

		if (token != ";")
		{
			b_error("'while': missing ';'");
			return;
		}

		Next();

		b_AddByte(code, op_jnz);
		b_AddInt(code, pos);

		return;
	}

	//while(exp) block
	if (token == "while")
	{
		s_Stp(code);

		int pos;
		int start = code->pos;

		Next();

		if (token != "(")
		{
			b_error("'while': missing '('");
			return;
		}

		Next();

		exp_t res = e_Expression(code);
		if (g_err) return;

		if (res.type != 2) e_TypeCast(code, res, 2, true);
		if (g_err) return;

		if (token != ")")
		{
			b_error("'while': missing ')'");
			return;
		}

		b_AddByte(code, op_jz);
		pos = code->pos;
		b_AddInt(code, 0);

		Next();

		Block(code, 0);
		if (g_err) return;

		b_AddByte(code, op_jmp);
		b_AddInt(code, start);

		int cur_pos = code->pos;
		code->pos = pos;
		b_AddInt(code, cur_pos);

		code->pos = cur_pos;

		return;
	}

	//if(exp) block [else block]
	if (token == "if")
	{
		s_Stp(code);

		int pos;

		Next();

		if (token != "(")
		{
			b_error("'if': missing '('");
			return;
		}

		Next();

		exp_t res = e_Expression(code);
		if (g_err) return;

		if (token != ")")
		{
			b_error("'if': missing ')'");
			return;
		}

		if (res.type != 2) e_TypeCast(code, res, 2, true);
		if (g_err) return;

		b_AddByte(code, op_jz);
		pos = code->pos;
		b_AddInt(code, 0);

		Next();

		Block(code, 0);
		if (g_err) return;

		int cur_pos = code->pos;
		code->pos = pos;
		b_AddInt(code, cur_pos);

		code->pos = cur_pos;

		return;
	}

	int f;

	if((f = b_FindType())!=-1)
	{
		Next(); 
		d_Declare(code, NULL, NULL, NULL, f, 1);
		if (g_err) return;
	}
	else 
	{
		exp_t res = e_Expression(code);
		if (g_err) return;
		if(res.pointer) exp_size += 4;
		else exp_size += ttab[res.type].size;

		//Ошибка: отсутствие ';'
		if (token != ";")
		{
			b_error("missing ';'");
			return;
		}

		Next();
		return;
	}

	return;
}
