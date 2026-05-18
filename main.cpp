#include <Windows.h>
#include <d3d9.h>
#include <cmath>
#include "detours.h"
#pragma comment(lib, "d3d9.lib")

typedef HRESULT(WINAPI* xDrawPrim)(LPDIRECT3DDEVICE9 pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount);
xDrawPrim oDrawPrim = NULL;

typedef HRESULT(WINAPI* xEndScene)(LPDIRECT3DDEVICE9 pDevice);
xEndScene oEndScene = NULL;

LPDIRECT3DVERTEXBUFFER9 StreamData;
UINT Stride;
UINT OffsetInBytes;

// Textures for Weapon Chams
LPDIRECT3DTEXTURE9 texBlack = NULL;
LPDIRECT3DTEXTURE9 texDarkOrange = NULL;

// Textures for Classic Chams
LPDIRECT3DTEXTURE9 GREEN = NULL;
LPDIRECT3DTEXTURE9 BLACK = NULL;
bool texturesInitialized = false; // Flag to initialize textures only once

// Menu, Crosshair, Chams, Weapon Chams, Classic Chams Variables
bool bMenuVisible = false; // Menu visibility (Insert)
bool bCrosshair = false; // Crosshair ON/OFF
bool bChams = true; // Player Chams ON/OFF (solid color)
bool bWeaponChams = false; // Weapon Chams mode
bool bClassicChams = false; // Classic Chams mode
bool bMenuTogglePressed = false; // For Insert debounce
bool bUpPressed = false; // For Up arrow debounce
bool bDownPressed = false; // For Down arrow debounce
bool bLeftPressed = false; // For Left arrow debounce
bool bRightPressed = false; // For Right arrow debounce
bool bCursorVisible = true; // Blinking cursor state
DWORD lastCursorToggle = 0; // Time of last cursor toggle
float ScreenCenterX = 0.0f; // Crosshair center X
float ScreenCenterY = 0.0f; // Crosshair center Y
D3DCOLOR currentCrosshairColor = D3DCOLOR_XRGB(255, 0, 0); // Current crosshair color (starts red)
D3DVIEWPORT9 g_ViewPort; // Viewport for screen dimensions
int crosshairState = 0; // 0: Red, 1: Blue, 2: Green, 3: Yellow, 4: Violet, 5: Black, 6: Orange, 7: DotCircle (same as normal color), 8: OFF
int chamsState = 8; // Start with blue (0-12: ON colors, 13: OFF)
int selectedOption = 0; // Current menu option (0-3)

// Crosshair color array (7 colors + DotCircle uses current normal color + OFF)
D3DCOLOR crosshairColors[] = {
    D3DCOLOR_XRGB(255, 0, 0),      // Red
    D3DCOLOR_XRGB(0, 0, 255),      // Blue
    D3DCOLOR_XRGB(0, 255, 0),      // Green
    D3DCOLOR_XRGB(255, 255, 0),    // Yellow
    D3DCOLOR_XRGB(148, 0, 211),    // Violet
    D3DCOLOR_XRGB(0, 0, 0),        // Black
    D3DCOLOR_XRGB(255, 165, 0)     // Orange
};
const int numCrosshairColors = sizeof(crosshairColors) / sizeof(crosshairColors[0]);

// Player Chams color array
D3DCOLOR chamColors[] = {
    D3DCOLOR_ARGB(255, 255, 0, 0),      // Red
    D3DCOLOR_ARGB(255, 255, 255, 0),    // Yellow
    D3DCOLOR_ARGB(255, 0, 0, 0),        // Black
    D3DCOLOR_ARGB(255, 0, 255, 0),      // Green
    D3DCOLOR_ARGB(255, 255, 255, 255),  // White
    D3DCOLOR_ARGB(255, 255, 105, 180),  // Pink
    D3DCOLOR_ARGB(255, 148, 0, 211),    // Violet
    D3DCOLOR_ARGB(255, 255, 165, 0),    // Orange
    D3DCOLOR_ARGB(255, 0, 0, 255),      // Blue
    D3DCOLOR_ARGB(255, 0, 100, 0),      // Dark Green
    D3DCOLOR_ARGB(255, 139, 69, 19),    // Brown
    D3DCOLOR_ARGB(255, 204, 153, 0),    // Dark Yellow
    D3DCOLOR_ARGB(255, 128, 128, 128)   // Gray
};
const int numColors = sizeof(chamColors) / sizeof(chamColors[0]);

// Pixel font (5x7 grid, a-z, 0-9, -, /, :, ., space)
const int fontWidth = 5, fontHeight = 7;
const int font[64][7][5] = {
    // a
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{0,0,0,0,1},{0,1,1,1,1},{1,0,0,0,1},{0,1,1,1,1}},
    // b
    {{1,0,0,0,0},{1,0,0,0,0},{1,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,1,1,1,0}},
    // c
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{1,0,0,0,0},{1,0,0,0,0},{1,0,0,0,0},{0,1,1,1,0}},
    // d
    {{0,0,0,0,1},{0,0,0,0,1},{0,1,1,1,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1}},
    // e
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{1,0,0,0,1},{1,1,1,1,1},{1,0,0,0,0},{0,1,1,1,0}},
    // f
    {{0,0,1,1,0},{0,1,0,0,1},{0,1,0,0,0},{1,1,1,1,0},{0,1,0,0,0},{0,1,0,0,0},{0,1,0,0,0}},
    // g
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1},{0,0,0,0,1}},
    // h
    {{1,0,0,0,0},{1,0,0,0,0},{1,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1}},
    // i
    {{0,0,1,0,0},{0,0,0,0,0},{0,1,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,1,1,1,0}},
    // j
    {{0,0,0,1,0},{0,0,0,0,0},{0,0,0,1,0},{0,0,0,1,0},{0,0,0,1,0},{1,0,0,1,0},{0,1,1,0,0}},
    // k
    {{1,0,0,0,0},{1,0,0,0,0},{1,0,0,1,0},{1,0,1,0,0},{1,1,0,0,0},{1,0,1,0,0},{1,0,0,1,0}},
    // l
    {{0,1,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,1,1,1,0}},
    // m
    {{0,0,0,0,0},{0,0,0,0,0},{1,1,0,1,1},{1,0,1,0,1},{1,0,1,0,1},{1,0,1,0,1},{1,0,1,0,1}},
    // n
    {{0,0,0,0,0},{0,0,0,0,0},{1,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1}},
    // o
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // p
    {{0,0,0,0,0},{0,0,0,0,0},{1,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,1,1,1,0},{1,0,0,0,0}},
    // q
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1},{0,0,0,0,1}},
    // r
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,1,1,0},{1,1,0,0,1},{1,0,0,0,0},{1,0,0,0,0},{1,0,0,0,0}},
    // s
    {{0,0,0,0,0},{0,0,0,0,0},{0,1,1,1,0},{1,0,0,0,0},{0,1,1,1,0},{0,0,0,0,1},{1,1,1,1,0}},
    // t
    {{0,0,1,0,0},{0,0,1,0,0},{1,1,1,1,1},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,1,1,1,0}},
    // u
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1}},
    // v
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,0,1,0},{0,0,1,0,0}},
    // w
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,1,0,1},{1,1,0,1,1},{1,0,0,0,1}},
    // x
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,0,0,1},{0,1,0,1,0},{0,0,1,0,0},{0,1,0,1,0},{1,0,0,0,1}},
    // y
    {{0,0,0,0,0},{0,0,0,0,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1},{0,0,0,0,1}},
    // z
    {{0,0,0,0,0},{0,0,0,0,0},{1,1,1,1,1},{0,0,0,1,0},{0,0,1,0,0},{0,1,0,0,0},{1,1,1,1,1}},
    // 0
    {{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // 1
    {{0,0,1,0,0},{0,1,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,1,1,1,0}},
    // 2
    {{0,1,1,1,0},{1,0,0,0,1},{0,0,0,0,1},{0,0,1,1,0},{0,1,0,0,0},{1,0,0,0,0},{1,1,1,1,1}},
    // 3
    {{0,1,1,1,0},{1,0,0,0,1},{0,0,0,0,1},{0,1,1,1,0},{0,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // 4
    {{1,0,0,0,1},{1,0,0,0,1},{1,0,0,0,1},{1,1,1,1,1},{0,0,0,0,1},{0,0,0,0,1},{0,0,0,0,1}},
    // 5
    {{1,1,1,1,1},{1,0,0,0,0},{1,0,0,0,0},{1,1,1,1,0},{0,0,0,0,1},{0,0,0,0,1},{1,1,1,1,0}},
    // 6
    {{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,0},{1,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // 7
    {{1,1,1,1,1},{0,0,0,0,1},{0,0,0,1,0},{0,0,1,0,0},{0,1,0,0,0},{0,1,0,0,0},{0,1,0,0,0}},
    // 8
    {{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // 9
    {{0,1,1,1,0},{1,0,0,0,1},{1,0,0,0,1},{0,1,1,1,1},{0,0,0,0,1},{1,0,0,0,1},{0,1,1,1,0}},
    // -
    {{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{1,1,1,1,1},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0}},
    // /
    {{0,0,0,0,1},{0,0,0,1,0},{0,0,1,0,0},{0,1,0,0,0},{1,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0}},
    // :
    {{0,0,0,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,0,0,0},{0,0,1,0,0},{0,0,1,0,0},{0,0,0,0,0}},
    // .
    {{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,1,0,0},{0,0,0,0,0}}
};

// Color names for crosshair and chams (updated for "dot")
const char* crosshairColorNames[] = { "red", "blue", "green", "yellow", "violet", "black", "orange", "dot" };
const char* chamColorNames[] = { "red", "yellow", "black", "green", "white", "pink", "violet", "orange", "blue", "d.green", "brown", "d.yellow", "gray" };

// Helper function to generate 1x1 solid color texture
void GenerateTexture(LPDIRECT3DDEVICE9 pDevice, LPDIRECT3DTEXTURE9* ppTexture, D3DCOLOR color)
{
    if (FAILED(pDevice->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, ppTexture, NULL)))
        return;

    D3DLOCKED_RECT lr;
    if (SUCCEEDED((*ppTexture)->LockRect(0, &lr, NULL, 0)))
    {
        *(DWORD*)lr.pBits = color;
        (*ppTexture)->UnlockRect(0);
    }
}

// Draw a single pixel (1x1 for smaller font)
void DrawPixel(LPDIRECT3DDEVICE9 pDevice, int x, int y, D3DCOLOR color)
{
    D3DRECT rect = { x, y, x + 1, y + 1 };
    pDevice->Clear(1, &rect, D3DCLEAR_TARGET, color, 0, 0);
}

// Draw a character using 5x7 pixel font
void DrawChar(LPDIRECT3DDEVICE9 pDevice, char c, int x, int y, D3DCOLOR color)
{
    int index;
    if (c >= 'a' && c <= 'z') index = c - 'a';
    else if (c >= '0' && c <= '9') index = 26 + (c - '0');
    else if (c == '-') index = 36;
    else if (c == '/') index = 37;
    else if (c == ':') index = 38;
    else if (c == '.') index = 39;
    else return; // Skip unsupported chars (space is empty)

    for (int i = 0; i < fontHeight; i++)
    {
        for (int j = 0; j < fontWidth; j++)
        {
            if (font[index][i][j])
                DrawPixel(pDevice, x + j, y + i, color);
        }
    }
}

// Draw a string
void DrawString(LPDIRECT3DDEVICE9 pDevice, const char* str, int x, int y, D3DCOLOR color)
{
    for (int i = 0; str[i]; i++)
    {
        DrawChar(pDevice, str[i], x + i * 7, y, color); // 7px spacing (5px char + 2px gap)
    }
}

// Hooked DrawPrimitive Function
HRESULT WINAPI hkDrawPrim(LPDIRECT3DDEVICE9 pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount)
{
    if (pDevice->GetStreamSource(0, &StreamData, &OffsetInBytes, &Stride) == D3D_OK)
    {
        StreamData->Release();
    }

    // Solid Player Chams (Stride == 64)
    if (Stride == 64 && bChams)
    {
        pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, chamColors[chamsState]);
        pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
        oDrawPrim(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

        pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    }

    // Classic Chams (new version - green through walls, black visible)
    if (Stride == 64 && bClassicChams)
    {
        if (!texturesInitialized)
        {
            GenerateTexture(pDevice, &GREEN, D3DCOLOR_ARGB(255, 0, 255, 0));  // GREEN for Enemy / through walls
            GenerateTexture(pDevice, &BLACK, D3DCOLOR_ARGB(255, 0, 0, 0));   // BLACK for Teammate / visible
            texturesInitialized = true;
        }

        pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);  // Disable Depth Buffer (Wallhack)
        pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE); // Prevent Invisible Model Bug
        pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE); // Anti-Lag Fix

        // Wallhack / through walls = Green
        pDevice->SetTexture(0, GREEN);
        oDrawPrim(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

        // Visible / in front = Black
        pDevice->SetTexture(0, BLACK);
        pDevice->SetRenderState(D3DRS_ZENABLE, TRUE); // Restore Normal Depth Buffer
    }

    // Weapon Chams (Stride == 32)
    else if (Stride == 32 && bWeaponChams)
    {
        // Pass 1: Behind walls – black
        pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        pDevice->SetTexture(0, texBlack);
        oDrawPrim(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

        // Pass 2: In front – dark orange
        pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        pDevice->SetTexture(0, texDarkOrange);
        oDrawPrim(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

        // Restore texture state
        pDevice->SetTexture(0, NULL);
    }

    return oDrawPrim(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);
}

// Hooked EndScene Function (unchanged)
HRESULT WINAPI hkEndScene(LPDIRECT3DDEVICE9 pDevice)
{
    // Get viewport dimensions
    pDevice->GetViewport(&g_ViewPort);
    ScreenCenterX = (float)g_ViewPort.Width / 2;
    ScreenCenterY = (float)g_ViewPort.Height / 2;

    // Draw crosshair if enabled
    if (bCrosshair)
    {
        if (crosshairState < 7) // Normal crosshair (0-6)
        {
            D3DRECT rec2 = { (LONG)(ScreenCenterX - 15), (LONG)ScreenCenterY, (LONG)(ScreenCenterX + 15), (LONG)(ScreenCenterY + 1) }; // Horizontal
            D3DRECT rec3 = { (LONG)ScreenCenterX, (LONG)(ScreenCenterY - 15), (LONG)(ScreenCenterX + 1), (LONG)(ScreenCenterY + 15) }; // Vertical
            pDevice->Clear(1, &rec2, D3DCLEAR_TARGET, crosshairColors[crosshairState], 0, 0);
            pDevice->Clear(1, &rec3, D3DCLEAR_TARGET, crosshairColors[crosshairState], 0, 0);
        }
        else if (crosshairState == 7) // Dot Circle in Box (uses current normal crosshair color)
        {
            D3DCOLOR color = crosshairColors[crosshairState % 7]; // Use the last normal color
            float halfW = 12.5f;  // 25 / 2
            float halfH = 12.5f;

            // Draw 2px thick box
            D3DRECT top = { (LONG)(ScreenCenterX - halfW), (LONG)(ScreenCenterY - halfH), (LONG)(ScreenCenterX + halfW), (LONG)(ScreenCenterY - halfH + 2) };
            D3DRECT bottom = { (LONG)(ScreenCenterX - halfW), (LONG)(ScreenCenterY + halfH - 2), (LONG)(ScreenCenterX + halfW), (LONG)(ScreenCenterY + halfH) };
            D3DRECT left = { (LONG)(ScreenCenterX - halfW), (LONG)(ScreenCenterY - halfH), (LONG)(ScreenCenterX - halfW + 2), (LONG)(ScreenCenterY + halfH) };
            D3DRECT right = { (LONG)(ScreenCenterX + halfW - 2), (LONG)(ScreenCenterY - halfH), (LONG)(ScreenCenterX + halfW), (LONG)(ScreenCenterY + halfH) };

            pDevice->Clear(1, &top, D3DCLEAR_TARGET, color, 0, 0);
            pDevice->Clear(1, &bottom, D3DCLEAR_TARGET, color, 0, 0);
            pDevice->Clear(1, &left, D3DCLEAR_TARGET, color, 0, 0);
            pDevice->Clear(1, &right, D3DCLEAR_TARGET, color, 0, 0);

            // Draw 1px thick circle (radius ~6px)
            int radius = 6;
            int cx = (int)ScreenCenterX;
            int cy = (int)ScreenCenterY;
            for (int y = -radius; y <= radius; y++)
            {
                int x = (int)sqrt(radius * radius - y * y);
                D3DRECT h1 = { cx - x, cy + y, cx - x + 1, cy + y + 1 };
                D3DRECT h2 = { cx + x, cy + y, cx + x + 1, cy + y + 1 };
                pDevice->Clear(1, &h1, D3DCLEAR_TARGET, color, 0, 0);
                pDevice->Clear(1, &h2, D3DCLEAR_TARGET, color, 0, 0);
            }
            for (int x = -radius; x <= radius; x++)
            {
                int y = (int)sqrt(radius * radius - x * x);
                D3DRECT v1 = { cx + x, cy - y, cx + x + 1, cy - y + 1 };
                D3DRECT v2 = { cx + x, cy + y, cx + x + 1, cy + y + 1 };
                pDevice->Clear(1, &v1, D3DCLEAR_TARGET, color, 0, 0);
                pDevice->Clear(1, &v2, D3DCLEAR_TARGET, color, 0, 0);
            }

            // Center dot
            D3DRECT center = { cx, cy, cx + 1, cy + 1 };
            pDevice->Clear(1, &center, D3DCLEAR_TARGET, color, 0, 0);
        }
    }

    // Menu input handling
    if (GetAsyncKeyState(VK_INSERT) & 0x8000)
    {
        if (!bMenuTogglePressed)
        {
            bMenuVisible = !bMenuVisible;
            bMenuTogglePressed = true;
            MessageBeep(MB_OK); // Beep for toggle
        }
    }
    else
    {
        bMenuTogglePressed = false;
    }

    if (bMenuVisible)
    {
        // Navigate menu (Up/Down for selection, Left/Right for toggling/cycling)
        if (GetAsyncKeyState(VK_UP) & 0x8000)
        {
            if (!bUpPressed)
            {
                selectedOption = (selectedOption - 1 + 4) % 4; // Wrap around (now 4 options)
                bUpPressed = true;
            }
        }
        else
        {
            bUpPressed = false;
        }

        if (GetAsyncKeyState(VK_DOWN) & 0x8000)
        {
            if (!bDownPressed)
            {
                selectedOption = (selectedOption + 1) % 4; // Wrap around
                bDownPressed = true;
            }
        }
        else
        {
            bDownPressed = false;
        }

        if (GetAsyncKeyState(VK_LEFT) & 0x8000)
        {
            if (!bLeftPressed)
            {
                switch (selectedOption)
                {
                case 0: // Crosshair
                    crosshairState = (crosshairState - 1 + 9) % 9; // Now 9 states
                    bCrosshair = (crosshairState != 8);
                    break;
                case 1: // Player Chams (solid)
                    chamsState = (chamsState - 1 + 14) % 14; // Reverse cycle
                    bChams = (chamsState != 13);
                    break;
                case 2: // Weapon Chams
                    bWeaponChams = !bWeaponChams;
                    break;
                case 3: // Classic Chams
                    bClassicChams = !bClassicChams;
                    break;
                }
                bLeftPressed = true;
            }
        }
        else
        {
            bLeftPressed = false;
        }

        if (GetAsyncKeyState(VK_RIGHT) & 0x8000)
        {
            if (!bRightPressed)
            {
                switch (selectedOption)
                {
                case 0: // Crosshair
                    crosshairState = (crosshairState + 1) % 9; // Now 9 states
                    bCrosshair = (crosshairState != 8);
                    break;
                case 1: // Player Chams (solid)
                    chamsState = (chamsState + 1) % 14;
                    bChams = (chamsState != 13);
                    break;
                case 2: // Weapon Chams
                    bWeaponChams = !bWeaponChams;
                    break;
                case 3: // Classic Chams
                    bClassicChams = !bClassicChams;
                    break;
                }
                bRightPressed = true;
            }
        }
        else
        {
            bRightPressed = false;
        }

        // Draw menu background
        D3DRECT menuRect = { 50, 50, 200, 200 }; // 150x150
        pDevice->Clear(1, &menuRect, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 0, 0); // Black

        // Draw double-line border (neon green)
        D3DRECT outerBorder = { 48, 48, 202, 202 }; // 2px outside
        for (int i = 0; i < 2; i++)
        {
            D3DRECT rect = { outerBorder.x1 + i, outerBorder.y1 + i, outerBorder.x2 - i, outerBorder.y1 + i + 1 }; // Top
            pDevice->Clear(1, &rect, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);
            rect = { outerBorder.x1 + i, outerBorder.y2 - i - 1, outerBorder.x2 - i, outerBorder.y2 - i }; // Bottom
            pDevice->Clear(1, &rect, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);
            rect = { outerBorder.x1 + i, outerBorder.y1 + i, outerBorder.x1 + i + 1, outerBorder.y2 - i }; // Left
            pDevice->Clear(1, &rect, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);
            rect = { outerBorder.x2 - i - 1, outerBorder.y1 + i, outerBorder.x2 - i, outerBorder.y2 - i }; // Right
            pDevice->Clear(1, &rect, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);
        }

        // Draw horizontal border between title and options
        D3DRECT separator = { 50, 75, 200, 77 }; // 2px thick
        pDevice->Clear(1, &separator, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);

        // Draw title
        DrawString(pDevice, "sxf haxxxx", 60, 60, D3DCOLOR_XRGB(0, 255, 0)); // Neon green

        // Draw menu options
        const char* options[4] = {
            bCrosshair ? "xhair: " : "xhair: off",
            bChams ? "chams: " : "chams: off",
            bWeaponChams ? "weapon chams: on" : "weapon chams: off",
            bClassicChams ? "classic chams: on" : "classic chams: off"
        };

        for (int i = 0; i < 4; i++)
        {
            D3DCOLOR color = (i == selectedOption) ? D3DCOLOR_XRGB(0, 255, 0) : D3DCOLOR_XRGB(150, 150, 150);
            int y = 85 + i * 15; // 15px spacing for 4 options

            // Draw option text
            DrawString(pDevice, options[i], 60, y, color);

            // Append color names for crosshair and player chams
            if (i == 0 && bCrosshair)
                DrawString(pDevice, crosshairColorNames[crosshairState], 60 + 7 * 11, y, color); // After "crosshair: "
            if (i == 1 && bChams)
                DrawString(pDevice, chamColorNames[chamsState], 60 + 7 * 7, y, color); // After "chams: "
        }

        // Draw blinking cursor for selected option
        if (GetTickCount() - lastCursorToggle > 500)
        {
            bCursorVisible = !bCursorVisible;
            lastCursorToggle = GetTickCount();
        }
        if (bCursorVisible)
        {
            int y = 85 + selectedOption * 15;
            D3DRECT cursor = { 55, y, 59, y + 7 }; // 4x7 cursor
            pDevice->Clear(1, &cursor, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 255, 0), 0, 0);
        }
    }

    return oEndScene(pDevice);
}

DWORD Device;

// DirectX Initialization
LRESULT CALLBACK MsgProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void DirectX()
{
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, MsgProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, L"DX", NULL };
    RegisterClassEx(&wc);
    HWND hWnd = CreateWindow(L"DX", NULL, WS_OVERLAPPEDWINDOW, 100, 100, 300, 300, GetDesktopWindow(), NULL, wc.hInstance, NULL);

    LPDIRECT3D9 pD3D = Direct3DCreate9(D3D_SDK_VERSION);
    D3DPRESENT_PARAMETERS d3dpp;
    ZeroMemory(&d3dpp, sizeof(d3dpp));
    d3dpp.Windowed = TRUE;
    d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;

    LPDIRECT3DDEVICE9 pd3dDevice;
    pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &pd3dDevice);

    // Create textures for Weapon Chams
    pd3dDevice->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &texBlack, NULL);
    D3DLOCKED_RECT lr;
    texBlack->LockRect(0, &lr, NULL, 0);
    *(DWORD*)lr.pBits = D3DCOLOR_ARGB(255, 0, 0, 0); // Black
    texBlack->UnlockRect(0);

    pd3dDevice->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &texDarkOrange, NULL);
    texDarkOrange->LockRect(0, &lr, NULL, 0);
    *(DWORD*)lr.pBits = D3DCOLOR_ARGB(255, 204, 102, 0); // Dark orange
    texDarkOrange->UnlockRect(0);

    DWORD* pVTable = (DWORD*)pd3dDevice;
    pVTable = (DWORD*)pVTable[0];

    Device = pVTable[82]; // Index for DrawPrimitive
    oEndScene = (xEndScene)DetourFunction((PBYTE)pVTable[42], (PBYTE)hkEndScene); // Hook EndScene
    oDrawPrim = (xDrawPrim)DetourFunction((PBYTE)Device, (PBYTE)hkDrawPrim);

    DestroyWindow(hWnd);
}

DWORD WINAPI Hook(void* Param)
{
    DirectX();
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved)
{
    if (fdwReason == DLL_PROCESS_ATTACH)
    {
        // Display message box when DLL is loaded
        MessageBoxA(NULL, "Made by SXF", "DLL Loaded", MB_OK | MB_ICONINFORMATION);
        CreateThread(0, 0, Hook, 0, 0, 0);
    }
    else if (fdwReason == DLL_PROCESS_DETACH)
    {
        // Release textures
        if (texBlack) texBlack->Release();
        if (texDarkOrange) texDarkOrange->Release();
        if (GREEN) GREEN->Release();
        if (BLACK) BLACK->Release();
    }
    return TRUE;
}