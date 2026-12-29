//----------------------------------------------------
//
//	Utility runtime procedures
//	(c) 2005 Kye Bitossi
//
//  Version: $Id: runutil.cpp,v 1.4 2006/03/20 17:59:34 kyeman Exp $
// 
//----------------------------------------------------

#ifdef WIN32
#include <windows.h>
#else
#include "system.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../raknet/BitStream.h"

//----------------------------------------------------
// not used by the server

void Util_UrlUnencode(char *enc)
{
	char *write_pos = enc;

	while(*enc)
	{
		if(*enc=='%')
		{
			*write_pos = (*++enc>'/'&&*enc<':')?((*enc-('0'))<<4):((*enc-('7'))<<4);
			*write_pos |= (*++enc>'/'&&*enc<':')?(*enc-'0'):(*enc-'7');
		}
		else if (*enc=='+')
			*write_pos= ' ';
		else
			*write_pos= *enc;

		write_pos++; enc++;
	}
	*write_pos='\0';
}

//----------------------------------------------------

// 0x468c60
char Util_toupper(char c) {return ((c>(char)0x60) && (c<(char)0x7b))? c-0x20:c;}

//----------------------------------------------------

// 0x468c80
char *Util_stristr(const char *String, const char *Pattern)
{
      char *pptr, *sptr, *start;

      for (start = (char *)String; *start != 0; start++)
      {
            /* find start of pattern in string */
            for ( ; ((*start!=0) && (Util_toupper(*start) != Util_toupper(*Pattern))); start++)
                  ;
            if (0 == *start)
                  return NULL;

            pptr = (char *)Pattern;
            sptr = (char *)start;

            while (Util_toupper(*sptr) == Util_toupper(*pptr))
            {
                  sptr++;
                  pptr++;

                  /* if end of pattern then pattern was found */

                  if (0 == *pptr)
                        return (start);
            }
      }
      return NULL;
}

//----------------------------------------------------

// 0x468d20
void Util_strupr(char *string)
{
	char *p = string;

	while(*p) {
		*p = Util_toupper(*p);
		p++;
	}
}

//----------------------------------------------------
// not used by the server

int Util_wildcmp(char *wild, char *string)
{
	char *cp, *mp;
	
	while((*string) && (*wild != '*'))
	{
		if((*wild != *string) && (*wild != '?'))
		{
			return 0;
		}
		wild++;
		string++;
	}
		
	while (*string)
	{
		if (*wild == '*')
		{
			if (!*++wild)
			{
				return 1;
			}
			mp = wild;
			cp = string+1;
		}
		else if ((*wild == *string) || (*wild == '?'))
		{
			wild++;
			string++;
		}
		else
		{
			wild = mp;
			string = cp++;
		}
	}
		
	while (*wild == '*')
	{
		wild++;
	}

	return !*wild;
}

//----------------------------------------------------

// 0x468d50
int Util_strnicmp(const char *s1, const char *s2, size_t n)
{

  if (n == 0) return 0;

  do
  {
    if (Util_toupper((unsigned char)*s1) != Util_toupper((unsigned char)*s2++))
      return (int)Util_toupper((unsigned char)*s1) - (int)Util_toupper((unsigned char)*--s2);
    if (*s1++ == 0)
      break;

  } while (--n != 0);

  return 0;
}

//----------------------------------------------------
// not used by the server

char *Util_strrev(char *str)
{
      char *p1, *p2;

      if (! str || ! *str)
            return str;
      for (p1 = str, p2 = str + strlen(str) - 1; p2 > p1; ++p1, --p2)
      {
            *p1 ^= *p2;
            *p2 ^= *p1;
            *p1 ^= *p2;
      }
      return str;
}

//----------------------------------------------------

// 0x468dc0
char * Util_itoa(int v, char *s, int r)
{
	int i,neg = 0;
	char *p = s;
	char *q = s;

	if (r < 0 || r > 35) {
		*s = 0;
		return (s);
		}
	if (r == 0) r = 10;
	if (v == 0) {
		*p++ = '0';
		*p = 0;
		return (s);
		}
	if (v < 0) {
		neg = 1;
		v = -v;
		}
	while (v > 0) {
		i = v % r;
		if (i > 9) i += 7;
		*p++ = '0' + i;
		v /= r;
		}
	if (neg) *p++ = '-';
	*p-- = 0;
	q = s;
	while (p > q) {
		i = *q;
		*q++ = *p;
		*p-- = i;
		}
	return (s);
}

//----------------------------------------------------

// 0x468e60
char * Util_uitoa(unsigned int v, char *s, int r)
{
	int i;
	char *p = s;
	char *q = s;

	if (r < 0 || r > 35) {
		*s = 0;
		return (s);
		}
	if (r == 0) r = 10;
	if (v == 0) {
		*p++ = '0';
		*p = 0;
		return (s);
		}
	while (v > 0) {
		i = v % r;
		if (i > 9) i += 7;
		*p++ = '0' + i;
		v /= r;
		}
	*p-- = 0;
	q = s;
	while (p > q) {
		i = *q;
		*q++ = *p;
		*p-- = i;
		}
	return (s);
}

//----------------------------------------------------
// not used by the server, only the alphabet is left in the exe

char * Base64Encoding = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

void Util_Base64Encode( char *cpInput, char *cpOutput )
{
int nIdx[ 4 ];  
while ( '\0' != *cpInput )
{
  nIdx[0] = ((*cpInput) & 0xFC)>>2;
  nIdx[1] = ((*cpInput) & 0x03)<<4;
  cpInput++;
  if ( '\0' != *cpInput )
  {
    nIdx[1] |= ((*cpInput) & 0xF0)>>4;
    nIdx[2]  = ((*cpInput) & 0x0F)<<2;
    cpInput++;
    if ( '\0' != (*cpInput) )
    {
      nIdx[2] |= ((*cpInput) & 0xC0) >> 6;
      nIdx[3]  = (*cpInput) & 0x3F;
      cpInput++;
    }
    else
      nIdx[3] = 64;
  }
  else
  {
    nIdx[2] = 64;
    nIdx[3] = 64;
  }

  *(cpOutput+0) = *(Base64Encoding + nIdx[0]);
  *(cpOutput+1) = *(Base64Encoding + nIdx[1]);
  *(cpOutput+2) = *(Base64Encoding + nIdx[2]);
  *(cpOutput+3) = *(Base64Encoding + nIdx[3]);
  cpOutput += 4;
}

*cpOutput = '\0';

return;
}

//----------------------------------------------------

// 0x468ee0
bool ContainsInvalidNickChars(char * szString)
{
	while(*szString) {
		if( (*szString >= '0' && *szString <= '9') ||
			(*szString >= 'A' && *szString <= 'Z') ||
			(*szString >= 'a' && *szString <= 'z') ||
			*szString == ']' || *szString == '[' ||
			*szString == '_' || *szString == '$' ||
			*szString == '=' || *szString == '(' ||
			*szString == ')' || *szString == '@' ||
			*szString == '.' ) {

			szString++;
		} else {
			return true;
		}
	}
	return false;
}

//----------------------------------------------------

// 0x468f40
int IsHexDigit(char c)
{
	if( (c >= '0' && c <= '9') ||
		(c >= 'A' && c <= 'F') ||
		(c >= 'a' && c <= 'f') ) return 1;
	return 0;
}

//----------------------------------------------------

// 0x468f70
// {RRGGBB} at the start of the string, -1 when there is none
DWORD GetEmbeddedColor(char * szString)
{
	if( szString[0] && szString[0] == '{' &&
		szString[1] && IsHexDigit(szString[1]) &&
		szString[2] && IsHexDigit(szString[2]) &&
		szString[3] && IsHexDigit(szString[3]) &&
		szString[4] && IsHexDigit(szString[4]) &&
		szString[5] && IsHexDigit(szString[5]) &&
		szString[6] && IsHexDigit(szString[6]) &&
		szString[7] && szString[7] == '}' )
	{
		char szColor[17];
		memset(szColor,0,sizeof(szColor));
		strncpy(szColor,szString+1,6);
		return strtoul(szColor,NULL,16);
	}
	return -1;
}

//----------------------------------------------------

// 0x469080
void RemoveEmbeddedColors(char * szString)
{
	char *p;
	BOOL bFound;

	do {
		bFound = FALSE;
		p = szString;
		while(*p) {
			if(GetEmbeddedColor(p) != -1) {
				strcpy(p,p+8);
				bFound = TRUE;
			} else {
				p++;
			}
		}
	} while(bFound);
	*p = 0;
}

//----------------------------------------------------

// 0x4690d0
void ReplaceBadChars(char * szString)
{
	RemoveEmbeddedColors(szString);

	while(*szString) {
		if(*szString == '%' || (*szString == '~' && *(szString+1) == 'k')) *szString = '#';
		szString++;
	}
}

//----------------------------------------------------

// 0x469110
int CanFileBeOpenedForReading(char * filename)
{
	FILE *f;
	if(f=fopen(filename,"r")) {
		fclose(f);
		return 1;
	}
	return 0;
}

//----------------------------------------------------
