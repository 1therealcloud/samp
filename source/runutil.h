//----------------------------------------------------
//
//	Utility and runtime procedures header
//	(c) 2005 Kye Bitossi
//
//  Version: $Id: runutil.h,v 1.3 2006/03/20 17:44:19 kyeman Exp $
//
//----------------------------------------------------

#ifndef RUNUTIL_H
#define RUNUTIL_H

#include <stddef.h>

extern const char g_base64Alphabet[66];

extern const char* g_base64Encoding;

void Util_strupr(char* text);

char Util_toupper(char c);

#endif // RUNUTIL_H
