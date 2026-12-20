#include "game/modelfile.h"

#include "game/custommodels.h"

#include <LzmaLib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x00155470
const BYTE g_modelLzmaProperties[5] = {0x5d, 0, 0, 1, 0};

// 0x000bc060
DWORD CModelFileStream::WriteFileChunks(FILE* file)
{
    BYTE* buffer = data;
    DWORD offset = 0;
    while (offset < length)
    {
        DWORD next = offset + 1024;
        if (next < length)
        {
            fwrite(buffer + offset, 1, 1024, file);
            offset = next;
        }
        else
        {
            fwrite(buffer + offset, 1, length - offset, file);
            offset = length;
        }
    }
    return length;
}

// 0x000bc0c0
DWORD CModelFileStream::SaveFile(const char* filename)
{
    FILE* file = fopen(filename, g_customDownloadWriteMode);
    if (!file)
        return 0;
    WriteFileChunks(file);
    fclose(file);
    return length;
}

// 0x000bc100
DWORD CModelFileStream::SaveHandle(FILE* file)
{
    return WriteFileChunks(file);
}

// 0x000bc110
bool CModelFileStream::CopyBuffer()
{
    BYTE* copy = (BYTE*)malloc(length);
    if (!copy)
        return false;
    memcpy(copy, data, length);
    data = copy;
    owned = 1;
    return true;
}

// 0x000bc150
DWORD CModelFileStream::Write(const void* input, DWORD count)
{
    if (position + count > length)
    {
        if (!owned)
            CopyBuffer();
        DWORD extra = count - length + position;
        data = (BYTE*)realloc(data, length + extra);
        length += extra;
    }
    memcpy(data + position, input, count);
    position += count;
    return count;
}

// 0x000bc1d0
DWORD CModelFileStream::Read(void* output, DWORD count)
{
    memset(output, 0, count);
    if (position + count > length)
        count = length - position;
    if (count <= 0)
        return 0;
    memcpy(output, data + position, count);
    DWORD next = position + count;
    if (next < length)
        position = next;
    else
    {
        position = length;
        ended = 1;
    }
    return count;
}

// 0x000bc250
int CModelFileStream::Compress()
{
    BYTE properties[5];
    DWORD propertySize = 5;
    DWORD size = length;
    scratchLength = size;
    if (compressed)
        return -1;
    scratch = (BYTE*)malloc(size);
    int result = LzmaCompress(scratch, (size_t*)&scratchLength, data, size, properties, (size_t*)&propertySize, 1, 0x10000, 3, 0, 2, 32, 1);
    if (!result)
    {
        if (owned)
            free(data);
        data = scratch;
        owned = 1;
        length = scratchLength;
        compressed = 1;
    }
    else
    {
        free(scratch);
        compressed = 0;
    }
    return result;
}

// 0x000bc300
int CModelFileStream::Decompress(DWORD outputLength)
{
    if (!compressed)
        return -1;
    scratch = (BYTE*)malloc(outputLength);
    int result = LzmaUncompress(scratch, (size_t*)&outputLength, data, (size_t*)&length, g_modelLzmaProperties, 5);
    if (!result)
    {
        if (owned)
            free(data);
        owned = 1;
        data = scratch;
        length = outputLength;
        compressed = 0;
    }
    else
    {
        free(scratch);
        compressed = 1;
    }
    return result;
}

// 0x000bc390
DWORD CModelFileStream::LoadFile(const char* filename)
{
    BYTE buffer[2048];
    position = 0;
    if (owned && data)
    {
        free(data);
        data = 0;
    }
    FILE* file = fopen(filename, g_customDownloadReadMode);
    if (!file)
        return 0;
    owned = 1;
    data = (BYTE*)malloc(1);
    length = 1;
    // Native loops on the VC7 FILE EOF bit, without a separate ferror escape.
    while (!(*(BYTE*)((BYTE*)file + 0xc) & 0x10))
    {
        DWORD count = (DWORD)fread(buffer, 1, 2048, file);
        Write(buffer, count);
    }
    fclose(file);
    position = 0;
    ended = 0;
    return length;
}

#if defined(MATCHING)
// 0x000bc450
DWORD CModelFileStream::WriteDwordOutOfLine(DWORD value)
{
    return Write(&value, 4);
}

// 0x000bc460
DWORD CModelFileStream::WriteWord(WORD value)
{
    return Write(&value, 2);
}

// 0x000bc470
DWORD CModelFileStream::ReadDwordOutOfLine()
{
    DWORD value = 0;
    Read(&value, 4);
    return value;
}
#endif
