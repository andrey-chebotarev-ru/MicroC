#define true 1
#define false 0
#define TRUE 1
#define FALSE 0
#define bool char
#define byte char
#define BOOL char
#define BYTE char

struct point
{
	int x;
	int y;
};


void import scan (char*);
void import print (char*);
void import ftoa (char*, float);
void import itoa (char*, int);
int import atoi (char*);
float import atof (char*, int);
void import strcpy (char*, char*);
void import memcpy (void*, void*, int);
void import GetCursorPos (point* p);
void import newline ();
void import GetAsyncKeyState (char);
void import fopen (char*, char*, int);
void import fwrite (void*, int, int, int);
void import fread (void*, int, int, int);
void import fclose (int);
int import fsize (int);
void import fseek (int, int);
bool import feof (int);
char import getchar ();
int import GetTime ();
