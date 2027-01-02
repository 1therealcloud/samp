#include "clump.h"

#include <stdio.h>
#include <stdlib.h>

// 0x000016c0
CRwChunk* CClump::ReadChunk(CMemoryStream* Stream)
{
    if (Stream->Size == 0)
        return 0;
    if (Stream->End)
        return 0;
    CRwChunk* Chunk = new CRwChunk;
    Chunk->Header.Type = Stream->ReadUInt();
    Chunk->Header.Size = Stream->ReadUInt();
    Chunk->Header.Build = Stream->ReadWord();
    Chunk->Header.Version = Stream->ReadWord();
    Chunk->Stream.Attach(Stream->Current(), Chunk->Header.Size);
    Stream->Skip(Chunk->Header.Size);
    return Chunk;
}

// 0x000017d0
int CClump::ReadClump(CRwChunk* Chunk)
{
    CRwChunk* Child = ReadChunk(&Chunk->Stream);
    while (Child)
    {
        switch (Child->Header.Type)
        {
            case 1:
                if (Struct)
                    delete Child;
                else
                    Struct = Child;
                break;
            case 0xe:
                if (FrameList)
                {
                    delete Child;
                    SetError(0xabf0);
                    return 0;
                }
                FrameList = Child;
                break;
            case 0x1a:
                if (GeometryList)
                {
                    delete Child;
                    SetError(0xabef);
                    return 0;
                }
                GeometryList = Child;
                break;
            case 3:
                if (Extension)
                    delete Child;
                else
                    Extension = Child;
                break;
            case 0x14:
                if (Atomic)
                {
                    delete Child;
                    SetError(0xabf1);
                    return 0;
                }
                Atomic = Child;
                break;
            default:
                delete Child;
                break;
        }
        Child = ReadChunk(&Chunk->Stream);
    }
    return 1;
}

// 0x00001910
int CClump::Load(const char* FileName)
{
    if (!File.Load(FileName))
        return -1;
    FileSize = File.Size;
    Root = ReadChunk(&File);
    if (Root)
    {
        if (Root->Header.Type == 0x2b)
        {
            delete Root;
            Root = 0;
            Root = ReadChunk(&File);
        }
        if (Root->Header.Type == 0x10)
        {
            if (!ReadClump(Root))
                return 0;
            if (Extension && Extension->Header.Size > 0)
            {
                // the chunk is never released
                CRwChunk* Col = ReadChunk(&Extension->Stream);
                if (Col && Col->Header.Type == 0x253f2ff)
                    HasCol = true;
            }
        }
        else
        {
            SetError(0xabe0);
            return 0;
        }
    }
    return 1;
}

// 0x000019d0
int CClump::Save(const char* FileName)
{
    CMemoryStream Output;
    if (!Root)
        return 0;
    unsigned int Size = Struct->Header.Size + 12;
    Size += FrameList->Header.Size + 12;
    Size += GeometryList->Header.Size + 12;
    Size += Atomic->Header.Size + 12;
    Size += Extension->Header.Size + 12;
    Root->Header.Size = Size;
    Output.Write(&Root->Header, 12);
    Struct->Header.Size = 12;
    Output.Write(&Struct->Header, 12);
    Struct->Stream.Rewind();
    unsigned int Value = Struct->Stream.ReadUInt();
    Output.WriteUInt(Value);
    Output.WriteUInt(0);
    Output.WriteUInt(0);
    Output.Write(&FrameList->Header, 12);
    Output.Write(FrameList->Stream.Data, FrameList->Stream.Size);
    Output.Write(&GeometryList->Header, 12);
    Output.Write(GeometryList->Stream.Data, GeometryList->Stream.Size);
    Output.Write(&Atomic->Header, 12);
    Output.Write(Atomic->Stream.Data, Atomic->Stream.Size);
    Output.Write(&Extension->Header, 12);
    Output.Write(Extension->Stream.Data, Extension->Stream.Size);
    return Output.Save(FileName);
}

// 0x00001bb0
int CClump::AppendChunk(CRwChunk* Destination, CRwChunk* Source)
{
    if (!Destination || !Source)
        return 0;
    Destination->Stream.Write(&Source->Header, 12);
    Destination->Stream.Write(Source->Stream.Data, Source->Stream.Size);
    Destination->Header.Size += Source->Stream.Size + 12;
    return 1;
}

// 0x00001c00
int CClump::AppendCol(const char* FileName)
{
    CRwChunk Col;
    if (!Root || !Extension)
        return -1;
    if (!Col.Stream.Load(FileName))
        return -2;
    Col.Header.Size = Col.Stream.Size;
    Col.Header.Type = 0x253f2ff;
    return AppendChunk(Extension, &Col);
}

// 0x00001bb0 (kdff.exe)
int CClump::ReadFrameExtension(CRwChunk* Chunk)
{
    RwChunkHeader Header;
    while (!Chunk->Stream.End)
    {
        Chunk->Stream.Read(&Header, 12);
        if (Header.Type == 0x11e)
        {
            Chunk->Stream.Skip(Header.Size);
        }
        else if (Header.Type == 0x253f2fe)
        {
            if (Header.Size >= 24)
                return 0;
            Chunk->Stream.Skip(Header.Size);
        }
        else
        {
            Chunk->Stream.Skip(Header.Size);
        }
    }
    return 1;
}

// 0x00001c40 (kdff.exe)
int CClump::ReadFrames()
{
    if (!FrameList)
        return 0;
    FrameList->Stream.Rewind();
    RwChunkHeader Header;
    FrameList->Stream.Read(&Header, 12);
    if (Header.Type != 1)
    {
        SetError(0xabe7);
        ErrorDetail = 1;
        return 0;
    }
    unsigned int Count = FrameList->Stream.ReadUInt();
    if (Count >= 256)
    {
        SetError(0xabec);
        ErrorDetail = Count;
        return 0;
    }
    Frames = (RwFrame*)calloc(Count, 56);
    FrameList->Stream.Read(Frames, Count * 56);
    CRwChunk* Extension = ReadChunk(&FrameList->Stream);
    while (Extension)
    {
        if (Extension->Header.Type == 3 && Extension->Header.Size > 0)
        {
            if (!ReadFrameExtension(Extension))
            {
                delete Extension;
                SetError(0xabee);
                return 0;
            }
        }
        delete Extension;
        Extension = ReadChunk(&FrameList->Stream);
    }
    return 1;
}

// 0x00001d80
bool CClump::RebuildGeometry()
{
    if (Geometries.Count <= 0)
        return false;
    CGeometry* Geometry = Geometries.Get(0);
    if (Geometry && (Geometry->Modified || Geometry->ModifiedOther))
    {
        CRwChunk* List = new CRwChunk;
        CRwChunk* Header = new CRwChunk;
        List->Header.Type = 0x1a;
        Header->Header.Type = 1;
        Header->Stream.WriteUInt(1);
        Header->Header.Size = Header->Stream.Size;
        CRwChunk* Data = Geometry->Write();
        AppendChunk(List, Header);
        AppendChunk(List, Data);
        delete Header;
        delete Data;
        if (GeometryList)
        {
            delete GeometryList;
            GeometryList = 0;
        }
        GeometryList = List;
        return true;
    }
    return false;
}

// 0x00002170
int CClump::ReadGeometry()
{
    if (!GeometryList)
        return false;
    GeometryList->Stream.Rewind();
    RwChunkHeader Header;
    GeometryList->Stream.Read(&Header, 12);
    if (Header.Type != 1 || Header.Size != 4)
    {
        SetError(0xabe7);
        return false;
    }
    unsigned int Count = GeometryList->Stream.ReadUInt();
    printf("[geometry:info] Geometry list contains %u geometries\n", Count);
    if (Count != 1)
    {
        printf("[geometry:error] Only a clump with 1 geometry is supported\n");
        SetError(0xabe6);
        return false;
    }
    CRwChunk* Chunk = ReadChunk(&GeometryList->Stream);
    if (Chunk)
    {
        if (Chunk->Header.Type == 0xf)
        {
            Chunk->Stream.Read(&Header, 12);
            if (Header.Type == 1)
            {
                CGeometry* Geometry = new CGeometry;
                if (Geometry->Read(&Chunk->Stream, Chunk->Header.Version))
                {
                    Geometries.Add(Geometry);
                }
                else
                {
                    printf("[info] Read geometry failed error = %u\n", Geometry->Error);
                    SetError(Geometry->Error);
                    ErrorDetail = Geometry->ErrorDetail;
                    delete Geometry;
                    // Native failure branch does not release the borrowed chunk.
                    return false;
                }
            }
        }
        delete Chunk;
    }
    return true;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
void CClump::Print()
{
    printf("clump: %u\n", Error);
    printf("clump: %u\n", ErrorDetail);
    printf("clump: %u\n", FileSize);
    printf("clump: %u\n", HasCol);
    printf("clump: %u\n", Geometries.Count);
    printf("clump: %u\n", Root ? Root->Header.Size : 0);
    printf("clump: %u\n", Struct ? Struct->Header.Size : 0);
    printf("clump: %u\n", FrameList ? FrameList->Header.Size : 0);
    printf("clump: %u\n", GeometryList ? GeometryList->Header.Size : 0);
    printf("clump: %u\n", Atomic ? Atomic->Header.Size : 0);
    printf("clump: %u\n", Extension ? Extension->Header.Size : 0);
    printf("clump: %u\n", Root ? Root->Header.Version : 0);
    printf("clump: %u\n", Struct ? Struct->Header.Version : 0);
    printf("clump: %u\n", FrameList ? FrameList->Header.Version : 0);
    printf("clump: %u\n", GeometryList ? GeometryList->Header.Version : 0);
    printf("clump: %u\n", Atomic ? Atomic->Header.Version : 0);
    printf("clump: %u\n", Extension ? Extension->Header.Version : 0);
    printf("clump: %u\n", File.Position);
    printf("clump: %u\n", File.Size);
    printf("clump: %u\n", File.Compressed);
    printf("clump: %u\n", File.ScratchLength);
    printf("clump: %u\n", Root ? Root->Header.Build : 0);
    printf("clump: %u\n", Struct ? Struct->Header.Build : 0);
    printf("clump: %u\n", FrameList ? FrameList->Header.Build : 0);
    printf("clump: %u\n", GeometryList ? GeometryList->Header.Build : 0);
    printf("clump: %u\n", Atomic ? Atomic->Header.Build : 0);
}
