// ID3DXSpriteHook
#ifndef ID3DXSPRITEHOOK_H
#define ID3DXSPRITEHOOK_H

#include <d3dx9.h>

// Native vtable RVA 0x0011c76c. State is shared, as in the DLL.
class CFontColorSprite : public ID3DXSprite
{
public:
    // 0x00073960
#if defined(MATCHING)
    CFontColorSprite() {}
#else
    CFontColorSprite();
#endif
    // 0x00073880
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output);
    // 0x00073890
    virtual ULONG STDMETHODCALLTYPE AddRef();
    // 0x000738a0
    virtual ULONG STDMETHODCALLTYPE Release();
    // 0x000738b0
    virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9** device);
    // 0x000738c0
    virtual HRESULT STDMETHODCALLTYPE GetTransform(D3DXMATRIX* transform);
    // 0x000738d0
    virtual HRESULT STDMETHODCALLTYPE SetTransform(const D3DXMATRIX* transform);
    // 0x000738e0
    virtual HRESULT STDMETHODCALLTYPE SetWorldViewRH(const D3DXMATRIX* world, const D3DXMATRIX* view);
    // 0x000738f0
    virtual HRESULT STDMETHODCALLTYPE SetWorldViewLH(const D3DXMATRIX* world, const D3DXMATRIX* view);
    // 0x00073900
    virtual HRESULT STDMETHODCALLTYPE Begin(DWORD flags);
    // 0x00073660
    virtual HRESULT STDMETHODCALLTYPE Draw(IDirect3DTexture9* texture, const RECT* rect, const D3DXVECTOR3* center, const D3DXVECTOR3* position, D3DCOLOR color);
    // 0x00073910
    virtual HRESULT STDMETHODCALLTYPE Flush();
    // 0x00073920
    virtual HRESULT STDMETHODCALLTYPE End();
    // 0x00073930
    virtual HRESULT STDMETHODCALLTYPE OnLostDevice();
    // 0x00073940
    virtual HRESULT STDMETHODCALLTYPE OnResetDevice();
};
#endif
