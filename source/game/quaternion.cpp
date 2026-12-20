#include "game/quaternion.h"

#include "game/game.h"
#include "game/util.h"

#include <d3dx9.h>

#include <math.h>
#include <string.h>
// 0x001181a8
const float g_quaternionMatrixTwo = 2.0f;
// 0x00117b9c
const float g_quaternionMatrixOne = 1.0f;
// 0x0011f588
const float g_quaternionOppositeThreshold = 0.0001f;

// 0x0011d7c8
const float g_quaternionEulerNegativeTwo = -2.0f;

// 0x000b65c0
void GameQuaternionToMatrixComponents(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}

// 0x000b4d50
void GameQuaternionFromMatrix(const CMatrix* matrix, GameQuaternion* out)
{
    D3DXQUATERNION quaternion;
    D3DXQUATERNION* result = &quaternion;
    // GTA SA virtual addresses: USA 7EB5C0; all other version values use EU 7EB600
    DWORD target = g_gameVersion == 1 ? 0x7eb5c0 : 0x7eb600;
    // clang-format off
    __asm {
        push matrix
        push result
        mov eax, target
        call eax
        pop edx
        pop edx
    }
    // clang-format on
    out->w = quaternion.w;
    out->x = quaternion.x;
    out->y = quaternion.y;
    out->z = quaternion.z;
}

// 0x000b5040
void GameQuaternionNormalize(GameQuaternion* quaternion)
{
    D3DXQUATERNION input, output;
    input.w = quaternion->w;
    input.x = quaternion->x;
    input.y = quaternion->y;
    input.z = quaternion->z;
    D3DXQuaternionNormalize(&output, &input);
    quaternion->w = output.w;
    quaternion->x = output.x;
    quaternion->y = output.y;
    quaternion->z = output.z;
}

// The original keeps sx, sz, xz and xy in x87 registers but spills other
// products to float. VC7 C++ reschedules/spills these differently; explicit x87
// preserves the native rounding boundaries and caller precision control.
// Flags, padding and translation are untouched; zero input is not special-cased.
// 0x000b4e40
__declspec(naked) void GameQuaternionToMatrixBody(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm {
        // Raw cdecl frame; x,y,z are retained while scale is computed.
        sub esp,0x30
        mov eax,dword ptr [esp + 0x34]
        fld float ptr [eax + 0x4]
        mov ecx,dword ptr [eax]
        fld float ptr [eax + 0x8]
        mov dword ptr [esp + 0x34],ecx
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0x8]
        fld float ptr [eax + 0x4]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st(0)
        fld float ptr [esp + 0x34]
        fmul float ptr [esp + 0x34]
        // scale = float(2 / (((x*x+y*y)+z*z)+w*w)).
        faddp st(1),st(0)
        fdivr float ptr g_quaternionMatrixTwo
        fstp float ptr [esp + 0x34]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        // sx and sz remain extended; only sy is rounded to float here.
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x1c]
        fld float ptr [esp + 0x34]
        fmul st(0),st(2)
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x38]
        fld st(0)
        // wx,wy,wz,xx,yy,zz,yz have native float-store boundaries.
        fmul st(0),st(3)
        fstp float ptr [esp]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x4]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x8]
        fld st(1)
        fmul st(0),st(5)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(4)
        fstp float ptr [esp + 0x10]
        fld st(0)
        fmul st(0),st(3)
        fstp float ptr [esp + 0x14]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x24]
        fmul st(0),st(1)
        fstp st(2)
        fstp st(0)
        fld float ptr [esp + 0x1c]
        fmul st(0),st(2)
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0x10]
        fsubr float ptr g_quaternionMatrixOne
        // Publish nine basis components in native order; xz and xy stay extended.
        fstp float ptr [eax]
        fld float ptr [esp + 0x8]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x4]
        fld st(1)
        fsub float ptr [esp + 0x4]
        fstp float ptr [eax + 0x8]
        fsub float ptr [esp + 0x8]
        fstp float ptr [eax + 0x10]
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x14]
        fld float ptr [esp]
        fadd float ptr [esp + 0x24]
        fstp float ptr [eax + 0x18]
        fld float ptr [esp + 0x4]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x20]
        fstp st(0)
        fstp st(0)
        fld float ptr [esp + 0x24]
        fsub float ptr [esp]
        fstp float ptr [eax + 0x24]
        fld float ptr [esp + 0x10]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x28]
        add esp,0x30
        ret
    }
    // clang-format on
}

// Native forwarding entry shares the cdecl argument frame with the body.
// 0x000b4fb0
__declspec(naked) void GameQuaternionToMatrix(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm { jmp GameQuaternionToMatrixBody }
    // clang-format on
}

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();

// Snapshot both inputs in D3DX x,y,z,w order before publishing the result.
// 0x000b4fc0
void GameQuaternionSlerp(GameQuaternion* out, const GameQuaternion* from, const GameQuaternion* to, float amount)
{
    D3DXQUATERNION first, second, result;
    first.w = from->w;
    first.x = from->x;
    first.y = from->y;
    first.z = from->z;
    second.w = to->w;
    second.x = to->x;
    second.y = to->y;
    second.z = to->z;
    D3DXQuaternionSlerp(&result, &first, &second, amount);
    out->w = result.w;
    out->x = result.x;
    out->y = result.y;
    out->z = result.z;
}

// Euler inputs are radians. Native FSIN/FCOS and mixed float/x87 intermediates
// implement the half-angle rotation; all inputs are consumed before output stores.
// 0x000b50a0
__declspec(naked) void GameQuaternionFromEuler(const CVector* angles, GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        sub esp,0x10
        mov eax,dword ptr [esp + 0x14]
        fld float ptr [eax + 0x8]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fld float ptr [eax + 0x4]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp + 0x4]
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x18]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp]
        fxch st(3)
        fsin
        fstp float ptr [esp + 0x14]
        fsin
        fstp float ptr [esp + 0x8]
        fxch st(1)
        fsin
        fxch st(1)
        fld float ptr [esp + 0x8]
        fmul st(0),st(2)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp]
        fmul float ptr [esp + 0x4]
        fmul st(0),st(1)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x14]
        faddp st(1),st(0)
        fstp float ptr [eax]
        fld float ptr [esp + 0x4]
        fmul st(0),st(2)
        fmul st(0),st(1)
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp]
        fsubp st(1),st(0)
        fstp float ptr [eax + 0x4]
        fxch st(1)
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp]
        fmul st(0),st(2)
        faddp st(1),st(0)
        fstp float ptr [eax + 0x8]
        fld float ptr [esp + 0x14]
        fmul float ptr [esp]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0xc]
        fmul st(0),st(2)
        fsubp st(1),st(0)
        fstp float ptr [eax + 0xc]
        fstp st(0)
        add esp,0x10
        ret
    }
    // clang-format on
}

// Native FPATAN and CRT asin return radians, without clamping or normalization.
// Inputs are re-read after each output store; overlapping buffers follow that order.
// 0x000b5160
__declspec(naked) void GameQuaternionToEuler(const GameQuaternion* quaternion, CVector* angles)
{
    // clang-format off
    __asm {
        sub esp,0xc
        push esi
        mov esi,dword ptr [esp + 0x14]
        fld float ptr [esi]
        push edi
        fld st(0)
        mov edi,dword ptr [esp + 0x1c]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x10]
        fstp st(0)
        fld float ptr [esi + 0x4]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0x8]
        fstp st(0)
        fld float ptr [esi + 0x8]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0x18]
        fstp st(0)
        fld float ptr [esi + 0xc]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0xc]
        fstp st(0)
        fld float ptr [esi + 0x8]
        fmul float ptr [esi + 0x4]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi]
        faddp st(1),st(0)
        fadd st(0),st(0)
        fld float ptr [esp + 0x8]
        fsub float ptr [esp + 0x18]
        fsub float ptr [esp + 0xc]
        fadd float ptr [esp + 0x10]
        fpatan
        fstp float ptr [edi]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi + 0x4]
        fld float ptr [esi + 0x8]
        fmul float ptr [esi]
        fsubp st(1),st(0)
        fmul float ptr g_quaternionEulerNegativeTwo
        call _CIasin
        fstp float ptr [edi + 0x4]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi + 0x8]
        fld float ptr [esi + 0x4]
        fmul float ptr [esi]
        faddp st(1),st(0)
        fadd st(0),st(0)
        fld float ptr [esp + 0x18]
        fadd float ptr [esp + 0x8]
        fsubr float ptr [esp + 0xc]
        fadd float ptr [esp + 0x10]
        fpatan
        fstp float ptr [edi + 0x8]
        pop edi
        pop esi
        add esp,0xc
        ret
    }
    // clang-format on
}

// Selected static CRT helper, not a recovered SA-MP implementation.
// 0x000fd048
extern "C" double __cdecl _copysign(double magnitude, double sign);

// Native register/spill boundaries and unordered comparisons are observable.
// Square-root terms are clamped with the original x87 status tests, then signs
// are copied from the three antisymmetric differences by the selected CRT.
// 0x000b48b0
void GameMatrixComponentsToQuaternion(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float* w, float* x, float* y, float* z)
{
    float term = m00 + m11 + m22 + 1.0f;
    if (term < 0.0f)
        term = 0.0f;
    float qw = (float)(sqrt(term) * 0.5f);
    term = m00 + 1.0f - m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qx = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 + m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qy = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 - m11 + m22;
    if (term < 0.0f)
        term = 0.0f;
    float qz = (float)(sqrt(term) * 0.5f);
    if (qw < 0.0f)
        qw = 0.0f;
    if (qx < 0.0f)
        qx = 0.0f;
    if (qy < 0.0f)
        qy = 0.0f;
    if (qz < 0.0f)
        qz = 0.0f;
    float sx = (float)_copysign(qx, (double)(m21 - m12));
    float sy = (float)_copysign(qy, (double)(m02 - m20));
    float sz = (float)_copysign(qz, (double)(m10 - m01));
    *w = qw;
    *x = sx;
    *y = sy;
    *z = sz;
}

// Inputs are passed by value before the conversion publishes w,x,y,z.
// 0x000b4df0
void GameQuaternionFromMatrixComponents(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// Inputs are snapshotted before output. Preserve the original near-opposite
// fallback (-from.z,from.y,from.x), float spills, and final x,y,z,w store order.
// There is no additional zero-length guard.
// 0x000b4b60
__declspec(naked) void GameQuaternionFromVectors(GameQuaternion* out, const CVector* from, const CVector* to)
{
    // clang-format off
    __asm {
        sub esp,0x18
        mov eax,dword ptr [esp + 0x20]
        mov ecx,dword ptr [eax]
        mov edx,dword ptr [eax + 0x4]
        mov eax,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20],eax
        mov eax,dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x4],ecx
        mov ecx,dword ptr [eax]
        mov dword ptr [esp],edx
        mov edx,dword ptr [eax + 0x4]
        mov eax,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24],eax
        fld float ptr [esp + 0x24]
        mov dword ptr [esp + 0x8],edx
        fmul float ptr [esp]
        mov dword ptr [esp + 0xc],ecx
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x20]
        fsubp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x4]
        fsubp st(1),st(0)
        fstp float ptr [esp + 0x10]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0xc]
        fmul float ptr [esp]
        fsubp st(1),st(0)
        fstp float ptr [esp + 0x14]
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x24]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x8]
        faddp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0xc]
        faddp st(1),st(0)
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp]
        fmul float ptr [esp]
        faddp st(1),st(0)
        fld float ptr [esp + 0x4]
        fmul float ptr [esp + 0x4]
        faddp st(1),st(0)
        fmulp st(1),st(0)
        fsqrt
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp]
        faddp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x4]
        faddp st(1),st(0)
        faddp st(1),st(0)
        fst float ptr [esp + 0x24]
        fcomp float ptr g_quaternionOppositeThreshold
        fnstsw ax
        test ah,0x5
        jp q_vectors_normalize
        mov ecx,dword ptr [esp]
        fstp st(0)
        fld float ptr [esp + 0x20]
        mov edx,dword ptr [esp + 0x4]
        fchs
        mov dword ptr [esp + 0x10],ecx
        mov dword ptr [esp + 0x14],edx
        mov dword ptr [esp + 0x24],0x0
q_vectors_normalize:
        fld float ptr [esp + 0x24]
        mov eax,dword ptr [esp + 0x1c]
        fmul float ptr [esp + 0x24]
        fld float ptr [esp + 0x14]
        fmul float ptr [esp + 0x14]
        faddp st(1),st(0)
        fld float ptr [esp + 0x10]
        fmul float ptr [esp + 0x10]
        faddp st(1),st(0)
        fld st(1)
        fmul st(0),st(2)
        faddp st(1),st(0)
        fsqrt
        fld float ptr g_quaternionMatrixOne
        fdiv st(0),st(1)
        fstp float ptr [esp + 0x20]
        fstp st(0)
        fld float ptr [esp + 0x20]
        fmul st(0),st(1)
        fstp float ptr [eax + 0x4]
        fstp st(0)
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x10]
        fstp float ptr [eax + 0x8]
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x14]
        fstp float ptr [eax + 0xc]
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x24]
        fstp float ptr [eax]
        add esp,0x18
        ret
    }
    // clang-format on
}

// The four input components are passed by value, without normalization.
// Keep products in x87 registers until the native output stores. Output order
// is 00,11,22,10,01,20,02,21,12; output pointers may alias.
#if defined(MATCHING)
// 0x000b4a50
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22)
{
    // clang-format off
    __asm {
        fld dword ptr [esp + 4]
        mov eax, dword ptr [esp + 0x14]
        fmul dword ptr [esp + 4]
        mov ecx, dword ptr [esp + 0x24]
        fld dword ptr [esp + 8]
        mov edx, dword ptr [esp + 0x34]
        fmul dword ptr [esp + 8]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        _emit 0xd9
        _emit 0xc2 // fld st(2)
        _emit 0xd8
        _emit 0xe2 // fsub st(2)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xd8
        _emit 0xc4 // fadd st(4)
        fstp dword ptr [eax]
        _emit 0xd9
        _emit 0xc1 // fld st(1)
        mov eax, dword ptr [esp + 0x20]
        _emit 0xd8
        _emit 0xe3 // fsub st(3)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xd8
        _emit 0xc4 // fadd st(4)
        fstp dword ptr [ecx]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        mov ecx, dword ptr [esp + 0x18]
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xd8
        _emit 0xe9 // fsubr st(1)
        _emit 0xd8
        _emit 0xc3 // fadd st(3)
        fstp dword ptr [edx]
        mov edx, dword ptr [esp + 0x2c]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x10]
        _emit 0xd9
        _emit 0xc0 // fld st(0)
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [eax]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        mov eax, dword ptr [esp + 0x1c]
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [ecx]
        mov ecx, dword ptr [esp + 0x30]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0xc]
        _emit 0xd9
        _emit 0xc1 // fld st(1)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [edx]
        _emit 0xd8
        _emit 0xc1 // fadd st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [eax]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        _emit 0xd9
        _emit 0xc0 // fld st(0)
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [ecx]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        mov edx, dword ptr [esp + 0x28]
        fstp dword ptr [edx]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        ret
    }
    // clang-format on
}
#else
// 0x000b4a50
void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22)
{
    float ww = w * w, xx = x * x, yy = y * y, zz = z * z;
    *m00 = ((xx - yy) - zz) + ww;
    *m11 = ((yy - xx) - zz) + ww;
    *m22 = (zz - (xx + yy)) + ww;
    float xy = x * y, wz = w * z;
    *m10 = 2.0f * (wz + xy);
    *m01 = 2.0f * (xy - wz);
    float xz = x * z, wy = w * y;
    *m20 = 2.0f * (xz - wy);
    *m02 = 2.0f * (wy + xz);
    float yz = y * z, wx = w * x;
    *m21 = 2.0f * (wx + yz);
    *m12 = 2.0f * (yz - wx);
}
#endif

// Native scalar x,y,z,w inputs; double output order and x87 spill boundaries matter.
// 0x0009d040
__declspec(naked) void GameQuaternionDoubleToEuler(double x, double y, double z, double w, double* roll, double* pitch, double* yaw)
{
    // clang-format off
    __asm {
        sub esp, 0x10
        fld qword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x34]
        fmul qword ptr [esp + 0x1c]
        fstp qword ptr [esp + 8]
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x24]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x2c]
        faddp st(1),st
        fadd st(0), st(0)
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x14]
        fadd qword ptr [esp + 8]
        fadd st(0), st(0)
        fsubr g_pedParachuteOne
        fpatan
        fstp qword ptr [eax]
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x2c]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x24]
        fsubp st(1),st
        fadd st(0), st(0)
        fst qword ptr [esp]
        fabs
        fcomp g_pedParachuteOne
        fld qword ptr [esp]
        fnstsw ax
        test ah, 1
        jne native_0009d0b8
        fsin
        mov ecx, dword ptr [esp + 0x38]
        fmul g_aimVectorHalfPi
        fstp qword ptr [ecx]
        jmp native_0009d0c3
    native_0009d0b8:
        call _CIasin
        mov edx, dword ptr [esp + 0x38]
        fstp qword ptr [edx]
    native_0009d0c3:
        fld qword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x3c]
        fmul qword ptr [esp + 0x1c]
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x2c]
        faddp st(1),st
        fadd st(0), st(0)
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x24]
        fadd qword ptr [esp + 8]
        fadd st(0), st(0)
        fsubr g_pedParachuteOne
        fpatan
        fstp qword ptr [eax]
        add esp, 0x10
        ret
    }
    // clang-format on
}

// Half cross-product and half(1+dot), then normalization; no opposite fallback.
// 0x000b6530
__declspec(naked) void GameQuaternionFromVectorsHalf(GameQuaternion* out, const CVector* from, const CVector* to)
{
    // clang-format off
    __asm {
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 8]
        fsubp st(1),st
        fld dword ptr [ecx]
        fmul dword ptr [eax + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax]
        fsubp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 4]
        fsubp st(1),st
        fstp dword ptr [esp + 8]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 8]
        faddp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 4]
        mov eax, dword ptr [esp + 0x10]
        push eax
        faddp st(1),st
        fstp dword ptr [esp + 0x18]
        fxch st(1)
        fmul g_textDrawHalf
        fstp dword ptr [eax + 4]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 8]
        fld dword ptr [esp + 0xc]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 0xc]
        fld dword ptr [esp + 0x18]
        fadd g_quaternionMatrixOne
        fmul g_textDrawHalf
        fstp dword ptr [eax]
        call GameQuaternionNormalize
        add esp, 0x10
        ret
    }
    // clang-format on
}

// x squared plus y squared plus z squared then w squared.
// 0x000b4cc0
__declspec(naked) float GameQuaternionLengthSquared(const GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        fld dword ptr [eax + 0xc]
        fld dword ptr [eax + 8]
        fld dword ptr [eax + 4]
        fld dword ptr [eax]
        fld st(1)
        fmul st(0),st(2)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st
        fld st(4)
        fmul st(0),st(5)
        faddp st(1),st
        fld st(1)
        fmul st(0),st(2)
        faddp st(1),st
        fstp st(4)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        ret
    }
    // clang-format on
}

// Separate identical native adapter; original distinct name is unresolved.
// 0x000b4da0
void GameQuaternionFromMatrixComponents4DA0(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// Separate identical native adapter, no implicit normalization.
// 0x000b4f60
void GameQuaternionToMatrixComponents4F60(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}
