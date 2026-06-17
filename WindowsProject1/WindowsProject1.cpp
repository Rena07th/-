// WindowsProject1.cpp : アプリケーションのエントリ ポイントを定義します。
//

#include "framework.h"
#include "WindowsProject1.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <ole2.h>
#include <algorithm>
#include <gdiplus.h>
#include <iostream>
#include <ctime>
#include <cstdlib>
#pragma comment(lib, "Gdiplus.lib")
#pragma comment(lib, "Msimg32.lib") // for TransparentBlt
#define MAX_LOADSTRING 100

// グローバル変数:
HINSTANCE hInst;                                // 現在のインターフェイス
WCHAR szTitle[MAX_LOADSTRING];                  // タイトル バーのテキスト
WCHAR szWindowClass[MAX_LOADSTRING];            // メイン ウィンドウ クラス名
// スプライト関連（koishi.bmp を実行フォルダから読み込む）
HBITMAP g_hSprite = NULL;
int g_spriteX = 50;
int g_spriteY = 50;
int g_spriteW = 0;
int g_spriteH = 0;
const int g_spriteMoveDelta = 10;
// 弾幕（上から降ってくる弾）
struct Bullet { bool active; int x; int y; int vx; int vy; int size; };
const int g_maxBullets = 128;
Bullet g_bullets[g_maxBullets];
int g_spawnCounter = 0; // フレームごとのカウンタ
bool g_gameOver = false;
int g_patternMode = 0;
int g_patternTimer = 0;
// GDI+ resources
ULONG_PTR g_gdiplusToken = 0;
Gdiplus::Image* g_pSpriteImage = NULL; // load koishi.png
int g_score = 0;
// 背景の星（点滅）
struct Star { int x; int y; int phase; int speed; };
const int g_numStars = 200;
Star g_stars[g_numStars];

// このコード モジュールに含まれる関数の宣言を転送します:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: ここにコードを挿入してください。
    
    // グローバル文字列を初期化する
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_WINDOWSPROJECT1, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // アプリケーション初期化の実行:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_WINDOWSPROJECT1));

    MSG msg;

    // メイン メッセージ ループ:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  関数: MyRegisterClass()
//
//  目的: ウィンドウ クラスを登録します。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_WINDOWSPROJECT1));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_WINDOWSPROJECT1);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   関数: InitInstance(HINSTANCE, int)
//
//   目的: インスタンス ハンドルを保存して、メイン ウィンドウを作成します
//
//   コメント:
//
//        この関数で、グローバル変数でインスタンス ハンドルを保存し、
//        メイン プログラム ウィンドウを作成および表示します。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // グローバル変数にインスタンス ハンドルを格納する

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   // 実行フォルダからスプライト画像を読み込む（koishi.bmp）
   g_hSprite = (HBITMAP)LoadImageW(NULL, L"koishi.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
   if (g_hSprite)
   {
       BITMAP bm;
       GetObject(g_hSprite, sizeof(bm), &bm);
       g_spriteW = bm.bmWidth;
       g_spriteH = bm.bmHeight;
       // 初期 Y 位置はウィンドウ上部に固定（必要なら調整）
       // 起動時は画面中央に配置する
       RECT rc;
       GetClientRect(hWnd, &rc);
       int cw = rc.right - rc.left;
       int ch = rc.bottom - rc.top;
       g_spriteX = (cw - g_spriteW) / 2;
       g_spriteY = (ch - g_spriteH) / 2;
   }
   else
   {
       // スプライト読み込み失敗時の代替サイズ
       g_spriteW = 32;
       g_spriteH = 32;
   }

   // 乱数初期化、弾配列初期化、タイマー開始
   srand((unsigned)time(NULL));
   for (int i = 0; i < g_maxBullets; ++i) { g_bullets[i].active = false; }
  // 星を初期化
  RECT rc2;
  GetClientRect(hWnd, &rc2);
  int cw2 = rc2.right - rc2.left;
  int ch2 = rc2.bottom - rc2.top;
  for (int i = 0; i < g_numStars; ++i)
  {
      g_stars[i].x = rand() % ((cw2>1)?cw2:1);
      g_stars[i].y = rand() % ((ch2>1)?ch2:1);
      g_stars[i].phase = rand() % 360;
      g_stars[i].speed = 1 + (rand() % 3);
  }

   SetTimer(hWnd, 1, 30, NULL); // 約33FPS

   return TRUE;
}

//
//  関数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目的: メイン ウィンドウのメッセージを処理します。
//
//  WM_COMMAND  - アプリケーション メニューの処理
//  WM_PAINT    - メイン ウィンドウを描画する
//  WM_DESTROY  - 中止メッセージを表示して戻る
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 選択されたメニューの解析:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            BeginPaint(hWnd, &ps);
            RECT rc;
            GetClientRect(hWnd, &rc);
            int cw = rc.right - rc.left;
            int ch = rc.bottom - rc.top;

            // ダブルバッファ用メモリ DC
            HDC memDC = CreateCompatibleDC(ps.hdc);
            HBITMAP hbmMem = CreateCompatibleBitmap(ps.hdc, cw > 0 ? cw : 1, ch > 0 ? ch : 1);
            HBITMAP hOldMem = (HBITMAP)SelectObject(memDC, hbmMem);

            // 黒背景で塗りつぶす
            HBRUSH hBrush = CreateSolidBrush(RGB(0,0,0));
            FillRect(memDC, &rc, hBrush);
            DeleteObject(hBrush);

            // 星を描画（点滅）
            for (int i = 0; i < g_numStars; ++i)
            {
                // フェーズを進めて明るさを変える
                g_stars[i].phase += g_stars[i].speed;
                if (g_stars[i].phase >= 360) g_stars[i].phase -= 360;
                // simple pulsate using sine (0..1)
                double rad = g_stars[i].phase * 3.14159 / 180.0;
                double t = (sin(rad) + 1.0) * 0.5; // 0..1
                int bright = (int)(80 + t * 175); // 80..255
                COLORREF col = RGB(bright, bright, bright);
                SetPixelV(memDC, g_stars[i].x, g_stars[i].y, col);
            }

            // ノイズ（薄い点を少し散らす）
            for (int i = 0; i < 50; ++i)
            {
                int nx = rand() % ((cw>1)?cw:1);
                int ny = rand() % ((ch>1)?ch:1);
                int val = 10 + (rand() % 40);
                SetPixelV(memDC, nx, ny, RGB(val, val, val));
            }

            // スプライトを描画（白を透過色として扱う）
            if (g_hSprite)
            {
                HDC srcDC = CreateCompatibleDC(ps.hdc);
                HBITMAP hOldSrc = (HBITMAP)SelectObject(srcDC, g_hSprite);
                // TransparentBlt を使って白(255,255,255)を透明にする
                TransparentBlt(memDC, g_spriteX, g_spriteY, g_spriteW, g_spriteH,
                               srcDC, 0, 0, g_spriteW, g_spriteH, RGB(255,255,255));
                SelectObject(srcDC, hOldSrc);
                DeleteDC(srcDC);
            }
            else
            {
                // 代替描画（スプライトが無い場合）
                HBRUSH hb = CreateSolidBrush(RGB(0, 255, 0));
                RECT r2 = { g_spriteX, g_spriteY, g_spriteX + g_spriteW, g_spriteY + g_spriteH };
                FillRect(memDC, &r2, hb);
                DeleteObject(hb);
            }

            // 弾を描画（中心に濃い色、周囲に同心円でグロー風）
            for (int i = 0; i < g_maxBullets; ++i)
            {
                if (g_bullets[i].active)
                {
                    int cx = g_bullets[i].x + g_bullets[i].size / 2;
                    int cy = g_bullets[i].y + g_bullets[i].size / 2;
                    int r0 = g_bullets[i].size / 2; // 中心半径
                    // 外側の大きな薄い円（グロー）
                    HBRUSH b1 = CreateSolidBrush(RGB(255, 160, 160));
                    HPEN p1 = CreatePen(PS_NULL, 0, RGB(255,160,160));
                    HBRUSH oldB;
                    HPEN oldP;
                    oldB = (HBRUSH)SelectObject(memDC, b1);
                    oldP = (HPEN)SelectObject(memDC, p1);
                    Ellipse(memDC, cx - r0*3, cy - r0*3, cx + r0*3, cy + r0*3);
                    SelectObject(memDC, oldB);
                    SelectObject(memDC, oldP);
                    DeleteObject(b1);
                    DeleteObject(p1);

                    // 中間のぼかし
                    HBRUSH b2 = CreateSolidBrush(RGB(255, 110, 110));
                    HPEN p2 = CreatePen(PS_NULL, 0, RGB(255,110,110));
                    oldB = (HBRUSH)SelectObject(memDC, b2);
                    oldP = (HPEN)SelectObject(memDC, p2);
                    Ellipse(memDC, cx - r0*2, cy - r0*2, cx + r0*2, cy + r0*2);
                    SelectObject(memDC, oldB);
                    SelectObject(memDC, oldP);
                    DeleteObject(b2);
                    DeleteObject(p2);

                    // 中心の濃い円
                    HBRUSH b3 = CreateSolidBrush(RGB(255, 64, 64));
                    HPEN p3 = CreatePen(PS_NULL, 0, RGB(255,64,64));
                    oldB = (HBRUSH)SelectObject(memDC, b3);
                    oldP = (HPEN)SelectObject(memDC, p3);
                    Ellipse(memDC, cx - r0, cy - r0, cx + r0, cy + r0);
                    SelectObject(memDC, oldB);
                    SelectObject(memDC, oldP);
                    DeleteObject(b3);
                    DeleteObject(p3);
                }
            }

            // ゲームオーバー表示
            if (g_gameOver)
            {
                SetTextColor(memDC, RGB(255,255,255));
                SetBkMode(memDC, TRANSPARENT);
                RECT rtxt = { 0, 0, cw, ch };
                DrawTextW(memDC, L"Game Over", -1, &rtxt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // メモリ DC を画面に転送
            BitBlt(ps.hdc, 0, 0, cw, ch, memDC, 0, 0, SRCCOPY);

            // 後始末
            SelectObject(memDC, hOldMem);
            DeleteObject(hbmMem);
            DeleteDC(memDC);

            EndPaint(hWnd, &ps);
        }
        break;
    case WM_KEYDOWN:
        {
            int vk = (int)wParam;
            RECT rc;
            GetClientRect(hWnd, &rc);
            int maxX = max(0, rc.right - g_spriteW);
            int maxY = max(0, rc.bottom - g_spriteH);
            if (vk == VK_LEFT)
            {
                g_spriteX -= g_spriteMoveDelta;
                if (g_spriteX < 0) g_spriteX = 0;
                InvalidateRect(hWnd, NULL, FALSE);
            }
            else if (vk == VK_RIGHT)
            {
                g_spriteX += g_spriteMoveDelta;
                if (g_spriteX > maxX) g_spriteX = maxX;
                InvalidateRect(hWnd, NULL, FALSE);
            }
            else if (vk == VK_UP)
            {
                g_spriteY -= g_spriteMoveDelta;
                if (g_spriteY < 0) g_spriteY = 0;
                InvalidateRect(hWnd, NULL, FALSE);
            }
            else if (vk == VK_DOWN)
            {
                g_spriteY += g_spriteMoveDelta;
                if (g_spriteY > maxY) g_spriteY = maxY;
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_ERASEBKGND:
        // 背景は WM_PAINT で常に黒で描画するので既定の消去は行わない（ちらつき防止）
        return 1;
    case WM_TIMER:
        if (wParam == 1 && !g_gameOver)
        {
            RECT rc;
            GetClientRect(hWnd, &rc);
            int cw = rc.right - rc.left;
            int ch = rc.bottom - rc.top;

            // パターン制御とスポーン間隔
            g_spawnCounter++;
            g_patternTimer++;
            if (g_patternTimer >= 600) { g_patternTimer = 0; g_patternMode = (g_patternMode + 1) % 3; }
            if (g_spawnCounter >= 10) // 約毎300ms（30ms * 10）
            {
                g_spawnCounter = 0;
                // 新しい弾を追加（パターン毎に異なるスポーン）
                if (g_patternMode == 0)
                {
                    // ランダム落下
                    for (int i = 0; i < g_maxBullets; ++i)
                    {
                        if (!g_bullets[i].active)
                        {
                            g_bullets[i].active = true;
                            g_bullets[i].size = 8 + (rand() % 12);
                            g_bullets[i].x = rand() % ((cw - g_bullets[i].size>1)?(cw - g_bullets[i].size):1);
                            g_bullets[i].y = -g_bullets[i].size;
                            g_bullets[i].vx = 0;
                            g_bullets[i].vy = 2 + (rand() % 4);
                            break;
                        }
                    }
                }
                else if (g_patternMode == 1)
                {
                    // 中央から扇状に降らせる
                    int centerX = cw / 2;
                    int count = 5;
                    for (int k = -count/2; k <= count/2; ++k)
                    {
                        for (int i = 0; i < g_maxBullets; ++i)
                        {
                            if (!g_bullets[i].active)
                            {
                                g_bullets[i].active = true;
                                g_bullets[i].size = 10 + (rand() % 8);
                                g_bullets[i].x = centerX + k * (g_bullets[i].size + 4);
                                g_bullets[i].y = -g_bullets[i].size;
                                g_bullets[i].vx = k; // 横方向の広がり
                                g_bullets[i].vy = 3 + (rand() % 3);
                                break;
                            }
                        }
                    }
                }
                else
                {
                    // ランダムトライアングル（左右から斜めに降らせる）
                    for (int side = 0; side < 2; ++side)
                    {
                        for (int i = 0; i < g_maxBullets; ++i)
                        {
                            if (!g_bullets[i].active)
                            {
                                g_bullets[i].active = true;
                                g_bullets[i].size = 6 + (rand() % 14);
                                if (side == 0)
                                {
                                    g_bullets[i].x = -g_bullets[i].size;
                                    g_bullets[i].vx = 1 + (rand() % 3);
                                }
                                else
                                {
                                    g_bullets[i].x = cw + g_bullets[i].size;
                                    g_bullets[i].vx = -1 - (rand() % 3);
                                }
                                g_bullets[i].y = rand() % ((ch/2>1)?(ch/2):1) - g_bullets[i].size;
                                g_bullets[i].vy = 2 + (rand() % 3);
                                break;
                            }
                        }
                    }
                }
            }

            // 弾移動と当たり判定
            for (int i = 0; i < g_maxBullets; ++i)
            {
                if (g_bullets[i].active)
                {
                    // 位置更新（横移動対応）
                    g_bullets[i].x += g_bullets[i].vx;
                    g_bullets[i].y += g_bullets[i].vy;
                    if (g_bullets[i].y > ch || g_bullets[i].x < -g_bullets[i].size || g_bullets[i].x > cw + g_bullets[i].size)
                    {
                        g_bullets[i].active = false;
                        // スコア加算（避けた弾1点）
                        g_score += 1;
                        continue;
                    }
                    // 衝突判定（簡易 AABB）
                    RECT sr = { g_spriteX, g_spriteY, g_spriteX + g_spriteW, g_spriteY + g_spriteH };
                    RECT br = { g_bullets[i].x, g_bullets[i].y, g_bullets[i].x + g_bullets[i].size, g_bullets[i].y + g_bullets[i].size };
                    if (!(sr.right <= br.left || sr.left >= br.right || sr.bottom <= br.top || sr.top >= br.bottom))
                    {
                        g_gameOver = true;
                        // 停止
                        //break; // continue updating others but game over flag will stop spawning
                    }
                }
            }

            InvalidateRect(hWnd, NULL, FALSE);
        }
        break;
    case WM_DESTROY:
        KillTimer(hWnd, 1);
        if (g_hSprite)
        {
            DeleteObject(g_hSprite);
            g_hSprite = NULL;
        }
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// バージョン情報ボックスのメッセージ ハンドラーです。
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
