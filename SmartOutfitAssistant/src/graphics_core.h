#ifndef GRAPHICS_CORE_H
#define GRAPHICS_CORE_H

#include <graphics.h>
#include <tchar.h>
#include <string>
#include <windows.h>

// ========== 窗口常量 ==========
extern const int WIN_WIDTH;
extern const int WIN_HEIGHT;
extern const int MENU_BTN_X;
extern const int MENU_BTN_Y;
extern const int MENU_BTN_WIDTH;
extern const int MENU_BTN_HEIGHT;
extern const int MENU_BTN_SPACING;
extern const int STAR_COUNT;

extern const COLORREF COLOR_SURFACE;
extern const COLORREF COLOR_SURFACE_LIGHT;
extern const COLORREF COLOR_BORDER;
extern const COLORREF COLOR_TEXT;
extern const COLORREF COLOR_MUTED;
extern const COLORREF COLOR_ACCENT;

extern int actualWindowWidth;
extern int actualWindowHeight;
extern double uiScale;

// ========== 文字转换 ==========
std::wstring Utf8ToWide(const std::string& text);
std::string WideToUtf8(const std::wstring& text);

// ========== 图形基础 ==========
void SetUiTextStyle(int height, LPCTSTR fontName, int weight = FW_NORMAL);
int LogicalMouseX(const ExMessage& message);
int LogicalMouseY(const ExMessage& message);
void PresentFrame();
int LogicalTextWidth(const std::wstring& text);
int LogicalTextWidth(const std::string& text);
int LogicalTextHeight(const std::wstring& text = L"国Ag");

// ========== 文字绘制 ==========
std::wstring EllipsizeText(const std::wstring& text, int maxWidth);
std::string EllipsizeText(const std::string& text, int maxWidth);
std::wstring TailTextToWidth(const std::wstring& text, int maxWidth);
void DrawCenteredText(int left, int right, int y, const std::wstring& text);
void DrawCenteredText(int left, int right, int y, const std::string& text);
void DrawTextCenteredInRect(int left, int top, int right, int bottom, const std::wstring& text);
void DrawTextCenteredInRect(int left, int top, int right, int bottom, const std::string& text);
void DrawFittedTextInRect(int left, int top, int right, int bottom,
    const std::wstring& text, int preferredSize, int minimumSize,
    LPCTSTR fontName = _T("Microsoft YaHei UI"), int weight = FW_NORMAL);
void DrawFittedTextInRect(int left, int top, int right, int bottom,
    const std::string& text, int preferredSize, int minimumSize,
    LPCTSTR fontName = _T("Microsoft YaHei UI"), int weight = FW_NORMAL);

// ========== 颜色与装饰 ==========
COLORREF GetGradientColor(COLORREF c1, COLORREF c2, float ratio);
void DrawGradientBackground();

#endif
