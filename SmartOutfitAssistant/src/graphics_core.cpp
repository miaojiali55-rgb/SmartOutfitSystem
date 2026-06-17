#include "graphics_core.h"
#include <algorithm>
#include <cmath>

using namespace std;

// ========== 常量定义 ==========
const int WIN_WIDTH = 1024;
const int WIN_HEIGHT = 768;
const int MENU_BTN_X = 624;
const int MENU_BTN_Y = 240;
const int MENU_BTN_WIDTH = 300;
const int MENU_BTN_HEIGHT = 54;
const int MENU_BTN_SPACING = 62;
const int STAR_COUNT = 30;

const COLORREF COLOR_SURFACE = RGB(35, 32, 55);
const COLORREF COLOR_SURFACE_LIGHT = RGB(48, 44, 72);
const COLORREF COLOR_BORDER = RGB(84, 80, 118);
const COLORREF COLOR_TEXT = RGB(238, 236, 248);
const COLORREF COLOR_MUTED = RGB(164, 160, 190);
const COLORREF COLOR_ACCENT = RGB(225, 176, 92);

int actualWindowWidth = WIN_WIDTH;
int actualWindowHeight = WIN_HEIGHT;
double uiScale = 1.0;

// ========== 文字转换 ==========
wstring Utf8ToWide(const string& text)
{
    if (text.empty()) return L"";
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
        static_cast<int>(text.size()), nullptr, 0);
    if (length <= 0) return wstring(text.begin(), text.end());
    wstring result(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
        &result[0], length);
    return result;
}

string WideToUtf8(const wstring& text)
{
    if (text.empty()) return "";
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0) return "";
    string result(length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
        &result[0], length, nullptr, nullptr);
    return result;
}

// ========== 图形基础 ==========
void SetUiTextStyle(int height, LPCTSTR fontName, int weight)
{
    (void)weight;
    settextstyle(height, 0, fontName);
}

int LogicalMouseX(const ExMessage& message)
{
    return message.x * WIN_WIDTH / actualWindowWidth;
}

int LogicalMouseY(const ExMessage& message)
{
    return message.y * WIN_HEIGHT / actualWindowHeight;
}

void PresentFrame()
{
    FlushBatchDraw();
}

int LogicalTextWidth(const wstring& text)
{
    return static_cast<int>(textwidth(text.c_str()) * 1.12 + 0.5);
}

int LogicalTextWidth(const string& text)
{
    return LogicalTextWidth(Utf8ToWide(text));
}

int LogicalTextHeight(const wstring& text)
{
    return textheight(text.c_str());
}

// ========== 文字绘制 ==========
wstring EllipsizeText(const wstring& text, int maxWidth)
{
    if (LogicalTextWidth(text) <= maxWidth) return text;

    const wstring suffix = L"...";
    wstring result = text;
    while (!result.empty() && LogicalTextWidth(result + suffix) > maxWidth)
        result.pop_back();
    return result + suffix;
}

string EllipsizeText(const string& text, int maxWidth)
{
    return WideToUtf8(EllipsizeText(Utf8ToWide(text), maxWidth));
}

wstring TailTextToWidth(const wstring& text, int maxWidth)
{
    if (LogicalTextWidth(text) <= maxWidth) return text;

    wstring result = text;
    while (!result.empty() && LogicalTextWidth(L"..." + result) > maxWidth)
        result.erase(result.begin());
    return L"..." + result;
}

void DrawCenteredText(int left, int right, int y, const wstring& text)
{
    const wstring fitted = EllipsizeText(text, max(1, right - left));
    outtextxy(left + (right - left - LogicalTextWidth(fitted)) / 2, y, fitted.c_str());
}

void DrawCenteredText(int left, int right, int y, const string& text)
{
    DrawCenteredText(left, right, y, Utf8ToWide(text));
}

void DrawTextCenteredInRect(int left, int top, int right, int bottom, const wstring& text)
{
    const wstring fitted = EllipsizeText(text, max(1, right - left - 12));
    const int x = left + (right - left - LogicalTextWidth(fitted)) / 2;
    const int y = top + (bottom - top - LogicalTextHeight(fitted)) / 2;
    outtextxy(x, y, fitted.c_str());
}

void DrawTextCenteredInRect(int left, int top, int right, int bottom, const string& text)
{
    DrawTextCenteredInRect(left, top, right, bottom, Utf8ToWide(text));
}

void DrawFittedTextInRect(int left, int top, int right, int bottom,
    const wstring& text, int preferredSize, int minimumSize,
    LPCTSTR fontName, int weight)
{
    const int availableWidth = max(1, right - left - 12);
    const int availableHeight = max(1, bottom - top - 4);
    int fontSize = preferredSize;
    SetUiTextStyle(fontSize, fontName, weight);
    while (fontSize > minimumSize &&
        (LogicalTextWidth(text) > availableWidth || LogicalTextHeight(text) > availableHeight))
    {
        --fontSize;
        SetUiTextStyle(fontSize, fontName, weight);
    }
    DrawTextCenteredInRect(left, top, right, bottom, text);
}

void DrawFittedTextInRect(int left, int top, int right, int bottom,
    const string& text, int preferredSize, int minimumSize,
    LPCTSTR fontName, int weight)
{
    DrawFittedTextInRect(left, top, right, bottom, Utf8ToWide(text),
        preferredSize, minimumSize, fontName, weight);
}

// ========== 颜色与装饰 ==========
COLORREF GetGradientColor(COLORREF c1, COLORREF c2, float ratio)
{
    int r = (int)(GetRValue(c1) * (1 - ratio) + GetRValue(c2) * ratio);
    int g = (int)(GetGValue(c1) * (1 - ratio) + GetGValue(c2) * ratio);
    int b = (int)(GetBValue(c1) * (1 - ratio) + GetBValue(c2) * ratio);
    return RGB(r, g, b);
}

void DrawGradientBackground()
{
    static int starX[STAR_COUNT]{};
    static int starY[STAR_COUNT]{};
    static int starBrightness[STAR_COUNT]{};
    static bool starsInitialized = false;
    if (!starsInitialized)
    {
        for (int i = 0; i < STAR_COUNT; ++i)
        {
            do
            {
                starX[i] = rand() % WIN_WIDTH;
                starY[i] = rand() % WIN_HEIGHT;
            } while (starY[i] < 185 ||
                (starX[i] < 535 && starY[i] < 470) ||
                (starX[i] > 540 && starY[i] < 660) ||
                starY[i] > 690);
            starBrightness[i] = rand() % 140 + 80;
        }
        starsInitialized = true;
    }

    for (int i = 0; i < WIN_HEIGHT; ++i)
    {
        const float ratio = static_cast<float>(i) / WIN_HEIGHT;
        const COLORREF color = GetGradientColor(RGB(25, 25, 45), RGB(55, 35, 75), ratio);
        setlinecolor(color);
        line(0, i, WIN_WIDTH, i);
    }

    SetUiTextStyle(16, _T("Segoe UI"));
    for (int i = 0; i < STAR_COUNT; ++i)
    {
        settextcolor(RGB(starBrightness[i], starBrightness[i], 210));
        outtextxy(starX[i], starY[i], _T("*"));
    }
}
