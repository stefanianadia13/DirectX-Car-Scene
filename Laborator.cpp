#include <Windows.h>
#include <mmsystem.h>
#include <d3dx9.h>

#include "Camera.h"
#include "DrawingObject.h"
#include "InputDeviceObject.h"
#include "DirectShowBaseObject.h"

#pragma comment(lib, "winmm.lib")

LPDIRECT3D9 D3D = NULL;
LPDIRECT3DDEVICE9 d3dDevice = NULL;

CXCamera* camera = NULL;
CustomMeshObject* car = NULL;

InputDeviceObject* inputDevice = NULL;
DirectShowBaseObject* directShowBaseObject = NULL;

HWND hWnd = NULL;

float carRotationX = 0.0f;
float carRotationY = 0.0f;
float carRotationZ = 0.0f;

float camY = 3.0f;
float camZ = 8.0f;
float camOffsetX = 0.0f;
float camOffsetZ = 0.0f;

float mouseCamX = 0.0f;
float mouseCamY = 0.0f;

LPDIRECT3DTEXTURE9 skyTex[6] =
{
    NULL, NULL, NULL,
    NULL, NULL, NULL
};

struct SKYVERTEX
{
    float x, y, z;
    float u, v;
};

#define D3DFVF_SKYVERTEX (D3DFVF_XYZ | D3DFVF_TEX1)

HRESULT InitD3D(HWND hWnd)
{
    D3DPRESENT_PARAMETERS d3dpp;
    ZeroMemory(&d3dpp, sizeof(d3dpp));

    D3D = Direct3DCreate9(D3D_SDK_VERSION);

    if (!D3D)
        return E_FAIL;  

    d3dpp.Windowed = TRUE;
    d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
    d3dpp.EnableAutoDepthStencil = TRUE;
    d3dpp.AutoDepthStencilFormat = D3DFMT_D16;  

    if (FAILED(D3D->CreateDevice(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        hWnd,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING,
        &d3dpp,
        &d3dDevice)))
    {
        return E_FAIL;
    }

    d3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
    d3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    d3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    d3dDevice->SetRenderState(D3DRS_AMBIENT, 0x00FFFFFF);

    d3dDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    d3dDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    d3dDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

    return S_OK;
}

void LoadSkybox()
{
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_front.bmp", &skyTex[0]);
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_back.bmp", &skyTex[1]);
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_left.bmp", &skyTex[2]);
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_right.bmp", &skyTex[3]);
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_top.bmp", &skyTex[4]);
    D3DXCreateTextureFromFileA(d3dDevice, "skybox_bottom.bmp", &skyTex[5]);
}

void DrawQuad(LPDIRECT3DTEXTURE9 tex, SKYVERTEX v[4])
{
    d3dDevice->SetTexture(0, tex);
    d3dDevice->SetFVF(D3DFVF_SKYVERTEX);

    d3dDevice->DrawPrimitiveUP(
        D3DPT_TRIANGLESTRIP,
        2,
        v,
        sizeof(SKYVERTEX)
    );
}

void DrawSkybox()
{
    d3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);   
    d3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

    float s = 50.0f;

    SKYVERTEX front[] =
    {
        {-s,-s, s,0,1}, {-s, s, s,0,0},
        { s,-s, s,1,1}, { s, s, s,1,0}
    };

    SKYVERTEX back[] =
    {
        { s,-s,-s,0,1}, { s, s,-s,0,0},
        {-s,-s,-s,1,1}, {-s, s,-s,1,0}
    };

    SKYVERTEX left[] =
    {
        {-s,-s,-s,0,1}, {-s, s,-s,0,0},
        {-s,-s, s,1,1}, {-s, s, s,1,0}
    };

    SKYVERTEX right[] =
    {
        {s,-s, s,0,1}, {s, s, s,0,0},
        {s,-s,-s,1,1}, {s, s,-s,1,0}
    };

    SKYVERTEX top[] =
    {
        {-s, s, s,0,1}, {-s, s,-s,0,0},
        { s, s, s,1,1}, { s, s,-s,1,0}
    };

    SKYVERTEX bottom[] =
    {
        {-s,-s,-s,0,1}, {-s,-s, s,0,0},
        { s,-s,-s,1,1}, { s,-s, s,1,0}
    };

    D3DXMATRIX oldView, view;

    d3dDevice->GetTransform(D3DTS_VIEW, &oldView);

    view = oldView;

    view._41 = 0.0f;
    view._42 = 0.0f;
    view._43 = 0.0f;

    d3dDevice->SetTransform(D3DTS_VIEW, &view);

    DrawQuad(skyTex[0], front);
    DrawQuad(skyTex[1], back);
    DrawQuad(skyTex[2], left);
    DrawQuad(skyTex[3], right);
    DrawQuad(skyTex[4], top);
    DrawQuad(skyTex[5], bottom);

    d3dDevice->SetTransform(D3DTS_VIEW, &oldView);

    d3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
}

HRESULT InitGeometry()
{
    car = new CustomMeshObject(d3dDevice);

    car->LoadMesh("copcrsr_hp.x");

    car->translationZ = -2.0f;
    car->scale = 0.5f;

    camera = new CXCamera(d3dDevice);

    LoadSkybox();

    return S_OK;
}

VOID Cleanup()
{
    if (car) delete car;
    if (camera) delete camera;

    for (int i = 0; i < 6; i++)
    {
        if (skyTex[i])
            skyTex[i]->Release();
    }

    if (d3dDevice)
        d3dDevice->Release();

    if (D3D)
        D3D->Release();
}

VOID Render()
{
    d3dDevice->Clear(
        0,
        NULL,
        D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
        D3DCOLOR_XRGB(180, 180, 180),
        1.0f,
        0
    );

    if (SUCCEEDED(d3dDevice->BeginScene()))
    {
        D3DXVECTOR3 eye(
            car->translationX + sin(mouseCamX) * cos(mouseCamY) * camZ + camOffsetX,
            car->translationY + sin(mouseCamY) * camZ + camY,
            car->translationZ + cos(mouseCamX) * cos(mouseCamY) * camZ + camOffsetZ
        );

        D3DXVECTOR3 look(
            car->translationX,
            car->translationY,
            car->translationZ
        );

        D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);

        camera->LookAtPos(&eye, &look, &up);
        camera->Update();

        D3DXMATRIX proj;

        D3DXMatrixPerspectiveFovLH(
            &proj,
            D3DX_PI / 4,
            1000.0f / 650.0f,
            1.0f,
            100.0f
        );

        d3dDevice->SetTransform(D3DTS_PROJECTION, &proj);

        DrawSkybox();

        car->rotationX = carRotationX;
        car->rotationY = carRotationY;
        car->rotationZ = carRotationZ;

        car->DrawMesh();

        d3dDevice->EndScene();
    }

    d3dDevice->Present(NULL, NULL, NULL, NULL);
}

LRESULT WINAPI MsgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_DESTROY)
    {
        Cleanup();

        PostQuitMessage(0);

        return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

INT WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, INT)
{
    WNDCLASSEX wc =
    {
        sizeof(WNDCLASSEX),
        CS_CLASSDC,
        MsgProc,
        0L,
        0L,
        GetModuleHandle(NULL),
        NULL,
        NULL,
        NULL,
        NULL,
        "D3D Tutorial",
        NULL
    };

    RegisterClassEx(&wc);

    hWnd = CreateWindow(
        "D3D Tutorial",
        "D3D Mesh Project",
        WS_OVERLAPPEDWINDOW,
        100,
        100,
        1000,
        650,
        NULL,
        NULL,
        wc.hInstance,
        NULL
    );


    if (SUCCEEDED(InitD3D(hWnd)))
    {
        inputDevice = new InputDeviceObject(hInst, hWnd);

        if (SUCCEEDED(InitGeometry()))
        {
            ShowWindow(hWnd, SW_SHOWDEFAULT);

            UpdateWindow(hWnd);

           

            PlaySound(
                TEXT("police.wav"),
                NULL,
                SND_FILENAME | SND_ASYNC | SND_LOOP
            );

            MSG msg;

            ZeroMemory(&msg, sizeof(msg));

            while (msg.message != WM_QUIT)
            {
                if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
                {
                    TranslateMessage(&msg);

                    DispatchMessage(&msg);
                }
                else
                {
                    inputDevice->DetectInput();

                    mouseCamX += inputDevice->g_pMousestate.lX * 0.008f;
                    mouseCamY += inputDevice->g_pMousestate.lY * 0.008f;

                   
                    if (mouseCamX > 1.5f) mouseCamX = 1.5f;
                    if (mouseCamX < -1.5f)  mouseCamX = -1.5f;




                    if (mouseCamY > 1.4f)  mouseCamY = 1.4f;
                    if (mouseCamY < -0.5f) mouseCamY = -0.5f;

                    if (inputDevice->g_pMousestate.rgbButtons[0] & 0x80)
                        carRotationY += 0.01f;

                    if (inputDevice->g_Keystate[DIK_LEFT] & 0x80)
                    {
                        camOffsetX -= cos(mouseCamX) * 0.1f;
                        camOffsetZ += sin(mouseCamX) * 0.1f;
                    }

                    if (inputDevice->g_Keystate[DIK_RIGHT] & 0x80)
                    {
                        camOffsetX += cos(mouseCamX) * 0.1f;
                        camOffsetZ -= sin(mouseCamX) * 0.1f;
                    }

                    if (inputDevice->g_Keystate[DIK_UP] & 0x80)
                    {
                        camOffsetX -= sin(mouseCamX) * 0.1f;
                        camOffsetZ -= cos(mouseCamX) * 0.1f;
                    }

                    if (inputDevice->g_Keystate[DIK_DOWN] & 0x80)
                    {
                        camOffsetX += sin(mouseCamX) * 0.1f;
                        camOffsetZ += cos(mouseCamX) * 0.1f;
                    }

                    if (inputDevice->g_Keystate[DIK_4] & 0x80)
                    {
                        camZ -= 0.1f;
                        if (camZ < 3.0f) camZ = 3.0f;
                    }

                    if (inputDevice->g_Keystate[DIK_5] & 0x80)
                    {
                        camZ += 0.1f;
                        if (camZ > 20.0f) camZ = 20.0f;
                    }

                    if (inputDevice->g_Keystate[DIK_W] & 0x80)
                        car->translationZ += 0.3f;

                    if (inputDevice->g_Keystate[DIK_S] & 0x80)
                        car->translationZ -= 0.3f;

                    if (inputDevice->g_Keystate[DIK_A] & 0x80)
                        car->translationX -= 0.3f;

                    if (inputDevice->g_Keystate[DIK_D] & 0x80)
                        car->translationX += 0.3f;

                    if (inputDevice->g_Keystate[DIK_Q] & 0x80)
                        car->translationY += 0.3f;

                    if (inputDevice->g_Keystate[DIK_E] & 0x80)
                        car->translationY -= 0.3f;

                    if (inputDevice->g_Keystate[DIK_Z] & 0x80)
                        carRotationY -= 0.05f;

                    if (inputDevice->g_Keystate[DIK_X] & 0x80)
                        carRotationY += 0.05f;

                    if (inputDevice->g_Keystate[DIK_C] & 0x80)
                        carRotationX -= 0.05f;

                    if (inputDevice->g_Keystate[DIK_V] & 0x80)
                        carRotationX += 0.05f;

                    if (inputDevice->g_Keystate[DIK_ESCAPE] & 0x80)
                    {
                        PostMessage(hWnd, WM_DESTROY, 0, 0);
                    }

                    Render();
                }
            }
        }
    }

    CoUninitialize();

    UnregisterClass("D3D Tutorial", wc.hInstance);

    return 0;
}