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
// 0x0011f8d8
const float g_modelCollisionVertexScale = 128.0f;
// 0x0011f8dc
const float g_modelCollisionVertexInvScale = 0.0078125f;
// 0x00117884
extern const float g_textDrawHalf;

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

// 0x000bc510
DWORD CModelGeometry::SetRepeatedVertexColors(const BYTE* first, const BYTE* second)
{
    modified = 1;
    flags = (WORD)((flags & 0xffdf) | 8);
    if (colors)
    {
        free(colors);
        colors = 0;
    }
    if (unknown20)
    {
        free(unknown20);
        unknown20 = 0;
    }
    hasColors = 1;
    unknown1b = 1;
    colors = calloc(vertexCount, 4);
    unknown20 = calloc(vertexCount, 4);
    for (DWORD i = 0; i != (DWORD)vertexCount; ++i)
    {
        ((BYTE*)colors)[i * 4] = first[0];
        ((BYTE*)colors)[i * 4 + 1] = first[1];
        ((BYTE*)colors)[i * 4 + 2] = first[2];
        ((BYTE*)colors)[i * 4 + 3] = first[3];
        ((BYTE*)unknown20)[i * 4] = second[0];
        ((BYTE*)unknown20)[i * 4 + 1] = second[1];
        ((BYTE*)unknown20)[i * 4 + 2] = second[2];
        ((BYTE*)unknown20)[i * 4 + 3] = second[3];
    }
    return 1;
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

// 0x000bc710
DWORD CModelGeometry::AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child)
{
    if (!parent || !child)
        return 0;
    parent->stream.Write(child, 12);
    parent->stream.Write(child->stream.data, child->stream.length);
    parent->length += child->stream.length + 12;
    return 1;
}

// 0x000c5040
int __stdcall ModelLzmaEncode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD sourceLength, BYTE* properties, DWORD* propertySize, int level,
                              DWORD dictionary, int lc, int lp, int pb, int fastBytes, int threads)
{
    CLzmaEncProps options;
    LzmaEncProps_Init(&options);
    options.level = level;
    options.dictSize = dictionary;
    options.lc = lc;
    options.lp = lp;
    options.pb = pb;
    options.fb = fastBytes;
    options.numThreads = threads;
    return LzmaEncode(destination, (SizeT*)destinationLength, source, sourceLength, &options, properties, (SizeT*)propertySize, 0, 0, &g_Alloc, &g_Alloc);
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

// 0x000bda10
CModelFileChunk* CTxdFile::ReadChunk(CModelFileStream* input)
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

// 0x000bc4b0
void CModelGeometry::SetError(DWORD value)
{
    if (!error)
        error = value;
}

// 0x000bc600
CModelFileChunk* CModelGeometry::ReadChunk(CModelFileStream* input)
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

#if defined(MATCHING)
// 0x000bd180
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) bool CModelGeometry::ReadMaterial(CModelFileStream* input)
{
    // clang-format off
    __asm {
        sub esp, 0x50
        push ebp
        push esi
        push edi
        mov ebp, ecx
        push 0xa4
        push 1
        mov dword ptr [esp + 0x18], ebp
        call calloc
        mov esi, dword ptr [esp + 0x68]
        add esp, 8
        mov edi, eax
        push 0xc
        lea eax, [esp + 0x3c]
        push eax
        mov ecx, esi
        mov dword ptr [esp + 0x14], edi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x38], 1
        jne Lbd5b6
        cmp dword ptr [esp + 0x3c], 0x1c
        jne Lbd5b6
        push ebx
        push 4
        lea ecx, [esp + 0x68]
        push ecx
        xor ebx, ebx
        mov ecx, esi
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov edx, dword ptr [esp + 0x64]
        push 4
        lea eax, [esp + 0x68]
        push eax
        mov ecx, esi
        mov dword ptr [edi], edx
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov ecx, dword ptr [esp + 0x64]
        push 4
        lea edx, [esp + 0x68]
        mov dword ptr [edi + 4], ecx
        push edx
        mov ecx, esi
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0x64]
        push 4
        lea ecx, [esp + 0x68]
        push ecx
        mov ecx, esi
        mov dword ptr [edi + 8], eax
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov edx, dword ptr [esp + 0x64]
        push 4
        lea eax, [esp + 0x68]
        push eax
        mov ecx, esi
        mov dword ptr [edi + 0xc], edx
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov ecx, dword ptr [esp + 0x64]
        push 4
        lea edx, [esp + 0x68]
        mov dword ptr [edi + 0x10], ecx
        push edx
        mov ecx, esi
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0x64]
        push 4
        lea ecx, [esp + 0x68]
        push ecx
        mov ecx, esi
        mov dword ptr [edi + 0x14], eax
        mov dword ptr [esp + 0x6c], ebx
        call CModelFileStream::Read
        mov eax, dword ptr [edi + 0xc]
        mov edx, dword ptr [esp + 0x64]
        mov ebx, 2
        cmp eax, ebx
        mov dword ptr [edi + 0x18], edx
        jbe Lbd2af
        mov eax, dword ptr [ebp + 2]
        test eax, eax
        jne Lbd294
        mov dword ptr [ebp + 2], 0xabe8
    Lbd294:
        mov eax, dword ptr [edi + 0xc]
        mov dword ptr [ebp + 6], eax
    Lbd29a:
        push edi
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd2af:
        xor ebp, ebp
        test eax, eax
        je Lbd3bd
        add edi, 0x20
        _emit 0x8d
        _emit 0x64
        _emit 0x24
        _emit 0x00 // lea esp, [esp]
    Lbd2c0:
        push 0xc
        lea ecx, [esp + 0x58]
        push ecx
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x54], 6
        jne Lbd3a8
        push 0xc
        lea edx, [esp + 0x4c]
        push edx
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x48], 1
        jne Lbd4b6
        cmp dword ptr [esp + 0x4c], 4
        jne Lbd4b6
        push 4
        lea eax, [esp + 0x68]
        push eax
        mov ecx, esi
        mov dword ptr [esp + 0x6c], 0
        call CModelFileStream::Read
        mov ecx, dword ptr [esp + 0x64]
        push 0xc
        lea edx, [esp + 0x28]
        mov dword ptr [edi - 4], ecx
        push edx
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x24], ebx
        jne Lbd484
        mov eax, dword ptr [esp + 0x28]
        cmp eax, 0x20
        ja Lbd484
        push eax
        push edi
        mov ecx, esi
        call CModelFileStream::Read
        push 0xc
        lea eax, [esp + 0x28]
        push eax
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x24], ebx
        jne Lbd452
        mov eax, dword ptr [esp + 0x28]
        cmp eax, 0x20
        ja Lbd452
        push eax
        lea ecx, [edi + 0x20]
        push ecx
        mov ecx, esi
        call CModelFileStream::Read
        push 0xc
        lea edx, [esp + 0x1c]
        push edx
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x18], 3
        jne Lbd3a0
        mov eax, dword ptr [esp + 0x1c]
        test eax, eax
        je Lbd3a8
        push eax
        mov ecx, esi
        call CModelFileStream::Skip
        jmp Lbd3a8
    Lbd3a0:
        mov eax, dword ptr [esp + 0x1c]
        test eax, eax
        jne Lbd420
    Lbd3a8:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xc]
        inc ebp
        add edi, 0x44
        cmp ebp, ecx
        jne Lbd2c0
        mov edi, eax
    Lbd3bd:
        push 0xc
        lea edx, [esp + 0x1c]
        push edx
        mov ecx, esi
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x18], 3
        jne Lbd598
        mov eax, dword ptr [esp + 0x1c]
        test eax, eax
        mov edi, eax
        je Lbd54d
    Lbd3e4:
        push 0xc
        lea eax, [esp + 0x34]
        push eax
        mov ecx, esi
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0x30]
        sub edi, 0xc
        cmp eax, 0x253f2fc
        jne Lbd4e8
        mov eax, dword ptr [esi + 4]
        mov edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esi + 8]
        add eax, edx
        cmp eax, ecx
        jae Lbd53c
        mov dword ptr [esi + 4], eax
        jmp Lbd543
    Lbd420:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 2]
        test ecx, ecx
        jne Lbd432
        mov dword ptr [eax + 2], 0xabe7
    Lbd432:
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        mov dword ptr [eax + 6], 7
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd452:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 2]
        test ecx, ecx
        jne Lbd464
        mov dword ptr [eax + 2], 0xabe7
    Lbd464:
        mov edx, dword ptr [esp + 0x10]
        push edx
        mov dword ptr [eax + 6], 6
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd484:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 2]
        test ecx, ecx
        jne Lbd496
        mov dword ptr [eax + 2], 0xabe7
    Lbd496:
        mov dword ptr [eax + 6], 5
        mov eax, dword ptr [esp + 0x10]
        push eax
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd4b6:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 2]
        test ecx, ecx
        jne Lbd4c8
        mov dword ptr [eax + 2], 0xabe7
    Lbd4c8:
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        mov dword ptr [eax + 6], 4
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd4e8:
        cmp eax, 0x253f2f6
        jne Lbd504
        mov eax, dword ptr [esi + 4]
        mov edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esi + 8]
        add eax, edx
        cmp eax, ecx
        jae Lbd53c
        mov dword ptr [esi + 4], eax
        jmp Lbd543
    Lbd504:
        cmp eax, 0x120
        jne Lbd520
        mov eax, dword ptr [esi + 4]
        mov edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esi + 8]
        add eax, edx
        cmp eax, ecx
        jae Lbd53c
        mov dword ptr [esi + 4], eax
        jmp Lbd543
    Lbd520:
        cmp eax, 0x135
        jne Lbd56a
        mov eax, dword ptr [esi + 4]
        mov edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esi + 8]
        add eax, edx
        cmp eax, ecx
        jae Lbd53c
        mov dword ptr [esi + 4], eax
        jmp Lbd543
    Lbd53c:
        mov byte ptr [esi + 0xc], 1
        mov dword ptr [esi + 4], ecx
    Lbd543:
        sub edi, edx
        test edi, edi
        jne Lbd3e4
    Lbd54d:
        mov edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        push edx
        add ecx, 0x58
        call CModelArray<void *>::Insert
        pop ebx
        pop edi
        pop esi
        mov al, 1
        pop ebp
        add esp, 0x50
        ret 4
    Lbd56a:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [ecx + 2]
        test edx, edx
        jne Lbd57c
        mov dword ptr [ecx + 2], 0xabe2
    Lbd57c:
        mov dword ptr [ecx + 6], eax
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        call free
        add esp, 4
        pop ebx
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    Lbd598:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 2]
        test ecx, ecx
        jne Lbd5aa
        mov dword ptr [eax + 2], 0xabe7
    Lbd5aa:
        mov dword ptr [eax + 6], 8
        jmp Lbd29a
    Lbd5b6:
        mov eax, dword ptr [ebp + 2]
        test eax, eax
        jne Lbd5c4
        mov dword ptr [ebp + 2], 0xabe7
    Lbd5c4:
        test edi, edi
        mov dword ptr [ebp + 6], 9
        je Lbd5d8
        push edi
        call free
        add esp, 4
    Lbd5d8:
        pop edi
        pop esi
        xor al, al
        pop ebp
        add esp, 0x50
        ret 4
    }
    // clang-format on
}
#else
// 0x000bd180
bool CModelGeometry::ReadMaterial(CModelFileStream* input)
{
    CModelMaterialRecord* record = (CModelMaterialRecord*)calloc(1, 0xa4);
    DWORD header[3], texture[3], structure[3], string[3], extension[3], nested[3];
    input->Read(header, 12);
    if (header[0] == 1 && header[1] == 28)
    {
        record->values[0] = input->ReadDword();
        record->values[1] = input->ReadDword();
        record->values[2] = input->ReadDword();
        record->values[3] = input->ReadDword();
        record->values[4] = input->ReadDword();
        record->values[5] = input->ReadDword();
        record->values[6] = input->ReadDword();
        if (record->values[3] > 2)
        {
            if (!error)
                error = 0xabe8;
            detail = record->values[3];
            free(record);
            return false;
        }
        for (DWORD i = 0; i != record->values[3]; ++i)
        {
            input->Read(texture, 12);
            if (texture[0] == 6)
            {
                input->Read(structure, 12);
                if (structure[0] != 1 || structure[1] != 4)
                {
                    if (!error)
                        error = 0xabe7;
                    detail = 4;
                    free(record);
                    return false;
                }
                record->textures[i].flags = input->ReadDword();
                input->Read(string, 12);
                if (string[0] != 2 || string[1] > 32)
                {
                    if (!error)
                        error = 0xabe7;
                    detail = 5;
                    free(record);
                    return false;
                }
                input->Read(record->textures[i].name, string[1]);
                input->Read(string, 12);
                if (string[0] != 2 || string[1] > 32)
                {
                    if (!error)
                        error = 0xabe7;
                    detail = 6;
                    free(record);
                    return false;
                }
                input->Read(record->textures[i].mask, string[1]);
                input->Read(extension, 12);
                if (extension[0] == 3)
                {
                    if (extension[1])
                        input->Skip(extension[1]);
                }
                else if (extension[1])
                {
                    if (!error)
                        error = 0xabe7;
                    detail = 7;
                    free(record);
                    return false;
                }
            }
        }
        input->Read(extension, 12);
        if (extension[0] == 3)
        {
            DWORD remaining = extension[1];
            while (remaining)
            {
                input->Read(nested, 12);
                remaining -= 12;
                if (nested[0] == 0x253f2fc)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x253f2f6)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x120)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x135)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (!error)
                    error = 0xabe2;
                detail = nested[0];
                free(record);
                return false;
            }
            materials.Insert(record);
            return true;
        }
        if (!error)
            error = 0xabe7;
        detail = 8;
        free(record);
        return false;
    }
    if (!error)
        error = 0xabe7;
    detail = 9;
    if (record)
        free(record);
    return false;
}
#endif

#if defined(MATCHING)
// 0x000bd5f0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) bool CModelGeometry::ReadMaterials(CModelFileStream* input)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        sub esp, 0x18
        push esi
        push eax
        mov esi, ecx
        call CModelGeometry::ReadChunk
        mov dword ptr [esi + 0x4c], eax
        cmp dword ptr [eax], 8
        jne Lbd6da
        push edi
        push 0xc
        lea ecx, [esp + 0xc]
        push ecx
        lea ecx, [eax + 0xc]
        call CModelFileStream::Read
        cmp dword ptr [esp + 8], 1
        jne Lbd6b3
        mov ecx, dword ptr [esi + 0x4c]
        push 4
        lea edx, [esp + 0x28]
        xor edi, edi
        push edx
        add ecx, 0xc
        mov dword ptr [esp + 0x2c], edi
        call CModelFileStream::Read
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [esi + 0x54], eax
        mov eax, dword ptr [esi + 0x4c]
        mov ecx, dword ptr [eax + 0x10]
        add eax, 0xc
        lea edx, [ecx + edx - 4]
        mov ecx, dword ptr [eax + 8]
        cmp edx, ecx
        jae Lbd663
        mov dword ptr [eax + 4], edx
        jmp Lbd66a
    Lbd663:
        mov dword ptr [eax + 4], ecx
        mov byte ptr [eax + 0xc], 1
    Lbd66a:
        mov eax, dword ptr [esi + 0x54]
        cmp eax, edi
        jle Lbd6d5
        cmp eax, 0x100
        jge Lbd6d5
        cmp eax, edi
        jle Lbd6b3
        _emit 0x8d
        _emit 0x64
        _emit 0x24
        _emit 0x00 // lea esp, [esp]
    Lbd680:
        mov ecx, dword ptr [esi + 0x4c]
        push 0xc
        lea eax, [esp + 0x18]
        push eax
        add ecx, 0xc
        call CModelFileStream::Read
        cmp dword ptr [esp + 0x14], 7
        jne Lbd6ab
        mov ecx, dword ptr [esi + 0x4c]
        add ecx, 0xc
        push ecx
        mov ecx, esi
        call CModelGeometry::ReadMaterial
        test al, al
        je Lbd6bd
    Lbd6ab:
        mov eax, dword ptr [esi + 0x54]
        inc edi
        cmp edi, eax
        jl Lbd680
    Lbd6b3:
        pop edi
        mov al, 1
        pop esi
        add esp, 0x18
        ret 4
    Lbd6bd:
        mov eax, dword ptr [esi + 2]
        test eax, eax
    Lbd6c2:
        jne Lbd6cb
        mov dword ptr [esi + 2], 0xabe9
    Lbd6cb:
        pop edi
        xor al, al
        pop esi
        add esp, 0x18
        ret 4
    Lbd6d5:
        cmp dword ptr [esi + 2], edi
        jmp Lbd6c2
    Lbd6da:
        mov eax, dword ptr [esi + 2]
        test eax, eax
        jne Lbd6e8
        mov dword ptr [esi + 2], 0xabf3
    Lbd6e8:
        xor al, al
        pop esi
        add esp, 0x18
        ret 4
    }
    // clang-format on
}
#else
// 0x000bd5f0
bool CModelGeometry::ReadMaterials(CModelFileStream* input)
{
    material = ReadChunk(input);
    if (material->type == 8)
    {
        DWORD header[3], child[3];
        material->stream.Read(header, 12);
        if (header[0] == 1)
        {
            DWORD count = 0;
            material->stream.Read(&count, 4);
            materialCount = (int)count;
            material->stream.Skip(header[1] - 4);
            if (materialCount <= 0 || materialCount >= 256)
            {
                if (!error)
                    error = 0xabe9;
                return false;
            }
            for (int i = 0; i < materialCount; ++i)
            {
                material->stream.Read(child, 12);
                if (child[0] == 7 && !ReadMaterial(&material->stream))
                {
                    if (!error)
                        error = 0xabe9;
                    return false;
                }
            }
        }
        return true;
    }
    if (!error)
        error = 0xabf3;
    return false;
}
#endif

// 0x000bc760
bool CModelGeometry::ReadSkin(CModelFileStream* input)
{
    if (vertexCount <= 0)
        return false;
    BYTE boneCount = 0;
    input->Read(&boneCount, 1);
    skin.boneCount = boneCount;
    BYTE usedBoneCount = 0;
    input->Read(&usedBoneCount, 1);
    skin.usedBoneCount = usedBoneCount;
    BYTE maxWeights = 0;
    input->Read(&maxWeights, 1);
    skin.maxWeights = maxWeights;
    BYTE unknown3 = 0;
    input->Read(&unknown3, 1);
    skin.unknown3 = unknown3;
    if (skin.boneCount >= 64 || skin.usedBoneCount > skin.boneCount)
        return false;
    skin.usedBones = calloc(skin.usedBoneCount, 1);
    input->Read(skin.usedBones, skin.usedBoneCount);
    skin.indices = calloc(vertexCount, 4);
    input->Read(skin.indices, (DWORD)vertexCount * 4);
    skin.weights = calloc(vertexCount, 16);
    input->Read(skin.weights, (DWORD)vertexCount * 16);
    skin.matrices = calloc(skin.boneCount, 64);
    input->Read(skin.matrices, (DWORD)skin.boneCount * 64);
    DWORD word = 0;
    input->Read(&word, 4);
    skin.unknown14 = word;
    word = 0;
    input->Read(&word, 4);
    skin.unknown18 = word;
    word = 0;
    input->Read(&word, 4);
    skin.unknown1c = word;
    if (skin.unknown14 > 0 || skin.unknown18 > 0 || skin.unknown1c > 0)
        return false;
    return true;
}

// 0x000bce70
bool CModelGeometry::ReadExtensions(CModelFileStream* input)
{
    extension = ReadChunk(input);
    if (extension->type == 3)
    {
        while (extension->stream.Remaining() > 12)
        {
            DWORD header[3];
            extension->stream.Read(header, 12);
            if (header[0] == 0x50e)
            {
                unknown60 = 1;
                DWORD value = 0;
                extension->stream.Read(&value, 4);
                unknown61 = value;
                value = 0;
                extension->stream.Read(&value, 4);
                unknown65 = value;
                value = 0;
                extension->stream.Read(&value, 4);
                unknown69 = value;
                if (unknown65 >= 100000)
                {
                    if (!error)
                        error = 0xabe5;
                    return false;
                }
                for (DWORD i = 0; i < unknown65; ++i)
                {
                    BYTE* mesh = (BYTE*)calloc(1, 12);
                    value = 0;
                    extension->stream.Read(&value, 4);
                    *(DWORD*)mesh = value;
                    value = 0;
                    extension->stream.Read(&value, 4);
                    *(DWORD*)(mesh + 4) = value;
                    void* indices = calloc(*(DWORD*)mesh, 4);
                    *(void**)(mesh + 8) = indices;
                    extension->stream.Read(indices, *(DWORD*)mesh * 4);
                    meshes.Insert(mesh);
                }
            }
            else if (header[0] == 0x253f2fd)
            {
                extension->stream.Skip(header[1]);
            }
            else if (header[0] == 0x253f2f9)
            {
                if (((header[1] - 4) >> 2) == (DWORD)vertexCount)
                {
                    unknown1b = 1;
                    extension->stream.Skip(4);
                    unknown20 = calloc(vertexCount, 4);
                    if (!unknown20 || extension->stream.Remaining() < (DWORD)vertexCount * 4)
                    {
                        if (!error)
                            error = 0xabe1;
                        detail = 0x253f2f9;
                        return false;
                    }
                    extension->stream.Read(unknown20, (DWORD)vertexCount * 4);
                }
            }
            else if (header[0] == 0x116)
            {
                DWORD previous = extension->stream.position;
                if (!ReadSkin(&extension->stream) || header[1] != extension->stream.position - previous)
                {
                    if (!error)
                        error = 0xabe7;
                    detail = 0x116;
                    return false;
                }
            }
            else if (header[0] == 0x105)
            {
                extension->stream.Skip(header[1]);
            }
            else if (header[0] == 0x253f2f8)
            {
                extension->stream.Skip(header[1]);
            }
            else
            {
                if (!error)
                    error = 0xabe2;
                detail = header[0];
                return false;
            }
        }
        return true;
    }
    if (!error)
        error = 0xabf2;
    detail = 0;
    return false;
}

// 0x000bd700
bool CModelGeometry::Read(CModelFileStream* input, WORD version)
{
    DWORD flagsValue = 0;
    input->Read(&flagsValue, 2);
    flags = (WORD)flagsValue;
    DWORD value = 0;
    input->Read(&value, 2);
    textureSets = (WORD)value;
    value = 0;
    input->Read(&value, 4);
    triangleCount = (int)value;
    value = 0;
    input->Read(&value, 4);
    vertexCount = (int)value;
    value = 0;
    input->Read(&value, 4);
    morphCount = (int)value;
    if ((WORD)((version >> 6) + 0x300) < 0x340)
    {
        input->ReadDword();
        input->ReadDword();
        input->ReadDword();
    }
    if (input->ended)
    {
        if (!error)
            error = 0xabe1;
        return false;
    }
    if (triangleCount < 0 || triangleCount > 100000)
    {
        if (!error)
            error = 0xabe5;
        return false;
    }
    if (vertexCount < 0 || vertexCount > 200000)
    {
        if (!error)
            error = 0xabe4;
        return false;
    }
    if (flags & 8)
    {
        hasColors = 1;
        colors = calloc(vertexCount, 4);
        if (!colors || input->Remaining() < (DWORD)vertexCount * 4)
        {
            if (!error)
                error = 0xabe1;
            return false;
        }
        input->Read(colors, (DWORD)vertexCount * 4);
    }
    if (flags & 0x84)
    {
        uv = calloc(vertexCount, 8);
        if (!uv || input->Remaining() < (DWORD)vertexCount * 8)
        {
            if (!error)
                error = 0xabe1;
            return false;
        }
        input->Read(uv, (DWORD)vertexCount * 8);
    }
    triangles = calloc(triangleCount, 8);
    if (!triangles || input->Remaining() < (DWORD)triangleCount * 8)
    {
        if (!error)
            error = 0xabe1;
        return false;
    }
    input->Read(triangles, (DWORD)triangleCount * 8);
    if (input->ended)
    {
        if (!error)
            error = 0xabe1;
        return false;
    }
    input->Read(sphere, 16);
    hasVertices = input->ReadDword();
    hasNormals = input->ReadDword();
    if (hasVertices)
    {
        vertices = calloc(vertexCount, 12);
        if (!vertices || input->Remaining() < (DWORD)vertexCount * 12)
        {
            if (!error)
                error = 0xabe1;
            return false;
        }
        input->Read(vertices, (DWORD)vertexCount * 12);
    }
    if (flags & 0x10)
    {
        normals = calloc(vertexCount, 12);
        if (!normals || input->Remaining() < (DWORD)vertexCount * 12)
        {
            if (!error)
                error = 0xabe1;
            return false;
        }
        input->Read(normals, (DWORD)vertexCount * 12);
    }
    if (!ReadMaterials(input))
    {
        if (!error)
            error = 0xabea;
        return false;
    }
    if (!ReadExtensions(input))
    {
        if (!error)
            error = 0xabeb;
        return false;
    }
    return true;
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

// 0x000bb070
WORD CModelFileStream::ReadWord()
{
    WORD value = 0;
    Read(&value, 2);
    return value;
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

// 0x000bb5a0
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename)
{
    CModelFileStream output;
    output.Write(chunk, 12);
    output.Write(chunk->stream.data, chunk->stream.length);
    return output.SaveFile(filename);
}

// 0x000bcbc0
bool CModelGeometry::CopySecondaryColors(const CModelGeometry* other)
{
    if (!other->hasColors)
        return false;
    if (unknown20)
    {
        free(unknown20);
        unknown20 = 0;
    }
    unknown20 = calloc(vertexCount, 4);
    memcpy(unknown20, colors, (DWORD)vertexCount * 4);
    int count = other->vertexCount;
    if (count > vertexCount)
        count = vertexCount;
    memcpy(unknown20, other->colors, (DWORD)count * 4);
    unknown1b = 1;
    modified = 1;
    return true;
}

// 0x000bc900
CModelFileChunk* CModelGeometry::BuildStructure()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    chunk->type = 1;
    chunk->stream.WriteWord(flags);
    chunk->stream.WriteWord(textureSets);
    chunk->stream.WriteDword((DWORD)triangleCount);
    chunk->stream.WriteDword((DWORD)vertexCount);
    chunk->stream.WriteDword((DWORD)morphCount);
    if ((flags & 8) && hasColors)
        chunk->stream.Write(colors, (DWORD)vertexCount * 4);
    if (flags & 0x84)
        chunk->stream.Write(uv, (DWORD)vertexCount * 8);
    chunk->stream.Write(triangles, (DWORD)triangleCount * 8);
    chunk->stream.Write(sphere, 16);
    chunk->stream.WriteDword(hasVertices);
    chunk->stream.WriteDword(hasNormals);
    if (hasVertices && vertices)
        chunk->stream.Write(vertices, (DWORD)vertexCount * 12);
    if ((flags & 0x10) && normals)
        chunk->stream.Write(normals, (DWORD)vertexCount * 12);
    chunk->length = chunk->stream.length;
    return chunk;
}

// 0x000bca90
bool CModelGeometry::RemoveExtension(DWORD type)
{
    CModelFileChunk* replacement = new CModelFileChunk;
    replacement->type = 3;
    extension->stream.Reset();
    while (extension->stream.Remaining() >= 12)
    {
        DWORD header[3];
        extension->stream.Read(header, 12);
        if (header[0] != type)
        {
            replacement->stream.Write(header, 12);
            replacement->stream.Write(extension->stream.Current(), header[1]);
        }
        extension->stream.Skip(header[1]);
    }
    replacement->length = replacement->stream.length;
    if (extension)
    {
        delete extension;
        extension = 0;
    }
    extension = replacement;
    return true;
}

// 0x000bcc40
CModelFileChunk* CModelGeometry::BuildChunk()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    CModelFileChunk* structure = BuildStructure();
    chunk->type = 0xf;
    AppendChunk(chunk, structure);
    if (structure)
        delete structure;
    AppendChunk(chunk, material);
    if (unknown20)
    {
        CModelFileChunk* secondary = new CModelFileChunk;
        secondary->type = 0x253f2f9;
        secondary->stream.WriteDword(0x37505050);
        secondary->stream.Write(unknown20, (DWORD)vertexCount * 4);
        secondary->length = secondary->stream.length;
        RemoveExtension(0x253f2f9);
        AppendChunk(extension, secondary);
        delete secondary;
    }
    AppendChunk(chunk, extension);
    return chunk;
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

extern "C" __int64 __cdecl _ftol2();
// 0x000b95d0
DWORD CModelCollisionFile::SetInitialHeaderSize()
{
    *(DWORD*)(nativeState + 4) = 0x74;
    return 1;
}

// 0x000b95e0
DWORD CModelCollisionFile::CalculateGeometryBounds(const CModelGeometry* geometry, float* minimum, float* maximum)
{
    minimum[0] = 100000.0f;
    minimum[1] = 100000.0f;
    minimum[2] = 100000.0f;
    maximum[0] = -100000.0f;
    maximum[1] = -100000.0f;
    maximum[2] = -100000.0f;
    if (!geometry->vertices)
        return 0;
    for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
    {
        if (((float*)geometry->vertices)[i * 3] < minimum[0])
            minimum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] < minimum[1])
            minimum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] < minimum[2])
            minimum[2] = ((float*)geometry->vertices)[i * 3 + 2];
        if (((float*)geometry->vertices)[i * 3] > maximum[0])
            maximum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] > maximum[1])
            maximum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] > maximum[2])
            maximum[2] = ((float*)geometry->vertices)[i * 3 + 2];
    }
    return 1;
}

// 0x000b96e0
DWORD CModelCollisionFile::SetGeometryBounds(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    return 1;
}

// 0x000ba190
DWORD CModelCollisionFile::AddSphere(ModelCollisionSphere* sphere)
{
    return ((CModelCollisionSphereArray*)(nativeState + 0x80))->Insert(sphere);
}

// 0x000ba1a0
DWORD CModelCollisionFile::AddBox(ModelCollisionBox* box)
{
    return ((CModelCollisionBoxArray*)(nativeState + 0x78))->Insert(box);
}

// 0x000ba240
DWORD CModelCollisionFile::BuildBoxFromGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    ModelCollisionBox* box = (ModelCollisionBox*)calloc(1, 28);
    memcpy(box->bounds.minimum, nativeState + 0x20, 12);
    memcpy(box->bounds.maximum, nativeState + 0x2c, 12);
    box->data[3] = box->data[2] = 255;
    box->data[0] = 0;
    AddBox(box);
    return 1;
}

// 0x000b9710
DWORD CModelCollisionFile::BuildGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    if (geometry->hasVertices)
    {
        if (*(void**)(nativeState + 0x88))
        {
            free(*(void**)(nativeState + 0x88));
            *(void**)(nativeState + 0x88) = 0;
        }
        *(void**)(nativeState + 0x88) = calloc(geometry->triangleCount, 8);
        *(DWORD*)(nativeState + 0x8c) = geometry->triangleCount;
        for (DWORD i = 0; i != (DWORD)geometry->triangleCount; ++i)
        {
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[0] = ((WORD*)geometry->triangles)[i * 4 + 3];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[1] = ((WORD*)geometry->triangles)[i * 4];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[2] = ((WORD*)geometry->triangles)[i * 4 + 1];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].surface = 0;
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].lighting = 255;
        }
        if (*(void**)(nativeState + 0x90))
        {
            free(*(void**)(nativeState + 0x90));
            *(void**)(nativeState + 0x90) = 0;
        }
        *(void**)(nativeState + 0x90) = calloc(geometry->vertexCount, 6);
        *(DWORD*)(nativeState + 0x94) = geometry->vertexCount;
        for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
        {
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[0] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 0] * g_modelCollisionVertexScale);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[1] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 1] * g_modelCollisionVertexScale);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[2] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 2] * g_modelCollisionVertexScale);
        }
        return 1;
    }
    return 0;
}

// 0x000b98a0
bool CModelCollisionFile::ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds)
{
    float point[3];
    point[0] = vertex->values[0] * g_modelCollisionVertexInvScale;
    point[1] = vertex->values[1] * g_modelCollisionVertexInvScale;
    point[2] = vertex->values[2] * g_modelCollisionVertexInvScale;
    if (point[0] >= bounds->minimum[0] && point[0] <= bounds->maximum[0] && point[1] >= bounds->minimum[1] && point[1] <= bounds->maximum[1] && point[2] >= bounds->minimum[2] &&
        point[2] <= bounds->maximum[2])
        return true;
    return false;
}

// 0x000b9950
bool CModelCollisionFile::TriangleHasVertexInBounds(const ModelCollisionTriangle* triangle, const ModelCollisionBounds* bounds)
{
    ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(nativeState + 0x90);
    if (ContainsVertex(vertices + triangle->vertices[0], bounds) || ContainsVertex(vertices + triangle->vertices[1], bounds) ||
        ContainsVertex(vertices + triangle->vertices[2], bounds))
        return true;
    return false;
}

// 0x000b99c0
void CModelCollisionFile::MinVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] < target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] < target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] < target->values[2])
        target->values[2] = value->values[2];
}

// 0x000b9a00
void CModelCollisionFile::MaxVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] > target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] > target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] > target->values[2])
        target->values[2] = value->values[2];
}

// 0x000b9a40
void* CModelCollisionBoxArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// 0x000b9a60
DWORD CModelCollisionBoxArray::GetCount()
{
    return count;
}

// 0x000b9b70
bool CModelCollisionBoxArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    void** resized = (void**)realloc(items, size * 4);
    if (!resized)
        return false;
    items = resized;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

// 0x000ba040
DWORD CModelCollisionBoxArray::Insert(void* value)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        void** entries = items;
        void** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = value;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = value;
    return previous;
}

// 0x000b9a70
void* CModelCollisionSphereArray::Get(DWORD index)
{
    if (index >= count)
        return 0;
    return items[index];
}

// 0x000b9a90
DWORD CModelCollisionSphereArray::GetCount()
{
    return count;
}

// 0x000b9be0
bool CModelCollisionSphereArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    void** resized = (void**)realloc(items, size * 4);
    if (!resized)
        return false;
    items = resized;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

// 0x000ba0a0
DWORD CModelCollisionSphereArray::Insert(void* value)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        void** entries = items;
        void** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = value;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = value;
    return previous;
}

// 0x000ba750
CModelCollisionNode::~CModelCollisionNode()
{
    delete left;
    delete right;
}

// 0x000b9d10
void CModelCollisionNode::CountLeaves(DWORD* count)
{
    if (left)
    {
        left->CountLeaves(count);
        right->CountLeaves(count);
        return;
    }
    if (triangles.size() > 0)
        ++*count;
}

// 0x000ba320
void CModelCollisionNode::WriteLeaves(CModelCollisionFile* file)
{
    if (left)
    {
        left->WriteLeaves(file);
        right->WriteLeaves(file);
    }
    else if (triangles.size() > 0)
    {
        ModelCollisionFaceGroup** groups = (ModelCollisionFaceGroup**)(file->nativeState + 0x98);
        DWORD* groupCount = (DWORD*)(file->nativeState + 0x9c);
        DWORD* triangleCount = (DWORD*)(file->nativeState + 0x8c);
        (*groups)[*groupCount].first = (WORD)*triangleCount;
        (*groups)[*groupCount].last = (WORD)(*triangleCount + triangles.size() - 1);
        ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(file->nativeState + 0x90);
        ModelCollisionVertex minimum = vertices[triangles[0].vertices[0]];
        ModelCollisionVertex maximum = vertices[triangles[0].vertices[0]];
        for (DWORD i = 0; i < triangles.size(); i++)
        {
            (*(ModelCollisionTriangle**)(file->nativeState + 0x88))[*triangleCount + i] = triangles[i];
            vertices = *(ModelCollisionVertex**)(file->nativeState + 0x90);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[0]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[1]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[2]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[0]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[1]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[2]]);
        }
        (*groups)[*groupCount].bounds.minimum[0] = minimum.values[0] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.minimum[1] = minimum.values[1] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.minimum[2] = minimum.values[2] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[0] = maximum.values[0] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[1] = maximum.values[1] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[2] = maximum.values[2] * g_modelCollisionVertexInvScale;
        ++*groupCount;
        *triangleCount += triangles.size();
    }
}

// 0x000babf0
void CModelCollisionNode::Split(CModelCollisionFile* file)
{
    left = new CModelCollisionNode;
    right = new CModelCollisionNode;
    memcpy(left->bounds.minimum, bounds.minimum, 12);
    memcpy(left->bounds.maximum, bounds.maximum, 12);
    memcpy(right->bounds.minimum, bounds.minimum, 12);
    memcpy(right->bounds.maximum, bounds.maximum, 12);
    float size[3];
    size[0] = bounds.maximum[0] - bounds.minimum[0];
    size[1] = bounds.maximum[1] - bounds.minimum[1];
    size[2] = bounds.maximum[2] - bounds.minimum[2];
    if (size[0] > size[1] && size[0] > size[2])
    {
        left->bounds.maximum[0] = bounds.minimum[0] + size[0] * 0.5f;
        right->bounds.minimum[0] = bounds.minimum[0] + size[0] * 0.5f;
    }
    else if (size[1] > size[2])
    {
        left->bounds.maximum[1] = bounds.minimum[1] + size[1] * 0.5f;
        right->bounds.minimum[1] = bounds.minimum[1] + size[1] * 0.5f;
    }
    else
    {
        left->bounds.maximum[2] = bounds.minimum[2] + size[2] * 0.5f;
        right->bounds.minimum[2] = bounds.minimum[2] + size[2] * 0.5f;
    }
    for (DWORD i = 0; i < triangles.size(); ++i)
    {
        if (file->TriangleHasVertexInBounds(&triangles[i], &left->bounds))
            left->triangles.push_back(triangles[i]);
        else
            right->triangles.push_back(triangles[i]);
    }
    // frees the storage too, leaving an empty vector
    triangles.~ModelCollisionTriangleVector();
    if (left->triangles.size() > 80)
        left->Split(file);
    if (right->triangles.size() > 80)
        right->Split(file);
}

// 0x000baec0
DWORD CModelCollisionFile::BuildFaceGroups()
{
    CModelCollisionNode root;
    for (DWORD i = 0; i < *(DWORD*)(nativeState + 0x8c); ++i)
        root.triangles.push_back((*(ModelCollisionTriangle**)(nativeState + 0x88))[i]);
    memcpy(&root.bounds.maximum, nativeState + 0x2c, 12);
    memcpy(&root.bounds.minimum, nativeState + 0x20, 12);
    root.Split(this);
    DWORD count = 0;
    if (root.left)
    {
        root.left->CountLeaves(&count);
        root.right->CountLeaves(&count);
    }
    else if (root.triangles.size() > 0)
        count = 1;
    *(void**)(nativeState + 0x98) = calloc(count, 28);
    *(DWORD*)(nativeState + 0x9c) = 0;
    *(DWORD*)(nativeState + 0x8c) = 0;
    root.WriteLeaves(this);
    return count;
}

// 0x000b9d50
DWORD CModelCollisionFile::SaveFile(const char* filename, const char* modelName)
{
    CModelFileStream output;
    strncpy((char*)nativeState + 8, modelName, 20);
    SetInitialHeaderSize();
    output.Write(nativeState, 0x78);
    CModelArray<void*>* spheres = (CModelArray<void*>*)(nativeState + 0x80);
    CModelArray<void*>* boxes = (CModelArray<void*>*)(nativeState + 0x78);
    DWORD total = spheres->GetCount();
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(nativeState + 0x48) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (spheres->Get(i))
                output.Write(spheres->Get(i), 20);
        *(DWORD*)(nativeState + 4) += output.position - offset - 4;
        *(DWORD*)(nativeState + 0x54) = offset;
    }
    total = boxes->GetCount();
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(nativeState + 0x4a) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (boxes->Get(i))
                output.Write(boxes->Get(i), 28);
        *(DWORD*)(nativeState + 4) += output.position - offset - 4;
        *(DWORD*)(nativeState + 0x58) = offset;
    }
    if (*(DWORD*)(nativeState + 0x9c))
    {
        DWORD offset = output.position;
        *(DWORD*)(nativeState + 0x50) |= 8;
        output.Write(*(void**)(nativeState + 0x98), *(DWORD*)(nativeState + 0x9c) * 28);
        *(DWORD*)(nativeState + 4) += output.position - offset;
        DWORD count = *(DWORD*)(nativeState + 0x9c);
        output.Write(&count, 4);
        *(DWORD*)(nativeState + 4) += 4;
    }
    if (*(DWORD*)(nativeState + 0x8c))
    {
        DWORD offset = output.position - 4;
        DWORD count = *(DWORD*)(nativeState + 0x8c);
        *(WORD*)(nativeState + 0x4c) = (WORD)count;
        output.Write(*(void**)(nativeState + 0x88), count * 8);
        *(DWORD*)(nativeState + 4) += output.position - offset - 4;
        *(DWORD*)(nativeState + 0x64) = offset;
    }
    if (*(DWORD*)(nativeState + 0x94))
    {
        DWORD offset = output.position - 4;
        output.Write(*(void**)(nativeState + 0x90), *(DWORD*)(nativeState + 0x94) * 6);
        *(DWORD*)(nativeState + 4) += output.position - offset - 4;
        *(DWORD*)(nativeState + 0x60) = offset;
    }
    output.position = 0;
    output.ended = 0;
    output.Write(nativeState, 0x78);
    output.SaveFile(filename);
    return 1;
}

// 0x000b6610
void GameParseStreamData(const void* data, DWORD length, void* destination)
{
    CModelFileStream* reader = new CModelFileStream((BYTE*)data, length);
    DWORD selected = 0;
    DWORD count = reader->ReadDword();
    if (count == 0 || count > 128)
    {
        delete reader;
        return;
    }
    for (DWORD i = count; i != 0; i--)
    {
        if (reader->HasEnded())
            break;
        BYTE position[12];
        reader->Read(position, 12);
        DWORD type = reader->ReadDword();
        DWORD size = reader->ReadDword();
        if (type == 0)
        {
            if (size == 80 || size == 76)
                ++selected;
        }
        else if (type == 10 && size == 40)
            ++selected;
        reader->Skip(size);
    }
    if (!selected)
        return; // native leaks the reader on this path
    BYTE* result = (BYTE*)calloc(1, selected * 64 + 4);
    *(DWORD*)result = selected;
    DWORD written = 0;
    reader->Reset();
    reader->ReadDword();
    do
    {
        if (reader->HasEnded())
            break;
        BYTE position[12];
        reader->Read(position, 12);
        DWORD type = reader->ReadDword();
        DWORD size = reader->ReadDword();
        if (type == 0 && (size == 80 || size == 76))
        {
            BYTE effect[56];
            memset(effect, 0, sizeof(effect));
            memcpy(effect, position, 12);
            *(DWORD*)(effect + 12) = type;
            *(DWORD*)(effect + 16) = reader->ReadDword(); // color
            *(float*)(effect + 20) = reader->ReadFloat();
            *(float*)(effect + 24) = reader->ReadFloat();
            *(float*)(effect + 28) = reader->ReadFloat();
            *(float*)(effect + 32) = reader->ReadFloat();
            effect[38] = reader->ReadByte();
            effect[39] = reader->ReadByte();
            effect[40] = reader->ReadByte();
            effect[41] = reader->ReadByte();
            BYTE low = reader->ReadByte();
            char first[65], second[65];
            memset(first, 0, sizeof(first));
            memset(second, 0, sizeof(second));
            reader->Read(first, 24);
            reader->Read(second, 24);
            effect[42] = reader->ReadByte();
            BYTE high = reader->ReadByte();
            *(WORD*)(effect + 36) = (high << 8) + low;
            if (size == 80)
            {
                effect[43] = reader->ReadByte();
                effect[44] = reader->ReadByte();
                effect[45] = reader->ReadByte();
                reader->ReadByte();
            }
            else
            {
                effect[43] = 0;
                effect[44] = 0;
                effect[45] = 100;
            }
            reader->ReadByte();
            if (strlen(first))
                *(void**)(effect + 48) = GameLoadDictionaryTexture("particle", first);
            if (strlen(second))
                *(void**)(effect + 52) = GameLoadDictionaryTexture("particle", second);
            memcpy(result + 4 + written * 64, effect, 56);
            ++written;
        }
        else if (type == 10 && size == 40)
        {
            BYTE effect[53];
            memset(effect, 0, sizeof(effect));
            memcpy(effect, position, 12);
            *(DWORD*)(effect + 12) = 10;
            reader->Read(effect + 16, 12);
            reader->Read(effect + 28, 12);
            reader->Read(effect + 40, 12);
            effect[52] = (BYTE)reader->ReadDword();
            memcpy(result + 4 + written * 64, effect, 53);
            ++written;
        }
        else
            reader->Skip(size);
    }
    while (written != selected);
    if (written > 0)
    {
        *(DWORD*)result = written;
        *(void**)((BYTE*)destination + 0x78) = result;
    }
    else
        free(result);
    delete reader;
}

// 0x000c50d0
int __stdcall CustomModelLzmaDecode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD* sourceLength, const BYTE* properties, DWORD propertySize)
{
    ELzmaStatus status;
    return LzmaDecode(destination, (SizeT*)destinationLength, source, (SizeT*)sourceLength, properties, propertySize, LZMA_FINISH_ANY, &status, &g_Alloc);
}
