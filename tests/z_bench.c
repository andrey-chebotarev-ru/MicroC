#include "z_std.h"


void bench (int* i, int* j)
{
	print("ll");
		
	if (*j == 100)
	{
		print("sss");
		*j = 0;
	}
}

void main()
{
	int last_time = GetTime();
	int i = 0, j = 0;

	while (i<999999)
	{
		bench(&i, &j);

		i++;
		j++;
	}
	
	int new_time = GetTime();

	char arr[10];
	itoa(arr, new_time - last_time);
	print(arr);
	newline();
	print("done!");
	
}

