#define DIGIT 1
#define NAME 2
#define OPR 3
#define STRING 4
#define RVALUE 5
#define LVALUE 6

//Variable
struct var_t
{
	char name [64];
	int type;
	bool pointer;
	long address;
	int arr_count;
};

//Expression
struct exp_t
{
	int type;
	bool pointer;
	int access;
	bool array;
};

struct func_t
{
	char name [64];
	int ret_type;
	bool ret_pointer;
	int arg_count;
	var_t args [64];
	bool body;
	bool import;
	bool use;
	int offset;
};

//Type
struct type_t
{
	char name [64];
	int size;
	var_t fields [32];
	int field_count;
};

//Definition
struct def_t
{
	token_t key;
	token_t value;
};

extern int ftab_current;

extern token_t token;
extern token_t next;

extern int ttab_count;
extern type_t ttab [256]; 

extern int loctab_address;
extern int loctab_count;
extern int loctab_size;
extern int loctab_pos;
extern var_t loctab [512];

extern var_t vtab [1024];
extern int vtab_address;
extern int vtab_count;

extern int ftab_count;
extern func_t ftab [1024];

extern int strtab_count;
extern str_t strtab[256];

extern char firsterror[256];

extern int exp_size;

extern bool g_err;
extern int curline;


extern code_t code;
extern code_t entry;

extern FILE* curfile;
extern char curfile_name [256];

extern int deftab_count;
extern def_t deftab [512];

extern int nextline;

void Next();
void CreateArgs(code_t*, int);
void Block(code_t*, int);
int Args (var_t*);
void CreateFunction (code_t*, int);
void Begin ();
void Stmts (code_t*);
