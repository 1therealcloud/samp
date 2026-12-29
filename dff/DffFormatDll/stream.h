#ifndef KDFF_STREAM_H
#define KDFF_STREAM_H

#include <new>
#include <stdio.h>
#include <stdlib.h>

// keeps the first error
#define SetError(Code) if (!Error) Error = (Code)

#pragma pack(push, 1)
class CMemoryStream
{
public:
    unsigned char* Data;    // +0x00
    unsigned int Position;  // +0x04
    unsigned int Size;      // +0x08
    bool End;               // +0x0c
    bool OwnsData;          // +0x0d
    unsigned char* Scratch;     // +0x0e
    unsigned int ScratchLength; // +0x12
    bool Compressed;            // +0x16

    CMemoryStream()
    {
        Data = 0;
        Size = 0;
        Position = 0;
        End = false;
        OwnsData = false;
        Compressed = false;
        ScratchLength = 0;
        Scratch = 0;
    }

    // 0x00001070
    ~CMemoryStream()
    {
        if (OwnsData && Data)
        {
            free(Data);
            Data = 0;
        }
    }

    // 0x00001630
    unsigned int Skip(int Count)
    {
        unsigned int NewPosition = Position + Count;
        if (NewPosition < Size)
        {
            Position = NewPosition;
            return Position;
        }
        Position = Size;
        End = true;
        return Position;
    }

    void Attach(unsigned char* NewData, unsigned int NewSize)
    {
        Data = NewData;
        Size = NewSize;
        Position = 0;
        End = false;
        OwnsData = false;
    }

    void Rewind()
    {
        Position = 0;
        End = false;
    }

    unsigned int Remaining() { return Size - Position; }
    unsigned char* Current() { return Data + Position; }

    // 0x00002d60
    unsigned int Save(FILE* File);
    // 0x00002dc0
    unsigned int Save(const char* FileName);
    // 0x00002e00
    bool MakeOwned();
    // 0x00002e40
    unsigned int Write(const void* Buffer, unsigned int Count);
    // 0x00002ec0
    unsigned int Read(void* Buffer, unsigned int Count);
    // 0x00002f40
    unsigned int Load(const char* FileName);
    int Compress();
    int Decompress(unsigned int NewSize);

    // 0x00003030
    int ReadInt()
    {
        int Value = 0;
        Read(&Value, 4);
        return Value;
    }

    unsigned int ReadUInt()
    {
        unsigned int Value = 0;
        Read(&Value, 4);
        return Value;
    }

    float ReadFloat()
    {
        float Value = 0;
        Read(&Value, 4);
        return Value;
    }

    unsigned short ReadWord()
    {
        unsigned int Value = 0;
        Read(&Value, 2);
        return (unsigned short)Value;
    }

    unsigned char ReadByte()
    {
        unsigned char Value = 0;
        Read(&Value, 1);
        return Value;
    }

    void WriteUInt(unsigned int Value) { Write(&Value, 4); }
    void WriteWord(unsigned short Value) { Write(&Value, 2); }
    bool Append(const CMemoryStream* Other);
};

struct RwChunkHeader
{
    unsigned int Type;
    unsigned int Size;
    unsigned short Build;
    unsigned short Version;
};

class CRwChunk
{
public:
    RwChunkHeader Header;
    CMemoryStream Stream;

    // 0x00001660
    CRwChunk()
    {
        Header.Type = 0;
        Header.Size = 0;
        Header.Build = 0xffff;
        Header.Version = 0x1803;
    }
    // 0x00001690
    ~CRwChunk() {}

    void Append(CRwChunk* Source)
    {
        Stream.Write(&Source->Header, 12);
        Stream.Write(Source->Stream.Data, Source->Stream.Size);
        Header.Size += Source->Stream.Size + 12;
    }
};
#pragma pack(pop)

#endif
