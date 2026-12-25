#include <windows.h>
#include <stdio.h>
#include "tokenizer.h"
#include "vm.h"
#include "parser.h"
int rr=1;
token_t l_Next (FILE* g_file, int* line)
{
	token_t tok;
	char c = {};
	int t,type,pos;

	memset (tok.cur, 0, 64);

	pos = 0;

	//Пропустим пробелы и табуляцию
	do
	{
		if (c == 10)
		{
			*line = *line + 1;
		}
		fread(&c, 1, 1, g_file);

		//Выходим, если далее идет конец файла
		if (feof(g_file))
		{
			tok.type = 0;
			return tok;
		}
		
	}
	while (c == 10 || c == 13 || c == 9 || c == ' '); 

	//CHAR
	if (c == 39)
	{
		fread(&c, 1, 1, g_file);
		sprintf(tok.cur, "%i", (int)c);
		tok.type = 1;
		fread(&c, 1, 1, g_file);
		goto l_check;
	}

	//STRING
	if (c == '"')
	{
		while (1)
		{
			fread(&c, 1, 1, g_file);
			if (c == '"') break;
			tok.cur[pos++] = c;	
		}
		tok.type = 4;
		goto l_check;
	}

	//NAME
	if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
	{
		while (1)
		{

			if (((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '_')) && !feof(g_file))
			{
				tok.cur[pos++] = c;
			}
			else
			{
				tok.type = 2;
				fseek(g_file, -1, SEEK_CUR);
				goto l_check;
			}
			fread(&c, 1, 1, g_file);
		}
	}

	//DIGIT
	if ((c >= '0' && c <= '9'))
	{
		while (1)
		{

			if (((c >= '0' && c <= '9') || (c == '.')) && !feof(g_file))
			{
				tok.cur[pos++] = c;
			}
			else
			{
				tok.type = 1;
				fseek(g_file, -1, SEEK_CUR);
				goto l_check;
			}
			fread(&c, 1, 1, g_file);
		}
	}

	if (strchr("({[,)}];#", c))
	{
		tok.cur[0] = c;
		tok.type = 3;
		goto l_check;
	}

	if (strchr("+-*/\=%<>|&!.:", c))
	{
		while (1)
		{
			if (strchr("+-*/\=%<>|&!.:", c) && !feof(g_file))
			{
				tok.cur[pos++] = c;
			}
			else
			{
				tok.type = 3;
				fseek(g_file, -1, SEEK_CUR);
				goto l_check;
			}
			fread(&c, 1, 1, g_file);
		}
	}

	
	fread(&c, 1, 1, g_file);
	tok.type = 4;
	return tok;


l_check:
	for (int i=0;i<deftab_count;i++)
	{
		if (tok == deftab[i].key)
		{
			tok = deftab[i].value;
			break;
		}
	}
	return tok;
}

