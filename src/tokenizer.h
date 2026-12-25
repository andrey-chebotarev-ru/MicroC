/*
	tokenizer.h
*/

class token_t
{
public:
	token_t ();
	int type;
	bool operator == (const char*);
	bool operator == (token_t);
	bool operator != (token_t);
	bool operator != (const char*);
	void operator = (const char*);
	char cur [64];
};
