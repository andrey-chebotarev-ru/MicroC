/*
************************************************
	
	***Тестовый скрипт MicroC***
		   Парсер выражений

  Приоритеты операторов(в порядке убывания) :
  ()     - скобки
  +,-    - изменение знака     (унарные)
  *,/    - мультипликторные
  +,-,%  - аддитивные
  >,<	 - отн. сравнивание
  =,~	 - абс. сравнивание
  &		 - логич. "И"
  |		 - логич. "ИЛИ"

					11.09.2011 03:10
					Чеботарев А.
 ************************************************
 */


//Прототипы стандартых внешних функций
#include "z_std.h"
// *************************************

//Прототипы наших функции (для видимости из main)
void exp (float*, int);
float GetNum ();
// *************************************

//Глобальные переменные
int error = 0; //Датчик ошибки
int pos = 0; //Текущая позиция в строке
char str[256]; //Сама строка
// *************************************

/*
Точка входа
 */
void main ()
{
	float res;
	char res_s[16];
	
	print("Expression: ");
	scan(str);

	exp(&res, 0);

	ftoa(res_s, res);
	
	if(error == 0)
	{
		print("Result:");
		print(res_s);
	}
}  

/*
Получает и возвращает операнд
 */
float GetNum ()
{
	float res=0; //Результат
	int len; //Длина числа в строке
	int del; //Множитель для последовательности чисел в строке
	
	len = 0; 
	del = 1;

	//Находим длину последовательности чисел
	while (str[pos+len] >= '0' && str[pos+len] <= '9')
	{
		del = del * 10; //Заодно считаем множитель, например в числе 300 он будет равен 100, а в 70 - 10
		len++;
	}

	//Если длина равно нулю - ошибка
	if (len == 0)
	{
		print("Bad operand");
		error = 1;
		return 0;
	}

	//Делим на 10 чтобы убрать лишние десятые
	del = del / 10;

	//Теперь идем по строке и "конструируем" число
	while (str[pos] >= '0' && str[pos] <= '9')
	{
		res = res + (str[pos] - 48) * del; 
		pos++;

		//После каждой интерации нужно делить на 10 для определение след. позиции "символа" в числе
		del = del / 10;
	}

	//Откатываемся на 1
	pos--;

	return res;
}

/*
Вычисление выражения с помощью рекурсий
 */
void exp (float* d, int mode)
{
	float tmp;
	char op;

	if (mode == 0)
	{
		exp(d, 1);
		while (str[pos] == '|')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 1);

			*d = *d || tmp;
		}
	}

	if (mode == 1)
	{
		exp(d, 2);
		while (str[pos] == '&')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 2);

			*d = *d && tmp;
		}
	}

	if (mode == 2)
	{
		exp(d, 3);
		while (str[pos] == '=' || str[pos] == '~')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 3);

			if (op == '=') *d = *d = tmp;
			if (op == '~') *d = *d != tmp;
		}
	}

	if (mode == 3)
	{
		exp(d, 4);
		while (str[pos] == '<' || str[pos] == '>')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 4);

			if (op == '>') *d = *d > tmp;
			if (op == '<') *d = *d < tmp;	
			
		}
	}

	if (mode == 4)
	{
		exp(d, 5);
		while (str[pos] == '+' || str[pos] == '-' || str[pos] == '%')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 5);

			if (op == '+') *d = *d + tmp;
			if (op == '-') *d = *d - tmp;	
			if (op == '%') *d = *d % tmp;
		}
	}

	if (mode == 5)
	{
		exp(d, 6);
		while (str[pos] == '*' || str[pos] == '/')
		{
			op = str[pos];
			pos++;

			exp(&tmp, 6);

			if (op == '*') *d = *d * tmp;
			if (op == '/') 
			{
				if (tmp == 0) 
				{
					print("Deviding by zero");
					error = 1;
					return;
				}

				*d = *d / tmp;	
			}
		}
	}

	if (mode == 6)
	{
		if (str[pos] == '+' || str[pos] == '-')
		{
			op = str[pos];
			pos++;
			exp(d, 7);
			if (op == '-') *d = -(*d);
			return;
		}
		exp(d, 7);
	}
	

	if (mode == 7)
	{
		
		if (str[pos] == '(')
		{
			pos++;
			exp(d, 0);
			if (str[pos] != ')') 
			{
				print("Missing ')'");
				error = 1;
			}
			pos++;
			return;
		}

		*d = GetNum();
		
		pos++;
	}
}

 