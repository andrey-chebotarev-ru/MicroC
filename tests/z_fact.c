#include "z_std.h"


int fact (int i)
{
	
	int count,res;

	count = 0;
	res = 1;

	while(count < i)
	{
		res = res * (count + 1);
		count++;
	}

	
	return res;
}

void main ()
{
	print("Enter int:");
	char str[10];
	scan(str);
	int i;
	i = atoi(str);
	while (i>1)
	{
		itoa(str, fact(i));
		print(str);
		i--;
	}
	
}




