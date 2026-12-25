#include <windows.h>
#include <conio.h>
#include <stdio.h>

#include "tokenizer.h"

//token_t
token_t::token_t ()
{
	memset(cur, 0, 64);
	type = 0;
}

bool token_t::operator == (const char* str)
{
	if (!strcmp(cur, str)) return 1;
	return 0;
}

bool token_t::operator != (const char* str)
{
	if (strcmp(cur, str)) return 1;
	return 0;
}

bool token_t::operator == (token_t tok)
{
	if (!strcmp(cur, tok.cur)) return 1;
	return 0;
}

bool token_t::operator != (token_t tok)
{
	if (strcmp(cur, tok.cur)) return 1;
	return 0;
}

void token_t::operator = (const char* str)
{
	strcpy(cur, str);
}