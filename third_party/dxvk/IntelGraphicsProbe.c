#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

void mainCRTStartup(void)
{
    IDirect3D9Ex *d3d;
    IDirect3DDevice9Ex *device;
    IDirect3DSurface9 *target, *readback;
    D3DLOCKED_RECT pixels;
    D3DPRESENT_PARAMETERS params = {
        .BackBufferWidth = 32,
        .BackBufferHeight = 32,
        .BackBufferFormat = D3DFMT_A8R8G8B8,
        .SwapEffect = D3DSWAPEFFECT_DISCARD,
        .Windowed = TRUE,
    };
    static const struct { float x, y, z, rhw; DWORD color; } triangle[] = {
        { 0, 0, 0, 1, 0xff00ff00 }, { 32, 0, 0, 1, 0xff00ff00 }, { 0, 32, 0, 1, 0xff00ff00 },
    };

    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);

    HMODULE library = LoadLibraryW(L"d3d9.dll");
    HRESULT (WINAPI *create_d3d9_ex)(UINT, IDirect3D9Ex **) =
        library ? (void *)GetProcAddress(library, "Direct3DCreate9Ex") : NULL;
    if (!create_d3d9_ex) ExitProcess(2);

    HWND window = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 32, 32, NULL, NULL, NULL, NULL);
    if (!window) ExitProcess(2);
    params.hDeviceWindow = window;
    if (FAILED(create_d3d9_ex(D3D_SDK_VERSION, &d3d))) ExitProcess(3);
    if (FAILED(IDirect3D9Ex_CreateDeviceEx(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
            D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &params, NULL, &device))) ExitProcess(4);

    // Render and read back a pixel, exercising shader translation and GPU execution.
    if (FAILED(IDirect3DDevice9Ex_Clear(device, 0, NULL, D3DCLEAR_TARGET, 0xff000000, 1, 0)) ||
        FAILED(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_CULLMODE, D3DCULL_NONE)) ||
        FAILED(IDirect3DDevice9Ex_SetFVF(device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE)) ||
        FAILED(IDirect3DDevice9Ex_BeginScene(device)) ||
        FAILED(IDirect3DDevice9Ex_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, 1, triangle, sizeof(triangle[0]))) ||
        FAILED(IDirect3DDevice9Ex_EndScene(device))) ExitProcess(5);
    if (FAILED(IDirect3DDevice9Ex_GetRenderTarget(device, 0, &target)) ||
        FAILED(IDirect3DDevice9Ex_CreateOffscreenPlainSurface(device, 32, 32, D3DFMT_A8R8G8B8,
            D3DPOOL_SYSTEMMEM, &readback, NULL)) ||
        FAILED(IDirect3DDevice9Ex_GetRenderTargetData(device, target, readback)) ||
        FAILED(IDirect3DSurface9_LockRect(readback, &pixels, NULL, D3DLOCK_READONLY))) ExitProcess(6);
    DWORD pixel = ((const DWORD *)((const char *)pixels.pBits + 8 * pixels.Pitch))[8];
    IDirect3DSurface9_UnlockRect(readback);
    IDirect3DSurface9_Release(readback);
    IDirect3DSurface9_Release(target);
    IDirect3DDevice9Ex_Release(device);
    IDirect3D9Ex_Release(d3d);
    DestroyWindow(window);
    ExitProcess((pixel & 0x00ffffff) == 0x0000ff00 ? 0 : 7);
}
