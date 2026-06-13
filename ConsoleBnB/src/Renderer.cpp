#include "../include/Renderer.h"

#include <algorithm>
#include <iostream>
#include <windowsx.h>

namespace
{
constexpr COLORREF Navy = RGB(18, 42, 74);
constexpr COLORREF Sky = RGB(77, 178, 236);
constexpr COLORREF DeepSky = RGB(28, 111, 208);
constexpr COLORREF GrassA = RGB(80, 190, 68);
constexpr COLORREF GrassB = RGB(106, 213, 86);
constexpr COLORREF GrassDot = RGB(229, 232, 84);
constexpr COLORREF Stone = RGB(178, 186, 186);
constexpr COLORREF StoneDark = RGB(92, 103, 106);
constexpr COLORREF Crate = RGB(184, 124, 43);
constexpr COLORREF CrateLight = RGB(236, 184, 84);
constexpr COLORREF CrateDark = RGB(124, 75, 30);
constexpr COLORREF Water = RGB(46, 166, 245);
constexpr COLORREF WaterLight = RGB(156, 230, 255);
constexpr COLORREF White = RGB(245, 248, 255);
constexpr COLORREF Black = RGB(20, 23, 31);
constexpr COLORREF Pink = RGB(236, 74, 202);
constexpr COLORREF Yellow = RGB(255, 230, 88);
constexpr COLORREF Red = RGB(228, 64, 55);
constexpr COLORREF Panel = RGB(12, 27, 45);
constexpr int Cell = 38;
constexpr int BoardX = 177;
constexpr int BoardY = 98;
constexpr int BoardW = MAP_W * Cell;
constexpr int BoardH = MAP_H * Cell;

Renderer* g_renderer = nullptr;

bool pointInRect(POINT p, RECT r)
{
    return p.x >= r.left && p.x <= r.right && p.y >= r.top && p.y <= r.bottom;
}
}

LRESULT CALLBACK GameWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (g_renderer != nullptr)
    {
        switch (msg)
        {
        case WM_LBUTTONDOWN:
            g_renderer->hasClick_ = true;
            g_renderer->click_ = POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            return 0;
        case WM_KEYDOWN:
            if (wParam == VK_F10)
            {
                g_renderer->toggleFullscreen();
                return 0;
            }
            break;
        case WM_CLOSE:
            g_renderer->closed_ = true;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            g_renderer->closed_ = true;
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

Renderer::Renderer()
    : out_(GetStdHandle(STD_OUTPUT_HANDLE))
{
}

void Renderer::setupConsole()
{
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    SetConsoleTitleW(L"BnB 로그 콘솔");
    hideCursor();
    std::wcout << L"[LOG] 콘솔은 로그/에러 확인용입니다. 실제 게임은 새 그래픽 창에서 실행됩니다.\n";

    g_renderer = this;
    const HINSTANCE instance = GetModuleHandleW(nullptr);

    WNDCLASSW wc{};
    wc.lpfnWndProc = GameWndProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ConsoleBnBGameWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassW(&wc);

    RECT rect{ 0, 0, width_, height_ };
    AdjustWindowRect(&rect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    hwnd_ = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"콘솔 크레이지 아케이드 - 그래픽 창",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        instance,
        nullptr);

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    windowStyle_ = static_cast<DWORD>(GetWindowLongPtrW(hwnd_, GWL_STYLE));
}

void Renderer::hideCursor()
{
    CONSOLE_CURSOR_INFO info{};
    info.dwSize = 1;
    info.bVisible = FALSE;
    SetConsoleCursorInfo(out_, &info);
}

void Renderer::clearScreen()
{
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
    fillRect(dc, 0, 0, width_, height_, Black);
    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

bool Renderer::pumpMessages()
{
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return !closed_;
}

bool Renderer::windowClosed() const
{
    return closed_;
}

bool Renderer::consumeMenuClick(MenuChoice& choice)
{
    if (!hasClick_)
    {
        return false;
    }

    const POINT p = click_;
    hasClick_ = false;

    if (pointInRect(p, menuButtonRect(MenuChoice::Start)))
    {
        choice = MenuChoice::Start;
        return true;
    }
    if (pointInRect(p, menuButtonRect(MenuChoice::Help)))
    {
        choice = MenuChoice::Help;
        return true;
    }
    if (pointInRect(p, menuButtonRect(MenuChoice::Exit)))
    {
        choice = MenuChoice::Exit;
        return true;
    }
    return false;
}

void Renderer::drawMainMenu(MenuChoice selected)
{
    pumpMessages();
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);

    fillRect(dc, 0, 0, width_, height_, RGB(22, 118, 205));
    roundRect(dc, 70, 55, 860, 670, 28, RGB(82, 206, 91), RGB(7, 53, 116));
    drawGrass(dc, 90, 80, 820, 620);

    centered(dc, 90, L"크레이지 아케이드", 48, White, true);
    centered(dc, 150, L"물풍선을 터뜨려 상대를 가두고 팡!", 24, RGB(12, 49, 89), true);

    drawButton(dc, MenuChoice::Start, L"게임 시작", selected == MenuChoice::Start);
    drawButton(dc, MenuChoice::Help, L"게임 설명", selected == MenuChoice::Help);
    drawButton(dc, MenuChoice::Exit, L"종료", selected == MenuChoice::Exit);

    text(dc, 260, 610, L"마우스로 버튼 클릭 또는 방향키/Enter", 22, White, true);
    text(dc, 214, 646, L"1P: W A S D + Shift/Ctrl     2P: 방향키 + Space     갇힘 탈출: N     전체화면: F10", 22, RGB(5, 50, 86), true);

    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

void Renderer::drawHelp()
{
    pumpMessages();
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);

    fillRect(dc, 0, 0, width_, height_, RGB(12, 18, 30));
    roundRect(dc, 70, 50, 860, 690, 24, Panel, Sky);
    centered(dc, 82, L"게임 설명", 38, White, true);

    text(dc, 105, 134, L"1. 승리 규칙", 24, Yellow, true);
    text(dc, 105, 168, L"물풍선은 3초 뒤 십자(+) 모양 물줄기로 터집니다.", 20, White);
    text(dc, 105, 196, L"물줄기에 맞으면 물방울에 갇힙니다. 갇힌 상대에게 부딪히면 팡! 탈락합니다.", 20, White);
    text(dc, 105, 224, L"갇힌 상태에서 시간이 지나도 탈락합니다. 자기 물풍선도 자신을 가둘 수 있습니다.", 20, RGB(255, 178, 178));

    text(dc, 105, 274, L"2. 조작법", 24, Yellow, true);
    text(dc, 105, 308, L"1P 이동: W A S D        1P 물풍선: Shift 또는 Ctrl", 20, RGB(110, 235, 255));
    text(dc, 105, 336, L"2P 이동: 방향키         2P 물풍선: Space Bar", 20, RGB(255, 114, 235));
    text(dc, 105, 364, L"바늘 탈출: N            F10: 전체화면 전환            ESC: 게임 강제 종료", 20, White);

    text(dc, 105, 414, L"3. 아이템 - 상자를 부수면 30% 확률로 등장합니다.", 24, Yellow, true);
    text(dc, 105, 448, L"[*] 풍선: 설치 가능한 물풍선 개수 +1, 최대 8개. 먹는 즉시 적용됩니다.", 20, RGB(102, 190, 255));
    text(dc, 105, 476, L"[+] 물약: 물줄기 사거리 +1, 최대 8칸. 먹는 즉시 적용됩니다.", 20, RGB(255, 125, 255));
    text(dc, 105, 504, L"[!] 롤러스케이트: 5초 동안 이동 속도 1.7배 상승. 먹는 즉시 적용됩니다.", 20, RGB(137, 255, 126));
    text(dc, 105, 532, L"[N] 바늘: 최대 3개 보관. 물방울에 갇혔을 때 N 키를 누르면 1개 소비하고 탈출합니다.", 20, RGB(255, 245, 150));

    text(dc, 105, 582, L"4. 게임 흐름", 24, Yellow, true);
    text(dc, 105, 616, L"결과 화면에서 Enter/Space를 누르면 메인 화면으로 돌아갑니다. 바로 재시작되지 않습니다.", 20, White);
    text(dc, 105, 644, L"메인 화면에서 다시 게임 시작을 선택해야 새 게임이 시작됩니다.", 20, White);

    centered(dc, 706, L"Enter 또는 ESC를 누르면 메뉴로 돌아갑니다.", 22, Sky, true);
    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

void Renderer::drawCountdown(int count)
{
    pumpMessages();
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);

    fillRect(dc, 0, 0, width_, height_, RGB(22, 118, 205));
    drawGrass(dc, 0, 0, width_, height_);
    centered(dc, 210, L"준비하세요", 52, White, true);
    centered(dc, 310, count > 0 ? std::to_wstring(count) : L"시작!", 110, Yellow, true);
    centered(dc, 500, L"곧 게임이 시작됩니다", 28, RGB(10, 66, 99), true);

    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

void Renderer::draw(
    const GameMap& map,
    const Player& p1,
    const Player& p2,
    const std::vector<Bomb>& bombs,
    const std::vector<Flame>& flames,
    GameResult result)
{
    (void)result;
    pumpMessages();
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);

    fillRect(dc, 0, 0, width_, height_, RGB(15, 26, 42));
    roundRect(dc, 92, 48, 816, 650, 18, RGB(28, 79, 135), RGB(87, 177, 245));
    fillRect(dc, BoardX, BoardY, BoardW, BoardH, GrassA);

    for (int y = 0; y < MAP_H; ++y)
    {
        for (int x = 0; x < MAP_W; ++x)
        {
            const Vec2 pos{ x, y };
            const int sx = BoardX + x * Cell;
            const int sy = BoardY + y * Cell;
            drawGrass(dc, sx, sy, Cell, Cell);

            if (hasFlameAt(pos, flames))
            {
                drawFlame(dc, sx, sy, Cell);
            }
            else
            {
                switch (map.tileAt(pos))
                {
                case Tile::Wall:
                    drawWall(dc, sx, sy, Cell);
                    break;
                case Tile::Block:
                    drawCrate(dc, sx, sy, Cell);
                    break;
                case Tile::Empty:
                    drawItem(dc, sx, sy, Cell, map.itemAt(pos));
                    break;
                }
            }

            if (hasBombAt(pos, bombs))
            {
                drawBomb(dc, sx, sy, Cell);
            }
        }
    }

    if (p1.alive)
    {
        drawPlayer(dc, BoardX + p1.pos.x * Cell, BoardY + p1.pos.y * Cell, Cell, p1, RGB(42, 222, 245));
    }
    if (p2.alive)
    {
        drawPlayer(dc, BoardX + p2.pos.x * Cell, BoardY + p2.pos.y * Cell, Cell, p2, RGB(255, 72, 210));
    }

    const int uiY = BoardY + BoardH + 34;
    text(dc, 145, uiY, L"1P 상태: " + std::wstring(p1.alive ? (p1.trapped ? L"갇힘" : L"생존") : L"탈락") +
        L"    물풍선 " + std::to_wstring(p1.activeBombs) + L"/" + std::to_wstring(p1.maxBombs) +
        L"    사거리 " + std::to_wstring(p1.range) +
        L"    바늘 " + std::to_wstring(p1.needles), 22, RGB(87, 235, 255), true);
    text(dc, 145, uiY + 34, L"2P 상태: " + std::wstring(p2.alive ? (p2.trapped ? L"갇힘" : L"생존") : L"탈락") +
        L"    물풍선 " + std::to_wstring(p2.activeBombs) + L"/" + std::to_wstring(p2.maxBombs) +
        L"    사거리 " + std::to_wstring(p2.range) +
        L"    바늘 " + std::to_wstring(p2.needles), 22, RGB(255, 99, 229), true);
    text(dc, 145, uiY + 82, L"1P: W A S D + Shift/Ctrl      2P: 방향키 + Space      N: 갇힘 탈출      ESC: 종료", 20, White, true);

    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

void Renderer::drawGameOver(GameResult result)
{
    drawResultScreen(result);
}

void Renderer::drawResultScreen(GameResult result)
{
    pumpMessages();
    HDC windowDc = nullptr;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HDC dc = beginPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);

    fillRect(dc, 0, 0, width_, height_, RGB(22, 118, 205));
    drawGrass(dc, 0, 0, width_, height_);
    roundRect(dc, 110, 150, 780, 430, 30, RGB(9, 33, 71), Sky);

    std::wstring message = L"무승부!";
    if (result == GameResult::P1Win)
    {
        message = L"1P 승리!";
    }
    else if (result == GameResult::P2Win)
    {
        message = L"2P 승리!";
    }
    else if (result == GameResult::Quit)
    {
        message = L"게임 종료";
    }

    centered(dc, 245, message, 86, Yellow, true);
    centered(dc, 365, L"Enter: 메인 화면으로 돌아가기", 28, White, true);
    centered(dc, 425, L"ESC: 게임 종료", 22, RGB(150, 230, 255), true);
    endPaintFrame(windowDc, memoryDc, bitmap, oldBitmap);
}

HDC Renderer::beginPaintFrame(HDC& windowDc, HDC& memoryDc, HBITMAP& bitmap, HBITMAP& oldBitmap)
{
    windowDc = GetDC(hwnd_);
    RECT client{};
    GetClientRect(hwnd_, &client);
    const int clientW = client.right - client.left;
    const int clientH = client.bottom - client.top;
    memoryDc = CreateCompatibleDC(windowDc);
    bitmap = CreateCompatibleBitmap(windowDc, clientW, clientH);
    oldBitmap = static_cast<HBITMAP>(SelectObject(memoryDc, bitmap));
    SetBkMode(memoryDc, TRANSPARENT);
    fillRect(memoryDc, 0, 0, clientW, clientH, Black);

    const int offsetX = std::max(0, (clientW - width_) / 2);
    const int offsetY = std::max(0, (clientH - height_) / 2);
    SetViewportOrgEx(memoryDc, offsetX, offsetY, nullptr);
    return memoryDc;
}

void Renderer::endPaintFrame(HDC windowDc, HDC memoryDc, HBITMAP bitmap, HBITMAP oldBitmap)
{
    RECT client{};
    GetClientRect(hwnd_, &client);
    BitBlt(windowDc, 0, 0, client.right - client.left, client.bottom - client.top, memoryDc, 0, 0, SRCCOPY);
    SelectObject(memoryDc, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memoryDc);
    ReleaseDC(hwnd_, windowDc);
}

void Renderer::toggleFullscreen()
{
    if (hwnd_ == nullptr)
    {
        return;
    }

    if (!fullscreen_)
    {
        windowStyle_ = static_cast<DWORD>(GetWindowLongPtrW(hwnd_, GWL_STYLE));
        GetWindowPlacement(hwnd_, &windowPlacement_);

        HMONITOR monitor = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
        MONITORINFO monitorInfo{ sizeof(MONITORINFO) };
        GetMonitorInfoW(monitor, &monitorInfo);

        SetWindowLongPtrW(hwnd_, GWL_STYLE, windowStyle_ & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(
            hwnd_,
            HWND_TOP,
            monitorInfo.rcMonitor.left,
            monitorInfo.rcMonitor.top,
            monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
            monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        fullscreen_ = true;
    }
    else
    {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, windowStyle_);
        SetWindowPlacement(hwnd_, &windowPlacement_);
        SetWindowPos(
            hwnd_,
            nullptr,
            0,
            0,
            0,
            0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        fullscreen_ = false;
    }
}

void Renderer::fillRect(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    RECT r{ x, y, x + w, y + h };
    FillRect(dc, &r, brush);
    DeleteObject(brush);
}

void Renderer::roundRect(HDC dc, int x, int y, int w, int h, int radius, COLORREF fill, COLORREF border)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 4, border);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void Renderer::text(HDC dc, int x, int y, const std::wstring& value, int size, COLORREF color, bool bold)
{
    HFONT font = CreateFontW(size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
        HANGEUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"맑은 고딕");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, value.c_str(), static_cast<int>(value.size()));
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void Renderer::centered(HDC dc, int y, const std::wstring& value, int size, COLORREF color, bool bold)
{
    HFONT font = CreateFontW(size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
        HANGEUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"맑은 고딕");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SIZE s{};
    GetTextExtentPoint32W(dc, value.c_str(), static_cast<int>(value.size()), &s);
    SetTextColor(dc, color);
    TextOutW(dc, (width_ - s.cx) / 2, y, value.c_str(), static_cast<int>(value.size()));
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

RECT Renderer::menuButtonRect(MenuChoice choice) const
{
    int y = 285;
    if (choice == MenuChoice::Help)
    {
        y = 365;
    }
    else if (choice == MenuChoice::Exit)
    {
        y = 445;
    }
    return RECT{ 350, y, 650, y + 58 };
}

void Renderer::drawButton(HDC dc, MenuChoice choice, const std::wstring& label, bool selected)
{
    RECT r = menuButtonRect(choice);
    roundRect(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 18,
        selected ? RGB(255, 221, 83) : RGB(14, 77, 145),
        selected ? RGB(255, 255, 255) : RGB(110, 205, 255));
    centered(dc, r.top + 9, label, 28, selected ? RGB(30, 65, 92) : White, true);
}

void Renderer::drawGrass(HDC dc, int x, int y, int w, int h)
{
    fillRect(dc, x, y, w, h, GrassA);
    for (int yy = y + 4; yy < y + h; yy += 18)
    {
        for (int xx = x + ((yy / 18) % 2) * 9 + 4; xx < x + w; xx += 18)
        {
            fillRect(dc, xx, yy, 4, 4, GrassB);
            if (((xx + yy) / 18) % 3 == 0)
            {
                fillRect(dc, xx + 5, yy + 5, 3, 3, GrassDot);
            }
        }
    }
}

void Renderer::drawWall(HDC dc, int x, int y, int size)
{
    fillRect(dc, x + 2, y + 2, size - 4, size - 4, Stone);
    fillRect(dc, x + 6, y + 6, size - 12, 6, RGB(224, 230, 230));
    fillRect(dc, x + 6, y + size - 12, size - 12, 6, StoneDark);
}

void Renderer::drawCrate(HDC dc, int x, int y, int size)
{
    fillRect(dc, x + 3, y + 3, size - 6, size - 6, Crate);
    HPEN pen = CreatePen(PS_SOLID, 4, CrateDark);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, x + 6, y + 6, nullptr);
    LineTo(dc, x + size - 6, y + size - 6);
    MoveToEx(dc, x + size - 6, y + 6, nullptr);
    LineTo(dc, x + 6, y + size - 6);
    Rectangle(dc, x + 3, y + 3, x + size - 3, y + size - 3);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    fillRect(dc, x + 9, y + 9, 8, 8, CrateLight);
}

void Renderer::drawBomb(HDC dc, int x, int y, int size)
{
    HBRUSH brush = CreateSolidBrush(Water);
    HPEN pen = CreatePen(PS_SOLID, 3, RGB(16, 87, 191));
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, x + 8, y + 8, x + size - 6, y + size - 4);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
    fillRect(dc, x + 16, y + 11, 7, 7, WaterLight);
}

void Renderer::drawFlame(HDC dc, int x, int y, int size)
{
    fillRect(dc, x + 2, y + 13, size - 4, 16, Water);
    fillRect(dc, x + 13, y + 2, 16, size - 4, Water);
    fillRect(dc, x + 17, y + 17, 8, 8, WaterLight);
}

void Renderer::drawPlayer(HDC dc, int x, int y, int size, const Player& player, COLORREF color)
{
    if (player.trapped)
    {
        drawBomb(dc, x, y, size);
    }

    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 3, RGB(20, 40, 70));
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, x + 8, y + 7, x + size - 8, y + size - 7);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
    text(dc, x + 14, y + 8, player.id == 1 ? L"P" : L"Q", 20, Black, true);
}

void Renderer::drawItem(HDC dc, int x, int y, int size, ItemType item)
{
    if (item == ItemType::None)
    {
        return;
    }
    COLORREF color =
        item == ItemType::Speed ? RGB(64, 255, 99) :
        item == ItemType::Range ? Pink :
        item == ItemType::BombCount ? Water :
        RGB(255, 230, 92);
    std::wstring label =
        item == ItemType::Speed ? L"!" :
        item == ItemType::Range ? L"+" :
        item == ItemType::BombCount ? L"*" :
        L"N";
    roundRect(dc, x + 8, y + 8, size - 16, size - 16, 10, color, White);
    text(dc, x + 16, y + 7, label, 22, Black, true);
}

bool Renderer::hasBombAt(Vec2 p, const std::vector<Bomb>& bombs) const
{
    for (const Bomb& bomb : bombs)
    {
        if (!bomb.exploded && bomb.pos == p)
        {
            return true;
        }
    }
    return false;
}

bool Renderer::hasFlameAt(Vec2 p, const std::vector<Flame>& flames) const
{
    for (const Flame& flame : flames)
    {
        for (Vec2 cell : flame.cells)
        {
            if (cell == p)
            {
                return true;
            }
        }
    }
    return false;
}
