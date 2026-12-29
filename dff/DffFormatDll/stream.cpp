#include "stream.h"

#include <LzmaLib.h>
#include <string.h>

// 0x00011050
unsigned char LzmaProperties[5] = {0x5d, 0, 0, 1, 0};

// 0x00002d60
unsigned int CMemoryStream::Save(FILE* File)
{
    unsigned char* Source = Data;
    unsigned int Offset = 0;
    while (Offset < Size)
    {
        if (Offset + 1024 < Size)
        {
            fwrite(Source + Offset, 1, 1024, File);
            Offset += 1024;
        }
        else
        {
            fwrite(Source + Offset, 1, Size - Offset, File);
            Offset = Size;
        }
    }
    return Size;
}

// 0x00002dc0
unsigned int CMemoryStream::Save(const char* FileName)
{
    FILE* File = fopen(FileName, "wb");
    if (!File)
        return 0;
    Save(File);
    fclose(File);
    return Size;
}

// 0x00002e00
bool CMemoryStream::MakeOwned()
{
    unsigned char* Copy = static_cast<unsigned char*>(malloc(Size));
    if (!Copy)
        return false;
    memcpy(Copy, Data, Size);
    Data = Copy;
    OwnsData = true;
    return true;
}

// 0x00002e40
unsigned int CMemoryStream::Write(const void* Buffer, unsigned int Count)
{
    if (Position + Count > Size)
    {
        if (!OwnsData)
            MakeOwned();
        unsigned int Extra = Count - Size + Position;
        Data = static_cast<unsigned char*>(realloc(Data, Size + Extra));
        Size += Extra;
    }
    memcpy(Data + Position, Buffer, Count);
    Position += Count;
    return Count;
}

// 0x00002ec0
unsigned int CMemoryStream::Read(void* Buffer, unsigned int Count)
{
    memset(Buffer, 0, Count);
    if (Position + Count > Size)
        Count = Size - Position;
    if (Count <= 0)
        return 0;
    memcpy(Buffer, Data + Position, Count);
    unsigned int Next = Position + Count;
    if (Next < Size)
        Position = Next;
    else
    {
        Position = Size;
        End = true;
    }
    return Count;
}

int CMemoryStream::Compress()
{
    unsigned char Properties[5];
    size_t PropertiesSize = 5;
    ScratchLength = Size;
    if (Compressed)
        return -1;
    Scratch = static_cast<unsigned char*>(malloc(Size));
    int Result = LzmaCompress(Scratch, (size_t*)&ScratchLength, Data, Size, Properties, &PropertiesSize, 1, 0x10000, 3, 0, 2, 32, 1);
    if (Result)
    {
        free(Scratch);
        Compressed = false;
        return Result;
    }
    if (OwnsData)
        free(Data);
    Data = Scratch;
    OwnsData = true;
    Size = ScratchLength;
    Compressed = true;
    return Result;
}

int CMemoryStream::Decompress(unsigned int NewSize)
{
    if (!Compressed)
        return -1;
    Scratch = static_cast<unsigned char*>(malloc(NewSize));
    int Result = LzmaUncompress(Scratch, (size_t*)&NewSize, Data, (size_t*)&Size, LzmaProperties, 5);
    if (Result)
    {
        free(Scratch);
        Compressed = true;
        return Result;
    }
    if (OwnsData)
        free(Data);
    OwnsData = true;
    Data = Scratch;
    Size = NewSize;
    Compressed = false;
    return Result;
}

// 0x00002f40
unsigned int CMemoryStream::Load(const char* FileName)
{
    Position = 0;
    if (OwnsData && Data)
    {
        free(Data);
        Data = 0;
    }
    FILE* File = fopen(FileName, "rb");
    if (!File)
        return 0;
    OwnsData = true;
    Data = static_cast<unsigned char*>(malloc(1));
    Size = 1;
    unsigned char Buffer[2048];
    while (!feof(File))
    {
        unsigned int Count = static_cast<unsigned int>(fread(Buffer, 1, sizeof(Buffer), File));
        Write(Buffer, Count);
    }
    fclose(File);
    Position = 0;
    End = false;
    return Size;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
bool CMemoryStream::Append(const CMemoryStream* Other)
{
    if (!Other->Data)
        return false;
    return Write(Other->Data, Other->Size) == Other->Size;
}
