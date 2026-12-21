// IDirect3DDevice9Hook.cpp

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "main.h"

#include "anticheat.h"
#include "game/aimstuff.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/playerped.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/playertags.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <DXUT.h>
#include <DXUTgui.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

#ifdef GetSystemMetrics
#undef GetSystemMetrics
#endif

extern CDXUTDialog* g_guiScoreboardDialog;
extern BYTE g_renderShowVehicleInfo;
extern BYTE* g_devicePlateManager;
extern CChatBubble* g_renderChatBubble;
extern CHelpDialog* g_renderHelp;
extern CSrvNetStats* g_renderServerNetStats;
extern CNetStats* g_renderNetStats;
extern CTextDrawSelection* g_renderTextDrawSelection;
extern CObjectSelection* g_renderObjectSelection;
extern CDownloadWindow* g_renderDownloadWindow;
extern CRenderPanel* g_renderPanel;
extern CDialog* g_renderDialog;
// 0x00140bdc
GroundHeightFunction g_renderGroundHeight = (GroundHeightFunction)0x569660; // GTA SA virtual address.
// 0x0017e988
CMatrix g_nametagVehicleMatrix = {0};
#if defined(MATCHING)
// 0x0017e9c8
BYTE g_unused17E9C8[320] = {0};
#endif
// 0x0017eb08
char g_nametagName[128] = {0};
// 0x0017eb88
CMatrix g_nametagLocalMatrix = {0};
#if defined(MATCHING)
// 0x0017ebc8
BYTE g_unused17EBC8[4] = {0};
#endif
// 0x0017ebcc
CVector g_nametagBone = {0};
#if defined(MATCHING)
// 0x0017ebd8
BYTE g_unused17EBD8[4] = {0};
#endif
#if defined(MATCHING)
// 0x0017ebdc
BYTE g_unused17EBDC[4] = {0};
#endif
// 0x0017ebe0
BYTE g_renderMenuWasVisible = 0;
#if defined(MATCHING)
// 0x0017ebe4
BYTE g_unused17EBE4[12] = {0};
#endif
// 0x0017ebf0
DWORD g_deviceMaterialIndex = 0;
// 0x0017ebf4
CVector g_nametagDrawPosition = {0};
// 0x0017ec00
D3DMATRIX g_deviceViewMatrix = {0};
// 0x0017ec40
D3DMATRIX g_deviceProjectionMatrix = {0};
// 0x0017ec80
D3DMATRIX g_deviceWorldMatrix = {0};
// 0x0011c7a4
const Scripting::OpcodeInfo g_nametagLineOfSightCommand = {0x6bd, "ffffffiiiii"};
// 0x0011c7b8
#if !defined(MATCHING)
const char g_nametagNameFormat[8] = "%s (%d)";
#endif
extern void* g_devicePlateTexture;
extern CAudioStream* g_renderAudioStream;
extern CDXUTDialog* g_renderFirstDialog;
extern CDXUTDialog* g_renderSecondDialog;
#if !defined(MATCHING)
// 0x0011bbd4
const int g_renderMapClickRpc = 119;
#endif

// 0x000739e0
void __cdecl ObjectEditBuildCursorRay(float rayLength, CVector* origin, CVector* end)
{
    IDirect3DSurface9* surface = 0;
    D3DSURFACE_DESC description;
    g_gameD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &surface);
    surface->GetDesc(&description);
    surface->Release();
    POINT point;
    GetCursorPos(&point);
    ScreenToClient((*(HWND*)0x00c97c1c), &point);
    const D3DXMATRIX* projection = (const D3DXMATRIX*)&g_deviceProjectionMatrix;
    D3DXVECTOR3 v;
    v.x = (((2.0f * point.x) / description.Width) - 1) / projection->_11;
    v.y = -(((2.0f * point.y) / description.Height) - 1) / projection->_22;
    v.z = 1.0f;
    D3DXMATRIX worldView = *(const D3DXMATRIX*)&g_deviceWorldMatrix * *(const D3DXMATRIX*)&g_deviceViewMatrix;
    D3DXMATRIX m;
    D3DXMatrixInverse(&m, 0, &worldView);
#if defined(MATCHING)
    // the original emits the matrix assignment at the head of this object
    if (sizeof(int) == 0)
        D3DXMATRIX copy((const D3DMATRIX&)worldView);
#endif
    end->x = v.x * m._11 + v.y * m._21 + v.z * m._31;
    end->y = v.x * m._12 + v.y * m._22 + v.z * m._32;
    end->z = v.x * m._13 + v.y * m._23 + v.z * m._33;
    origin->x = m._41;
    origin->y = m._42;
    origin->z = m._43;
    end->x = rayLength * end->x + origin->x;
    end->y = rayLength * end->y + origin->y;
    end->z = rayLength * end->z + origin->z;
}

// 0x00073b80
int ClientSaveRenderTarget(IDirect3DDevice9* device, const char* filename)
{
    IDirect3DSurface9 *target = 0, *surface = 0;
    POINT origin = {0, 0};
    RECT rect;
    ClientToScreen((*(HWND*)0x00c97c1c), &origin);
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    rect.left += origin.x;
    rect.right += origin.x;
    rect.top += origin.y;
    rect.bottom += origin.y;
    if (FAILED(device->GetRenderTarget(0, &target)))
        return 1;
    D3DSURFACE_DESC desc;
    if (FAILED(target->GetDesc(&desc)))
        return 2;
    if (FAILED(device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &surface, 0)))
        return 3;
    if (FAILED(device->GetRenderTargetData(target, surface)))
        return 4;
    D3DXSaveSurfaceToFileA(filename, D3DXIFF_PNG, surface, 0, &rect);
    target->Release();
    surface->Release();
    return 0;
}

// 0x00073cb0
void ClientDrawPlayerTags()
{
    if (!g_pNetGame || !((CNetGame*)g_pNetGame)->settings->showNameTags)
        return;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CPlayerPool* players = *(CPlayerPool**)(pools + 8);
    g_pGame->GetPlayerPed()->GetMatrix(&g_nametagLocalMatrix);
    g_devicePlayerTags->BeginHealthBar();
    int highest = players->GetLargestId();
    for (int i = 0; i <= highest; i++)
    {
        WORD id = (WORD)i;
        if (players->IsConnected(id) != 1)
            continue;
        CPlayerInfo* info = players->players[id];
        if (!info)
            continue;
        CRemotePlayer* remote = info->remote;
        if (!remote)
            continue;
        CPed* ped = remote->GetPed();
        if (!ped || !remote->GetState() || !remote->m_state.showNameTag)
            continue;
        if (!(ped->GetDistanceToCamera() <= ((CNetGame*)g_pNetGame)->settings->nameTagDrawDistance))
            continue;
        if (remote->GetState() == 0x13 && remote->GetVehicle() && remote->GetVehicle()->IsRC())
        {
            remote->GetVehicle()->GetMatrix(&g_nametagVehicleMatrix);
            memcpy(&g_nametagBone, &g_nametagVehicleMatrix.position, 12);
        }
        else
        {
            if (!ped->DoesExist())
                continue;
            memset(&g_nametagBone, 0, 12);
            ped->GetBonePosition(8, &g_nametagBone);
        }
        memcpy(&g_nametagDrawPosition, &g_nametagBone, 12);
        CameraAim* aim = AimStuff::GetInternalAim();
        DWORD visible = 0;
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight)
            visible = Scripting::ProcessCommand(&g_nametagLineOfSightCommand, g_nametagDrawPosition.x, g_nametagDrawPosition.y, g_nametagDrawPosition.z, aim->source.x,
                                                aim->source.y, aim->source.z, 1, 0, 0, 1, 0);
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight && !visible)
            continue;
        if (remote->m_state.rawFlag1c)
            continue;
        float armour = remote->GetReportedArmour();
        float health = remote->GetReportedHealth();
        g_devicePlayerTags->DrawHealthBar(&g_nametagDrawPosition, health, armour, ped->GetDistanceToCamera());
    }
    g_devicePlayerTags->EndHealthBar();
}

// 0x00073f10
void ClientProcessMenuTransition()
{
    if (g_pGame)
    {
        if (g_pGame->IsMenuVisible() && !g_renderMenuWasVisible)
        {
            g_renderMenuWasVisible = 1;
            GameReleaseRenderResource();
            return;
        }
        if (!g_pGame->IsMenuVisible() && g_renderMenuWasVisible)
        {
            g_renderMenuWasVisible = 0;
            GameReleaseRenderResource();
        }
    }
}

// 0x00073f60
HRESULT __stdcall IDirect3DDevice9Hook::QueryInterface(REFIID riid, void** ppvObj)
{
    return g_gameD3DDevice->QueryInterface(riid, ppvObj);
}

// 0x00073f70
ULONG __stdcall IDirect3DDevice9Hook::AddRef()
{
    return g_gameD3DDevice->AddRef();
}

// 0x00073f80
ULONG __stdcall IDirect3DDevice9Hook::Release()
{
    return g_gameD3DDevice->Release();
}

// 0x00073f90
HRESULT __stdcall IDirect3DDevice9Hook::TestCooperativeLevel()
{
    return g_gameD3DDevice->TestCooperativeLevel();
}

// 0x00073fa0
UINT __stdcall IDirect3DDevice9Hook::GetAvailableTextureMem()
{
    return g_gameD3DDevice->GetAvailableTextureMem();
}

// 0x00073fb0
HRESULT __stdcall IDirect3DDevice9Hook::EvictManagedResources()
{
    return g_gameD3DDevice->EvictManagedResources();
}

// 0x00073fc0
HRESULT __stdcall IDirect3DDevice9Hook::GetDirect3D(IDirect3D9** ppD3D9)
{
    return g_gameD3DDevice->GetDirect3D(ppD3D9);
}

// 0x00073fd0
HRESULT __stdcall IDirect3DDevice9Hook::GetDeviceCaps(D3DCAPS9* pCaps)
{
    return g_gameD3DDevice->GetDeviceCaps(pCaps);
}

// 0x00073fe0
HRESULT __stdcall IDirect3DDevice9Hook::GetDisplayMode(UINT iSwapChain, D3DDISPLAYMODE* pMode)
{
    return g_gameD3DDevice->GetDisplayMode(iSwapChain, pMode);
}

// 0x00073ff0
HRESULT __stdcall IDirect3DDevice9Hook::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* pParameters)
{
    return g_gameD3DDevice->GetCreationParameters(pParameters);
}

// 0x00074000
HRESULT __stdcall IDirect3DDevice9Hook::SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface9* pCursorBitmap)
{
    return g_gameD3DDevice->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap);
}

// 0x00074010
void __stdcall IDirect3DDevice9Hook::SetCursorPosition(int X, int Y, DWORD Flags)
{
    g_gameD3DDevice->SetCursorPosition(X, Y, Flags);
}

// 0x00074020
BOOL __stdcall IDirect3DDevice9Hook::ShowCursor(BOOL bShow)
{
    return g_gameD3DDevice->ShowCursor(bShow);
}

// 0x00074030
HRESULT __stdcall IDirect3DDevice9Hook::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* pPresentationParameters, IDirect3DSwapChain9** pSwapChain)
{
    return g_gameD3DDevice->CreateAdditionalSwapChain(pPresentationParameters, pSwapChain);
}

// 0x00074040
HRESULT __stdcall IDirect3DDevice9Hook::GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9** pSwapChain)
{
    return g_gameD3DDevice->GetSwapChain(iSwapChain, pSwapChain);
}

// 0x00074050
UINT __stdcall IDirect3DDevice9Hook::GetNumberOfSwapChains()
{
    return g_gameD3DDevice->GetNumberOfSwapChains();
}

// 0x00074060
HRESULT __stdcall IDirect3DDevice9Hook::Reset(D3DPRESENT_PARAMETERS* pPresentationParameters)
{
    ClientDeviceObjectsLost();
    HRESULT result = g_gameD3DDevice->Reset(pPresentationParameters);
    if (SUCCEEDED(result))
        ClientDeviceObjectsReset();
    return result;
}

// 0x00074090
HRESULT __stdcall IDirect3DDevice9Hook::GetBackBuffer(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface9** ppBackBuffer)
{
    return g_gameD3DDevice->GetBackBuffer(iSwapChain, iBackBuffer, Type, ppBackBuffer);
}

// 0x000740a0
HRESULT __stdcall IDirect3DDevice9Hook::GetRasterStatus(UINT iSwapChain, D3DRASTER_STATUS* pRasterStatus)
{
    return g_gameD3DDevice->GetRasterStatus(iSwapChain, pRasterStatus);
}

// 0x000740b0
HRESULT __stdcall IDirect3DDevice9Hook::SetDialogBoxMode(BOOL bEnableDialogs)
{
    return g_gameD3DDevice->SetDialogBoxMode(bEnableDialogs);
}

// 0x000740c0
void __stdcall IDirect3DDevice9Hook::SetGammaRamp(UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP* pRamp)
{
    g_gameD3DDevice->SetGammaRamp(iSwapChain, Flags, pRamp);
}

// 0x000740d0
void __stdcall IDirect3DDevice9Hook::GetGammaRamp(UINT iSwapChain, D3DGAMMARAMP* pRamp)
{
    g_gameD3DDevice->GetGammaRamp(iSwapChain, pRamp);
}

// 0x000740e0
HRESULT __stdcall IDirect3DDevice9Hook::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9** ppTexture,
                                                      HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateTexture(Width, Height, Levels, Usage, Format, Pool, ppTexture, pSharedHandle);
}

// 0x000740f0
HRESULT __stdcall IDirect3DDevice9Hook::CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                                            IDirect3DVolumeTexture9** ppVolumeTexture, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture, pSharedHandle);
}

// 0x00074100
HRESULT __stdcall IDirect3DDevice9Hook::CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture9** ppCubeTexture,
                                                          HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pSharedHandle);
}

// 0x00074110
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer9** ppVertexBuffer, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle);
}

// 0x00074120
HRESULT __stdcall IDirect3DDevice9Hook::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer9** ppIndexBuffer, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle);
}

// 0x00074130
HRESULT __stdcall IDirect3DDevice9Hook::CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable,
                                                           IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateRenderTarget(Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle);
}

// 0x00074140
HRESULT __stdcall IDirect3DDevice9Hook::CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
                                                                  BOOL Discard, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateDepthStencilSurface(Width, Height, Format, D3DMULTISAMPLE_NONE, MultisampleQuality, Discard, ppSurface, pSharedHandle);
}

// 0x00074160
HRESULT __stdcall IDirect3DDevice9Hook::UpdateSurface(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestinationSurface, CONST POINT* pDestPoint)
{
    return g_gameD3DDevice->UpdateSurface(pSourceSurface, pSourceRect, pDestinationSurface, pDestPoint);
}

// 0x00074170
HRESULT __stdcall IDirect3DDevice9Hook::UpdateTexture(IDirect3DBaseTexture9* pSourceTexture, IDirect3DBaseTexture9* pDestinationTexture)
{
    return g_gameD3DDevice->UpdateTexture(pSourceTexture, pDestinationTexture);
}

// 0x00074180
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderTargetData(IDirect3DSurface9* pRenderTarget, IDirect3DSurface9* pDestSurface)
{
    return g_gameD3DDevice->GetRenderTargetData(pRenderTarget, pDestSurface);
}

// 0x000741a0
HRESULT __stdcall IDirect3DDevice9Hook::GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9* pDestSurface)
{
    return g_gameD3DDevice->GetFrontBufferData(iSwapChain, pDestSurface);
}

// 0x000741c0
HRESULT __stdcall IDirect3DDevice9Hook::StretchRect(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestSurface, CONST RECT* pDestRect,
                                                    D3DTEXTUREFILTERTYPE Filter)
{
    return g_gameD3DDevice->StretchRect(pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter);
}

// 0x000741e0
HRESULT __stdcall IDirect3DDevice9Hook::ColorFill(IDirect3DSurface9* pSurface, CONST RECT* pRect, D3DCOLOR color)
{
    return g_gameD3DDevice->ColorFill(pSurface, pRect, color);
}

// 0x00074200
HRESULT __stdcall IDirect3DDevice9Hook::CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return g_gameD3DDevice->CreateOffscreenPlainSurface(Width, Height, Format, Pool, ppSurface, pSharedHandle);
}

// 0x00074220
HRESULT __stdcall IDirect3DDevice9Hook::SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9* pRenderTarget)
{
    return g_gameD3DDevice->SetRenderTarget(RenderTargetIndex, pRenderTarget);
}

// 0x00074240
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9** ppRenderTarget)
{
    return g_gameD3DDevice->GetRenderTarget(RenderTargetIndex, ppRenderTarget);
}

// 0x00074260
HRESULT __stdcall IDirect3DDevice9Hook::SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil)
{
    return g_gameD3DDevice->SetDepthStencilSurface(pNewZStencil);
}

// 0x00074280
HRESULT __stdcall IDirect3DDevice9Hook::GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface)
{
    return g_gameD3DDevice->GetDepthStencilSurface(ppZStencilSurface);
}

// 0x000742a0
HRESULT __stdcall IDirect3DDevice9Hook::BeginScene()
{
    return g_gameD3DDevice->BeginScene();
}

// 0x000742c0
HRESULT __stdcall IDirect3DDevice9Hook::EndScene()
{
    GameDeviceIntegrityCycle();
    HRESULT result = g_gameD3DDevice->EndScene();
    GameDeviceIntegrityCycle();
    return result;
}

// 0x000742f0
HRESULT __stdcall IDirect3DDevice9Hook::Clear(DWORD Count, CONST D3DRECT* pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil)
{
    return g_gameD3DDevice->Clear(Count, pRects, Flags, Color, Z, Stencil);
}

// 0x00074310
HRESULT __stdcall IDirect3DDevice9Hook::SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX* mat)
{
    switch (State)
    {
    case D3DTS_VIEW:
        memcpy(&g_deviceViewMatrix, mat, 64);
        break;
    case D3DTS_PROJECTION:
        memcpy(&g_deviceProjectionMatrix, mat, 64);
        break;
    case D3DTS_WORLD:
        memcpy(&g_deviceWorldMatrix, mat, 64);
        break;
    }
    return g_gameD3DDevice->SetTransform(State, mat);
}

// 0x00074360
HRESULT __stdcall IDirect3DDevice9Hook::GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX* mat)
{
    return g_gameD3DDevice->GetTransform(State, mat);
}

// 0x00074380
HRESULT __stdcall IDirect3DDevice9Hook::MultiplyTransform(D3DTRANSFORMSTATETYPE argument0, CONST D3DMATRIX* argument1)
{
    return g_gameD3DDevice->MultiplyTransform(argument0, argument1);
}

// 0x000743a0
HRESULT __stdcall IDirect3DDevice9Hook::SetViewport(CONST D3DVIEWPORT9* pViewport)
{
    return g_gameD3DDevice->SetViewport(pViewport);
}

// 0x000743c0
HRESULT __stdcall IDirect3DDevice9Hook::GetViewport(D3DVIEWPORT9* pViewport)
{
    return g_gameD3DDevice->GetViewport(pViewport);
}

// 0x000743e0
HRESULT __stdcall IDirect3DDevice9Hook::SetMaterial(CONST D3DMATERIAL9* pMaterial)
{
    return g_gameD3DDevice->SetMaterial(pMaterial);
}

// 0x00074400
HRESULT __stdcall IDirect3DDevice9Hook::GetMaterial(D3DMATERIAL9* pMaterial)
{
    return g_gameD3DDevice->GetMaterial(pMaterial);
}

// 0x00074420
HRESULT __stdcall IDirect3DDevice9Hook::SetLight(DWORD Index, CONST D3DLIGHT9* argument1)
{
    return g_gameD3DDevice->SetLight(Index, argument1);
}

// 0x00074440
HRESULT __stdcall IDirect3DDevice9Hook::GetLight(DWORD Index, D3DLIGHT9* argument1)
{
    return g_gameD3DDevice->GetLight(Index, argument1);
}

// 0x00074460
HRESULT __stdcall IDirect3DDevice9Hook::LightEnable(DWORD Index, BOOL Enable)
{
    return g_gameD3DDevice->LightEnable(Index, Enable);
}

// 0x00074480
HRESULT __stdcall IDirect3DDevice9Hook::GetLightEnable(DWORD Index, BOOL* pEnable)
{
    return g_gameD3DDevice->GetLightEnable(Index, pEnable);
}

// 0x000744a0
HRESULT __stdcall IDirect3DDevice9Hook::SetClipPlane(DWORD Index, CONST float* pPlane)
{
    return g_gameD3DDevice->SetClipPlane(Index, pPlane);
}

// 0x000744c0
HRESULT __stdcall IDirect3DDevice9Hook::GetClipPlane(DWORD Index, float* pPlane)
{
    return g_gameD3DDevice->GetClipPlane(Index, pPlane);
}

// 0x000744e0
HRESULT __stdcall IDirect3DDevice9Hook::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)
{
    return g_gameD3DDevice->SetRenderState(State, Value);
}

// 0x00074500
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderState(D3DRENDERSTATETYPE State, DWORD* pValue)
{
    return g_gameD3DDevice->GetRenderState(State, pValue);
}

// 0x00074520
HRESULT __stdcall IDirect3DDevice9Hook::CreateStateBlock(D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9** ppSB)
{
    return g_gameD3DDevice->CreateStateBlock(Type, ppSB);
}

// 0x00074540
HRESULT __stdcall IDirect3DDevice9Hook::BeginStateBlock()
{
    return g_gameD3DDevice->BeginStateBlock();
}

// 0x00074560
HRESULT __stdcall IDirect3DDevice9Hook::EndStateBlock(IDirect3DStateBlock9** ppSB)
{
    return g_gameD3DDevice->EndStateBlock(ppSB);
}

// 0x00074580
HRESULT __stdcall IDirect3DDevice9Hook::SetClipStatus(CONST D3DCLIPSTATUS9* pClipStatus)
{
    return g_gameD3DDevice->SetClipStatus(pClipStatus);
}

// 0x000745a0
HRESULT __stdcall IDirect3DDevice9Hook::GetClipStatus(D3DCLIPSTATUS9* pClipStatus)
{
    return g_gameD3DDevice->GetClipStatus(pClipStatus);
}

// 0x000745c0
HRESULT __stdcall IDirect3DDevice9Hook::GetTexture(DWORD Stage, IDirect3DBaseTexture9** ppTexture)
{
    return g_gameD3DDevice->GetTexture(Stage, ppTexture);
}

#if defined(MATCHING)
// 0x000745e0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) HRESULT __stdcall IDirect3DDevice9Hook::SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [g_deviceMaterialOverrideEnabled]
        test eax, eax
        push esi
        push edi
        mov edi, dword ptr [esp + 0x14]
        je L74623
        mov ecx, dword ptr [g_deviceMaterialOverrides]
        test ecx, ecx
        je L74623
        xor eax, eax
        mov dword ptr [g_deviceMaterialIndex], eax
    L74600:
        cmp dword ptr [ecx + eax*4 + 0x110b], edi
        jne L74618
        mov edx, dword ptr [ecx + eax*4 + 0x114b]
        test edx, edx
        jne L746a4
    L74618:
        inc eax
        cmp eax, 0x10
        mov dword ptr [g_deviceMaterialIndex], eax
        jne L74600
    L74623:
        call GameGetVehiclePlateTexture
        test eax, eax
        je L746fd
        cmp eax, edi
        jne L746fd
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je L746fd
        mov edx, dword ptr [eax + 0x3de]
        mov esi, dword ptr [edx + 0xc]
        test esi, esi
        je L746fd
        mov eax, dword ptr [g_hookSavedEsi]
        push eax
        mov ecx, esi
        call CVehiclePool::Find
        mov ecx, esi
        push eax
        call CVehiclePool::Get
        mov esi, eax
        test esi, esi
        je L746c5
        mov eax, dword ptr [esi + 0x8f]
        test eax, eax
        je L746c5
        push 2
        push 9
        call ClientSetRenderState
        mov eax, dword ptr [g_gameD3DDevice]
        mov edx, dword ptr [esi + 0x8f]
        mov ecx, dword ptr [eax]
        add esp, 8
        pop edi
        pop esi
        mov dword ptr [esp + 0xc], edx
        mov dword ptr [esp + 4], eax
        jmp dword ptr [ecx + 0x104]
    L746a4:
        mov eax, dword ptr [ecx + eax*4 + 0x114b]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_gameD3DDevice]
        mov esi, dword ptr [edx]
        push eax
        push ecx
        push edx
        call dword ptr [esi + 0x104]
        pop edi
        pop esi
        ret 0xc
    L746c5:
        mov eax, dword ptr [g_devicePlateManager]
        mov ecx, dword ptr [eax + 0x20]
        test ecx, ecx
        je L746fd
        push 2
        push 9
        call ClientSetRenderState
        mov eax, dword ptr [g_gameD3DDevice]
        mov edx, dword ptr [g_devicePlateManager]
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x20]
        add esp, 8
        pop edi
        pop esi
        mov dword ptr [esp + 0xc], edx
        mov dword ptr [esp + 4], eax
        jmp dword ptr [ecx + 0x104]
    L746fd:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [g_gameD3DDevice]
        mov ecx, dword ptr [eax]
        push edi
        push edx
        push eax
        call dword ptr [ecx + 0x104]
        pop edi
        pop esi
        ret 0xc
    }
    // clang-format on
}
#else
// 0x000745e0
HRESULT __stdcall IDirect3DDevice9Hook::SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture)
{
    if (g_deviceMaterialOverrideEnabled && g_deviceMaterialOverrides)
    {
        for (g_deviceMaterialIndex = 0; g_deviceMaterialIndex != 16; ++g_deviceMaterialIndex)
        {
            DWORD index = g_deviceMaterialIndex;
            if (*(IDirect3DBaseTexture9**)(g_deviceMaterialOverrides + 0x110b + index * 4) == pTexture && *(DWORD*)(g_deviceMaterialOverrides + 0x114b + index * 4))
                return g_gameD3DDevice->SetTexture(Stage, *(IDirect3DBaseTexture9**)(g_deviceMaterialOverrides + 0x114b + index * 4));
        }
    }
    void* plate = GameGetVehiclePlateTexture();
    if (plate && plate == pTexture && g_pNetGame)
    {
        CVehiclePool* pool = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        if (pool)
        {
            BYTE* vehicle = (BYTE*)pool->Get(pool->Find((void*)g_hookSavedEsi));
            // Additional observed texture field; the full vehicle layout is open.
            if (vehicle && *(DWORD*)(vehicle + 0x8f))
            {
                ClientSetRenderState(9, 2);
                return g_gameD3DDevice->SetTexture(Stage, *(IDirect3DBaseTexture9**)(vehicle + 0x8f));
            }
            if (*(DWORD*)(g_devicePlateManager + 0x20))
            {
                ClientSetRenderState(9, 2);
                return g_gameD3DDevice->SetTexture(Stage, *(IDirect3DBaseTexture9**)(g_devicePlateManager + 0x20));
            }
        }
    }
    return g_gameD3DDevice->SetTexture(Stage, pTexture);
}
#endif

// 0x00074720
HRESULT __stdcall IDirect3DDevice9Hook::GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD* pValue)
{
    return g_gameD3DDevice->GetTextureStageState(Stage, Type, pValue);
}

// 0x00074740
HRESULT __stdcall IDirect3DDevice9Hook::SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value)
{
    return g_gameD3DDevice->SetTextureStageState(Stage, Type, Value);
}

// 0x00074760
HRESULT __stdcall IDirect3DDevice9Hook::GetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD* pValue)
{
    return g_gameD3DDevice->GetSamplerState(Sampler, Type, pValue);
}

// 0x00074780
HRESULT __stdcall IDirect3DDevice9Hook::SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value)
{
    return g_gameD3DDevice->SetSamplerState(Sampler, Type, Value);
}

// 0x000747a0
HRESULT __stdcall IDirect3DDevice9Hook::ValidateDevice(DWORD* pNumPasses)
{
    return g_gameD3DDevice->ValidateDevice(pNumPasses);
}

// 0x000747c0
HRESULT __stdcall IDirect3DDevice9Hook::SetPaletteEntries(UINT PaletteNumber, CONST PALETTEENTRY* pEntries)
{
    return g_gameD3DDevice->SetPaletteEntries(PaletteNumber, pEntries);
}

// 0x000747e0
HRESULT __stdcall IDirect3DDevice9Hook::GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY* pEntries)
{
    return g_gameD3DDevice->GetPaletteEntries(PaletteNumber, pEntries);
}

// 0x00074800
HRESULT __stdcall IDirect3DDevice9Hook::SetCurrentTexturePalette(UINT PaletteNumber)
{
    return g_gameD3DDevice->SetCurrentTexturePalette(PaletteNumber);
}

// 0x00074820
HRESULT __stdcall IDirect3DDevice9Hook::GetCurrentTexturePalette(UINT* PaletteNumber)
{
    return g_gameD3DDevice->GetCurrentTexturePalette(PaletteNumber);
}

// 0x00074840
HRESULT __stdcall IDirect3DDevice9Hook::SetScissorRect(CONST RECT* pRect)
{
    return g_gameD3DDevice->SetScissorRect(pRect);
}

// 0x00074860
HRESULT __stdcall IDirect3DDevice9Hook::GetScissorRect(RECT* pRect)
{
    return g_gameD3DDevice->GetScissorRect(pRect);
}

// 0x00074880
HRESULT __stdcall IDirect3DDevice9Hook::SetSoftwareVertexProcessing(BOOL bSoftware)
{
    return g_gameD3DDevice->SetSoftwareVertexProcessing(bSoftware);
}

// 0x000748a0
BOOL __stdcall IDirect3DDevice9Hook::GetSoftwareVertexProcessing()
{
    return g_gameD3DDevice->GetSoftwareVertexProcessing();
}

// 0x000748c0
HRESULT __stdcall IDirect3DDevice9Hook::SetNPatchMode(float nSegments)
{
    return g_gameD3DDevice->SetNPatchMode(nSegments);
}

// 0x000748e0
float __stdcall IDirect3DDevice9Hook::GetNPatchMode()
{
    return g_gameD3DDevice->GetNPatchMode();
}

// 0x00074900
HRESULT __stdcall IDirect3DDevice9Hook::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)
{
    return g_gameD3DDevice->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
}

// 0x00074920
HRESULT __stdcall IDirect3DDevice9Hook::DrawIndexedPrimitive(D3DPRIMITIVETYPE argument0, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex,
                                                             UINT primCount)
{
    return g_gameD3DDevice->DrawIndexedPrimitive(argument0, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
}

// 0x00074940
HRESULT __stdcall IDirect3DDevice9Hook::DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
    return g_gameD3DDevice->DrawPrimitiveUP(PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride);
}

// 0x00074960
HRESULT __stdcall IDirect3DDevice9Hook::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertices, UINT PrimitiveCount, CONST void* pIndexData,
                                                               D3DFORMAT IndexDataFormat, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
    return g_gameD3DDevice->DrawIndexedPrimitiveUP(PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData, IndexDataFormat, pVertexStreamZeroData,
                                                   VertexStreamZeroStride);
}

// 0x00074980
HRESULT __stdcall IDirect3DDevice9Hook::ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer9* pDestBuffer,
                                                        IDirect3DVertexDeclaration9* pVertexDecl, DWORD Flags)
{
    return g_gameD3DDevice->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBuffer, pVertexDecl, Flags);
}

// 0x000749a0
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexDeclaration(CONST D3DVERTEXELEMENT9* pVertexElements, IDirect3DVertexDeclaration9** ppDecl)
{
    return g_gameD3DDevice->CreateVertexDeclaration(pVertexElements, ppDecl);
}

// 0x000749c0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl)
{
    return g_gameD3DDevice->SetVertexDeclaration(pDecl);
}

// 0x000749e0
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexDeclaration(IDirect3DVertexDeclaration9** ppDecl)
{
    return g_gameD3DDevice->GetVertexDeclaration(ppDecl);
}

// 0x00074a00
HRESULT __stdcall IDirect3DDevice9Hook::SetFVF(DWORD FVF)
{
    return g_gameD3DDevice->SetFVF(FVF);
}

// 0x00074a20
HRESULT __stdcall IDirect3DDevice9Hook::GetFVF(DWORD* pFVF)
{
    return g_gameD3DDevice->GetFVF(pFVF);
}

// 0x00074a40
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexShader(CONST DWORD* pFunction, IDirect3DVertexShader9** ppShader)
{
    return g_gameD3DDevice->CreateVertexShader(pFunction, ppShader);
}

// 0x00074a60
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShader(IDirect3DVertexShader9* pShader)
{
    return g_gameD3DDevice->SetVertexShader(pShader);
}

// 0x00074a80
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShader(IDirect3DVertexShader9** ppShader)
{
    return g_gameD3DDevice->GetVertexShader(ppShader);
}

// 0x00074aa0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount)
{
    return g_gameD3DDevice->SetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ac0
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount)
{
    return g_gameD3DDevice->GetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ae0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount)
{
    return g_gameD3DDevice->SetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074b00
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount)
{
    return g_gameD3DDevice->GetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074b20
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount)
{
    return g_gameD3DDevice->SetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074b40
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount)
{
    return g_gameD3DDevice->GetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074b60
HRESULT __stdcall IDirect3DDevice9Hook::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9* pStreamData, UINT OffsetInBytes, UINT Stride)
{
    return g_gameD3DDevice->SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride);
}

// 0x00074b80
HRESULT __stdcall IDirect3DDevice9Hook::GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9** ppStreamData, UINT* OffsetInBytes, UINT* pStride)
{
    return g_gameD3DDevice->GetStreamSource(StreamNumber, ppStreamData, OffsetInBytes, pStride);
}

// 0x00074ba0
HRESULT __stdcall IDirect3DDevice9Hook::SetStreamSourceFreq(UINT StreamNumber, UINT Divider)
{
    return g_gameD3DDevice->SetStreamSourceFreq(StreamNumber, Divider);
}

// 0x00074bc0
HRESULT __stdcall IDirect3DDevice9Hook::GetStreamSourceFreq(UINT StreamNumber, UINT* Divider)
{
    return g_gameD3DDevice->GetStreamSourceFreq(StreamNumber, Divider);
}

// 0x00074be0
HRESULT __stdcall IDirect3DDevice9Hook::SetIndices(IDirect3DIndexBuffer9* pIndexData)
{
    return g_gameD3DDevice->SetIndices(pIndexData);
}

// 0x00074c00
HRESULT __stdcall IDirect3DDevice9Hook::GetIndices(IDirect3DIndexBuffer9** ppIndexData)
{
    return g_gameD3DDevice->GetIndices(ppIndexData);
}

// 0x00074c20
HRESULT __stdcall IDirect3DDevice9Hook::CreatePixelShader(CONST DWORD* pFunction, IDirect3DPixelShader9** ppShader)
{
    return g_gameD3DDevice->CreatePixelShader(pFunction, ppShader);
}

// 0x00074c40
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShader(IDirect3DPixelShader9* pShader)
{
    return g_gameD3DDevice->SetPixelShader(pShader);
}

// 0x00074c60
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShader(IDirect3DPixelShader9** ppShader)
{
    return g_gameD3DDevice->GetPixelShader(ppShader);
}

// 0x00074c80
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount)
{
    return g_gameD3DDevice->SetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ca0
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount)
{
    return g_gameD3DDevice->GetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074cc0
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount)
{
    return g_gameD3DDevice->SetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074ce0
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount)
{
    return g_gameD3DDevice->GetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074d00
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount)
{
    return g_gameD3DDevice->SetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074d20
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount)
{
    return g_gameD3DDevice->GetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074d40
HRESULT __stdcall IDirect3DDevice9Hook::DrawRectPatch(UINT Handle, CONST float* pNumSegs, CONST D3DRECTPATCH_INFO* pRectPatchInfo)
{
    return g_gameD3DDevice->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo);
}

// 0x00074d60
HRESULT __stdcall IDirect3DDevice9Hook::DrawTriPatch(UINT Handle, CONST float* pNumSegs, CONST D3DTRIPATCH_INFO* pTriPatchInfo)
{
    return g_gameD3DDevice->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo);
}

// 0x00074d80
HRESULT __stdcall IDirect3DDevice9Hook::DeletePatch(UINT Handle)
{
    return g_gameD3DDevice->DeletePatch(Handle);
}

// 0x00074da0
HRESULT __stdcall IDirect3DDevice9Hook::CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9** ppQuery)
{
    return g_gameD3DDevice->CreateQuery(Type, ppQuery);
}

#if defined(MATCHING)
// 0x00074dc0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void ClientDrawLabels()
{
#if defined(MATCHING)
    static const char g_nametagNameFormat[] = "%s (%d)";
#endif
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 8
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        push ebx
        push ebp
        push esi
        push edi
        je L75032
        mov eax, dword ptr [eax + 0x3d5]
        mov cl, byte ptr [eax + 0x38]
        test cl, cl
        je L75032
        mov ecx, dword ptr [g_devicePlayerTags]
        call CPlayerTags::BeginLabel
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [g_pGame]
        mov ebx, dword ptr [edx + 8]
        push offset g_nametagLocalMatrix
        call CGame::GetPlayerPed
        mov ecx, eax
        call CEntity::GetMatrix
        mov eax, dword ptr [ebx + 0x22]
        xor edi, edi
        test eax, eax
        mov dword ptr [esp + 0x14], eax
        jl L75027
        _emit 0x8d
        _emit 0x49
        _emit 0x00 // lea ecx, [ecx]
    L74e30:
        cmp di, 0x3ec
        jae L7501a
        movzx eax, di
        mov ecx, dword ptr [ebx + eax*4 + 0xfd6]
        cmp ecx, 1
        lea eax, [ebx + eax*4]
        jne L7501a
        mov eax, dword ptr [eax + 0x26]
        test eax, eax
        je L7501a
        mov esi, dword ptr [eax + 8]
        test esi, esi
        je L7501a
        mov ebp, dword ptr [esi + 4]
        test ebp, ebp
        je L7501a
        mov al, byte ptr [esi + 0x1a]
        test al, al
        je L7501a
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        je L7501a
        mov ecx, ebp
        call CEntity::GetDistanceToCamera
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3d5]
        fcomp dword ptr [edx + 0x27]
        fnstsw ax
        test ah, 0x41
        jp L7501a
        cmp byte ptr [esi + 0x1a], 0x13
        jne L74ef0
        mov ecx, dword ptr [esi + 8]
        test ecx, ecx
        je L74ef0
        call CVehicle::IsRC
        test eax, eax
        je L74ef0
        mov ecx, dword ptr [esi + 8]
        push offset g_nametagVehicleMatrix
        call CEntity::GetMatrix
        mov eax, dword ptr [g_nametagVehicleMatrix+48]
        mov ecx, dword ptr [g_nametagVehicleMatrix+52]
        mov edx, dword ptr [g_nametagVehicleMatrix+56]
        mov dword ptr [g_nametagBone], eax
        mov dword ptr [g_nametagBone+4], ecx
        mov dword ptr [g_nametagBone+8], edx
        jmp L74f1e
    L74ef0:
        mov ecx, ebp
        call CEntity::DoesExist
        test eax, eax
        je L7501a
        xor eax, eax
        mov dword ptr [g_nametagBone], eax
        push offset g_nametagBone
        mov dword ptr [g_nametagBone+4], eax
        push 8
        mov ecx, ebp
        mov dword ptr [g_nametagBone+8], eax
        call CPed::GetBonePosition
    L74f1e:
        mov ecx, dword ptr [g_nametagBone]
        mov edx, dword ptr [g_nametagBone+4]
        mov eax, dword ptr [g_nametagBone+8]
        mov dword ptr [g_nametagDrawPosition], ecx
        mov dword ptr [g_nametagDrawPosition+4], edx
        mov dword ptr [g_nametagDrawPosition+8], eax
        call AimStuff::GetInternalAim
        mov edx, dword ptr [g_pNetGame]
        mov edx, dword ptr [edx + 0x3d5]
        xor ecx, ecx
        cmp byte ptr [edx + 0x2f], cl
        je L74fa3
        fld dword ptr [eax + 0x14]
        push ecx
        push 1
        push ecx
        push ecx
        push 1
        sub esp, 0x30
        fstp qword ptr [esp + 0x28]
        fld dword ptr [eax + 0x10]
        fstp qword ptr [esp + 0x20]
        fld dword ptr [eax + 0xc]
        fstp qword ptr [esp + 0x18]
        fld dword ptr [g_nametagDrawPosition+8]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [g_nametagDrawPosition+4]
        fstp qword ptr [esp + 8]
        fld dword ptr [g_nametagDrawPosition]
        fstp qword ptr [esp]
        push offset g_nametagLineOfSightCommand
        call Scripting::ProcessCommand
        add esp, 0x48
        mov ecx, eax
    L74fa3:
        mov eax, dword ptr [g_pNetGame]
        mov edx, dword ptr [eax + 0x3d5]
        mov al, byte ptr [edx + 0x2f]
        test al, al
        je L74fb9
        test ecx, ecx
        je L7501a
    L74fb9:
        push edi
        push edi
        mov ecx, ebx
        call CPlayerPool::GetName
        push eax
        push offset g_nametagNameFormat
        push offset g_nametagName
        call sprintf
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x10
        test eax, eax
        jne L7501a
        mov ecx, esi
        call CRemotePlayer::GetStatus
        push eax
        mov eax, dword ptr [g_pNetGame]
        xor ecx, ecx
        mov cl, byte ptr [eax + 0x234]
        push ecx
        mov ecx, ebp
        call CEntity::GetDistanceToCamera
        push ecx
        mov ecx, esi
        fstp dword ptr [esp]
        call CRemotePlayer::GetColorAsARGB
        mov ecx, dword ptr [g_devicePlayerTags]
        push eax
        push offset g_nametagName
        push offset g_nametagDrawPosition
        call CPlayerTags::DrawLabel
    L7501a:
        mov eax, dword ptr [esp + 0x14]
        inc edi
        cmp edi, eax
        jle L74e30
    L75027:
        mov ecx, dword ptr [g_devicePlayerTags]
        call CPlayerTags::EndLabel
    L75032:
        pop edi
        pop esi
        pop ebp
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x00074dc0
void ClientDrawLabels()
{
    if (!g_pNetGame || !((CNetGame*)g_pNetGame)->settings->showNameTags)
        return;
    g_devicePlayerTags->BeginLabel();
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CPlayerPool* players = *(CPlayerPool**)(pools + 8);
    g_pGame->GetPlayerPed()->GetMatrix(&g_nametagLocalMatrix);
    int highest = players->GetLargestId();
    for (int i = 0; i <= highest; i++)
    {
        WORD id = (WORD)i;
        if (players->IsConnected(id) != 1)
            continue;
        CPlayerInfo* info = players->players[id];
        if (!info)
            continue;
        CRemotePlayer* remote = info->remote;
        if (!remote)
            continue;
        CPed* ped = remote->GetPed();
        if (!ped || !remote->GetState() || !remote->m_state.showNameTag)
            continue;
        if (!(ped->GetDistanceToCamera() <= ((CNetGame*)g_pNetGame)->settings->nameTagDrawDistance))
            continue;
        if (remote->GetState() == 0x13 && remote->GetVehicle() && remote->GetVehicle()->IsRC())
        {
            remote->GetVehicle()->GetMatrix(&g_nametagVehicleMatrix);
            memcpy(&g_nametagBone, &g_nametagVehicleMatrix.position, 12);
        }
        else
        {
            if (!ped->DoesExist())
                continue;
            memset(&g_nametagBone, 0, 12);
            ped->GetBonePosition(8, &g_nametagBone);
        }
        memcpy(&g_nametagDrawPosition, &g_nametagBone, 12);
        CameraAim* aim = AimStuff::GetInternalAim();
        DWORD visible = 0;
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight)
            visible = Scripting::ProcessCommand(&g_nametagLineOfSightCommand, g_nametagDrawPosition.x, g_nametagDrawPosition.y, g_nametagDrawPosition.z, aim->source.x,
                                                aim->source.y, aim->source.z, 1, 0, 0, 1, 0);
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight && !visible)
            continue;
        sprintf(g_nametagName, g_nametagNameFormat, players->GetName(id), i);
        if (remote->m_state.rawFlag1c)
            continue;
        g_devicePlayerTags->DrawLabel(&g_nametagDrawPosition, g_nametagName, remote->GetColorAsARGB(), ped->GetDistanceToCamera(),
                                      ((CNetGame*)g_pNetGame)->showNameTagStatus, remote->GetStatus());
    }
    g_devicePlayerTags->EndLabel();
}
#endif

// 0x00075040
#if defined(MATCHING)
extern "C" void fn_4fd143b53a();
#pragma comment(linker, "/alternatename:_fn_4fd143b53a=??3@YAXPAX@Z")
extern "C" void ScreenshotEhHandlers();
extern "C" void __CxxFrameHandler();
__declspec(naked) void ClientCaptureScreenshot()
{
    static const char str_c1fed76c71[] = "Unable to save screenshot.";
    static const char str_54e9cb1bf6[] = "Screenshot Taken - sa-mp-%03i.png";
    __asm
    {
    push -1
    push offset ScreenshotEhHandlers + 8
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x38
    push ebx
    push ebp
    xor ebx, ebx
    push esi
    push edi
    mov dword ptr [g_renderScreenshotRequested], ebx
    mov dword ptr [esp + 0x44], 0xf
    mov dword ptr [esp + 0x40], ebx
    mov byte ptr [esp + 0x30], bl
    lea eax, [esp + 0x2c]
    push eax
    mov dword ptr [esp + 0x54], ebx
    call ClientFindScreenshotFilename
    mov ecx, dword ptr [g_gameD3DDevice]
    mov esi, dword ptr [GetSystemMetrics]
    mov ebp, dword ptr [ecx]
    add esp, 4
    push ebx
    lea edx, [esp + 0x14]
    push edx
    push 3
    push 0x15
    push 1
    mov edi, eax
    call esi
    push eax
    push ebx
    call esi
    push eax
    mov eax, dword ptr [g_gameD3DDevice]
    push eax
    call dword ptr [ebp + 0x90]
    mov edx, dword ptr [esp + 0x10]
    mov eax, dword ptr [g_gameD3DDevice]
    mov ecx, dword ptr [eax]
    push edx
    push ebx
    push eax
    call dword ptr [ecx + 0x84]
    test eax, eax
    mov esi, 0x10
    jl L75167
    lea eax, [esp + 0x14]
    mov dword ptr [esp + 0x14], ebx
    mov dword ptr [esp + 0x18], ebx
    _emit 0x8b
    _emit 0x0d
    _emit 0x1c
    _emit 0x7c
    _emit 0xc9
    _emit 0x00 // mov ecx, dword ptr [0xc97c1c]
    push eax
    push ecx
    call dword ptr [ClientToScreen]
    _emit 0xa1
    _emit 0x1c
    _emit 0x7c
    _emit 0xc9
    _emit 0x00 // mov eax, dword ptr [0xc97c1c]
    lea edx, [esp + 0x1c]
    push edx
    push eax
    call dword ptr [GetClientRect]
    mov eax, dword ptr [esp + 0x14]
    mov ecx, dword ptr [esp + 0x1c]
    mov ebp, dword ptr [esp + 0x24]
    mov edx, dword ptr [esp + 0x20]
    add ecx, eax
    add ebp, eax
    mov eax, dword ptr [esp + 0x18]
    mov dword ptr [esp + 0x1c], ecx
    mov ecx, dword ptr [esp + 0x28]
    add edx, eax
    add ecx, eax
    cmp dword ptr [esp + 0x44], esi
    mov eax, dword ptr [esp + 0x30]
    mov dword ptr [esp + 0x24], ebp
    mov dword ptr [esp + 0x20], edx
    mov dword ptr [esp + 0x28], ecx
    jae L7513e
    lea eax, [esp + 0x30]
L7513e:
    mov edx, dword ptr [esp + 0x10]
    lea ecx, [esp + 0x1c]
    push ecx
    push ebx
    push edx
    push 3
    push eax
    call D3DXSaveSurfaceToFileA
    mov eax, dword ptr [g_pChat]
    push edi
    push offset str_54e9cb1bf6
    push eax
    call CChat::AddInfoMessage
    add esp, 0xc
    jmp L7517b
L75167:
    mov ecx, dword ptr [g_pChat]
    push offset str_c1fed76c71
    push ecx
    call CChat::AddDebugMessage
    add esp, 8
L7517b:
    mov eax, dword ptr [esp + 0x44]
    pop edi
    cmp eax, esi
    pop esi
    pop ebp
    pop ebx
    jb L75194
    mov edx, dword ptr [esp + 0x20]
    push edx
    call fn_4fd143b53a
    add esp, 4
L75194:
    mov ecx, dword ptr [esp + 0x38]
    mov dword ptr fs:[0], ecx
    add esp, 0x44
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        g_renderScreenshotRequested = 0;
        std::string path;
        int index = ClientFindScreenshotFilename(&path);
        IDirect3DSurface9* surface;
        g_gameD3DDevice->CreateOffscreenPlainSurface(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH, &surface, 0);
        if (SUCCEEDED(g_gameD3DDevice->GetFrontBufferData(0, surface)))
        {
            POINT origin = {0, 0};
            ClientToScreen((*(HWND*)0x00c97c1c), &origin);
            RECT rect;
            GetClientRect((*(HWND*)0x00c97c1c), &rect);
            rect.left += origin.x;
            rect.right += origin.x;
            rect.top += origin.y;
            rect.bottom += origin.y;
            D3DXSaveSurfaceToFileA(path.c_str(), D3DXIFF_PNG, surface, 0, &rect);
            g_pChat->AddInfoMessage("Screenshot Taken - sa-mp-%03i.png", index);
        }
        else
            g_pChat->AddDebugMessage("Unable to save screenshot.");
        // Original does not release surface and does not check create/save HRESULTs.
    c_end:;
    }
}
#else
// 0x00075040
void ClientCaptureScreenshot()
{
    g_renderScreenshotRequested = 0;
    std::string path;
    int index = ClientFindScreenshotFilename(&path);
    IDirect3DSurface9* surface;
    g_gameD3DDevice->CreateOffscreenPlainSurface(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH, &surface, 0);
    if (SUCCEEDED(g_gameD3DDevice->GetFrontBufferData(0, surface)))
    {
        POINT origin = {0, 0};
        ClientToScreen((*(HWND*)0x00c97c1c), &origin);
        RECT rect;
        GetClientRect((*(HWND*)0x00c97c1c), &rect);
        rect.left += origin.x;
        rect.right += origin.x;
        rect.top += origin.y;
        rect.bottom += origin.y;
        D3DXSaveSurfaceToFileA(path.c_str(), D3DXIFF_PNG, surface, 0, &rect);
        g_pChat->AddInfoMessage("Screenshot Taken - sa-mp-%03i.png", index);
    }
    else
        g_pChat->AddDebugMessage("Unable to save screenshot.");
    // Original does not release surface and does not check create/save HRESULTs.
}
#endif

// 0x000751b0
#if defined(MATCHING)
extern "C" const float real_40000000;
#pragma comment(linker, "/alternatename:_real_40000000=__real@40000000")
extern "C" const float real_41a00000;
#pragma comment(linker, "/alternatename:_real_41a00000=__real@41a00000")
extern "C" void* fn_6e5ebb5962;
#pragma comment(linker, "/alternatename:_fn_6e5ebb5962=?g_renderGroundHeight@@3P6AMMM@ZA")
extern "C" const char str_8fd4fbcca7[];
#pragma comment(linker, "/alternatename:_str_8fd4fbcca7=??_C@_01NOFIACDB@w?$AA@")
extern "C" void __CxxFrameHandler();
extern "C" void g_presentBitStreamCtorAsm();
#pragma comment(linker, "/alternatename:_g_presentBitStreamCtorAsm=??0BitStream@RakNet@@QAE@XZ")
extern "C" void g_presentBitStreamDtorAsm();
#pragma comment(linker, "/alternatename:_g_presentBitStreamDtorAsm=??1BitStream@RakNet@@QAE@XZ")
extern "C" const DWORD g_presentEhInfo[9];
extern "C" void PresentEhHandlers();
__declspec(naked) HRESULT __stdcall IDirect3DDevice9Hook::Present(CONST RECT* source, CONST RECT* dest, HWND window, CONST RGNDATA* dirty)
{
    static const char str_ea0d1e822e[] = "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\012Distance: %.2fm\012PassengerSeats: %u\012cPos: %.3f,%.3f,%.3f\012sPos: %.3f,%.3f,%.3f";
    __asm
    {
    push ebp
    mov ebp, esp
    and esp, 0xfffffff8
    push -1
    push offset PresentEhHandlers + 0xb
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x280
    mov eax, dword ptr [g_renderScreenshotRequested]
    test eax, eax
    push ebx
    push esi
    push edi
    je L751e2
    call ClientCaptureScreenshot
L751e2:
    call ClientProcessMenuTransition
    mov ecx, dword ptr [g_pGame]
    call CGame::IsMenuVisible
    test eax, eax
    jne L755cb
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L75477
    mov eax, dword ptr [eax + 0x3de]
    mov esi, dword ptr [eax + 0xc]
    call ClientDrawPlayerTags
    call ClientDrawLabels
    mov ecx, dword ptr [g_renderAudioStream]
    test ecx, ecx
    je L75229
    call CAudioStream::DrawInfo
L75229:
    mov al, byte ptr [g_renderShowVehicleInfo]
    test al, al
    je L753ae
    mov ecx, dword ptr [g_deviceLabel]
    test ecx, ecx
    je L75245
    call CLabel::Begin
L75245:
    xor eax, eax
    lea edi, [esi + 0x11ad8]
    add esi, 0x3074
    xor ebx, ebx
    cmp ax, 0x7d0
    mov dword ptr [esp + 0x14], eax
    mov dword ptr [esp + 0x10], esi
    jae L7537d
L75267:
    mov eax, dword ptr [esi]
    cmp eax, 1
    jne L7537d
    test eax, eax
    je L7537d
    mov esi, dword ptr [esi - 0x1f40]
    test esi, esi
    je L7537d
    mov ecx, esi
    call CEntity::GetDistanceToLocalPlayer
    fcomp dword ptr [real_41a00000]
    fnstsw ax
    test ah, 0x41
    jp L7537d
    lea ecx, [esp + 0x28]
    push ecx
    mov ecx, esi
    call CEntity::GetMatrix
    fld dword ptr [edi + 4]
    mov ecx, dword ptr [esp + 0x60]
    mov edx, dword ptr [esp + 0x58]
    mov eax, dword ptr [esp + 0x5c]
    sub esp, 0x30
    fstp qword ptr [esp + 0x28]
    mov dword ptr [esp + 0x54], ecx
    fld dword ptr [edi]
    mov ecx, esi
    fstp qword ptr [esp + 0x20]
    mov dword ptr [esp + 0x4c], edx
    fld dword ptr [edi - 4]
    mov dword ptr [esp + 0x50], eax
    fstp qword ptr [esp + 0x18]
    fld dword ptr [esp + 0x90]
    fstp qword ptr [esp + 0x10]
    fld dword ptr [esp + 0x8c]
    fstp qword ptr [esp + 8]
    fld dword ptr [esp + 0x88]
    fstp qword ptr [esp]
    call CVehicle::GetMaxPassengers
    movzx edx, al
    push edx
    mov ecx, esi
    call CEntity::GetDistanceToLocalPlayer
    sub esp, 8
    mov ecx, esi
    fstp qword ptr [esp]
    call CEntity::GetModelIndex
    mov ecx, dword ptr [g_pGame]
    movzx edx, byte ptr [eax + ecx - 0x122]
    push edx
    mov ecx, esi
    call CVehicle::GetHealth
    sub esp, 8
    mov ecx, esi
    fstp qword ptr [esp]
    call CVehicle::GetSubtype
    push eax
    mov ecx, esi
    call CEntity::GetModelIndex
    push eax
    push ebx
    lea eax, [esp + 0x1d4]
    push offset str_ea0d1e822e
    push eax
    call sprintf
    add esp, 0x5c
    push 0
    push 1
    push 0xff358bd4
    lea ecx, [esp + 0x18c]
    push ecx
    mov ecx, dword ptr [g_deviceLabel]
    lea edx, [esp + 0x2c]
    push edx
    call CLabel::Draw
L7537d:
    mov eax, dword ptr [esp + 0x14]
    mov esi, dword ptr [esp + 0x10]
    inc eax
    add esi, 4
    inc ebx
    add edi, 0xc
    cmp ax, 0x7d0
    mov dword ptr [esp + 0x14], eax
    mov dword ptr [esp + 0x10], esi
    jb L75267
    mov ecx, dword ptr [g_deviceLabel]
    test ecx, ecx
    je L753ae
    call CLabel::End
L753ae:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L75477
    mov eax, dword ptr [g_deviceScoreboard]
    cmp dword ptr [eax], 0
    je L753e2
    mov ecx, dword ptr [g_pGame]
    push 0
    call CGame::EnableHUD
    mov ecx, dword ptr [g_deviceScoreboard]
    call CScoreboard::Draw
    jmp L756e6
L753e2:
    mov esi, dword ptr [GetAsyncKeyState]
    push 0x74
    call esi
    test ax, ax
    mov eax, dword ptr [g_pNetGame]
    je L75424
    cmp dword ptr [eax + 0x3cd], 5
    jne L75424
    mov ecx, dword ptr [g_pGame]
    push 0
    call CGame::EnableHUD
    mov ecx, dword ptr [g_renderNetStats]
    test ecx, ecx
    je L756e6
    call CNetStats::Draw
    jmp L756e6
L75424:
    test eax, eax
    je L75477
    push 0x79
    call esi
    test ax, ax
    je L75456
    mov ecx, dword ptr [g_pGame]
    push 0
    call CGame::EnableHUD
    mov ecx, dword ptr [g_renderServerNetStats]
    test ecx, ecx
    je L756e6
    call CSrvNetStats::Draw
    jmp L756e6
L75456:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L75477
    push 0x70
    call esi
    test ax, ax
    je L75477
    mov ecx, dword ptr [g_renderHelp]
    test ecx, ecx
    je L75477
    call CHelpDialog::Show
L75477:
    mov ecx, dword ptr [g_pChat]
    mov eax, dword ptr [ecx + 8]
    test eax, eax
    mov ecx, dword ptr [g_pGame]
    je L7548e
    push 1
    jmp L75490
L7548e:
    push 0
L75490:
    call CGame::EnableHUD
    mov ecx, dword ptr [g_pGame]
    test ecx, ecx
    je L754ce
    call CGame::GetPlayerPed
    test eax, eax
    je L754ce
    mov ecx, dword ptr [g_pGame]
    call CGame::GetPlayerPed
    mov ecx, eax
    call CPed::GetDrunkLevel
    cmp eax, 0x1388
    jle L754ce
    mov ecx, dword ptr [g_pGame]
    push 0
    call CGame::EnableHUD
L754ce:
    mov ecx, dword ptr [g_renderChatBubble]
    test ecx, ecx
    je L754dd
    call CChatBubble::Draw
L754dd:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L754f8
    mov edx, dword ptr [eax + 0x3de]
    mov ecx, dword ptr [edx + 0x1c]
    test ecx, ecx
    je L754f8
    call CLabelPool::Draw
L754f8:
    mov ecx, dword ptr [g_pChat]
    test ecx, ecx
    je L75507
    call CChat::Draw
L75507:
    mov ecx, dword ptr [g_pInput]
    test ecx, ecx
    je L75516
    call CInput::EnableCursor
L75516:
    mov ecx, dword ptr [g_deviceDeathWindow]
    test ecx, ecx
    je L75525
    call CDeathWindow::Draw
L75525:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L7556d
    mov ecx, dword ptr [g_renderDialog]
    test ecx, ecx
    je L7553d
    call CDialog::Draw
L7553d:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L7556d
    mov ecx, dword ptr [g_renderPanel]
    test ecx, ecx
    je L75555
    call CRenderPanel::Draw
L75555:
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L7556d
    mov ecx, dword ptr [g_renderDownloadWindow]
    test ecx, ecx
    je L7556d
    call CDownloadWindow::Draw
L7556d:
    mov ecx, dword ptr [g_renderFirstDialog]
    test ecx, ecx
    je L75581
    push 0x41200000
    call CDXUTDialog::OnRender
L75581:
    mov ecx, dword ptr [g_renderSecondDialog]
    test ecx, ecx
    je L75595
    push 0x41200000
    call CDXUTDialog::OnRender
L75595:
    mov ecx, dword ptr [g_deviceObjectEdit]
    test ecx, ecx
    je L755a4
    call CObjectEdit::Render
L755a4:
    mov ecx, dword ptr [g_renderObjectSelection]
    test ecx, ecx
    je L755b3
    call CObjectSelection::Draw
L755b3:
    mov ecx, dword ptr [g_renderTextDrawSelection]
    test ecx, ecx
    je L756e6
    call CTextDrawSelection::Process
    jmp L756e6
L755cb:
    mov ecx, dword ptr [g_pGame]
    call CGame::IsMenuVisible
    test eax, eax
    je L756e6
    mov eax, dword ptr [g_pNetGame]
    test eax, eax
    je L756e6
    _emit 0xa1
    _emit 0x74
    _emit 0x67
    _emit 0xba
    _emit 0x00 // mov eax, dword ptr [0xba6774]
    test eax, eax
    je L756e6
    push 2
    call dword ptr [GetAsyncKeyState]
    test al, 1
    je L756e6
    _emit 0xa0
    _emit 0x98
    _emit 0x82
    _emit 0xba
    _emit 0x00 // mov al, byte ptr [0xba8298]
    test al, al
    jne L756e6
    mov eax, 0xba873d
    mov ecx, 0xaf
    nop
L75620:
    cmp word ptr [eax], 0x1203
    jne L75635
    mov edx, dword ptr [eax - 0x1d]
    mov dword ptr [esp + 0x14], edx
    mov edx, dword ptr [eax - 0x19]
    mov dword ptr [esp + 0x10], edx
L75635:
    add eax, 0x28
    dec ecx
    jne L75620
    lea ecx, [esp + 0x68]
    call g_presentBitStreamCtorAsm
    mov eax, dword ptr [esp + 0x14]
    push 1
    push 0x20
    lea ecx, [esp + 0x20]
    push ecx
    lea ecx, [esp + 0x74]
    mov dword ptr [esp + 0x2a0], 0
    mov dword ptr [esp + 0x24], eax
    call RakNet::BitStream::WriteBits
    mov edx, dword ptr [esp + 0x10]
    push 1
    push 0x20
    lea eax, [esp + 0x20]
    push eax
    lea ecx, [esp + 0x74]
    mov dword ptr [esp + 0x24], edx
    call RakNet::BitStream::WriteBits
    mov ecx, dword ptr [esp + 0x10]
    mov edx, dword ptr [esp + 0x14]
    push ecx
    push edx
    call dword ptr [fn_6e5ebb5962]
    fadd dword ptr [real_40000000]
    add esp, 8
    push 1
    push 0x20
    fstp dword ptr [esp + 0x20]
    lea eax, [esp + 0x20]
    push eax
    lea ecx, [esp + 0x74]
    call RakNet::BitStream::WriteBits
    mov ecx, dword ptr [g_pNetGame]
    mov ecx, dword ptr [ecx + 0x2c]
    mov edx, dword ptr [ecx]
    push 0
    push 0
    push 8
    push 1
    lea eax, [esp + 0x78]
    push eax
    push offset str_8fd4fbcca7
    call dword ptr [edx + 0x64]
    lea ecx, [esp + 0x68]
    mov dword ptr [esp + 0x294], 0xffffffff
    call RakNet::BitStream::~BitStream
L756e6:
    mov eax, dword ptr [g_clientSettings]
    test eax, eax
    je L756f4
    call GameDebugDraw
L756f4:
    call GameDeviceIntegrityCycle
    mov edx, dword ptr [ebp + 0x18]
    mov eax, dword ptr [g_gameD3DDevice]
    mov ecx, dword ptr [eax]
    push edx
    mov edx, dword ptr [ebp + 0x14]
    push edx
    mov edx, dword ptr [ebp + 0x10]
    push edx
    mov edx, dword ptr [ebp + 0xc]
    push edx
    push eax
    call dword ptr [ecx + 0x44]
    mov esi, eax
    call GameDeviceIntegrityCycle
    mov ecx, dword ptr [esp + 0x28c]
    pop edi
    mov eax, esi
    pop esi
    mov dword ptr fs:[0], ecx
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0x14
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        if (g_renderScreenshotRequested)
            ClientCaptureScreenshot();
        ClientProcessMenuTransition();
        if (!g_pGame->IsMenuVisible())
        {
            if (g_pNetGame)
            {
                CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
                ClientDrawPlayerTags();
                ClientDrawLabels();
                if (g_renderAudioStream)
                    g_renderAudioStream->DrawInfo();
                if (g_renderShowVehicleInfo)
                {
                    if (g_deviceLabel)
                        g_deviceLabel->Begin();
                    for (WORD i = 0; i < 2000; i++)
                    {
                        if (vehicles->DoesExist(i) != TRUE)
                            continue;
                        CVehicle* vehicle = vehicles->Get(i);
                        if (!vehicle)
                            continue;
                        CEntity* entity = (CEntity*)vehicle;
                        if (entity->GetDistanceToLocalPlayer() <= 20.0f)
                        {
                            CMatrix matrix;
                            entity->GetMatrix(&matrix);
                            CVector position = matrix.position;
                            CVector* sync = (CVector*)((BYTE*)vehicles + 0x11ad4 + i * 12);
                            char text[256];
                            sprintf(text, "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\nDistance: %.2fm\nPassengerSeats: %u\ncPos: %.3f,%.3f,%.3f\nsPos: %.3f,%.3f,%.3f", i,
                                    entity->GetModelIndex(), vehicle->GetSubtype(), vehicle->GetHealth(), g_pGame->m_aKeepLoadedVehicleModels[entity->GetModelIndex() - 400],
                                    entity->GetDistanceToLocalPlayer(), vehicle->GetMaxPassengers(), matrix.position.x, matrix.position.y, matrix.position.z, sync->x, sync->y,
                                    sync->z);
                            g_deviceLabel->Draw(&position, text, 0xff358bd4, TRUE, FALSE);
                        }
                    }
                    if (g_deviceLabel)
                        g_deviceLabel->End();
                }
                if (g_pNetGame)
                {
                    if (*(DWORD*)g_deviceScoreboard)
                    {
                        g_pGame->EnableHUD(FALSE);
                        g_deviceScoreboard->Draw();
                        goto present;
                    }
                    SHORT key = GetAsyncKeyState(VK_F5);
                    if (key && *(DWORD*)((BYTE*)g_pNetGame + 0x3cd) == 5)
                    {
                        g_pGame->EnableHUD(FALSE);
                        if (g_renderNetStats)
                            g_renderNetStats->Draw();
                        goto present;
                    }
                    if (g_pNetGame)
                    {
                        key = GetAsyncKeyState(VK_F10);
                        if (key)
                        {
                            g_pGame->EnableHUD(FALSE);
                            if (g_renderServerNetStats)
                                g_renderServerNetStats->Draw();
                            goto present;
                        }
                        if (g_pNetGame && GetAsyncKeyState(VK_F1) && g_renderHelp)
                            g_renderHelp->Show();
                    }
                }
            }
            if (g_pChat->m_nMode)
                g_pGame->EnableHUD(TRUE);
            else
                g_pGame->EnableHUD(FALSE);
            if (g_pGame && g_pGame->GetPlayerPed() && (int)g_pGame->GetPlayerPed()->GetDrunkLevel() > 5000)
                g_pGame->EnableHUD(FALSE);
            if (g_renderChatBubble)
                g_renderChatBubble->Draw();
            if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))
                (*(CLabelPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))->Draw();
            if (g_pChat)
                g_pChat->Draw();
            if (g_pInput)
                g_pInput->EnableCursor();
            if (g_deviceDeathWindow)
                ((CDeathWindow*)g_deviceDeathWindow)->Draw();
            if (g_pNetGame)
            {
                if (g_renderDialog)
                    g_renderDialog->Draw();
                if (g_pNetGame)
                {
                    if (g_renderPanel)
                        g_renderPanel->Draw();
                    if (g_pNetGame && g_renderDownloadWindow)
                        g_renderDownloadWindow->Draw();
                }
            }
            if (g_renderFirstDialog)
                g_renderFirstDialog->OnRender(10.0f);
            if (g_renderSecondDialog)
                g_renderSecondDialog->OnRender(10.0f);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->Render();
            if (g_renderObjectSelection)
                g_renderObjectSelection->Draw();
            if (g_renderTextDrawSelection)
                g_renderTextDrawSelection->Process();
        }
        else if (g_pGame->IsMenuVisible() && g_pNetGame && *(DWORD*)0xba6774 && (GetAsyncKeyState(VK_RBUTTON) & 1) && !*(BYTE*)0xba8298)
        {
            // native leaves both coordinates uninitialized if no marker matches
            float x, y;
            BYTE* marker = (BYTE*)0xba873d;
            int count = 175;
            do
            {
                if (*(WORD*)marker == 0x1203)
                {
                    x = *(float*)(marker - 0x1d);
                    y = *(float*)(marker - 0x19);
                }
                marker += 40;
            } while (--count);
            RakNet::BitStream stream;
            stream.Write(x);
            stream.Write(y);
            float z = g_renderGroundHeight(x, y) + 2.0f;
            stream.Write(z);
            (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_renderMapClickRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
        }
    present:
        if (g_clientSettings.debug)
            GameDebugDraw();
        GameDeviceIntegrityCycle();
        HRESULT result = g_gameD3DDevice->Present(source, dest, window, dirty);
        GameDeviceIntegrityCycle();
        { (void)(result); goto c_end; }
    c_end:;
    }
}
#else
// 0x000751b0
HRESULT __stdcall IDirect3DDevice9Hook::Present(CONST RECT* source, CONST RECT* dest, HWND window, CONST RGNDATA* dirty)
{
    if (g_renderScreenshotRequested)
        ClientCaptureScreenshot();
    ClientProcessMenuTransition();
    if (!g_pGame->IsMenuVisible())
    {
        if (g_pNetGame)
        {
            CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
            ClientDrawPlayerTags();
            ClientDrawLabels();
            if (g_renderAudioStream)
                g_renderAudioStream->DrawInfo();
            if (g_renderShowVehicleInfo)
            {
                if (g_deviceLabel)
                    g_deviceLabel->Begin();
                for (WORD i = 0; i < 2000; i++)
                {
                    if (vehicles->DoesExist(i) != TRUE)
                        continue;
                    CVehicle* vehicle = vehicles->Get(i);
                    if (!vehicle)
                        continue;
                    CEntity* entity = (CEntity*)vehicle;
                    if (entity->GetDistanceToLocalPlayer() <= 20.0f)
                    {
                        CMatrix matrix;
                        entity->GetMatrix(&matrix);
                        CVector position = matrix.position;
                        CVector* sync = (CVector*)((BYTE*)vehicles + 0x11ad4 + i * 12);
                        char text[256];
                        sprintf(text, "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\nDistance: %.2fm\nPassengerSeats: %u\ncPos: %.3f,%.3f,%.3f\nsPos: %.3f,%.3f,%.3f", i,
                                entity->GetModelIndex(), vehicle->GetSubtype(), vehicle->GetHealth(), g_pGame->m_aKeepLoadedVehicleModels[entity->GetModelIndex() - 400],
                                entity->GetDistanceToLocalPlayer(), vehicle->GetMaxPassengers(), matrix.position.x, matrix.position.y, matrix.position.z, sync->x, sync->y,
                                sync->z);
                        g_deviceLabel->Draw(&position, text, 0xff358bd4, TRUE, FALSE);
                    }
                }
                if (g_deviceLabel)
                    g_deviceLabel->End();
            }
            if (g_pNetGame)
            {
                if (*(DWORD*)g_deviceScoreboard)
                {
                    g_pGame->EnableHUD(FALSE);
                    g_deviceScoreboard->Draw();
                    goto present;
                }
                SHORT key = GetAsyncKeyState(VK_F5);
                if (key && *(DWORD*)((BYTE*)g_pNetGame + 0x3cd) == 5)
                {
                    g_pGame->EnableHUD(FALSE);
                    if (g_renderNetStats)
                        g_renderNetStats->Draw();
                    goto present;
                }
                if (g_pNetGame)
                {
                    key = GetAsyncKeyState(VK_F10);
                    if (key)
                    {
                        g_pGame->EnableHUD(FALSE);
                        if (g_renderServerNetStats)
                            g_renderServerNetStats->Draw();
                        goto present;
                    }
                    if (g_pNetGame && GetAsyncKeyState(VK_F1) && g_renderHelp)
                        g_renderHelp->Show();
                }
            }
        }
        if (g_pChat->m_nMode)
            g_pGame->EnableHUD(TRUE);
        else
            g_pGame->EnableHUD(FALSE);
        if (g_pGame && g_pGame->GetPlayerPed() && (int)g_pGame->GetPlayerPed()->GetDrunkLevel() > 5000)
            g_pGame->EnableHUD(FALSE);
        if (g_renderChatBubble)
            g_renderChatBubble->Draw();
        if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))
            (*(CLabelPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x1c))->Draw();
        if (g_pChat)
            g_pChat->Draw();
        if (g_pInput)
            g_pInput->EnableCursor();
        if (g_deviceDeathWindow)
            ((CDeathWindow*)g_deviceDeathWindow)->Draw();
        if (g_pNetGame)
        {
            if (g_renderDialog)
                g_renderDialog->Draw();
            if (g_pNetGame)
            {
                if (g_renderPanel)
                    g_renderPanel->Draw();
                if (g_pNetGame && g_renderDownloadWindow)
                    g_renderDownloadWindow->Draw();
            }
        }
        if (g_renderFirstDialog)
            g_renderFirstDialog->OnRender(10.0f);
        if (g_renderSecondDialog)
            g_renderSecondDialog->OnRender(10.0f);
        if (g_deviceObjectEdit)
            ((CObjectEdit*)g_deviceObjectEdit)->Render();
        if (g_renderObjectSelection)
            g_renderObjectSelection->Draw();
        if (g_renderTextDrawSelection)
            g_renderTextDrawSelection->Process();
    }
    else if (g_pGame->IsMenuVisible() && g_pNetGame && *(DWORD*)0xba6774 && (GetAsyncKeyState(VK_RBUTTON) & 1) && !*(BYTE*)0xba8298)
    {
        // native leaves both coordinates uninitialized if no marker matches
        float x, y;
        BYTE* marker = (BYTE*)0xba873d;
        int count = 175;
        do
        {
            if (*(WORD*)marker == 0x1203)
            {
                x = *(float*)(marker - 0x1d);
                y = *(float*)(marker - 0x19);
            }
            marker += 40;
        } while (--count);
        RakNet::BitStream stream;
        stream.Write(x);
        stream.Write(y);
        float z = g_renderGroundHeight(x, y) + 2.0f;
        stream.Write(z);
        (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_renderMapClickRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
present:
    if (g_clientSettings.debug)
        GameDebugDraw();
    GameDeviceIntegrityCycle();
    HRESULT result = g_gameD3DDevice->Present(source, dest, window, dirty);
    GameDeviceIntegrityCycle();
    return result;
}
#endif

#if defined(MATCHING)
#pragma code_seg(".text$x")
extern "C" void g_screenshotStringDtorAsm();
#pragma comment(linker, "/alternatename:_g_screenshotStringDtorAsm=??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ")
extern "C" const DWORD g_screenshotEhInfo[9];
// 0x00116240
extern "C" __declspec(naked) void ScreenshotEhHandlers()
{
    __asm
    {
        lea ecx, [ebp - 0x28]
        jmp g_screenshotStringDtorAsm
        mov eax, offset g_screenshotEhInfo + 8
        jmp __CxxFrameHandler
    }
}
// 0x00116260
extern "C" __declspec(naked) void PresentEhHandlers()
{
    __asm
    {
        lea ecx, [ebp - 0x230]
        jmp g_presentBitStreamDtorAsm
        mov eax, offset g_presentEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma code_seg()
#pragma const_seg(".xdata$x")
// 0x001388e4
extern "C" const DWORD g_screenshotEhInfo[9] = { 0xffffffff, (DWORD)ScreenshotEhHandlers, 0x19930520, 1, (DWORD)g_screenshotEhInfo, 0, 0, 0, 0 };
// 0x00138908
extern "C" const DWORD g_presentEhInfo[9] = { 0xffffffff, (DWORD)PresentEhHandlers, 0x19930520, 1, (DWORD)g_presentEhInfo, 0, 0, 0, 0 };
#pragma const_seg()
#endif
