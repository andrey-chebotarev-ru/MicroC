struct vmfile_t;
struct code_t
{
	int pos;
	BYTE* code;
};

struct vmfunc_t
{
	char name [64];

	int arg_size;
	int ret_size;

	bool import;
	int offset;
	void (*func_ptr)(vmfile_t*);
};

struct vmvar_t
{
	char name [64];
	int address;
};

struct str_t
{
	char str [256];
	int address;
};


struct vmfile_t
{
	int vmstack_pos;
	int vmstack_count;

	BYTE* vmem;
	int vmem_count;

	vmfunc_t vmf[1024];
	int vmf_count;

	str_t vmstr[256];
	int vmstr_count;

	vmvar_t vmvar[1024];
	int vmvar_count;

	code_t vmcode;
	int vmcode_count;
};

BYTE VmGetByte (vmfile_t*);
void VmWrite (vmfile_t*, const char*);
void VmRead (vmfile_t*, char*);
bool VmSetImport (vmfile_t*, const char*, void (*)(vmfile_t*));
void VmReset (vmfile_t*);
void VmPopValue (vmfile_t*, void*, int);
void VmPushValue (vmfile_t*, void*, int);
bool VmSetFunc (vmfile_t*, const char*);
bool VmSetVar (vmfile_t*, char*, void**);
bool VmInstr (vmfile_t*);