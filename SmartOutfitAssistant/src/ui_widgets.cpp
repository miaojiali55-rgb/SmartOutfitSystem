#include "ui_widgets.h"
#include "engine.h"

using namespace std;

// ========== UI 组件 ==========
void DrawRoundedButton(int x, int y, int w, int h, const wstring& text, bool isHover)
{
    const COLORREF bgColor = isHover ? RGB(104, 91, 156) : RGB(67, 60, 104);
    const COLORREF borderColor = isHover ? COLOR_ACCENT : RGB(102, 94, 142);

    setfillcolor(RGB(20, 18, 34));
    setlinecolor(RGB(20, 18, 34));
    fillroundrect(x + 2, y + 4, x + w + 2, y + h + 4, 13, 13);
    setfillcolor(bgColor);
    setlinecolor(borderColor);
    setlinestyle(PS_SOLID, 1);
    fillroundrect(x, y, x + w, y + h, 13, 13);

    settextcolor(COLOR_TEXT);
    int fontSize = 18;
    SetUiTextStyle(fontSize, _T("Segoe UI"), FW_MEDIUM);
    while (fontSize > 12 && LogicalTextWidth(text) > w - 28)
    {
        --fontSize;
        SetUiTextStyle(fontSize, _T("Segoe UI"), FW_MEDIUM);
    }
    DrawTextCenteredInRect(x + 8, y + 2, x + w - 8, y + h - 2, text);
}

void DrawOptionChip(int x, int y, int w, int h, const wstring& text, bool selected, bool hovered)
{
    COLORREF bgColor;
    COLORREF borderColor;
    if (selected)
    {
        bgColor = COLOR_ACCENT;
        borderColor = RGB(200, 155, 70);
    }
    else if (hovered)
    {
        bgColor = RGB(104, 91, 156);
        borderColor = COLOR_ACCENT;
    }
    else
    {
        bgColor = RGB(67, 60, 104);
        borderColor = RGB(102, 94, 142);
    }

    setfillcolor(RGB(20, 18, 34));
    setlinecolor(RGB(20, 18, 34));
    fillroundrect(x + 2, y + 3, x + w + 2, y + h + 3, 10, 10);

    setfillcolor(bgColor);
    setlinecolor(borderColor);
    setlinestyle(PS_SOLID, 1);
    fillroundrect(x, y, x + w, y + h, 10, 10);

    settextcolor(selected ? RGB(30, 25, 50) : COLOR_TEXT);
    int fontSize = 15;
    SetUiTextStyle(fontSize, _T("Segoe UI"), FW_MEDIUM);
    while (fontSize > 10 && LogicalTextWidth(text) > w - 16)
    {
        --fontSize;
        SetUiTextStyle(fontSize, _T("Segoe UI"), FW_MEDIUM);
    }
    DrawTextCenteredInRect(x + 6, y + 2, x + w - 6, y + h - 2, text);
}

void DrawInputField(int x, int y, int w, int h, const wstring& value, bool focused)
{
    setfillcolor(RGB(20, 20, 38));
    setlinecolor(focused ? COLOR_ACCENT : RGB(100, 150, 220));
    setlinestyle(PS_SOLID, focused ? 2 : 1);
    fillroundrect(x, y, x + w, y + h, 8, 8);

    if (!value.empty())
    {
        settextcolor(RGB(240, 240, 255));
        SetUiTextStyle(18, _T("Segoe UI"));
        const wstring display = TailTextToWidth(value + (focused ? L"|" : L""), w - 20);
        outtextxy(x + 12, y + (h - LogicalTextHeight()) / 2, display.c_str());
    }
    else if (focused)
    {
        settextcolor(RGB(240, 240, 255));
        SetUiTextStyle(18, _T("Segoe UI"));
        outtextxy(x + 12, y + (h - LogicalTextHeight()) / 2, L"|");
    }
    else
    {
        settextcolor(RGB(100, 100, 140));
        SetUiTextStyle(15, _T("Segoe UI"));
        outtextxy(x + 12, y + (h - LogicalTextHeight()) / 2, L"点击输入...");
    }
}

// ========== 等待与消息 ==========
void WaitForDismiss()
{
    flushmessage(EX_MOUSE | EX_KEY);
    while (true)
    {
        ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        if (msg.message == WM_LBUTTONDOWN || msg.message == WM_KEYDOWN)
            return;
    }
}

void ShowMessage(const string& msg)
{
    ShowMessage(Utf8ToWide(msg));
}

void ShowMessage(const wstring& msg)
{
    DrawGradientBackground();
    setfillcolor(RGB(35, 30, 55));
    setlinecolor(RGB(120, 120, 180));
    fillroundrect(220, 235, 804, 500, 22, 22);
    settextcolor(RGB(200, 200, 255));
    SetUiTextStyle(24, _T("Segoe UI"), FW_SEMIBOLD);
    vector<wstring> messageLines;
    size_t start = 0;
    while (start < msg.size() && messageLines.size() < 3)
    {
        size_t end = start;
        size_t lastSpace = wstring::npos;
        while (end < msg.size())
        {
            if (msg[end] == L' ') lastSpace = end;
            if (LogicalTextWidth(msg.substr(start, end - start + 1)) > 500) break;
            ++end;
        }
        if (end == start) ++end;
        else if (end < msg.size() && lastSpace != wstring::npos && lastSpace > start) end = lastSpace;
        messageLines.push_back(msg.substr(start, end - start));
        start = end;
        while (start < msg.size() && msg[start] == L' ') ++start;
    }
    if (start < msg.size() && !messageLines.empty())
        messageLines.back() = EllipsizeText(messageLines.back() + L"...", 500);
    const int messageTop = 305 - static_cast<int>(messageLines.size() - 1) * 17;
    for (size_t i = 0; i < messageLines.size(); ++i)
        DrawCenteredText(260, 764, messageTop + static_cast<int>(i) * 34, messageLines[i]);
    settextcolor(RGB(150, 150, 190));
    SetUiTextStyle(16, _T("Segoe UI"));
    DrawCenteredText(260, 764, 390, L"点击鼠标或按任意键继续");
    PresentFrame();
    WaitForDismiss();
}

bool ConfirmAction(const wstring& message, const wstring& confirmLabel)
{
    int hoveredButton = -1;
    flushmessage(EX_MOUSE | EX_KEY);
    while (true)
    {
        DrawGradientBackground();
        setfillcolor(RGB(35, 30, 55));
        setlinecolor(RGB(120, 120, 180));
        fillroundrect(220, 235, 804, 500, 22, 22);
        settextcolor(COLOR_TEXT);
        DrawFittedTextInRect(260, 285, 764, 350, message,
            22, 14, _T("Microsoft YaHei UI"), FW_SEMIBOLD);
        DrawRoundedButton(292, 395, 190, 52, confirmLabel, hoveredButton == 0);
        DrawRoundedButton(542, 395, 190, 52, L"取消", hoveredButton == 1);
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(12, _T("Microsoft YaHei UI"));
        DrawCenteredText(280, 744, 464, L"回车确认  /  Esc 取消");
        PresentFrame();

        ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        if (msg.message == WM_MOUSEMOVE)
        {
            const int mx = LogicalMouseX(msg);
            const int my = LogicalMouseY(msg);
            hoveredButton = -1;
            if (my >= 395 && my <= 447)
            {
                if (mx >= 292 && mx <= 482) hoveredButton = 0;
                else if (mx >= 542 && mx <= 732) hoveredButton = 1;
            }
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            if (hoveredButton == 0) return true;
            if (hoveredButton == 1) return false;
        }
        else if (msg.message == WM_KEYDOWN)
        {
            if (msg.vkcode == VK_RETURN) return true;
            if (msg.vkcode == VK_ESCAPE) return false;
        }
    }
}

string SelectImageFile()
{
    wchar_t filePath[MAX_PATH]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = GetHWnd();
    dialog.lpstrFilter = L"图片文件\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff\0所有文件\0*.*\0";
    dialog.lpstrFile = filePath;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrTitle = L"选择衣物图片";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return "";
    flushmessage(EX_MOUSE | EX_KEY | EX_CHAR);
    return MakePathRelative(WideToUtf8(filePath));
}

int SelectMenu(const vector<wstring>& options, const wstring& title)
{
    int selected = -1;
    const int buttonWidth = 360;
    const int buttonHeight = 55;
    const int spacing = 70;
    const int startY = 220;
    const int buttonX = WIN_WIDTH / 2 - buttonWidth / 2;
    flushmessage(EX_MOUSE | EX_KEY);

    while (true)
    {
        DrawGradientBackground();
        settextcolor(RGB(255, 215, 0));
        SetUiTextStyle(32, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(180, 844, 100, title);
        settextcolor(RGB(150, 150, 190));
        SetUiTextStyle(15, _T("Segoe UI"));
        DrawCenteredText(180, 844, 155, L"请选择一个选项");

        for (size_t i = 0; i < options.size(); ++i)
            DrawRoundedButton(buttonX, startY + static_cast<int>(i) * spacing,
                buttonWidth, buttonHeight, options[i], selected == static_cast<int>(i));
        PresentFrame();

        ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        if (msg.message == WM_MOUSEMOVE)
        {
            const int mouseX = LogicalMouseX(msg);
            const int mouseY = LogicalMouseY(msg);
            selected = -1;
            if (mouseX >= buttonX && mouseX <= buttonX + buttonWidth)
            {
                for (size_t i = 0; i < options.size(); ++i)
                {
                    const int y = startY + static_cast<int>(i) * spacing;
                    if (mouseY >= y && mouseY <= y + buttonHeight) selected = static_cast<int>(i);
                }
            }
        }
        else if (msg.message == WM_LBUTTONDOWN && selected >= 0)
        {
            return selected;
        }
        else if (msg.message == WM_KEYDOWN && msg.vkcode >= '1' &&
            msg.vkcode < '1' + static_cast<int>(options.size()))
        {
            return msg.vkcode - '1';
        }
    }
}
