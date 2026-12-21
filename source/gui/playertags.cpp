#include "gui/playertags.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/aimstuff.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatbubble.h"
#include "gui/deathwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "render/fontrender.h"

#include <new>
#include <stdio.h>
#include <string.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#undef g_playerTagOuterLeft
extern const float g_playerTagOuterLeft;
#undef g_quaternionMatrixOne
extern const float g_quaternionMatrixOne;
#endif
// 0x00140878
PlayerTagVertex g_playerTagVertices[12] = {{0, 0, 0, 1, 0xff000000}, {0, 25, 0, 1, 0xff000000}, {100, 25, 0, 1, 0xff000000}, {100, 0, 0, 1, 0xff000000},
                                           {2, 2, 0, 1, 0xff4b0b14}, {2, 18, 0, 1, 0xff4b0b14}, {96, 18, 0, 1, 0xff4b0b14},  {96, 2, 0, 1, 0xff4b0b14},
                                           {2, 2, 0, 1, 0xffb92228}, {2, 18, 0, 1, 0xffb92228}, {96, 18, 0, 1, 0xffb92228},  {96, 2, 0, 1, 0xffb92228}};
extern const float g_playerTagOuterLeft;
#if !defined(MATCHING)
// 0x0011797c
const float g_playerTagArmourOffset = 8.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagArmourOffset@@3MB=__real@41000000")
#define g_playerTagArmourOffset (8.0f)
#endif
#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_playerTagArmourOffsetAsm@@3MB=__real@41000000")
extern const float g_playerTagArmourOffsetAsm;
#else
#define g_playerTagArmourOffsetAsm g_playerTagArmourOffset
#endif
extern const char g_playerTagStatusFront[];
// 0x00118388
#if !defined(MATCHING)
const char g_playerTagStatusBack[2] = "C";
#else
// the asm takes the pooled literal by address
#pragma comment(linker, "/alternatename:?g_playerTagStatusBack@@3QBDB=??_C@_01GFHCPBMG@C?$AA@")
#endif
#if !defined(MATCHING)
// 0x0011c670
const float g_playerTagDistanceHeight = 0.0475f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagDistanceHeight@@3MB=__real@3d428f5c")
static const float g_playerTagDistanceHeight_value = 0.0475f;
#define g_playerTagDistanceHeight g_playerTagDistanceHeight_value
#endif
#if !defined(MATCHING)
// 0x0011c674
const float g_playerTagFillScale = 0.38461539149284363f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagFillScale@@3MB=__real@3ec4ec4f")
static const float g_playerTagFillScale_value = 0.38461539149284363f;
#define g_playerTagFillScale g_playerTagFillScale_value
#endif
#if !defined(MATCHING)
// 0x0011c678
const float g_playerTagInnerBottom = 23.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagInnerBottom@@3MB=__real@41b80000")
static const float g_playerTagInnerBottom_value = 23.0f;
#define g_playerTagInnerBottom g_playerTagInnerBottom_value
#endif
#if !defined(MATCHING)
// 0x0011c67c
const float g_playerTagHalfWidth = 19.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagHalfWidth@@3MB=__real@41980000")
static const float g_playerTagHalfWidth_value = 19.0f;
#define g_playerTagHalfWidth g_playerTagHalfWidth_value
#endif
#if !defined(MATCHING)
// 0x0011c680
const float g_playerTagOuterRight = 21.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterRight@@3MB=__real@41a80000")
static const float g_playerTagOuterRight_value = 21.0f;
#define g_playerTagOuterRight g_playerTagOuterRight_value
#endif
#if !defined(MATCHING)
// 0x0011c684
const float g_playerTagOuterBottom = 24.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterBottom@@3MB=__real@41c00000")
static const float g_playerTagOuterBottom_value = 24.0f;
#define g_playerTagOuterBottom g_playerTagOuterBottom_value
#endif
#if !defined(MATCHING)
// 0x0011c688
const float g_playerTagOuterTop = 18.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterTop@@3MB=__real@41900000")
static const float g_playerTagOuterTop_value = 18.0f;
#define g_playerTagOuterTop g_playerTagOuterTop_value
#endif

// 0x0006c730
CPlayerTags::CPlayerTags(IDirect3DDevice9* value)
{
    device = value;
    state = 0;
    sprite = 0;
    D3DXCreateSprite(device, &sprite);
}

// 0x0006c760
CPlayerTags::~CPlayerTags()
{
    if (state)
        state->Release();
    // Original uses scalar delete storage release, not COM Release.
    if (sprite)
    {
        ::operator delete(sprite);
        sprite = 0;
    }
}

// 0x0006c790
void CPlayerTags::EndHealthBar()
{
    if (sprite)
        sprite->End();
    if (state)
        state->Apply();
}

// 0x0006c7c0
void CPlayerTags::BeginLabel()
{
    if (sprite)
        sprite->Begin(0x10);
}

// 0x0006c7d0
void CPlayerTags::EndLabel()
{
    if (sprite)
        sprite->End();
}

#if defined(MATCHING)
extern "C" __int64 __cdecl _ftol2();
#ifndef STUB_real_3e4ccccd
#define STUB_real_3e4ccccd
#pragma comment(linker, "/alternatename:_real_3e4ccccd=__real@3e4ccccd")
extern "C" const float real_3e4ccccd;
#endif
// 0x0006c7e0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPlayerTags::DrawLabel(const CVector* position, const char* text, DWORD color, float distance, BYTE drawStatus, int status)
{
    // clang-format off
    __asm {
        sub esp, 0x9c
        mov eax, dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xac]
        mov edx, dword ptr [eax]
        fmul dword ptr [g_playerTagDistanceHeight]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        push ebx
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [ecx]
        push ebp
        fadd dword ptr [esp + 0x30]
        push esi
        mov dword ptr [esp + 0x30], edx
        fadd dword ptr [real_3e4ccccd]
        push edi
        lea edx, [esp + 0x94]
        push edx
        fstp dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [eax]
        push eax
        call dword ptr [ecx + 0xc0]
        lea eax, [esp + 0x54]
        push eax
        push offset g_deviceViewMatrix
        push offset g_deviceProjectionMatrix
        lea ecx, [esp + 0xa0]
        push ecx
        lea edx, [esp + 0x40]
        push edx
        lea eax, [esp + 0x5c]
        push eax
        mov dword ptr [esp + 0xa4], 0
        mov dword ptr [esp + 0xa0], 0
        mov dword ptr [esp + 0x9c], 0
        mov dword ptr [esp + 0x98], 0
        mov dword ptr [esp + 0x90], 0
        mov dword ptr [esp + 0x8c], 0
        mov dword ptr [esp + 0x88], 0
        mov dword ptr [esp + 0x84], 0
        mov dword ptr [esp + 0x7c], 0
        mov dword ptr [esp + 0x78], 0
        mov dword ptr [esp + 0x74], 0
        mov dword ptr [esp + 0x70], 0
        mov dword ptr [esp + 0xa8], 0x3f800000
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x80], 0x3f800000
        mov dword ptr [esp + 0x6c], 0x3f800000
        call D3DXVec3Project
        fld dword ptr [esp + 0x50]
        fcomp dword ptr [g_quaternionMatrixOne]
        fnstsw ax
        test ah, 0x41
        je L6cac6
        fld dword ptr [esp + 0x48]
        call _ftol2
        fld dword ptr [esp + 0x4c]
        mov esi, eax
        mov edi, eax
        mov dword ptr [esp + 0x10], edi
        call _ftol2
        mov ecx, dword ptr [esp + 0xb4]
        push 0
        push ecx
        mov ecx, dword ptr [g_deviceFonts]
        lea edx, [esp + 0x48]
        mov ebp, eax
        push edx
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x24], esi
        mov dword ptr [esp + 0x28], eax
        mov ebx, eax
        call CFonts::GetLittleTextScreenSize
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0xb8]
        cdq
        sub eax, edx
        mov edx, dword ptr [esp + 0x44]
        push 1
        push ecx
        mov ecx, dword ptr [esp + 0x44]
        sar eax, 1
        sub edi, eax
        add esi, eax
        push 0x100
        sub esp, 0x10
        mov eax, 0x11
        sub eax, edx
        mov edx, esp
        mov dword ptr [edx], edi
        add ebp, eax
        mov eax, dword ptr [esp + 0xd0]
        mov dword ptr [edx + 4], ebp
        mov dword ptr [edx + 8], esi
        mov dword ptr [edx + 0xc], ebx
        mov edx, dword ptr [ecx + 8]
        mov ecx, dword ptr [g_deviceFonts]
        push eax
        push edx
        call CFonts::DrawLittleText
        mov al, byte ptr [esp + 0xc0]
        test al, al
        je L6cac6
        mov ecx, dword ptr [g_deviceDeathWindow]
        xor ebx, ebx
        cmp ecx, ebx
        je L6cac6
        cmp dword ptr [ecx + 0x14b], ebx
        jne L6c9dd
        call CDeathWindow::CreateAuxiliaryFonts
        mov ecx, dword ptr [g_deviceDeathWindow]
    L6c9dd:
        mov edi, dword ptr [ecx + 0x14f]
        cmp edi, ebx
        mov esi, dword ptr [ecx + 0x153]
        je L6cac6
        cmp esi, ebx
        je L6cac6
        mov eax, dword ptr [esi]
        push ebx
        push 0x505
        lea ecx, [esp + 0x28]
        push ecx
        push 1
        push offset g_playerTagStatusBack
        push ebx
        push esi
        mov dword ptr [esp + 0x3c], ebx
        mov dword ptr [esp + 0x40], ebx
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        call dword ptr [eax + 0x38]
        mov ecx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x2c]
        sub eax, ecx
        mov ecx, dword ptr [esp + 0x20]
        cdq
        sub eax, edx
        mov edx, dword ptr [esp + 0x14]
        sar eax, 1
        lea eax, [edx + eax + 0x11]
        mov dword ptr [esp + 0x14], eax
        add eax, 2
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esp + 0x28]
        sub eax, ecx
        cdq
        sub eax, edx
        sar eax, 1
        mov ecx, 0xffffffea
        sub ecx, eax
        mov eax, dword ptr [esp + 0x10]
        add eax, ecx
        mov dword ptr [esp + 0x10], eax
        inc eax
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0xc4]
        mov ebp, 2
        cmp eax, ebp
        jne L6cac6
        mov edx, dword ptr [esi]
        push 0xff000000
        push 0x105
        lea eax, [esp + 0x18]
        push eax
        push 1
        push offset g_playerTagStatusBack
        push ebx
        push esi
        call dword ptr [edx + 0x38]
        mov eax, dword ptr [esp + 0x14]
        push 0xffe3e1e3
        push 0x105
        lea edx, [esp + 0x18]
        push edx
        sub eax, ebp
        mov ebp, dword ptr [esp + 0x1c]
        push 1
        push offset g_playerTagStatusFront
        dec ebp
        push ebx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x28], ebp
        mov ecx, dword ptr [edi]
        push edi
        call dword ptr [ecx + 0x38]
    L6cac6:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret 0x18
    }
    // clang-format on
}
#else
// 0x0006c7e0
void CPlayerTags::DrawLabel(const CVector* position, const char* text, DWORD color, float distance, BYTE drawStatus, int status)
{
    CVector point = *position;
    point.z = (distance * g_playerTagDistanceHeight + point.z) + g_chatBubbleHeightLift;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > g_quaternionMatrixOne)
        return;
    int x = (int)projected.x;
    int y = (int)projected.y;
    RECT badge;
    badge.left = x;
    badge.top = y;
    badge.right = x;
    badge.bottom = y;
    RECT rect = badge;
    SIZE size = g_deviceFonts->GetLittleTextScreenSize(text, 0);
    rect.left -= size.cx / 2;
    rect.top += 17 - size.cy;
    rect.right += size.cx / 2;
    g_deviceFonts->DrawLittleText(sprite, text, rect, 0x100, color, TRUE);
    if (!drawStatus)
        return;
    CDeathWindow* window = (CDeathWindow*)g_deviceDeathWindow;
    if (!window)
        return;
    if (!*(DWORD*)(window->nativeState + 0x14b))
    {
        window->CreateAuxiliaryFonts();
        window = (CDeathWindow*)g_deviceDeathWindow;
    }
    ID3DXFont* front = *(ID3DXFont**)(window->nativeState + 0x14f);
    ID3DXFont* back = *(ID3DXFont**)(window->nativeState + 0x153);
    if (!front || !back)
        return;
    RECT bounds = {0, 0, 0, 0};
    back->DrawTextA(0, g_playerTagStatusBack, 1, &bounds, 0x505, 0);
    badge.top += (bounds.bottom - bounds.top) / 2 + 17;
    badge.bottom = badge.top + 2;
    badge.left += -22 - (bounds.right - bounds.left) / 2;
    badge.right = badge.left + 1;
    if (status == 2)
    {
        back->DrawTextA(0, g_playerTagStatusBack, 1, &badge, 0x105, 0xff000000);
        badge.top -= 2;
        badge.left -= 1;
        front->DrawTextA(0, g_playerTagStatusFront, 1, &badge, 0x105, 0xffe3e1e3);
    }
}
#endif

#if defined(MATCHING)
extern "C" __int64 __cdecl _ftol2();
#ifndef STUB_real_3e4ccccd
#define STUB_real_3e4ccccd
#pragma comment(linker, "/alternatename:_real_3e4ccccd=__real@3e4ccccd")
extern "C" const float real_3e4ccccd;
#endif
extern "C" const float real_42c80000;
#pragma comment(linker, "/alternatename:_real_42c80000=__real@42c80000")
// 0x0006cae0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPlayerTags::DrawHealthBar(const CVector* position, float health, float armour, float distance)
{
    // clang-format off
    __asm {
        sub esp, 0x74
        mov eax, dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x84]
        fmul dword ptr [g_playerTagDistanceHeight]
        push esi
        mov esi, ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi]
        fadd dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x18], edx
        lea edx, [esp + 0x20]
        fadd dword ptr [real_3e4ccccd]
        push edx
        mov dword ptr [esp + 0x18], ecx
        push eax
        fstp dword ptr [esp + 0x24]
        mov ecx, dword ptr [eax]
        call dword ptr [ecx + 0xc0]
        lea eax, [esp + 0x38]
        push eax
        push offset g_deviceViewMatrix
        push offset g_deviceProjectionMatrix
        lea ecx, [esp + 0x2c]
        push ecx
        lea edx, [esp + 0x24]
        push edx
        lea eax, [esp + 0x1c]
        push eax
        mov dword ptr [esp + 0x88], 0
        mov dword ptr [esp + 0x84], 0
        mov dword ptr [esp + 0x80], 0
        mov dword ptr [esp + 0x7c], 0
        mov dword ptr [esp + 0x74], 0
        mov dword ptr [esp + 0x70], 0
        mov dword ptr [esp + 0x6c], 0
        mov dword ptr [esp + 0x68], 0
        mov dword ptr [esp + 0x60], 0
        mov dword ptr [esp + 0x5c], 0
        mov dword ptr [esp + 0x58], 0
        mov dword ptr [esp + 0x54], 0
        mov dword ptr [esp + 0x8c], 0x3f800000
        mov dword ptr [esp + 0x78], 0x3f800000
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        call D3DXVec3Project
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [g_quaternionMatrixOne]
        fnstsw ax
        test ah, 0x41
        je L6d089
        fld dword ptr [esp + 0x80]
        fcomp dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah, 5
        jnp L6d089
        fld dword ptr [esp + 8]
        call _ftol2
        mov dword ptr [esp + 4], eax
        fild dword ptr [esp + 4]
        fstp dword ptr [esp + 8]
        fld dword ptr [esp + 0xc]
        call _ftol2
        mov dword ptr [esp + 4], eax
        fild dword ptr [esp + 4]
        mov eax, 0xffb92228
        mov dword ptr [g_playerTagVertices+156], eax
        mov dword ptr [g_playerTagVertices+136], eax
        fstp dword ptr [esp + 0xc]
        mov dword ptr [g_playerTagVertices+116], eax
        fld dword ptr [esp + 8]
        mov dword ptr [g_playerTagVertices+96], eax
        fsub dword ptr [g_playerTagOuterLeft]
        mov eax, 0xff4b0b14
        mov dword ptr [g_playerTagVertices+76], eax
        mov dword ptr [g_playerTagVertices+56], eax
        fst dword ptr [g_playerTagVertices]
        mov dword ptr [g_playerTagVertices+36], eax
        fld dword ptr [esp + 0xc]
        mov dword ptr [g_playerTagVertices+16], eax
        fadd dword ptr [g_playerTagOuterTop]
        fst dword ptr [g_playerTagVertices+4]
        fxch st(1)
        fstp dword ptr [g_playerTagVertices+20]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [g_playerTagOuterBottom]
        fst dword ptr [g_playerTagVertices+24]
        fld dword ptr [esp + 8]
        fadd dword ptr [g_playerTagOuterRight]
        fst dword ptr [g_playerTagVertices+40]
        fxch st(1)
        fstp dword ptr [g_playerTagVertices+44]
        fstp dword ptr [g_playerTagVertices+60]
        fstp dword ptr [g_playerTagVertices+64]
        fld dword ptr [esp + 8]
        fsub dword ptr [g_playerTagHalfWidth]
        fld st(0)
        fst dword ptr [g_playerTagVertices+80]
        fstp dword ptr [g_playerTagVertices]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [g_playerTagHalfWidth]
        fst dword ptr [g_playerTagVertices+84]
        mov ecx, dword ptr [g_playerTagVertices+84]
        fxch st(1)
        mov dword ptr [g_playerTagVertices+4], ecx
        fst dword ptr [g_playerTagVertices+100]
        fstp dword ptr [g_playerTagVertices+20]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [g_playerTagInnerBottom]
        fst dword ptr [g_playerTagVertices+104]
        mov edx, dword ptr [g_playerTagVertices+104]
        fld dword ptr [esp + 8]
        mov dword ptr [g_playerTagVertices+24], edx
        fadd dword ptr [g_playerTagHalfWidth]
        fst dword ptr [g_playerTagVertices+40]
        fxch st(1)
        fstp dword ptr [g_playerTagVertices+124]
        mov eax, dword ptr [g_playerTagVertices+124]
        mov dword ptr [g_playerTagVertices+44], eax
        fstp dword ptr [g_playerTagVertices+60]
        fstp dword ptr [g_playerTagVertices+144]
        mov ecx, dword ptr [g_playerTagVertices+144]
        fld dword ptr [esp + 0x80]
        mov dword ptr [g_playerTagVertices+64], ecx
        fcomp dword ptr [real_42c80000]
        fnstsw ax
        test ah, 0x41
        jne L6cd74
        mov dword ptr [esp + 0x80], 0x42c80000
    L6cd74:
        fld dword ptr [esp + 0x80]
        fmul dword ptr [g_playerTagFillScale]
        fsub dword ptr [g_playerTagHalfWidth]
        fadd dword ptr [esp + 8]
        fst dword ptr [g_playerTagVertices+120]
        fstp dword ptr [g_playerTagVertices+140]
        fld dword ptr [esp + 0x84]
        fcomp dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah, 0x41
        jne L6ce87
        fld dword ptr [g_playerTagVertices+4]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+4]
        fld dword ptr [g_playerTagVertices+84]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+4]
        fld dword ptr [g_playerTagVertices+84]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+84]
        fld dword ptr [g_playerTagVertices+24]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+24]
        fld dword ptr [g_playerTagVertices+104]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+24]
        fld dword ptr [g_playerTagVertices+104]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+104]
        fld dword ptr [g_playerTagVertices+44]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+44]
        fld dword ptr [g_playerTagVertices+124]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+44]
        fld dword ptr [g_playerTagVertices+124]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+124]
        fld dword ptr [g_playerTagVertices+64]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+64]
        fld dword ptr [g_playerTagVertices+144]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+64]
        fld dword ptr [g_playerTagVertices+144]
        fadd dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+144]
    L6ce87:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax]
        push 0x44
        push eax
        call dword ptr [edx + 0x164]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax]
        push 0x14
        push offset g_playerTagVertices
        push 2
        push 6
        push eax
        call dword ptr [ecx + 0x14c]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax]
        push 0x14
        push offset g_playerTagVertices
        push 2
        push 6
        push eax
        call dword ptr [edx + 0x14c]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax]
        push 0x14
        push offset g_playerTagVertices+80
        push 2
        push 6
        push eax
        call dword ptr [ecx + 0x14c]
        fld dword ptr [esp + 0x84]
        fcomp dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah, 0x41
        jne L6d089
        fld dword ptr [g_playerTagVertices+4]
        mov eax, 0xffc8c8c8
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        mov dword ptr [g_playerTagVertices+156], eax
        mov dword ptr [g_playerTagVertices+136], eax
        mov dword ptr [g_playerTagVertices+116], eax
        fstp dword ptr [g_playerTagVertices+4]
        mov dword ptr [g_playerTagVertices+96], eax
        fld dword ptr [g_playerTagVertices+4]
        mov eax, 0xff282828
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        mov dword ptr [g_playerTagVertices+76], eax
        mov dword ptr [g_playerTagVertices+56], eax
        mov dword ptr [g_playerTagVertices+36], eax
        fstp dword ptr [g_playerTagVertices+4]
        mov dword ptr [g_playerTagVertices+16], eax
        fld dword ptr [g_playerTagVertices+84]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+84]
        fld dword ptr [g_playerTagVertices+24]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+24]
        fld dword ptr [g_playerTagVertices+24]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+24]
        fld dword ptr [g_playerTagVertices+104]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+104]
        fld dword ptr [g_playerTagVertices+44]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+44]
        fld dword ptr [g_playerTagVertices+44]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+44]
        fld dword ptr [g_playerTagVertices+124]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+124]
        fld dword ptr [g_playerTagVertices+64]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+64]
        fld dword ptr [g_playerTagVertices+64]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+64]
        fld dword ptr [g_playerTagVertices+144]
        fsub dword ptr [g_playerTagArmourOffsetAsm]
        fstp dword ptr [g_playerTagVertices+144]
        fld dword ptr [esp + 0x84]
        fcomp dword ptr [real_42c80000]
        fnstsw ax
        test ah, 0x41
        jne L6d017
        mov dword ptr [esp + 0x84], 0x42c80000
    L6d017:
        fld dword ptr [esp + 0x84]
        push 0x44
        fmul dword ptr [g_playerTagFillScale]
        fsub dword ptr [g_playerTagHalfWidth]
        fadd dword ptr [esp + 0xc]
        fst dword ptr [g_playerTagVertices+120]
        fstp dword ptr [g_playerTagVertices+140]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax]
        push eax
        call dword ptr [edx + 0x164]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax]
        push 0x14
        push offset g_playerTagVertices
        push 2
        push 6
        push eax
        call dword ptr [ecx + 0x14c]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax]
        push 0x14
        push offset g_playerTagVertices
        push 2
        push 6
        push eax
        call dword ptr [edx + 0x14c]
        mov esi, dword ptr [esi]
        mov eax, dword ptr [esi]
        push 0x14
        push offset g_playerTagVertices+80
        push 2
        push 6
        push esi
        call dword ptr [eax + 0x14c]
    L6d089:
        pop esi
        add esp, 0x74
        ret 0x10
    }
    // clang-format on
}
#else
// 0x0006cae0
void CPlayerTags::DrawHealthBar(const CVector* position, float health, float armour, float distance)
{
    CVector point = *position;
    point.z = (distance * g_playerTagDistanceHeight + point.z) + g_chatBubbleHeightLift;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXVECTOR3 projected;
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > g_quaternionMatrixOne)
        return;
    if (health < g_objectScaleLowerBound)
        return;
    PlayerTagVertex* border = &g_playerTagVertices[0];
    PlayerTagVertex* background = &g_playerTagVertices[4];
    PlayerTagVertex* fill = &g_playerTagVertices[8];
    projected.x = (float)((int)projected.x);
    projected.y = (float)((int)projected.y);
    fill[0].color = fill[1].color = fill[2].color = fill[3].color = 0xffb92228;
    background[0].color = background[1].color = background[2].color = background[3].color = 0xff4b0b14;
    border[0].x = projected.x - g_playerTagOuterLeft;
    border[0].y = projected.y + g_playerTagOuterTop;
    border[1].x = projected.x - g_playerTagOuterLeft;
    border[1].y = projected.y + g_playerTagOuterBottom;
    border[2].x = projected.x + g_playerTagOuterRight;
    border[2].y = projected.y + g_playerTagOuterBottom;
    border[3].x = projected.x + g_playerTagOuterRight;
    border[3].y = projected.y + g_playerTagOuterTop;
    background[0].x = fill[0].x = projected.x - g_playerTagHalfWidth;
    background[0].y = fill[0].y = projected.y + g_playerTagHalfWidth;
    background[1].x = fill[1].x = projected.x - g_playerTagHalfWidth;
    background[1].y = fill[1].y = projected.y + g_playerTagInnerBottom;
    background[2].x = fill[2].x = projected.x + g_playerTagHalfWidth;
    background[2].y = fill[2].y = projected.y + g_playerTagInnerBottom;
    background[3].x = fill[3].x = projected.x + g_playerTagHalfWidth;
    background[3].y = fill[3].y = projected.y + g_playerTagHalfWidth;
    if (health > 100.0f)
        health = 100.0f;
    health *= g_playerTagFillScale;
    health -= g_playerTagHalfWidth;
    fill[2].x = projected.x + health;
    fill[3].x = projected.x + health;
    if (armour > g_objectScaleLowerBound)
    {
        for (int i = 0; i < 4; i++)
        {
            border[i].y += g_playerTagArmourOffset;
            background[i].y += g_playerTagArmourOffset;
            fill[i].y += g_playerTagArmourOffset;
        }
    }
    device->SetFVF(0x44);
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(PlayerTagVertex));
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(PlayerTagVertex));
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(PlayerTagVertex));
    if (armour > g_objectScaleLowerBound)
    {
        for (int i = 0; i < 4; i++)
        {
            border[i].y -= g_playerTagArmourOffset;
            background[i].y -= g_playerTagArmourOffset;
            fill[i].y -= g_playerTagArmourOffset;
        }
        fill[0].color = fill[1].color = fill[2].color = fill[3].color = 0xffc8c8c8;
        background[0].color = background[1].color = background[2].color = background[3].color = 0xff282828;
        if (armour > 100.0f)
            armour = 100.0f;
        armour *= g_playerTagFillScale;
        armour -= g_playerTagHalfWidth;
        fill[2].x = projected.x + armour;
        fill[3].x = projected.x + armour;
        device->SetFVF(0x44);
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(PlayerTagVertex));
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(PlayerTagVertex));
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(PlayerTagVertex));
    }
}
#endif

// 0x0006d090
void CPlayerTags::OnLostDevice()
{
    if (state)
    {
        state->Release();
        state = 0;
    }
    if (sprite)
        sprite->OnLostDevice();
}

// 0x0006d0c0
void CPlayerTags::OnResetDevice()
{
    if (sprite)
        sprite->OnResetDevice();
    if (!state)
        device->CreateStateBlock(D3DSBT_ALL, &state);
}

// 0x0006d0f0
void CPlayerTags::BeginHealthBar()
{
    if (!state)
        OnResetDevice();
    if (state)
        state->Capture();
    if (sprite)
        sprite->Begin(1);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    device->SetVertexShader(0);
    device->SetPixelShader(0);
    device->SetRenderState(D3DRS_ZENABLE, FALSE);
}
