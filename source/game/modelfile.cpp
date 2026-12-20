#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <Alloc.h>
#include <LzmaDec.h>
#include <LzmaEnc.h>

#include <new>
#include <stdlib.h>
#include <string.h>
// 0x00117c9c
const char g_customTxdVerifyError[] = "[warning] Could not verify 0x%X.txd. Error(%d) Deleting..";
// 0x00117c60
const char g_customTxdCountError[] = "[warning] Too many textures in 0x%X.txd. (%u) Deleting..";
// 0x00117dac
const char g_customDffVerifyError[] = "[warning] Could not validate 0x%X.dff. Error(%d) Deleting..";
// 0x00117d68
const char g_customDffParseError[] = "[warning] Could not validate 0x%X.dff. Error(%d:0x%X) Deleting..";
// 0x00117884
extern const float g_textDrawHalf;

// 0x000bb070
WORD CModelFileStream::ReadWord()
{
    WORD value = 0;
    Read(&value, 2);
    return value;
}

// 0x000bb170
CModelFileChunk* CDffFile::ReadChunk(CModelFileStream* input)
{
    if (!input->length)
        return 0;
    if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    DWORD word = 0;
    input->Read(&word, 4);
    chunk->type = word;
    word = 0;
    input->Read(&word, 4);
    chunk->length = word;
    word = 0;
    input->Read(&word, 2);
    chunk->build = (WORD)word;
    word = 0;
    input->Read(&word, 2);
    chunk->version = (WORD)word;
    chunk->stream.SetBuffer(input->data + input->position, chunk->length);
    input->Skip(chunk->length);
    return chunk;
}

// 0x000bb280
DWORD CDffFile::StoreFrames(CModelFileChunk* chunk)
{
    if (!frames)
    {
        frames = chunk;
        return 1;
    }
    return 0;
}

// 0x000bb2a0
DWORD CDffFile::StoreGeometryList(CModelFileChunk* chunk)
{
    if (!geometryList)
    {
        geometryList = chunk;
        return 1;
    }
    return 0;
}

// 0x000bb2c0
DWORD CDffFile::StoreAtomic(CModelFileChunk* chunk)
{
    if (!atomic)
    {
        atomic = chunk;
        return 1;
    }
    return 0;
}

// 0x000bb2e0
DWORD CDffFile::StoreStructure(CModelFileChunk* chunk)
{
    if (!structure)
    {
        structure = chunk;
        return 1;
    }
    return 0;
}

// 0x000bb300
DWORD CDffFile::StoreExtension(CModelFileChunk* chunk)
{
    if (!extension)
    {
        extension = chunk;
        return 1;
    }
    return 0;
}

// 0x000bb320
DWORD CDffFile::ReadChildren(CModelFileChunk* parent)
{
    CModelFileStream* input = &parent->stream;
    CModelFileChunk* chunk = ReadChunk(input);
    while (chunk)
    {
        switch (chunk->type)
        {
            case 1:
                if (!StoreStructure(chunk))
                    delete chunk;
                break;
            case 14:
                if (!StoreFrames(chunk))
                {
                    delete chunk;
                    if (!error)
                        error = 0xabf0;
                    return 0;
                }
                break;
            case 26:
                if (!StoreGeometryList(chunk))
                {
                    delete chunk;
                    if (!error)
                        error = 0xabef;
                    return 0;
                }
                break;
            case 3:
                if (!StoreExtension(chunk))
                    delete chunk;
                break;
            case 20:
                if (!StoreAtomic(chunk))
                {
                    delete chunk;
                    if (!error)
                        error = 0xabf1;
                    return 0;
                }
                break;
            default:
                delete chunk;
                break;
        }
        chunk = ReadChunk(input);
    }
    return 1;
}

// 0x000bb460
DWORD CDffFile::LoadFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root)
    {
        if (root->type == 0x2b)
        {
            delete root;
            root = 0;
            root = ReadChunk(&stream);
        }
        // Native does not recheck root after skipping the leading chunk.
        if (root->type == 0x10)
        {
            if (!ReadChildren(root))
                return 0;
            if (extension && extension->length > 0)
            {
                CModelFileChunk* chunk = ReadChunk(&extension->stream);
                if (chunk && chunk->type == 0x253f2ff)
                    hasCollision = 1;
                // The collision probe chunk is deliberately not deleted by native.
            }
        }
        else
        {
            if (!error)
                error = 44000;
            return 0;
        }
    }
    return 1;
}

// 0x000bb520
DWORD CDffFile::LoadCollisionFile(const char* filename)
{
    if (!stream.LoadFile(filename))
        return 0xffffffff;
    fileLength = stream.length;
    root = ReadChunk(&stream);
    if (root && root->type == 0x10)
    {
        ReadChildren(root);
        if (extension && extension->length > 0)
        {
            CModelFileChunk* chunk = ReadChunk(&extension->stream);
            if (chunk && chunk->type == 0x253f2ff)
                hasCollision = 1;
        }
    }
    return 1;
}

// 0x000bb5a0
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename)
{
    CModelFileStream output;
    output.Write(chunk, 12);
    output.Write(chunk->stream.data, chunk->stream.length);
    return output.SaveFile(filename);
}

// 0x000bb640
DWORD CDffFile::SaveFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    DWORD length = structure->length + frames->length + geometryList->length + extension->length;
    root->length = length + atomic->length + 60;
    output.Write(root, 12);
    structure->length = 12;
    output.Write(structure, 12);
    structure->stream.Reset();
    output.WriteDword(structure->stream.ReadDword());
    output.WriteDword(0);
    output.WriteDword(0);
    output.Write(frames, 12);
    output.Write(frames->stream.data, frames->stream.length);
    output.Write(geometryList, 12);
    output.Write(geometryList->stream.data, geometryList->stream.length);
    output.Write(atomic, 12);
    output.Write(atomic->stream.data, atomic->stream.length);
    output.Write(extension, 12);
    output.Write(extension->stream.data, extension->stream.length);
    return output.SaveFile(filename);
}

// 0x000bb820
DWORD CDffFile::SaveCompressedFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    output.WriteDword(0x504d4153);
    output.WriteByte(1);
    output.WriteDword(root->stream.length);
    root->stream.Compress();
    output.WriteDword(root->stream.length);
    output.Write(root->stream.data, root->stream.length);
    return output.SaveFile(filename);
}

// 0x000bb990
DWORD CDffFile::AppendCollisionFile(const char* filename)
{
    CModelFileChunk chunk;
    if (!root || !extension)
        return (DWORD)-1;
    if (!chunk.stream.LoadFile(filename))
        return (DWORD)-2;
    chunk.length = chunk.stream.length;
    chunk.type = 0x253f2ff;
    return AppendChunk(extension, &chunk);
}

// 0x000bbaa0
DWORD CDffFile::VerifyFrameExtension(CModelFileChunk* chunk)
{
    while (!chunk->stream.HasEnded())
    {
        DWORD header[3];
        chunk->stream.Read(header, 12);
        switch (header[0])
        {
        case 0x11e:
            chunk->stream.Skip(header[1]);
            break;
        case 0x253f2fe:
            if (header[1] >= 24)
                return 0;
            chunk->stream.Skip(header[1]);
            break;
        default:
            chunk->stream.Skip(header[1]);
            break;
        }
    }
    return 1;
}

extern "C" __int64 __cdecl _ftol2();
// 0x000bbb30
DWORD CDffFile::ReadFrames()
{
    if (!frames)
        return 0;
    frames->stream.Reset();
    DWORD header[3];
    frames->stream.Read(header, 12);
    if (header[0] != 1)
    {
        if (!error)
            error = 0xabe7;
        detail = 1;
        return 0;
    }
    DWORD count = 0;
    frames->stream.Read(&count, 4);
    if (count >= 256)
    {
        if (!error)
            error = 0xabec;
        detail = count;
        return 0;
    }
    frameData = calloc(count, 56);
    frames->stream.Read(frameData, count * 56);
    CModelFileChunk* chunk = ReadChunk(&frames->stream);
    while (chunk)
    {
        if (chunk->type == 3 && chunk->length > 0 && !VerifyFrameExtension(chunk))
        {
            delete chunk;
            if (!error)
                error = 0xabee;
            return 0;
        }
        delete chunk;
        chunk = ReadChunk(&frames->stream);
    }
    return 1;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x000bbc60
NativeModelArrayPrefix* NativeModelArrayPrefix::Initialize000bbc60()
{
    slots = 0;
    count = 0;
    return this;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x000bbc70
NativeModelArrayPrefix* NativeModelArrayPrefix::Initialize000bbc70()
{
    slots = 0;
    count = 0;
    return this;
}

// 0x000bbc80
bool CDffFile::IsModified()
{
    DWORD count = geometries.count;
    for (DWORD i = 0; i != count; ++i)
        if (geometries.Get(i)->IsModified())
            return true;
    return false;
}

// 0x000bbcc0
bool CDffFile::RebuildGeometryList()
{
    if (geometries.GetCount() <= 0)
        return false;
    CModelGeometry* geometry = geometries.Get(0);
    if (!geometry || !geometry->IsModified())
        return false;
    CModelFileChunk* replacement = new CModelFileChunk;
    CModelFileChunk* structure = new CModelFileChunk;
    replacement->type = 0x1a;
    structure->type = 1;
    structure->stream.WriteDword(1);
    structure->length = structure->stream.length;
    CModelFileChunk* body = geometry->BuildChunk();
    AppendChunk(replacement, structure);
    AppendChunk(replacement, body);
    delete structure;
    if (body)
        delete body;
    if (geometryList)
    {
        delete geometryList;
        geometryList = 0;
    }
    geometryList = replacement;
    return true;
}

// 0x000bbe80
CModelGeometry::CModelGeometry()
{
    error = 0;
    detail = 0;
    flags = 0;
    textureSets = 0;
    triangleCount = 0;
    vertexCount = 0;
    morphCount = 0;
    hasColors = 0;
    colors = 0;
    unknown1b = 0;
    unknown20 = 0;
    uv = 0;
    triangles = 0;
    memset((BYTE*)this + offsetof(CModelGeometry, sphere), 0, offsetof(CModelGeometry, material) - offsetof(CModelGeometry, sphere));
    materialCount = 0;
    unknown60 = 0;
    unknown61 = 0;
    unknown65 = 0;
    unknown69 = 0;
    modified = 0;
    modifiedOther = 0;
    memset(opaque75, 0, 44);
    material = 0;
    extension = 0;
}

// 0x000bbf00
DWORD CDffFile::ReadGeometries()
{
    if (!geometryList)
        return 0;
    geometryList->stream.Reset();
    DWORD header[3];
    geometryList->stream.Read(header, 12);
    if (header[0] != 1 || header[1] != 4)
    {
        if (!error)
            error = 0xabe7;
        return 0;
    }
    DWORD count = 0;
    geometryList->stream.Read(&count, 4);
    if (count != 1)
    {
        if (!error)
            error = 0xabe6;
        return 0;
    }
    CModelFileChunk* chunk = ReadChunk(&geometryList->stream);
    if (chunk)
    {
        if (chunk->type == 15)
        {
            chunk->stream.Read(header, 12);
            if (header[0] == 1)
            {
                CModelGeometry* geometry = new CModelGeometry;
                if (geometry->Read(&chunk->stream, chunk->version))
                {
                    geometries.Insert(geometry);
                }
                else
                {
                    if (!error)
                        error = geometry->error;
                    detail = geometry->detail;
                    delete geometry;
                    return 0;
                }
            }
        }
        delete chunk;
    }
    return 1;
}
