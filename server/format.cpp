/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		format.cpp
	desc:
		Formatted printing for the scripts.

*/

#include "main.h"
#include "runutil.h"
#include "sqlite/sqlite3.h"
#include "format.h"

#include <malloc.h>
#include <float.h>

#define MAX_NUMBER_LEN	64

cell* get_amxaddr(AMX *amx, cell amx_addr);

//----------------------------------------------------------------------------------
// reads a width or a precision, returns the cell after it

// 0x46d250
cell* ParseNumber(cell *fmt, int *number)
{
	char szNumber[12];
	int i = 0;

	while (*fmt && (char)*fmt >= '0' && (char)*fmt <= '9' && i < 11)
	{
		szNumber[i++] = (char)*fmt++;
	}
	szNumber[i] = '\0';
	*number = atol(szNumber);
	return fmt;
}

//----------------------------------------------------------------------------------

// 0x46d2a0
void AddString(char **buf_p, int *maxlen, cell *string, int width, int prec)
{
	char *buf = *buf_p;
	int size = 0;

	if (string == NULL) return;

	if (prec >= 0)
	{
		for (size = 0; size < prec; size++)
		{
			if (!string[size]) break;
		}
	}
	else
	{
		while (string[size++]) ;
		size--;
	}

	if (size > *maxlen)
		size = *maxlen;

	*maxlen -= size;
	width -= size;

	while (size--)
		*buf++ = (char)*string++;

	while (width > 0 && *maxlen)
	{
		(*maxlen)--;
		width--;
		*buf++ = ' ';
	}

	*buf_p = buf;
}

//----------------------------------------------------------------------------------

// 0x46d320
void AddString(char **buf_p, int *maxlen, char *string, int width, int prec)
{
	char *buf = *buf_p;
	int size = 0;

	if (string == NULL) return;

	if (prec >= 0)
	{
		for (size = 0; size < prec; size++)
		{
			if (!string[size]) break;
		}
	}
	else
	{
		while (string[size++]) ;
		size--;
	}

	if (size > *maxlen)
		size = *maxlen;

	*maxlen -= size;
	width -= size;

	while (size--)
		*buf++ = *string++;

	while (width > 0 && *maxlen)
	{
		(*maxlen)--;
		width--;
		*buf++ = ' ';
	}

	*buf_p = buf;
}

//----------------------------------------------------------------------------------

// 0x46d3a0
void AddFloat(char *buf, int maxlen, double fval, int width, int prec, int zeropad)
{
	char *p = buf;
	char text[MAX_NUMBER_LEN+1];
	int digits;
	int negative = 0;
	int val, i;

	if (prec < 0)
		prec = 6;

	if (maxlen >= 3)
	{
#ifdef WIN32
		if (_isnan(fval))
#else
		if (isnan(fval))
#endif
		{
			*(DWORD*)p = 0x4E614E; // "NaN"
			return;
		}

		if (fval < 0.0)
		{
			negative = 1;
			fval = -fval;
		}

		// the whole part
		digits = 0;
		val = (int)fval;
		i = val;
		do {
			text[digits++] = '0' + i % 10;
			i /= 10;
		} while (digits <= MAX_NUMBER_LEN && i);

		if (negative)
			text[digits++] = '-';

		while (digits < width && maxlen)
		{
			*p++ = zeropad ? '0' : ' ';
			width--;
			maxlen--;
		}

		while (digits-- && maxlen)
		{
			*p++ = text[digits];
			maxlen--;
		}

		// the fraction
		digits = 0;
		while (digits <= MAX_NUMBER_LEN)
		{
			if (digits >= prec) break;
			fval = (fval - val) * 10.0;
			val = (int)fval;
			text[digits++] = '0' + val % 10;
		}

		if (digits > 0 && maxlen)
		{
			*p++ = '.';
			maxlen--;
			for (i = 0; maxlen && i < digits; i++)
			{
				*p++ = text[i];
				maxlen--;
			}
		}
	}

	*p = '\0';
}

//----------------------------------------------------------------------------------

// 0x46d4e0
void AddInt(char *buf, int maxlen, int val, int width, int zeropad)
{
	char text[MAX_NUMBER_LEN+1];
	int negative = 0;
	int digits, i;

	if (val < 0)
	{
		val = -val;
		negative = 1;
	}

	Util_itoa(val, text, 10);
	digits = strlen(text);

	if (negative)
		*buf++ = '-';

	while (digits < width && maxlen)
	{
		*buf++ = zeropad ? '0' : ' ';
		width--;
		maxlen--;
	}

	i = 0;
	while (i != digits && maxlen)
	{
		*buf++ = text[i];
		maxlen--;
		i++;
	}

	*buf = '\0';
}

//----------------------------------------------------------------------------------

// 0x46d580
void AddHex(char *buf, int maxlen, unsigned int val, int width, int zeropad)
{
	char text[MAX_NUMBER_LEN+1];
	int digits, i;

	Util_uitoa(val, text, 16);
	digits = strlen(text);

	while (digits < width && maxlen)
	{
		*buf++ = zeropad ? '0' : ' ';
		width--;
		maxlen--;
	}

	i = 0;
	while (i != digits && maxlen)
	{
		*buf++ = text[i];
		maxlen--;
		i++;
	}

	*buf = '\0';
}

//----------------------------------------------------------------------------------

// 0x46d600
void AddBin(char *buf, int maxlen, unsigned int val, int width, int zeropad)
{
	char text[MAX_NUMBER_LEN+1];
	int digits, i;

	Util_uitoa(val, text, 2);
	digits = strlen(text);

	while (digits < width && maxlen)
	{
		*buf++ = zeropad ? '0' : ' ';
		width--;
		maxlen--;
	}

	i = 0;
	while (i != digits && maxlen)
	{
		*buf++ = text[i];
		maxlen--;
		i++;
	}

	*buf = '\0';
}

//----------------------------------------------------------------------------------

// 0x46d680
int atcprintf(char *buffer, int maxlen, cell *format, AMX *amx, cell *params, int *param)
{
	int args = params[0] / sizeof(cell);
	cell *fmt = format;
	int arg = *param;
	int llen = maxlen;
	int zeropad, width, prec;
	char text[MAX_NUMBER_LEN+1];
	char *p;

	while (*fmt & 0xFF)
	{
		if (llen <= 0) break;

		if ((char)*fmt == '%')
		{
			fmt++;
			if (!(char)*fmt)
			{
				*buffer++ = '%';
				break;
			}

			zeropad = 0;
			width = 0;
			prec = -1;

			while ((char)*fmt)
			{
				if ((char)*fmt != '0')
				{
					if ((char)*fmt != '-') break;
				}
				else zeropad = 1;
				fmt++;
			}

			if ((char)*fmt == '*')
			{
				width = *get_amxaddr(amx, params[arg]);
				arg++;
				fmt++;
			}
			else if ((char)*fmt >= '0' && (char)*fmt <= '9')
			{
				fmt = ParseNumber(fmt, &width);
			}

			if ((char)*fmt == '.')
			{
				fmt++;
				if ((char)*fmt == '*')
				{
					prec = *get_amxaddr(amx, params[arg]);
					arg++;
					fmt++;
				}
				else if ((char)*fmt >= '0' && (char)*fmt <= '9')
				{
					fmt = ParseNumber(fmt, &prec);
				}
			}

			if (!(char)*fmt)
			{
				*buffer++ = '%';
				break;
			}

			if ((char)*fmt == 'd' || (char)*fmt == 'i')
			{
				if (arg <= args)
				{
					AddInt(text, MAX_NUMBER_LEN, *get_amxaddr(amx, params[arg]), width, zeropad);
					p = text;
					do
					{
						if (!*p) break;
						*buffer++ = *p++;
					} while (--llen);
					arg++;
				}
			}
			else if ((char)*fmt == 'x' || (char)*fmt == 'h')
			{
				if (arg <= args)
				{
					AddHex(text, MAX_NUMBER_LEN, *get_amxaddr(amx, params[arg]), width, zeropad);
					p = text;
					do
					{
						if (!*p) break;
						*buffer++ = *p++;
					} while (--llen);
					arg++;
				}
			}
			else if ((char)*fmt == 'b')
			{
				if (arg <= args)
				{
					AddBin(text, MAX_NUMBER_LEN, *get_amxaddr(amx, params[arg]), width, zeropad);
					p = text;
					do
					{
						if (!*p) break;
						*buffer++ = *p++;
					} while (--llen);
					arg++;
				}
			}
			else if ((char)*fmt == 'f')
			{
				if (arg <= args)
				{
					AddFloat(text, MAX_NUMBER_LEN, amx_ctof(*get_amxaddr(amx, params[arg])), width, prec, zeropad);
					p = text;
					do
					{
						if (!*p) break;
						*buffer++ = *p++;
					} while (--llen);
					arg++;
				}
			}
			else if ((char)*fmt == 's')
			{
				if (arg <= args)
				{
					AddString(&buffer, &llen, get_amxaddr(amx, params[arg]), width, prec);
					arg++;
				}
			}
			else if ((char)*fmt == 'q')
			{
				if (arg <= args)
				{
					char *szString;
					amx_StrParam(amx, params[arg], szString);
					if (szString)
					{
						char *szQuoted = sqlite3_mprintf("%q", szString);
						AddString(&buffer, &llen, szQuoted, width, prec);
						sqlite3_free(szQuoted);
					}
					arg++;
				}
			}
			else if ((char)*fmt == '%')
			{
				*buffer++ = '%';
				llen--;
			}
			else if ((char)*fmt == 'c')
			{
				*buffer++ = (char)*get_amxaddr(amx, params[arg]);
				llen--;
				arg++;
			}
			else
			{
				*buffer++ = (char)*fmt;
				llen--;
			}
		}
		else
		{
			*buffer++ = (char)*fmt;
			llen--;
		}
		fmt++;
	}

	*buffer = '\0';
	*param = arg;
	return maxlen - llen;
}

//----------------------------------------------------------------------------------
