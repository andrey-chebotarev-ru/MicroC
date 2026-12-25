#include <windows.h>
#include <stdio.h>
#include <conio.h>

#include "op.h"
#include "tokenizer.h"
#include "vm.h"
#include "parser.h"


void b_error (const char* str, ...)
{
	if (g_err) return;
	int* ptr;
	ptr = (int*)&str;
	char res[256];
	int pos = 0;
	memset(res, 0, 256);

	for (int i=0;i<strlen(str);i++)
	{
		if (str[i] == '%')
		{
			i++;
			if (str[i] == 'i')
			{
				char digit[16];
				sprintf(digit, "%i", *(ptr+1));
				memcpy(res + pos, digit, strlen(digit));
				pos += strlen(digit);
				ptr++;
			}

			if (str[i] == 's')
			{
				if (strlen((char*)*(ptr+1)) != 0) sprintf(res, "%s%s", res, (char*)*(ptr+1));
				if (strlen((char*)*(ptr+1)) != 0) pos += strlen((char*)*(ptr+1));
				ptr++;
			}

		}
		else
			res[pos++] = str[i];
	}

	char tmp[256] = "error: ";
	sprintf(tmp, "%s%s", tmp, res);

	printf("%s(%i): ", curfile_name, curline);
	printf("%s\n", tmp);

	g_err = true;

	_getch();

}



void b_AddByte (code_t* c, int num)
{
	c->code[c->pos++] = (BYTE)num; 
}

void b_AddInt (code_t* c, int num)
{
	memcpy(c->code + c->pos, &num, 4);
	c->pos += 4;
}

void b_AddFloat (code_t* c, float num)
{
	memcpy(c->code + c->pos, &num, 4);
	c->pos += 4;
}

void b_AddStp (code_t* code, int num)
{
	if (!num) return;
	b_AddByte(code, op_stp);
	b_AddInt(code, num);
}

void b_AddIntP (code_t* c, int pos, int num)
{
	memcpy(c->code + pos, &num, 4);
}

int b_FindType ()
{
	
	for (int i=0;i<ttab_count;i++)
	{	
		if(token == ttab[i].name) 
		{
			
			return i;
		}
	}
	return -1;
}

int b_FindVar ()
{
	for (int i=0;i<vtab_count;i++)
		if(token == vtab[i].name) return i;
	return -1;
}

int b_FindLocVar ()
{
	//Поиск начинается с конца
	for (int i=loctab_count-1;i>=0;i--)
		if(token == loctab[i].name) return i;
	return -1;
}

int b_FindMember (int index)
{
	for (int i=0;i<ttab[index].field_count;i++)
		if (token == ttab[index].fields[i].name) return i;
	return -1;
}

int b_FindFunc (char* str)
{
	for (int i=0;i<ftab_count;i++)
		if (!strcmp(str, ftab[i].name)) return i;
	return -1;
}

void b_CheckIdent (var_t* tab, int pos, int count)
{
	int i;

	//А вдруг это вообще не Name
	if (token.type != NAME)
	{
		b_error("'%s': illegal identifier", token.cur);
		return;
	}
	
	//Если уже есть такая переменная
	for (i=pos;i<count;i++)
	{
		if (token == tab[i].name)
		{
			b_error("'%s': already defined", token.cur);
			return;			
		}
	}

	//Если вдруг это ключевое слово
	if (token == "do" || 
		token == "while" ||
		token == "if" ||
		token == "else")
	{
		b_error("'%s': illegal identifier", token.cur);
		return;
	}
		
	//Если вдруг это тип
	for (i=0;i<ttab_count;i++)
	{
		if (token == ttab[i].name)
		{
			b_error("'%s': illegal identifier", token.cur);
			return;
		}
	}
}

int b_VarSize (var_t* var)
{
	if (var->pointer) return 4 * var->arr_count;
	else
	return ttab[var->type].size * var->arr_count;
	
}
