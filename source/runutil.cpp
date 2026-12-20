//----------------------------------------------------
//
//	Utility runtime procedures
//	(c) 2005 Kye Bitossi
//
// Version: $Id: runutil.cpp,v 1.3 2006/03/20 17:44:19 kyeman Exp $
//
//----------------------------------------------------

#include "runutil.h"

#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 0x00118230
const char g_base64Alphabet[66] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

// 0x0013c4b4
const char* g_base64Encoding = g_base64Alphabet;

#if defined(MATCHING)
// 0x000171a0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) int FormatChatBubbleText(char* text, int width, int tolerance)
{
    // clang-format off
    __asm {
        sub esp, 0x20c
        push ebx
        mov ebx, dword ptr [esp + 0x214]
        push ebp
        push esi
        mov eax, ebx
        push edi
        lea edx, [eax + 1]
    L171b6:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne L171b6
        mov ebp, dword ptr [esp + 0x224]
        sub eax, edx
        mov dword ptr [esp + 0x10], eax
        xor edx, edx
        xor eax, eax
        mov ecx, 0x80
        lea edi, [esp + 0x18]
        rep stosd
        stosb
        mov eax, ebx
        mov dword ptr [esp + 0x14], 1
        lea esi, [eax + 1]
    L171e7:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne L171e7
        sub eax, esi
        cmp eax, 0x200
        jbe L17205
        pop edi
        pop esi
        pop ebp
        or eax, 0xffffffff
        pop ebx
        add esp, 0x20c
        ret
    L17205:
        mov ecx, dword ptr [esp + 0x224]
        cmp dword ptr [esp + 0x10], ecx
        jle L172ce
    L17216:
        lea esi, [ebx + ecx]
        cmp byte ptr [esi + edx], 0x20
        mov eax, ecx
        je L1722f
    L17221:
        test eax, eax
        je L1722f
        dec eax
        lea esi, [edx + eax]
        cmp byte ptr [esi + ebx], 0x20
        jne L17221
    L1722f:
        mov edi, dword ptr [esp + 0x228]
        mov esi, ebp
        sub esi, edx
        sub esi, eax
        cmp esi, edi
        jle L172a6
        lea edx, [ebx + ebp]
        lea esi, [esp + 0x18]
        mov eax, edx
        sub esi, edx
        jmp L17250
        _emit 0x8d
        _emit 0x49
        _emit 0x00 // lea ecx, [ecx]
    L17250:
        mov cl, byte ptr [eax]
        mov byte ptr [esi + eax], cl
        inc eax
        test cl, cl
        jne L17250
        lea eax, [esp + 0x18]
        mov byte ptr [ebx + ebp + 1], cl
        mov byte ptr [edx], 0xa
        mov ecx, eax
    L17267:
        mov dl, byte ptr [eax]
        inc eax
        test dl, dl
        jne L17267
        mov edi, ebx
        sub eax, ecx
        mov esi, ecx
        dec edi
    L17275:
        mov cl, byte ptr [edi + 1]
        inc edi
        test cl, cl
        jne L17275
        mov ecx, eax
        shr ecx, 2
        rep movsd
        mov ecx, eax
        mov eax, dword ptr [esp + 0x224]
        and ecx, 3
        rep movsb
        mov ecx, dword ptr [esp + 0x10]
        sub ecx, eax
        lea edx, [ebp + 1]
        mov dword ptr [esp + 0x10], ecx
        lea ebp, [edx + eax]
        mov ecx, eax
        jmp L172b9
    L172a6:
        mov esi, dword ptr [esp + 0x10]
        add edx, eax
        sub esi, eax
        mov byte ptr [edx + ebx], 0xa
        mov dword ptr [esp + 0x10], esi
        lea ebp, [edx + ecx]
    L172b9:
        mov esi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x10]
        inc esi
        cmp eax, ecx
        mov dword ptr [esp + 0x14], esi
        jg L17216
    L172ce:
        mov eax, dword ptr [esp + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20c
        ret
    }
    // clang-format on
}
#else
// 0x000171a0
int FormatChatBubbleText(char* text, int width, int tolerance)
{
    int remaining = (int)strlen(text);
    int base = 0, cursor = width, rows = 1;
    char temporary[513];
    memset(temporary, 0, sizeof(temporary));
    if (strlen(text) > 512)
        return -1;
    while (remaining > width)
    {
        int boundary = width;
        while (text[base + boundary] != ' ' && boundary)
            --boundary;
        if (cursor - base - boundary > tolerance)
        {
            strcpy(temporary, text + cursor);
            text[cursor + 1] = 0;
            text[cursor] = '\n';
            strcat(text, temporary);
            remaining -= width;
            base = cursor + 1;
            cursor = base + width;
        }
        else
        {
            base += boundary;
            text[base] = '\n';
            remaining -= boundary;
            cursor = base + width;
        }
        ++rows;
    }
    return rows;
}
#endif

// 0x000172e0
void Util_UrlUnencode(char* enc)
{
    char* write_pos = enc;

    while (*enc)
    {
        if (*enc == '%')
        {
            *write_pos = (*++enc > '/' && *enc < ':') ? ((*enc - ('0')) << 4) : ((*enc - ('7')) << 4);
            *write_pos |= (*++enc > '/' && *enc < ':') ? (*enc - '0') : (*enc - '7');
        }
        else if (*enc == '+')
            *write_pos = ' ';
        else
            *write_pos = *enc;

        write_pos++;
        enc++;
    }
    *write_pos = '\0';
}

// 0x00017360
char Util_toupper(char c)
{
    return ((c > (char)0x60) && (c < (char)0x7b)) ? c - 0x20 : c;
}

// 0x00017380
char* Util_stristr(const char* String, const char* Pattern)
{
    char *pptri, *sptri, *starti;

    for (starti = (char*)String; *starti != '\0'; starti++)
    {
        /* find start of pattern in string */
        for (; ((*starti != '\0') && (Util_toupper(*starti) != Util_toupper(*Pattern))); starti++)
            ;

        pptri = (char*)Pattern;
        sptri = (char*)starti;

        while (Util_toupper(*sptri) == Util_toupper(*pptri))
        {
            sptri++;
            pptri++;

            /* if end of pattern then pattern was found */
            if ('\0' == *pptri)
                return (starti);
        }
    }

    return (0);
}

// 0x00017440
void Util_strupr(char* text)
{
    while (*text)
    {
        *text = Util_toupper(*text);
        ++text;
    }
}

// 0x00017470
int Util_wildcmp(char* wild, char* string)
{
    char *cp, *mp;

    while ((*string) && (*wild != '*'))
    {
        if ((*wild != *string) && (*wild != '?'))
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
            cp = string + 1;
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

// 0x00017510
int Util_strnicmp(const char* first, const char* second, size_t count)
{
    if (count == 0)
        return 0;
    do
    {
        if (Util_toupper((unsigned char)*first) != Util_toupper((unsigned char)*second++))
            return (int)Util_toupper((unsigned char)*first) - (int)Util_toupper((unsigned char)*--second);
        if (*first++ == 0)
            break;
    }
    while (--count != 0);
    return 0;
}

// 0x000175b0
char* Util_strrev(char* str)
{
    char *p1, *p2;

    if (!str || !*str)
        return str;
    for (p1 = str, p2 = str + strlen(str) - 1; p2 > p1; ++p1, --p2)
    {
        *p1 ^= *p2;
        *p2 ^= *p1;
        *p1 ^= *p2;
    }
    return str;
}

// 0x00017600
char* Util_itoa(int v, char* s, int r)
{
    int i, neg = 0;
    char* p = s;
    char* q = s;

    if (r < 0 || r > 35)
    {
        *s = 0;
        return (s);
    }
    if (r == 0)
        r = 10;
    if (v == 0)
    {
        *p++ = '0';
        *p = 0;
        return (s);
    }
    if (v < 0)
    {
        neg = 1;
        v = -v;
    }
    while (v > 0)
    {
        i = v % r;
        if (i > 9)
            i += 7;
        *p++ = '0' + i;
        v /= r;
    }
    if (neg)
        *p++ = '-';
    *p-- = 0;
    q = s;
    while (p > q)
    {
        i = *q;
        *q++ = *p;
        *p-- = i;
    }
    return (s);
}

// 0x000176a0
void Util_Base64Encode(char* cpInput, char* cpOutput)
{
    int nIdx[4];
    while ('\0' != *cpInput)
    {
        nIdx[0] = ((*cpInput) & 0xFC) >> 2;
        nIdx[1] = ((*cpInput) & 0x03) << 4;
        cpInput++;
        if ('\0' != *cpInput)
        {
            nIdx[1] |= ((*cpInput) & 0xF0) >> 4;
            nIdx[2] = ((*cpInput) & 0x0F) << 2;
            cpInput++;
            if ('\0' != (*cpInput))
            {
                nIdx[2] |= ((*cpInput) & 0xC0) >> 6;
                nIdx[3] = (*cpInput) & 0x3F;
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

        *(cpOutput + 0) = *(g_base64Encoding + nIdx[0]);
        *(cpOutput + 1) = *(g_base64Encoding + nIdx[1]);
        *(cpOutput + 2) = *(g_base64Encoding + nIdx[2]);
        *(cpOutput + 3) = *(g_base64Encoding + nIdx[3]);
        cpOutput += 4;
    }

    *cpOutput = '\0';

    return;
}

// legacy
