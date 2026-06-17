#include "screens.h"

using namespace std;

#pragma warning(disable: 4834)

// ==================== 主菜单界面 ====================
void DrawMainMenu()
{
    DrawGradientBackground();
    settextcolor(COLOR_ACCENT);
    SetUiTextStyle(13, _T("Segoe UI"), FW_SEMIBOLD);
    outtextxy(72, 72, _T("智能穿搭助手"));
    setfillcolor(COLOR_ACCENT);
    setlinecolor(COLOR_ACCENT);
    fillroundrect(72, 102, 124, 106, 2, 2);

    settextcolor(COLOR_TEXT);
    SetUiTextStyle(44, _T("Segoe UI"), FW_SEMIBOLD);
    outtextxy(70, 166, _T("穿出风格，"));
    outtextxy(70, 221, _T("遇见更好的自己。"));
    settextcolor(COLOR_MUTED);
    SetUiTextStyle(17, _T("Segoe UI"));
    outtextxy(74, 310, _T("从电子衣柜选择真实单品，"));
    outtextxy(74, 338, _T("以卡片形式直观展示搭配组合。"));

    const wstring features[] = { L"真实衣物", L"卡片展示", L"保存搭配" };
    for (int i = 0; i < 3; ++i)
    {
        const int x = 74 + i * 145;
        setfillcolor(RGB(48, 43, 72));
        setlinecolor(RGB(77, 70, 108));
        fillroundrect(x, 405, x + 130, 443, 12, 12);
        settextcolor(RGB(194, 188, 215));
        DrawFittedTextInRect(x + 4, 407, x + 126, 441,
            features[i], 11, 9, _T("Segoe UI"), FW_MEDIUM);
    }

    setfillcolor(RGB(29, 26, 47));
    setlinecolor(COLOR_BORDER);
    fillroundrect(565, 145, 968, 620, 24, 24);
    settextcolor(COLOR_TEXT);
    DrawFittedTextInRect(588, 168, 945, 207,
        L"今天想做什么？", 21, 14, _T("Microsoft YaHei UI"), FW_SEMIBOLD);
    settextcolor(COLOR_MUTED);
    DrawFittedTextInRect(595, 208, 938, 240,
        L"先把衣物加入电子衣柜，再直接生成搭配", 13, 10, _T("Microsoft YaHei UI"));

    DrawRoundedButton(MENU_BTN_X, MENU_BTN_Y, MENU_BTN_WIDTH, MENU_BTN_HEIGHT, L"生成穿搭", hoverBtn == 1);
    DrawRoundedButton(MENU_BTN_X, MENU_BTN_Y + MENU_BTN_SPACING, MENU_BTN_WIDTH, MENU_BTN_HEIGHT, L"电子衣柜", hoverBtn == 2);
    DrawRoundedButton(MENU_BTN_X, MENU_BTN_Y + MENU_BTN_SPACING * 2, MENU_BTN_WIDTH, MENU_BTN_HEIGHT, L"搭配历史", hoverBtn == 3);
    DrawRoundedButton(MENU_BTN_X, MENU_BTN_Y + MENU_BTN_SPACING * 3, MENU_BTN_WIDTH, MENU_BTN_HEIGHT, L"数据分析", hoverBtn == 4);
    DrawRoundedButton(MENU_BTN_X, MENU_BTN_Y + MENU_BTN_SPACING * 4, MENU_BTN_WIDTH, MENU_BTN_HEIGHT, L"退出", hoverBtn == 5);

    settextcolor(RGB(105, 100, 130));
    SetUiTextStyle(12, _T("Segoe UI"));
    outtextxy(72, 720, _T("本地推荐  /  隐私优先  /  无需账号"));
    PresentFrame();
}

// ==================== 主函数 ====================
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    using SetProcessDPIAwareFunction = BOOL(WINAPI*)();
    const HMODULE user32 = GetModuleHandle(_T("user32.dll"));
    if (user32)
    {
        const auto setProcessDPIAwareFunction = reinterpret_cast<SetProcessDPIAwareFunction>(
            GetProcAddress(user32, "SetProcessDPIAware"));
        if (setProcessDPIAwareFunction) setProcessDPIAwareFunction();
    }
    InitRandom();

    wchar_t executablePath[MAX_PATH]{};
    const DWORD executablePathLength = GetModuleFileNameW(nullptr, executablePath, MAX_PATH);
    if (executablePathLength > 0 && executablePathLength < MAX_PATH)
    {
        wstring executableDirectory(executablePath, executablePathLength);
        const size_t separator = executableDirectory.find_last_of(L"\\/");
        if (separator != wstring::npos)
        {
            executableDirectory.resize(separator);
            SetDataDirectory(WideToUtf8(executableDirectory));
        }
    }
    LoadRecordFromFile();
    LoadWardrobeFromFile();
    ComputeWardrobeWearCounts();

    RECT workArea{};
    SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);
    const int workWidth = workArea.right - workArea.left;
    const int workHeight = workArea.bottom - workArea.top;
    double scale = static_cast<double>(workHeight) * 0.80 / WIN_HEIGHT;
    const double widthScale = static_cast<double>(workWidth) * 0.80 / WIN_WIDTH;
    if (scale > widthScale) scale = widthScale;
    if (scale < 1.0) scale = 1.0;
    if (scale > 2.10) scale = 2.10;
    uiScale = scale;
    actualWindowWidth = static_cast<int>(WIN_WIDTH * scale);
    actualWindowHeight = static_cast<int>(WIN_HEIGHT * scale);

    initgraph(actualWindowWidth, actualWindowHeight);
    const HWND applicationWindow = GetHWnd();
    SetWindowText(applicationWindow, _T("智能穿搭助手"));
    RECT windowBounds{};
    GetWindowRect(applicationWindow, &windowBounds);
    const int outerWidth = windowBounds.right - windowBounds.left;
    const int outerHeight = windowBounds.bottom - windowBounds.top;
    SetWindowPos(applicationWindow, nullptr,
        workArea.left + (workWidth - outerWidth) / 2,
        workArea.top + (workHeight - outerHeight) / 2,
        0, 0, SWP_NOSIZE | SWP_NOZORDER);
    setbkcolor(RGB(25, 25, 45));
    setbkmode(TRANSPARENT);
    BeginBatchDraw();
    setaspectratio(static_cast<float>(uiScale), static_cast<float>(uiScale));
    setbkmode(TRANSPARENT);

    DrawMainMenu();
    while (true)
    {
        ExMessage msg = getmessage(EX_MOUSE);
        if (msg.message == WM_MOUSEMOVE)
        {
            const int mx = LogicalMouseX(msg);
            const int my = LogicalMouseY(msg);
            int newHover = -1;

            if (mx >= MENU_BTN_X && mx <= MENU_BTN_X + MENU_BTN_WIDTH)
            {
                if (my >= MENU_BTN_Y && my <= MENU_BTN_Y + MENU_BTN_HEIGHT) newHover = 1;
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING && my <= MENU_BTN_Y + MENU_BTN_SPACING + MENU_BTN_HEIGHT) newHover = 2;
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 2 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 2 + MENU_BTN_HEIGHT) newHover = 3;
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 3 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 3 + MENU_BTN_HEIGHT) newHover = 4;
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 4 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 4 + MENU_BTN_HEIGHT) newHover = 5;
            }
            if (newHover != hoverBtn)
            {
                hoverBtn = newHover;
                DrawMainMenu();
            }
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            const int mx = LogicalMouseX(msg);
            const int my = LogicalMouseY(msg);
            if (mx >= MENU_BTN_X && mx <= MENU_BTN_X + MENU_BTN_WIDTH)
            {
                if (my >= MENU_BTN_Y && my <= MENU_BTN_Y + MENU_BTN_HEIGHT)
                {
                    if (allWardrobeItems.empty())
                    {
                        ShowMessage(L"电子衣柜为空，请先添加衣物");
                        DrawMainMenu();
                    }
                    else
                    {
                        MatchResult res{};
                        WardrobeOutfitSelection wardrobeSelection;
                        ApplyWardrobeToMatch(res, wardrobeSelection, false);
                        GraphicsShowOutfit(res, wardrobeSelection);
                        DrawMainMenu();
                    }
                }
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING && my <= MENU_BTN_Y + MENU_BTN_SPACING + MENU_BTN_HEIGHT)
                {
                    GraphicsWardrobe();
                    DrawMainMenu();
                }
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 2 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 2 + MENU_BTN_HEIGHT)
                {
                    GraphicsShowHistory();
                    DrawMainMenu();
                }
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 3 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 3 + MENU_BTN_HEIGHT)
                {
                    GraphicsDataAnalysis();
                    DrawMainMenu();
                }
                else if (my >= MENU_BTN_Y + MENU_BTN_SPACING * 4 && my <= MENU_BTN_Y + MENU_BTN_SPACING * 4 + MENU_BTN_HEIGHT)
                {
                    DrawGradientBackground();
                    settextcolor(RGB(255, 215, 0));
                    SetUiTextStyle(32, _T("Segoe UI"), FW_SEMIBOLD);
                    DrawCenteredText(200, 824, WIN_HEIGHT / 2 - 30, L"感谢使用");
                    DrawCenteredText(200, 824, WIN_HEIGHT / 2 + 20, L"再见");
                    PresentFrame();
                    Sleep(500);
                    EndBatchDraw();
                    closegraph();
                    return 0;
                }
            }
        }
    }

    EndBatchDraw();
    closegraph();
    return 0;
}
