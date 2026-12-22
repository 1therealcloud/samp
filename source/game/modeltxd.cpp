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
        SetError(0xd2f6);
        return 0;
    }
    native.filtering = input->ReadDword();
    char name[65], mask[65];
    memset(name, 0, sizeof(name));
    memset(mask, 0, sizeof(mask));
    input->Read(name, 32);
    if (strlen(name) > 31)
    {
        SetError(0xd2f5);
        return 0;
    }
    strncpy(native.name, name, 31);
    input->Read(mask, 32);
    if (strlen(mask) > 31)
    {
        SetError(0xd2f5);
        return 0;
    }
    strncpy(native.mask, mask, 31);
    native.rasterFormat = input->ReadDword();
    native.format = input->ReadDword();
    {
        DWORD value = 0;
        input->Read(&value, 2);
        native.width = (WORD)value;
    }
    {
        DWORD value = 0;
        input->Read(&value, 2);
        native.height = (WORD)value;
    }
    if (native.width > 2048 || native.height > 2048)
    {
        SetError(0xd2f7);
        return 0;
    }
    native.depth = input->ReadByte();
    native.levels = input->ReadByte();
    native.type = input->ReadByte();
    native.compression = input->ReadByte();
    ++parsedCount;
    return 1;
}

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
                SetError(0xd2f2);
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
                SetError(0xd2f2);
                return 0;
            }
        }
        else
        {
            SetError(54000);
            return 0;
        }
    }
    return 1;
}
