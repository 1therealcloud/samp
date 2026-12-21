#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <Alloc.h>
#include <LzmaDec.h>
#include <LzmaEnc.h>

#include <new>
#include <stdlib.h>
#include <string.h>
#if !defined(MATCHING)
extern const float g_textDrawHalf;
#else
#define g_textDrawHalf 0.5f
#endif
extern "C" __int64 __cdecl _ftol2();

// 0x000bda10
CModelFileChunk* CTxdFile::ReadChunk(CModelFileStream* input)
{
#if defined(MATCHING)
    if (sizeof(int) == 0)
        SetError(0);
#endif
    if (!input->length)
        return 0;
    if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    chunk->type = input->ReadDword();
    chunk->length = input->ReadDword();
    chunk->build = input->ReadWord();
    chunk->version = input->ReadWord();
#if defined(MATCHING)
    MODELFILE_STREAM_SET_BUFFER(chunk->stream, input->data + input->position, chunk->length);
#else
    chunk->stream.SetBuffer(input->data + input->position, chunk->length);
#endif
    input->Skip(chunk->length);
    return chunk;
}

// 0x000bdb20
DWORD CTxdFile::ReadStructure(CModelFileChunk* chunk)
{
    if (!structure)
    {
        structure = chunk;
        DWORD count = 0;
        chunk->stream.Read(&count, 2);
        textureCount = (WORD)count;
        return 1;
    }
    return 0;
}

#if defined(MATCHING)
// 0x000bdb60
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) DWORD CTxdFile::ReadTexture(CModelFileChunk* chunk)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 0xfc
        push ebx
        push esi
        mov esi, dword ptr [ebp + 8]
        push edi
        push 0xc
        lea eax, [esp + 0x18]
        mov dword ptr [esp + 0x14], ecx
        add esi, 0xc
        push eax
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x14], 1
        jne Lbdd75
        xor eax, eax
        mov ecx, 0x16
        lea edi, [esp + 0x20]
        rep stosd
        push 4
        lea ecx, [esp + 0x10]
        push ecx
        xor ebx, ebx
        mov ecx, esi
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0xc]
        cmp eax, 8
        mov dword ptr [esp + 0x20], eax
        je Lbdbe2
        cmp eax, 9
        je Lbdbe2
        mov eax, dword ptr [esp + 0x10]
        cmp dword ptr [eax], ebx
        jne Lbdd75
        mov dword ptr [eax], 0xd2f6
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret 4
    Lbdbe2:
        push 4
        lea edx, [esp + 0x10]
        push edx
        mov ecx, esi
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x24], eax
        xor eax, eax
        mov ecx, 0x10
        lea edi, [esp + 0xc0]
        rep stosd
        stosb
        xor eax, eax
        mov ecx, 0x10
        lea edi, [esp + 0x78]
        rep stosd
        push 0x20
        lea ecx, [esp + 0xc4]
        push ecx
        mov ecx, esi
        stosb
        call CModelFileStream::Read
        lea eax, [esp + 0xc0]
        lea edx, [eax + 1]
    Lbdc36:
        mov cl, byte ptr [eax]
        inc eax
        cmp cl, bl
        jne Lbdc36
        sub eax, edx
        cmp eax, 0x1f
        ja Lbdc7e
        push 0x1f
        lea edx, [esp + 0xc4]
        push edx
        lea eax, [esp + 0x30]
        push eax
        call strncpy
        add esp, 0xc
        push 0x20
        lea ecx, [esp + 0x7c]
        push ecx
        mov ecx, esi
        call CModelFileStream::Read
        lea eax, [esp + 0x78]
        lea edx, [eax + 1]
    Lbdc70:
        mov cl, byte ptr [eax]
        inc eax
        cmp cl, bl
        jne Lbdc70
        sub eax, edx
        cmp eax, 0x1f
        jbe Lbdc9b
    Lbdc7e:
        mov eax, dword ptr [esp + 0x10]
        cmp dword ptr [eax], ebx
        jne Lbdd75
        mov dword ptr [eax], 0xd2f5
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret 4
    Lbdc9b:
        push 0x1f
        lea edx, [esp + 0x7c]
        push edx
        lea eax, [esp + 0x50]
        push eax
        call strncpy
        add esp, 0xc
        push 4
        lea ecx, [esp + 0x10]
        push ecx
        mov ecx, esi
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        mov edx, dword ptr [esp + 0xc]
        push 4
        lea eax, [esp + 0x10]
        push eax
        mov ecx, esi
        mov dword ptr [esp + 0x70], edx
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        mov ecx, dword ptr [esp + 0xc]
        push 2
        lea edx, [esp + 0x10]
        mov dword ptr [esp + 0x70], ecx
        push edx
        mov ecx, esi
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        mov ax, word ptr [esp + 0xc]
        push 2
        lea ecx, [esp + 0x10]
        push ecx
        mov ecx, esi
        mov word ptr [esp + 0x78], ax
        mov dword ptr [esp + 0x14], ebx
        call CModelFileStream::Read
        cmp word ptr [esp + 0x70], 0x800
        mov eax, dword ptr [esp + 0xc]
        mov word ptr [esp + 0x72], ax
        ja Lbdd67
        cmp ax, 0x800
        ja Lbdd67
        mov ecx, esi
        call CModelFileStream::ReadByte
        mov ecx, esi
        mov byte ptr [esp + 0x74], al
        call CModelFileStream::ReadByte
        mov ecx, esi
        mov byte ptr [esp + 0x75], al
        call CModelFileStream::ReadByte
        mov ecx, esi
        mov byte ptr [esp + 0x76], al
        call CModelFileStream::ReadByte
        mov eax, dword ptr [esp + 0x10]
        inc word ptr [eax + 0x29]
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret 4
    Lbdd67:
        mov eax, dword ptr [esp + 0x10]
        cmp dword ptr [eax], ebx
        jne Lbdd75
        mov dword ptr [eax], 0xd2f7
    Lbdd75:
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        mov esp, ebp
        pop ebp
        ret 4
    }
    // clang-format on
}
#else
// 0x000bdb60
DWORD CTxdFile::ReadTexture(CModelFileChunk* chunk)
{
    DWORD header[3];
    CModelFileStream* input = &chunk->stream;
    input->Read(header, 12);
    if (header[0] != 1)
        return 0;
    CModelTextureNative native;
    memset(&native, 0, sizeof(native));
    native.platform = input->ReadDword();
    if (native.platform != 8 && native.platform != 9)
    {
        if (!error)
            error = 0xd2f6;
        return 0;
    }
    native.filtering = input->ReadDword();
    char name[65], mask[65];
    memset(name, 0, sizeof(name));
    memset(mask, 0, sizeof(mask));
    input->Read(name, 32);
    if (strlen(name) > 31)
    {
        if (!error)
            error = 0xd2f5;
        return 0;
    }
    strncpy(native.name, name, 31);
    input->Read(mask, 32);
    if (strlen(mask) > 31)
    {
        if (!error)
            error = 0xd2f5;
        return 0;
    }
    strncpy(native.mask, mask, 31);
    native.rasterFormat = input->ReadDword();
    native.format = input->ReadDword();
    DWORD value = 0;
    input->Read(&value, 2);
    native.width = (WORD)value;
    value = 0;
    input->Read(&value, 2);
    native.height = (WORD)value;
    if (native.width > 2048 || native.height > 2048)
    {
        if (!error)
            error = 0xd2f7;
        return 0;
    }
    native.depth = input->ReadByte();
    native.levels = input->ReadByte();
    native.type = input->ReadByte();
    native.compression = input->ReadByte();
    ++parsedCount;
    return 1;
}
#endif

// 0x000bdd80
DWORD CTxdFile::ReadChildren(CModelFileChunk* parent)
{
    CModelFileStream* input = &parent->stream;
    CModelFileChunk* chunk = ReadChunk(input);
    while (chunk)
    {
        switch (chunk->type)
        {
        case 1:
            if (!ReadStructure(chunk))
                delete chunk;
            break;
        case 0x15:
            if (!ReadTexture(chunk))
            {
                delete chunk;
                if (!error)
                    error = 0xd2f2;
                return 0;
            }
            // Native retains successful texture chunks without publishing a pointer.
            break;
        default:
            delete chunk;
            break;
        }
        chunk = ReadChunk(input);
    }
    return 1;
}

// 0x000bde10
DWORD CTxdFile::LoadFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root)
    {
        if (root->type == 0x16)
        {
            ReadChildren(root);
            if (textureCount != parsedCount)
            {
                if (!error)
                    error = 0xd2f2;
                return 0;
            }
        }
        else
        {
            if (!error)
                error = 54000;
            return 0;
        }
    }
    return 1;
}
