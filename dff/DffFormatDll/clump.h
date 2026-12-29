#ifndef KDFF_CLUMP_H
#define KDFF_CLUMP_H

#include "geometry.h"

#pragma pack(push, 1)
struct RwFrame
{
    unsigned char Data[56];
};

class CClump
{
public:
    unsigned int Error, ErrorDetail;
    CMemoryStream File;
    unsigned int FileSize;
    bool HasCol;
    CPointerArray<CGeometry> Geometries;
    CRwChunk* Root;
    CRwChunk* Struct;
    CRwChunk* FrameList;
    CRwChunk* GeometryList;
    CRwChunk* Atomic;
    CRwChunk* Extension;
    unsigned int Unknown44;
    RwFrame* Frames;

    // 0x00002300
    CClump()
    {
        Error = 0;
        ErrorDetail = 0;
        FileSize = 0;
        Root = 0;
        Struct = 0;
        FrameList = 0;
        GeometryList = 0;
        Atomic = 0;
        Extension = 0;
        HasCol = false;
        Unknown44 = 0;
        Frames = 0;
    }

    // 0x000023f0
    ~CClump()
    {
        if (Extension)
        {
            delete Extension;
            Extension = 0;
        }
        if (Atomic)
        {
            delete Atomic;
            Atomic = 0;
        }
        if (GeometryList)
        {
            delete GeometryList;
            GeometryList = 0;
        }
        if (FrameList)
        {
            delete FrameList;
            FrameList = 0;
        }
        if (Struct)
        {
            delete Struct;
            Struct = 0;
        }
        if (Root)
        {
            delete Root;
            Root = 0;
        }
        if (Frames)
        {
            delete Frames;
            Frames = 0;
        }
        int Count = Geometries.Count;
        for (int i = 0; i < Count; i++)
        {
            CGeometry* Geometry = Geometries.Get(i);
            if (Geometry)
                delete Geometry;
        }
        Geometries.Clear();
    }

    // 0x000016c0
    CRwChunk* ReadChunk(CMemoryStream* Stream);
    // 0x000017d0
    int ReadClump(CRwChunk* Chunk);
    // 0x00001910
    int Load(const char* FileName);
    // 0x000019d0
    int Save(const char* FileName);
    // 0x00001bb0
    int AppendChunk(CRwChunk* Destination, CRwChunk* Source);
    // 0x00001c00
    int AppendCol(const char* FileName);
    // 0x00001d80
    bool RebuildGeometry();
    // 0x00002170
    int ReadGeometry();
    // 0x00001bb0 (kdff.exe)
    int ReadFrameExtension(CRwChunk* Chunk);
    // 0x00001c40 (kdff.exe)
    int ReadFrames();
    int GetVertexCount();
};
#pragma pack(pop)

#endif
