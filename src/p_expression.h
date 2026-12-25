void e_TypeCast (code_t*, exp_t, int, bool);
exp_t e_Expression (code_t*);
exp_t e_CreateOperand (code_t*, token_t, exp_t, exp_t);
exp_t e_Access(code_t*);
exp_t e_GetOperand(code_t*);