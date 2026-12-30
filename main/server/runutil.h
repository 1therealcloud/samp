//----------------------------------------------------
//
//	Utility and runtime procedures header
//	(c) 2005 Kye Bitossi
//
//  Version: $Id: runutil.h,v 1.2 2006/03/20 17:59:34 kyeman Exp $
//
//----------------------------------------------------

char Util_toupper(char c);
char *Util_stristr(const char *String, const char *Pattern);
void Util_strupr(char *string);
int Util_strnicmp(const char *s1, const char *s2, size_t n);
char * Util_itoa(int v, char *s, int r);
char * Util_uitoa(unsigned int v, char *s, int r);
bool ContainsInvalidNickChars(char * szString);
DWORD GetEmbeddedColor(char * szString);
void RemoveEmbeddedColors(char * szString);
void ReplaceBadChars(char * szString);
int CanFileBeOpenedForReading(char * filename);

//----------------------------------------------------
