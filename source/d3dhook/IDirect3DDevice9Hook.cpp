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
#include "net/samprpc.h"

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
extern CLicensePlate* g_devicePlateManager;
extern CChatBubble* g_renderChatBubble;
extern CHelpDialog* pHelpDialog;
extern CSvrNetStats* pSvrNetStats;
extern CNetStats* pNetStats;
extern CTextDrawSelection* g_renderTextDrawSelection;
extern CObjectSelection* g_renderObjectSelection;
extern CDownloadWindow* g_renderDownloadWindow;
extern CRenderPanel* g_renderPanel;
extern CDialog* g_renderDialog;
// 0x00140bdc
GroundHeightFunction FindGroundZForCoord = (GroundHeightFunction)0x569660; // GTA SA virtual address.
// 0x0017e988
MATRIX4X4 g_nametagVehicleMatrix = {0};
// 0x0017e9c8
MATRIX4X4 g_nametagUnusedMatrices[5] = {0};
// 0x0017eb08
char g_nametagName[128] = {0};
// 0x0017eb88
MATRIX4X4 g_nametagLocalMatrix = {0};
// 0x0017ebc8
DWORD g_unused17EBC8 = 0;
// 0x0017ebcc
VECTOR g_nametagBone = {0};
// 0x0017ebd8
DWORD g_unused17EBD8 = 0;
// 0x0017ebdc
DWORD g_unused17EBDC = 0;
// 0x0017ebe0
BYTE g_renderMenuWasVisible = 0;
// 0x0017ebe4
VECTOR g_nametagUnusedVector = {0};
// 0x0017ebf0
DWORD g_deviceMaterialIndex = 0;
// 0x0017ebf4
VECTOR g_nametagDrawPosition = {0};
// 0x0017ec00
D3DXMATRIX g_deviceViewMatrix;
// 0x0017ec40
D3DXMATRIX g_deviceProjectionMatrix;
// 0x0017ec80
D3DXMATRIX g_deviceWorldMatrix;
// 0x0011c7a4
const SCRIPT_COMMAND g_nametagLineOfSightCommand = {0x6bd, "ffffffiiiii"};
extern void* g_devicePlateTexture;
extern CAudioStream* g_renderAudioStream;
extern CDXUTDialog* pGameUI;
extern CDXUTDialog* g_renderSecondDialog;

// 0x000739e0
void __cdecl ObjectEditBuildCursorRay(float rayLength, VECTOR* origin, VECTOR* end)
{
    IDirect3DSurface9* surface = 0;
    D3DSURFACE_DESC description;
    pD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &surface);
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
    end->X = v.x * m._11 + v.y * m._21 + v.z * m._31;
    end->Y = v.x * m._12 + v.y * m._22 + v.z * m._32;
    end->Z = v.x * m._13 + v.y * m._23 + v.z * m._33;
    origin->X = m._41;
    origin->Y = m._42;
    origin->Z = m._43;
    end->X = rayLength * end->X + origin->X;
    end->Y = rayLength * end->Y + origin->Y;
    end->Z = rayLength * end->Z + origin->Z;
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
void RenderPlayerTags()
{
    if (!pNetGame || !pNetGame->m_pSettings->m_bShowPlayerTags)
        return;
    CNetGamePools* pools = pNetGame->m_pPools;
    CPlayerPool* players = pools->m_pPlayerPool;
    pGame->FindPlayerPed()->GetMatrix(&g_nametagLocalMatrix);
    pNewPlayerTags->BeginHealthBar();
    int highest = players->GetLargestId();
    for (int i = 0; i <= highest; i++)
    {
        WORD id = (WORD)i;
        if (players->GetSlotState(id) != 1)
            continue;
        CPlayerInfo* info = players->m_pPlayers[id];
        if (!info)
            continue;
        CRemotePlayer* remote = info->m_pPlayer;
        if (!remote)
            continue;
        CPlayerPed* ped = remote->GetPlayerPed();
        if (!ped || !remote->GetState() || !remote->m_state.m_bShowNameTag)
            continue;
        if (!(ped->GetDistanceToCamera() <= pNetGame->m_pSettings->m_fNameTagDrawDistance))
            continue;
        if (remote->GetState() == 0x13 && remote->GetVehicle() && remote->GetVehicle()->IsRCVehicle())
        {
            remote->GetVehicle()->GetMatrix(&g_nametagVehicleMatrix);
            memcpy(&g_nametagBone, &g_nametagVehicleMatrix.pos, 12);
        }
        else
        {
            if (!ped->DoesExist())
                continue;
            memset(&g_nametagBone, 0, 12);
            ped->GetBonePosition(8, &g_nametagBone);
        }
        memcpy(&g_nametagDrawPosition, &g_nametagBone, 12);
        CAMERA_AIM* aim = GameGetInternalAim();
        DWORD visible = 0;
        if (pNetGame->m_pSettings->m_bNameTagLineOfSight)
            visible = ScriptCommand(&g_nametagLineOfSightCommand, g_nametagDrawPosition.X, g_nametagDrawPosition.Y, g_nametagDrawPosition.Z, aim->source.x,
                                                aim->source.y, aim->source.z, 1, 0, 0, 1, 0);
        if (pNetGame->m_pSettings->m_bNameTagLineOfSight && !visible)
            continue;
        if (remote->m_state.m_bIsNPC)
            continue;
        float armour = remote->GetReportedArmour();
        float health = remote->GetReportedHealth();
        pNewPlayerTags->DrawHealthBar(&g_nametagDrawPosition, health, armour, ped->GetDistanceToCamera());
    }
    pNewPlayerTags->EndHealthBar();
}

// 0x00073f10
void ClientProcessMenuTransition()
{
    if (pGame)
    {
        if (pGame->IsMenuActive() && !g_renderMenuWasVisible)
        {
            g_renderMenuWasVisible = 1;
            GameReleaseRenderResource();
            return;
        }
        if (!pGame->IsMenuActive() && g_renderMenuWasVisible)
        {
            g_renderMenuWasVisible = 0;
            GameReleaseRenderResource();
        }
    }
}

// 0x00073f60
HRESULT __stdcall IDirect3DDevice9Hook::QueryInterface(REFIID riid, void** ppvObj)
{
    return pD3DDevice->QueryInterface(riid, ppvObj);
}

// 0x00073f70
ULONG __stdcall IDirect3DDevice9Hook::AddRef()
{
    return pD3DDevice->AddRef();
}

// 0x00073f80
ULONG __stdcall IDirect3DDevice9Hook::Release()
{
    return pD3DDevice->Release();
}

// 0x00073f90
HRESULT __stdcall IDirect3DDevice9Hook::TestCooperativeLevel()
{
    return pD3DDevice->TestCooperativeLevel();
}

// 0x00073fa0
UINT __stdcall IDirect3DDevice9Hook::GetAvailableTextureMem()
{
    return pD3DDevice->GetAvailableTextureMem();
}

// 0x00073fb0
HRESULT __stdcall IDirect3DDevice9Hook::EvictManagedResources()
{
    return pD3DDevice->EvictManagedResources();
}

// 0x00073fc0
HRESULT __stdcall IDirect3DDevice9Hook::GetDirect3D(IDirect3D9** ppD3D9)
{
    return pD3DDevice->GetDirect3D(ppD3D9);
}

// 0x00073fd0
HRESULT __stdcall IDirect3DDevice9Hook::GetDeviceCaps(D3DCAPS9* pCaps)
{
    return pD3DDevice->GetDeviceCaps(pCaps);
}

// 0x00073fe0
HRESULT __stdcall IDirect3DDevice9Hook::GetDisplayMode(UINT iSwapChain, D3DDISPLAYMODE* pMode)
{
    return pD3DDevice->GetDisplayMode(iSwapChain, pMode);
}

// 0x00073ff0
HRESULT __stdcall IDirect3DDevice9Hook::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* pParameters)
{
    return pD3DDevice->GetCreationParameters(pParameters);
}

// 0x00074000
HRESULT __stdcall IDirect3DDevice9Hook::SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface9* pCursorBitmap)
{
    return pD3DDevice->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap);
}

// 0x00074010
void __stdcall IDirect3DDevice9Hook::SetCursorPosition(int X, int Y, DWORD Flags)
{
    pD3DDevice->SetCursorPosition(X, Y, Flags);
}

// 0x00074020
BOOL __stdcall IDirect3DDevice9Hook::ShowCursor(BOOL bShow)
{
    return pD3DDevice->ShowCursor(bShow);
}

// 0x00074030
HRESULT __stdcall IDirect3DDevice9Hook::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* pPresentationParameters, IDirect3DSwapChain9** pSwapChain)
{
    return pD3DDevice->CreateAdditionalSwapChain(pPresentationParameters, pSwapChain);
}

// 0x00074040
HRESULT __stdcall IDirect3DDevice9Hook::GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9** pSwapChain)
{
    return pD3DDevice->GetSwapChain(iSwapChain, pSwapChain);
}

// 0x00074050
UINT __stdcall IDirect3DDevice9Hook::GetNumberOfSwapChains()
{
    return pD3DDevice->GetNumberOfSwapChains();
}

// 0x00074060
HRESULT __stdcall IDirect3DDevice9Hook::Reset(D3DPRESENT_PARAMETERS* pPresentationParameters)
{
    d3d9DestroyDeviceObjects();
    HRESULT result = pD3DDevice->Reset(pPresentationParameters);
    if (SUCCEEDED(result))
        d3d9RestoreDeviceObjects();
    return result;
}

// 0x00074090
HRESULT __stdcall IDirect3DDevice9Hook::GetBackBuffer(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface9** ppBackBuffer)
{
    return pD3DDevice->GetBackBuffer(iSwapChain, iBackBuffer, Type, ppBackBuffer);
}

// 0x000740a0
HRESULT __stdcall IDirect3DDevice9Hook::GetRasterStatus(UINT iSwapChain, D3DRASTER_STATUS* pRasterStatus)
{
    return pD3DDevice->GetRasterStatus(iSwapChain, pRasterStatus);
}

// 0x000740b0
HRESULT __stdcall IDirect3DDevice9Hook::SetDialogBoxMode(BOOL bEnableDialogs)
{
    return pD3DDevice->SetDialogBoxMode(bEnableDialogs);
}

// 0x000740c0
void __stdcall IDirect3DDevice9Hook::SetGammaRamp(UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP* pRamp)
{
    pD3DDevice->SetGammaRamp(iSwapChain, Flags, pRamp);
}

// 0x000740d0
void __stdcall IDirect3DDevice9Hook::GetGammaRamp(UINT iSwapChain, D3DGAMMARAMP* pRamp)
{
    pD3DDevice->GetGammaRamp(iSwapChain, pRamp);
}

// 0x000740e0
HRESULT __stdcall IDirect3DDevice9Hook::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9** ppTexture,
                                                      HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateTexture(Width, Height, Levels, Usage, Format, Pool, ppTexture, pSharedHandle);
}

// 0x000740f0
HRESULT __stdcall IDirect3DDevice9Hook::CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                                            IDirect3DVolumeTexture9** ppVolumeTexture, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture, pSharedHandle);
}

// 0x00074100
HRESULT __stdcall IDirect3DDevice9Hook::CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture9** ppCubeTexture,
                                                          HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pSharedHandle);
}

// 0x00074110
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer9** ppVertexBuffer, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle);
}

// 0x00074120
HRESULT __stdcall IDirect3DDevice9Hook::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer9** ppIndexBuffer, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle);
}

// 0x00074130
HRESULT __stdcall IDirect3DDevice9Hook::CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable,
                                                           IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateRenderTarget(Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle);
}

// 0x00074140
HRESULT __stdcall IDirect3DDevice9Hook::CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
                                                                  BOOL Discard, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateDepthStencilSurface(Width, Height, Format, D3DMULTISAMPLE_NONE, MultisampleQuality, Discard, ppSurface, pSharedHandle);
}

// 0x00074160
HRESULT __stdcall IDirect3DDevice9Hook::UpdateSurface(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestinationSurface, CONST POINT* pDestPoint)
{
    return pD3DDevice->UpdateSurface(pSourceSurface, pSourceRect, pDestinationSurface, pDestPoint);
}

// 0x00074170
HRESULT __stdcall IDirect3DDevice9Hook::UpdateTexture(IDirect3DBaseTexture9* pSourceTexture, IDirect3DBaseTexture9* pDestinationTexture)
{
    return pD3DDevice->UpdateTexture(pSourceTexture, pDestinationTexture);
}

// 0x00074180
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderTargetData(IDirect3DSurface9* pRenderTarget, IDirect3DSurface9* pDestSurface)
{
    return pD3DDevice->GetRenderTargetData(pRenderTarget, pDestSurface);
}

// 0x000741a0
HRESULT __stdcall IDirect3DDevice9Hook::GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9* pDestSurface)
{
    return pD3DDevice->GetFrontBufferData(iSwapChain, pDestSurface);
}

// 0x000741c0
HRESULT __stdcall IDirect3DDevice9Hook::StretchRect(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestSurface, CONST RECT* pDestRect,
                                                    D3DTEXTUREFILTERTYPE Filter)
{
    return pD3DDevice->StretchRect(pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter);
}

// 0x000741e0
HRESULT __stdcall IDirect3DDevice9Hook::ColorFill(IDirect3DSurface9* pSurface, CONST RECT* pRect, D3DCOLOR color)
{
    return pD3DDevice->ColorFill(pSurface, pRect, color);
}

// 0x00074200
HRESULT __stdcall IDirect3DDevice9Hook::CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle)
{
    return pD3DDevice->CreateOffscreenPlainSurface(Width, Height, Format, Pool, ppSurface, pSharedHandle);
}

// 0x00074220
HRESULT __stdcall IDirect3DDevice9Hook::SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9* pRenderTarget)
{
    return pD3DDevice->SetRenderTarget(RenderTargetIndex, pRenderTarget);
}

// 0x00074240
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9** ppRenderTarget)
{
    return pD3DDevice->GetRenderTarget(RenderTargetIndex, ppRenderTarget);
}

// 0x00074260
HRESULT __stdcall IDirect3DDevice9Hook::SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil)
{
    return pD3DDevice->SetDepthStencilSurface(pNewZStencil);
}

// 0x00074280
HRESULT __stdcall IDirect3DDevice9Hook::GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface)
{
    return pD3DDevice->GetDepthStencilSurface(ppZStencilSurface);
}

// 0x000742a0
HRESULT __stdcall IDirect3DDevice9Hook::BeginScene()
{
    return pD3DDevice->BeginScene();
}

// 0x000742c0
HRESULT __stdcall IDirect3DDevice9Hook::EndScene()
{
    GameDeviceIntegrityCycle();
    HRESULT result = pD3DDevice->EndScene();
    GameDeviceIntegrityCycle();
    return result;
}

// 0x000742f0
HRESULT __stdcall IDirect3DDevice9Hook::Clear(DWORD Count, CONST D3DRECT* pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil)
{
    return pD3DDevice->Clear(Count, pRects, Flags, Color, Z, Stencil);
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
    return pD3DDevice->SetTransform(State, mat);
}

// 0x00074360
HRESULT __stdcall IDirect3DDevice9Hook::GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX* mat)
{
    return pD3DDevice->GetTransform(State, mat);
}

// 0x00074380
HRESULT __stdcall IDirect3DDevice9Hook::MultiplyTransform(D3DTRANSFORMSTATETYPE argument0, CONST D3DMATRIX* argument1)
{
    return pD3DDevice->MultiplyTransform(argument0, argument1);
}

// 0x000743a0
HRESULT __stdcall IDirect3DDevice9Hook::SetViewport(CONST D3DVIEWPORT9* pViewport)
{
    return pD3DDevice->SetViewport(pViewport);
}

// 0x000743c0
HRESULT __stdcall IDirect3DDevice9Hook::GetViewport(D3DVIEWPORT9* pViewport)
{
    return pD3DDevice->GetViewport(pViewport);
}

// 0x000743e0
HRESULT __stdcall IDirect3DDevice9Hook::SetMaterial(CONST D3DMATERIAL9* pMaterial)
{
    return pD3DDevice->SetMaterial(pMaterial);
}

// 0x00074400
HRESULT __stdcall IDirect3DDevice9Hook::GetMaterial(D3DMATERIAL9* pMaterial)
{
    return pD3DDevice->GetMaterial(pMaterial);
}

// 0x00074420
HRESULT __stdcall IDirect3DDevice9Hook::SetLight(DWORD Index, CONST D3DLIGHT9* argument1)
{
    return pD3DDevice->SetLight(Index, argument1);
}

// 0x00074440
HRESULT __stdcall IDirect3DDevice9Hook::GetLight(DWORD Index, D3DLIGHT9* argument1)
{
    return pD3DDevice->GetLight(Index, argument1);
}

// 0x00074460
HRESULT __stdcall IDirect3DDevice9Hook::LightEnable(DWORD Index, BOOL Enable)
{
    return pD3DDevice->LightEnable(Index, Enable);
}

// 0x00074480
HRESULT __stdcall IDirect3DDevice9Hook::GetLightEnable(DWORD Index, BOOL* pEnable)
{
    return pD3DDevice->GetLightEnable(Index, pEnable);
}

// 0x000744a0
HRESULT __stdcall IDirect3DDevice9Hook::SetClipPlane(DWORD Index, CONST float* pPlane)
{
    return pD3DDevice->SetClipPlane(Index, pPlane);
}

// 0x000744c0
HRESULT __stdcall IDirect3DDevice9Hook::GetClipPlane(DWORD Index, float* pPlane)
{
    return pD3DDevice->GetClipPlane(Index, pPlane);
}

// 0x000744e0
HRESULT __stdcall IDirect3DDevice9Hook::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)
{
    return pD3DDevice->SetRenderState(State, Value);
}

// 0x00074500
HRESULT __stdcall IDirect3DDevice9Hook::GetRenderState(D3DRENDERSTATETYPE State, DWORD* pValue)
{
    return pD3DDevice->GetRenderState(State, pValue);
}

// 0x00074520
HRESULT __stdcall IDirect3DDevice9Hook::CreateStateBlock(D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9** ppSB)
{
    return pD3DDevice->CreateStateBlock(Type, ppSB);
}

// 0x00074540
HRESULT __stdcall IDirect3DDevice9Hook::BeginStateBlock()
{
    return pD3DDevice->BeginStateBlock();
}

// 0x00074560
HRESULT __stdcall IDirect3DDevice9Hook::EndStateBlock(IDirect3DStateBlock9** ppSB)
{
    return pD3DDevice->EndStateBlock(ppSB);
}

// 0x00074580
HRESULT __stdcall IDirect3DDevice9Hook::SetClipStatus(CONST D3DCLIPSTATUS9* pClipStatus)
{
    return pD3DDevice->SetClipStatus(pClipStatus);
}

// 0x000745a0
HRESULT __stdcall IDirect3DDevice9Hook::GetClipStatus(D3DCLIPSTATUS9* pClipStatus)
{
    return pD3DDevice->GetClipStatus(pClipStatus);
}

// 0x000745c0
HRESULT __stdcall IDirect3DDevice9Hook::GetTexture(DWORD Stage, IDirect3DBaseTexture9** ppTexture)
{
    return pD3DDevice->GetTexture(Stage, ppTexture);
}

// 0x000745e0
// the original calls CVehiclePool::GetAt here instead of inlining it
#pragma inline_depth(0)
HRESULT __stdcall IDirect3DDevice9Hook::SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture)
{
    if (g_deviceMaterialOverrideEnabled && g_deviceMaterialOverrides)
    {
        for (g_deviceMaterialIndex = 0; g_deviceMaterialIndex != 16; ++g_deviceMaterialIndex)
        {
            DWORD index = g_deviceMaterialIndex;
            if (g_deviceMaterialOverrides->m_Materials.dxTextures[index] == pTexture && g_deviceMaterialOverrides->m_Materials.renderedText[index])
                return pD3DDevice->SetTexture(Stage, g_deviceMaterialOverrides->m_Materials.renderedText[index]);
        }
    }
    void* plate = GameGetVehiclePlateTexture();
    if (plate && plate == pTexture && pNetGame)
    {
        CVehiclePool* pool = pNetGame->m_pPools->m_pVehiclePool;
        if (pool)
        {
            CVehicle* vehicle = pool->GetAt(pool->FindIDFromGtaPtr((void*)g_hookSavedEsi));
            if (vehicle && vehicle->m_pLicensePlateTexture)
            {
                CallRwRenderStateSet(9, 2);
                return pD3DDevice->SetTexture(Stage, vehicle->m_pLicensePlateTexture);
            }
            if (g_devicePlateManager->defaultTexture)
            {
                CallRwRenderStateSet(9, 2);
                return pD3DDevice->SetTexture(Stage, g_devicePlateManager->defaultTexture);
            }
        }
    }
    return pD3DDevice->SetTexture(Stage, pTexture);
}
#pragma inline_depth()

// 0x00074720
HRESULT __stdcall IDirect3DDevice9Hook::GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD* pValue)
{
    return pD3DDevice->GetTextureStageState(Stage, Type, pValue);
}

// 0x00074740
HRESULT __stdcall IDirect3DDevice9Hook::SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value)
{
    return pD3DDevice->SetTextureStageState(Stage, Type, Value);
}

// 0x00074760
HRESULT __stdcall IDirect3DDevice9Hook::GetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD* pValue)
{
    return pD3DDevice->GetSamplerState(Sampler, Type, pValue);
}

// 0x00074780
HRESULT __stdcall IDirect3DDevice9Hook::SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value)
{
    return pD3DDevice->SetSamplerState(Sampler, Type, Value);
}

// 0x000747a0
HRESULT __stdcall IDirect3DDevice9Hook::ValidateDevice(DWORD* pNumPasses)
{
    return pD3DDevice->ValidateDevice(pNumPasses);
}

// 0x000747c0
HRESULT __stdcall IDirect3DDevice9Hook::SetPaletteEntries(UINT PaletteNumber, CONST PALETTEENTRY* pEntries)
{
    return pD3DDevice->SetPaletteEntries(PaletteNumber, pEntries);
}

// 0x000747e0
HRESULT __stdcall IDirect3DDevice9Hook::GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY* pEntries)
{
    return pD3DDevice->GetPaletteEntries(PaletteNumber, pEntries);
}

// 0x00074800
HRESULT __stdcall IDirect3DDevice9Hook::SetCurrentTexturePalette(UINT PaletteNumber)
{
    return pD3DDevice->SetCurrentTexturePalette(PaletteNumber);
}

// 0x00074820
HRESULT __stdcall IDirect3DDevice9Hook::GetCurrentTexturePalette(UINT* PaletteNumber)
{
    return pD3DDevice->GetCurrentTexturePalette(PaletteNumber);
}

// 0x00074840
HRESULT __stdcall IDirect3DDevice9Hook::SetScissorRect(CONST RECT* pRect)
{
    return pD3DDevice->SetScissorRect(pRect);
}

// 0x00074860
HRESULT __stdcall IDirect3DDevice9Hook::GetScissorRect(RECT* pRect)
{
    return pD3DDevice->GetScissorRect(pRect);
}

// 0x00074880
HRESULT __stdcall IDirect3DDevice9Hook::SetSoftwareVertexProcessing(BOOL bSoftware)
{
    return pD3DDevice->SetSoftwareVertexProcessing(bSoftware);
}

// 0x000748a0
BOOL __stdcall IDirect3DDevice9Hook::GetSoftwareVertexProcessing()
{
    return pD3DDevice->GetSoftwareVertexProcessing();
}

// 0x000748c0
HRESULT __stdcall IDirect3DDevice9Hook::SetNPatchMode(float nSegments)
{
    return pD3DDevice->SetNPatchMode(nSegments);
}

// 0x000748e0
float __stdcall IDirect3DDevice9Hook::GetNPatchMode()
{
    return pD3DDevice->GetNPatchMode();
}

// 0x00074900
HRESULT __stdcall IDirect3DDevice9Hook::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)
{
    return pD3DDevice->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
}

// 0x00074920
HRESULT __stdcall IDirect3DDevice9Hook::DrawIndexedPrimitive(D3DPRIMITIVETYPE argument0, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex,
                                                             UINT primCount)
{
    return pD3DDevice->DrawIndexedPrimitive(argument0, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
}

// 0x00074940
HRESULT __stdcall IDirect3DDevice9Hook::DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
    return pD3DDevice->DrawPrimitiveUP(PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride);
}

// 0x00074960
HRESULT __stdcall IDirect3DDevice9Hook::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertices, UINT PrimitiveCount, CONST void* pIndexData,
                                                               D3DFORMAT IndexDataFormat, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
    return pD3DDevice->DrawIndexedPrimitiveUP(PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData, IndexDataFormat, pVertexStreamZeroData,
                                                   VertexStreamZeroStride);
}

// 0x00074980
HRESULT __stdcall IDirect3DDevice9Hook::ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer9* pDestBuffer,
                                                        IDirect3DVertexDeclaration9* pVertexDecl, DWORD Flags)
{
    return pD3DDevice->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBuffer, pVertexDecl, Flags);
}

// 0x000749a0
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexDeclaration(CONST D3DVERTEXELEMENT9* pVertexElements, IDirect3DVertexDeclaration9** ppDecl)
{
    return pD3DDevice->CreateVertexDeclaration(pVertexElements, ppDecl);
}

// 0x000749c0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl)
{
    return pD3DDevice->SetVertexDeclaration(pDecl);
}

// 0x000749e0
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexDeclaration(IDirect3DVertexDeclaration9** ppDecl)
{
    return pD3DDevice->GetVertexDeclaration(ppDecl);
}

// 0x00074a00
HRESULT __stdcall IDirect3DDevice9Hook::SetFVF(DWORD FVF)
{
    return pD3DDevice->SetFVF(FVF);
}

// 0x00074a20
HRESULT __stdcall IDirect3DDevice9Hook::GetFVF(DWORD* pFVF)
{
    return pD3DDevice->GetFVF(pFVF);
}

// 0x00074a40
HRESULT __stdcall IDirect3DDevice9Hook::CreateVertexShader(CONST DWORD* pFunction, IDirect3DVertexShader9** ppShader)
{
    return pD3DDevice->CreateVertexShader(pFunction, ppShader);
}

// 0x00074a60
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShader(IDirect3DVertexShader9* pShader)
{
    return pD3DDevice->SetVertexShader(pShader);
}

// 0x00074a80
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShader(IDirect3DVertexShader9** ppShader)
{
    return pD3DDevice->GetVertexShader(ppShader);
}

// 0x00074aa0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount)
{
    return pD3DDevice->SetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ac0
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount)
{
    return pD3DDevice->GetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ae0
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount)
{
    return pD3DDevice->SetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074b00
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount)
{
    return pD3DDevice->GetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074b20
HRESULT __stdcall IDirect3DDevice9Hook::SetVertexShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount)
{
    return pD3DDevice->SetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074b40
HRESULT __stdcall IDirect3DDevice9Hook::GetVertexShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount)
{
    return pD3DDevice->GetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074b60
HRESULT __stdcall IDirect3DDevice9Hook::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9* pStreamData, UINT OffsetInBytes, UINT Stride)
{
    return pD3DDevice->SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride);
}

// 0x00074b80
HRESULT __stdcall IDirect3DDevice9Hook::GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9** ppStreamData, UINT* OffsetInBytes, UINT* pStride)
{
    return pD3DDevice->GetStreamSource(StreamNumber, ppStreamData, OffsetInBytes, pStride);
}

// 0x00074ba0
HRESULT __stdcall IDirect3DDevice9Hook::SetStreamSourceFreq(UINT StreamNumber, UINT Divider)
{
    return pD3DDevice->SetStreamSourceFreq(StreamNumber, Divider);
}

// 0x00074bc0
HRESULT __stdcall IDirect3DDevice9Hook::GetStreamSourceFreq(UINT StreamNumber, UINT* Divider)
{
    return pD3DDevice->GetStreamSourceFreq(StreamNumber, Divider);
}

// 0x00074be0
HRESULT __stdcall IDirect3DDevice9Hook::SetIndices(IDirect3DIndexBuffer9* pIndexData)
{
    return pD3DDevice->SetIndices(pIndexData);
}

// 0x00074c00
HRESULT __stdcall IDirect3DDevice9Hook::GetIndices(IDirect3DIndexBuffer9** ppIndexData)
{
    return pD3DDevice->GetIndices(ppIndexData);
}

// 0x00074c20
HRESULT __stdcall IDirect3DDevice9Hook::CreatePixelShader(CONST DWORD* pFunction, IDirect3DPixelShader9** ppShader)
{
    return pD3DDevice->CreatePixelShader(pFunction, ppShader);
}

// 0x00074c40
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShader(IDirect3DPixelShader9* pShader)
{
    return pD3DDevice->SetPixelShader(pShader);
}

// 0x00074c60
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShader(IDirect3DPixelShader9** ppShader)
{
    return pD3DDevice->GetPixelShader(ppShader);
}

// 0x00074c80
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount)
{
    return pD3DDevice->SetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074ca0
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount)
{
    return pD3DDevice->GetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

// 0x00074cc0
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount)
{
    return pD3DDevice->SetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074ce0
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount)
{
    return pD3DDevice->GetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

// 0x00074d00
HRESULT __stdcall IDirect3DDevice9Hook::SetPixelShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount)
{
    return pD3DDevice->SetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074d20
HRESULT __stdcall IDirect3DDevice9Hook::GetPixelShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount)
{
    return pD3DDevice->GetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}

// 0x00074d40
HRESULT __stdcall IDirect3DDevice9Hook::DrawRectPatch(UINT Handle, CONST float* pNumSegs, CONST D3DRECTPATCH_INFO* pRectPatchInfo)
{
    return pD3DDevice->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo);
}

// 0x00074d60
HRESULT __stdcall IDirect3DDevice9Hook::DrawTriPatch(UINT Handle, CONST float* pNumSegs, CONST D3DTRIPATCH_INFO* pTriPatchInfo)
{
    return pD3DDevice->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo);
}

// 0x00074d80
HRESULT __stdcall IDirect3DDevice9Hook::DeletePatch(UINT Handle)
{
    return pD3DDevice->DeletePatch(Handle);
}

// 0x00074da0
HRESULT __stdcall IDirect3DDevice9Hook::CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9** ppQuery)
{
    return pD3DDevice->CreateQuery(Type, ppQuery);
}

// 0x00074dc0
void ClientDrawLabels()
{
    if (!pNetGame || !pNetGame->m_pSettings->m_bShowPlayerTags)
        return;
    pNewPlayerTags->BeginLabel();
    CNetGamePools* pools = pNetGame->m_pPools;
    CPlayerPool* players = pools->m_pPlayerPool;
    pGame->FindPlayerPed()->GetMatrix(&g_nametagLocalMatrix);
    int highest = players->GetLargestId();
    for (int i = 0; i <= highest; i++)
    {
        WORD id = (WORD)i;
        if (players->GetSlotState(id) != 1)
            continue;
        CPlayerInfo* info = players->m_pPlayers[id];
        if (!info)
            continue;
        CRemotePlayer* remote = info->m_pPlayer;
        if (!remote)
            continue;
        CPlayerPed* ped = remote->GetPlayerPed();
        if (!ped || !remote->GetState() || !remote->m_state.m_bShowNameTag)
            continue;
        if (!(ped->GetDistanceToCamera() <= pNetGame->m_pSettings->m_fNameTagDrawDistance))
            continue;
        if (remote->GetState() == 0x13 && remote->GetVehicle() && remote->GetVehicle()->IsRCVehicle())
        {
            remote->GetVehicle()->GetMatrix(&g_nametagVehicleMatrix);
            memcpy(&g_nametagBone, &g_nametagVehicleMatrix.pos, 12);
        }
        else
        {
            if (!ped->DoesExist())
                continue;
            memset(&g_nametagBone, 0, 12);
            ped->GetBonePosition(8, &g_nametagBone);
        }
        g_nametagDrawPosition.X = g_nametagBone.X;
        g_nametagDrawPosition.Y = g_nametagBone.Y;
        g_nametagDrawPosition.Z = g_nametagBone.Z;
        CAMERA_AIM* aim = GameGetInternalAim();
        int visible = 0;
        if (pNetGame->m_pSettings->m_bNameTagLineOfSight)
            visible = ScriptCommand(&g_nametagLineOfSightCommand, g_nametagDrawPosition.X, g_nametagDrawPosition.Y, g_nametagDrawPosition.Z, aim->source.x,
                                                aim->source.y, aim->source.z, 1, 0, 0, 1, 0);
        if (pNetGame->m_pSettings->m_bNameTagLineOfSight && !visible)
            continue;
        sprintf(g_nametagName, "%s (%d)", players->GetPlayerName(id), i);
        if (remote->m_state.m_bIsNPC)
            continue;
        pNewPlayerTags->DrawLabel(&g_nametagDrawPosition, g_nametagName, remote->GetPlayerColorAsARGB(), ped->GetDistanceToCamera(),
                                      pNetGame->m_byteShowNameTagStatus, remote->GetStatus());
    }
    pNewPlayerTags->EndLabel();
}

// 0x00075040
// 0x00075040
void ClientCaptureScreenshot()
{
    g_bTakeScreenshot = 0;
    std::string path;
    int index = GetScreenshotFileName(&path);
    IDirect3DSurface9* surface;
    pD3DDevice->CreateOffscreenPlainSurface(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH, &surface, 0);
    if (SUCCEEDED(pD3DDevice->GetFrontBufferData(0, surface)))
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
        pChatWindow->AddInfoMessage("Screenshot Taken - sa-mp-%03i.png", index);
    }
    else
        pChatWindow->AddDebugMessage("Unable to save screenshot.");
    // Original does not release surface and does not check create/save HRESULTs.
}

// 0x000751b0
// 0x000751b0
HRESULT __stdcall IDirect3DDevice9Hook::Present(CONST RECT* source, CONST RECT* dest, HWND window, CONST RGNDATA* dirty)
{
    if (g_bTakeScreenshot)
        ClientCaptureScreenshot();
    ClientProcessMenuTransition();
    if (!pGame->IsMenuActive())
    {
        if (pNetGame)
        {
            CVehiclePool* vehicles = pNetGame->GetVehiclePool();
            RenderPlayerTags();
            ClientDrawLabels();
            if (g_renderAudioStream)
                g_renderAudioStream->DrawInfo();
            if (g_renderShowVehicleInfo)
            {
                if (pLabel)
                    pLabel->Begin();
                for (WORD i = 0; i < 2000; i++)
                {
                    if (vehicles->GetSlotState(i) != TRUE)
                        continue;
                    CVehicle* vehicle = vehicles->GetAt(i);
                    if (!vehicle)
                        continue;
                    CEntity* entity = (CEntity*)vehicle;
                    if (entity->GetDistanceFromLocalPlayerPed() <= 20.0f)
                    {
                        MATRIX4X4 matrix;
                        entity->GetMatrix(&matrix);
                        VECTOR position = matrix.pos;
                        char text[260];
                        sprintf(text, "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\nDistance: %.2fm\nPassengerSeats: %u\ncPos: %.3f,%.3f,%.3f\nsPos: %.3f,%.3f,%.3f", i,
                                entity->GetModelIndex(), vehicle->GetVehicleSubtype(), vehicle->GetHealth(), pGame->m_bKeepLoadedVehicleModels[entity->GetModelIndex() - 400],
                                entity->GetDistanceFromLocalPlayerPed(), vehicle->GetPassengersMax(), matrix.pos.X, matrix.pos.Y, matrix.pos.Z, vehicles->m_vecSpawnPosition[i].X,
                                vehicles->m_vecSpawnPosition[i].Y, vehicles->m_vecSpawnPosition[i].Z);
                        pLabel->Draw(&position, text, 0xff358bd4, TRUE, FALSE);
                    }
                }
                if (pLabel)
                    pLabel->End();
            }
            if (pNetGame)
            {
                if (pScoreBoard->m_bEnabled)
                {
                    pGame->DisplayHud(FALSE);
                    pScoreBoard->Draw();
                    goto present;
                }
                SHORT key = GetAsyncKeyState(VK_F5);
                if (key && pNetGame->GetGameState() == CNetGame::StateConnected)
                {
                    pGame->DisplayHud(FALSE);
                    if (pNetStats)
                        pNetStats->Draw();
                    goto present;
                }
                if (pNetGame)
                {
                    key = GetAsyncKeyState(VK_F10);
                    if (key)
                    {
                        pGame->DisplayHud(FALSE);
                        if (pSvrNetStats)
                            pSvrNetStats->Draw();
                        goto present;
                    }
                    if (pNetGame && GetAsyncKeyState(VK_F1) && pHelpDialog)
                        pHelpDialog->Draw();
                }
            }
        }
        if (pChatWindow->m_iEnabled)
            pGame->DisplayHud(TRUE);
        else
            pGame->DisplayHud(FALSE);
        if (pGame && pGame->FindPlayerPed() && (int)pGame->FindPlayerPed()->GetDrunkLevel() > 5000)
            pGame->DisplayHud(FALSE);
        if (g_renderChatBubble)
            g_renderChatBubble->Draw();
        if (pNetGame && pNetGame->GetLabelPool())
            pNetGame->GetLabelPool()->Draw();
        if (pChatWindow)
            pChatWindow->Draw();
        if (pCmdWindow)
            pCmdWindow->EnableCursor();
        if (pDeathWindow)
            pDeathWindow->Draw();
        if (pNetGame)
        {
            if (g_renderDialog)
                g_renderDialog->Draw();
            if (pNetGame)
            {
                if (g_renderPanel)
                    g_renderPanel->Draw();
                if (pNetGame && g_renderDownloadWindow)
                    g_renderDownloadWindow->Draw();
            }
        }
        if (pGameUI)
            pGameUI->OnRender(10.0f);
        if (g_renderSecondDialog)
            g_renderSecondDialog->OnRender(10.0f);
        if (g_deviceObjectEdit)
            g_deviceObjectEdit->Render();
        if (g_renderObjectSelection)
            g_renderObjectSelection->Draw();
        if (g_renderTextDrawSelection)
            g_renderTextDrawSelection->Process();
    }
    else if (pGame->IsMenuActive() && pNetGame && *(DWORD*)0xba6774 && (GetAsyncKeyState(VK_RBUTTON) & 1) && !*(BYTE*)0xba8298)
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
        stream.Write(FindGroundZForCoord(x, y) + 2.0f);
        pNetGame->GetRakClient()->RPC(RPC_MapClick, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
present:
    if (tSettings.bDebug)
        GameDebugDrawDebugScreens();
    GameDeviceIntegrityCycle();
    HRESULT result = pD3DDevice->Present(source, dest, window, dirty);
    GameDeviceIntegrityCycle();
    return result;
}
