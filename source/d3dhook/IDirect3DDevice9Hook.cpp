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
CMatrix g_nametagUnusedMatrices[5] = {0};
#endif
// 0x0017eb08
char g_nametagName[128] = {0};
// 0x0017eb88
CMatrix g_nametagLocalMatrix = {0};
#if defined(MATCHING)
// 0x0017ebc8
DWORD g_unused17EBC8 = 0;
#endif
// 0x0017ebcc
CVector g_nametagBone = {0};
#if defined(MATCHING)
// 0x0017ebd8
DWORD g_unused17EBD8 = 0;
// 0x0017ebdc
DWORD g_unused17EBDC = 0;
#endif
// 0x0017ebe0
BYTE g_renderMenuWasVisible = 0;
#if defined(MATCHING)
// 0x0017ebe4
CVector g_nametagUnusedVector = {0};
#endif
// 0x0017ebf0
DWORD g_deviceMaterialIndex = 0;
// 0x0017ebf4
CVector g_nametagDrawPosition = {0};
// 0x0017ec00
D3DXMATRIX g_deviceViewMatrix;
// 0x0017ec40
D3DXMATRIX g_deviceProjectionMatrix;
// 0x0017ec80
D3DXMATRIX g_deviceWorldMatrix;
// 0x0011c7a4
const Scripting::OpcodeInfo g_nametagLineOfSightCommand = {0x6bd, "ffffffiiiii"};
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
    const D3DXMATRIX* projection = &g_deviceProjectionMatrix;
    D3DXVECTOR3 v;
    v.x = (((2.0f * point.x) / description.Width) - 1) / projection->_11;
    v.y = -(((2.0f * point.y) / description.Height) - 1) / projection->_22;
    v.z = 1.0f;
    D3DXMATRIX worldView = g_deviceWorldMatrix * g_deviceViewMatrix;
    D3DXMATRIX m;
    D3DXMatrixInverse(&m, 0, &worldView);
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
        g_deviceViewMatrix = *mat;
        break;
    case D3DTS_PROJECTION:
        g_deviceProjectionMatrix = *mat;
        break;
    case D3DTS_WORLD:
        g_deviceWorldMatrix = *mat;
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

// 0x000745e0
// the original calls CVehiclePool::Get here instead of inlining it
#pragma inline_depth(0)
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
#pragma inline_depth()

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
        g_nametagDrawPosition.x = g_nametagBone.x;
        g_nametagDrawPosition.y = g_nametagBone.y;
        g_nametagDrawPosition.z = g_nametagBone.z;
        CameraAim* aim = AimStuff::GetInternalAim();
        int visible = 0;
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight)
            visible = Scripting::ProcessCommand(&g_nametagLineOfSightCommand, g_nametagDrawPosition.x, g_nametagDrawPosition.y, g_nametagDrawPosition.z, aim->source.x,
                                                aim->source.y, aim->source.z, 1, 0, 0, 1, 0);
        if (((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight && !visible)
            continue;
        sprintf(g_nametagName, "%s (%d)", players->GetName(id), i);
        if (remote->m_state.rawFlag1c)
            continue;
        g_devicePlayerTags->DrawLabel(&g_nametagDrawPosition, g_nametagName, remote->GetColorAsARGB(), ped->GetDistanceToCamera(),
                                      ((CNetGame*)g_pNetGame)->showNameTagStatus, remote->GetStatus());
    }
    g_devicePlayerTags->EndLabel();
}

// 0x00075040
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

// 0x000751b0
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
                        char text[260];
                        sprintf(text, "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\nDistance: %.2fm\nPassengerSeats: %u\ncPos: %.3f,%.3f,%.3f\nsPos: %.3f,%.3f,%.3f", i,
                                entity->GetModelIndex(), vehicle->GetSubtype(), vehicle->GetHealth(), g_pGame->m_aKeepLoadedVehicleModels[entity->GetModelIndex() - 400],
                                entity->GetDistanceToLocalPlayer(), vehicle->GetMaxPassengers(), matrix.position.x, matrix.position.y, matrix.position.z, vehicles->spawnPosition[i].x,
                                vehicles->spawnPosition[i].y, vehicles->spawnPosition[i].z);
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
        // both coordinates stay uninitialized if no marker matches
        float x, y;
        for (int i = 0; i < 0xaf * 0x28; i += 0x28)
        {
            if (*(short*)(0xba873d + i) == 4611)
            {
                float* pos = (float*)(0xba86f8 + 0x28 + i);
                x = *pos;
                y = *(pos + 1);
            }
        }
        RakNet::BitStream stream;
        stream.Write(x);
        stream.Write(y);
        stream.Write(g_renderGroundHeight(x, y) + 2.0f);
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
