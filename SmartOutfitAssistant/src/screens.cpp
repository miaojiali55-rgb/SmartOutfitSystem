#include "screens.h"
#include <algorithm>

using namespace std;

// ========== 全局状态 ==========
int hoverBtn = -1;

// ========== 衣柜选择辅助 ==========
int PickWardrobeItem(WardrobeCategory category, int previousIndex)
{
    (void)previousIndex;
    vector<int> candidates;
    for (size_t index = 0; index < allWardrobeItems.size(); ++index)
    {
        if (allWardrobeItems[index].category == category)
            candidates.push_back(static_cast<int>(index));
    }
    if (candidates.empty()) return -1;
    return candidates.front();
}

void SyncMatchResultWithWardrobe(MatchResult& result,
    const WardrobeOutfitSelection& selection)
{
    result.top = selection.top >= 0 ? allWardrobeItems[selection.top].name : "";
    result.bottom = selection.bottom >= 0 ? allWardrobeItems[selection.bottom].name : "";
    result.coat = selection.coat >= 0 ? allWardrobeItems[selection.coat].name : "";
    result.shoes = selection.shoes >= 0 ? allWardrobeItems[selection.shoes].name : "";
    result.suggest.clear();
}

void ApplyWardrobeToMatch(MatchResult& result, WardrobeOutfitSelection& selection,
    bool avoidPrevious)
{
    (void)avoidPrevious;
    selection.top = PickWardrobeItem(WARDROBE_TOP);
    selection.bottom = PickWardrobeItem(WARDROBE_BOTTOM);
    selection.coat = PickWardrobeItem(WARDROBE_COAT);
    selection.shoes = PickWardrobeItem(WARDROBE_SHOES);
    SyncMatchResultWithWardrobe(result, selection);
}

bool ChooseOutfitItem(WardrobeCategory category, WardrobeOutfitSelection& selection,
    MatchResult& result)
{
    vector<int> candidates;
    vector<wstring> options = { L"不穿" };
    for (size_t index = 0; index < allWardrobeItems.size(); ++index)
    {
        if (allWardrobeItems[index].category != category) continue;
        candidates.push_back(static_cast<int>(index));
        options.push_back(Utf8ToWide(allWardrobeItems[index].name));
    }

    const int selected = SelectMenu(options,
        Utf8ToWide("选择" + WardrobeCategoryToString(category)));
    const int previous = GetSelectionIndex(selection, category);
    const int newIndex = selected <= 0 ? -1 : candidates[selected - 1];
    if (previous == newIndex) return false;

    SetSelectionIndex(selection, category, newIndex);
    SyncMatchResultWithWardrobe(result, selection);
    return true;
}

// ========== 尺寸摘要 ==========
string WardrobeMeasurementSummary(const WardrobeItem& item, int index)
{
    const vector<string> labels = WardrobeMeasurementLabels(item.category);
    if (index < 0 || index >= static_cast<int>(labels.size())) return "";
    const int values[] = {
        item.measurement1, item.measurement2, item.measurement3, item.measurement4
    };
    return labels[index] + "：" + to_string(values[index]) +
        (item.category == WARDROBE_SHOES ? "" : " 厘米");
}

// ========== 添加衣物表单 ==========
bool AddWardrobeItem()
{
    WardrobeCategory category = WARDROBE_TOP;
    string imagePath;
    wstring nameValue;
    wstring measValues[4];
    wstring priceValue;
    int openingStyle = OPENING_NONE;

    int focusedField = -1;
    int hoveredCategory = 0;
    int hoveredAction = -1;
    int hoveredOpening = -1;

    const vector<wstring> categories = { L"上衣", L"裤子", L"鞋子", L"外套" };
    const int leftX = 80;
    const int rightX = 544;
    const int chipW = 85;
    const int chipH = 34;
    const int chipGap = 12;
    const int measInputX = rightX + 140;
    const int measInputW = 210;
    const int measInputH = 36;
    const int measRowH = 62;
    const int catChipY = 125;

    flushmessage(EX_MOUSE | EX_KEY | EX_CHAR);

    while (true)
    {
        const vector<string> labels = WardrobeMeasurementLabels(category);
        const bool isShoe = (category == WARDROBE_SHOES);

        DrawGradientBackground();

        settextcolor(RGB(255, 215, 0));
        SetUiTextStyle(30, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(0, WIN_WIDTH, 25, L"添加衣物");

        // 左栏：分类
        settextcolor(COLOR_TEXT);
        SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
        outtextxy(leftX, 95, L"衣物分类");

        for (int i = 0; i < 4; ++i)
            DrawOptionChip(leftX + i * (chipW + chipGap), catChipY, chipW, chipH,
                categories[i], category == i, hoveredCategory == i);

        // 左栏：图片
        settextcolor(COLOR_TEXT);
        SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
        outtextxy(leftX, 190, L"衣物图片");
        DrawRoundedButton(leftX, 220, 150, 36, L"选择图片", hoveredAction == 0);
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(14, _T("Segoe UI"));
        wstring pathDisplay = imagePath.empty() ? L"未选择图片" : Utf8ToWide(imagePath);
        if (LogicalTextWidth(pathDisplay) > 380)
            pathDisplay = EllipsizeText(pathDisplay, 380);
        outtextxy(leftX, 268, pathDisplay.c_str());

        // 左栏：名称
        settextcolor(COLOR_TEXT);
        SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
        outtextxy(leftX, 315, L"衣物名称");
        DrawInputField(leftX, 345, 380, 42, nameValue, focusedField == 0);

        // 左栏：价格
        settextcolor(COLOR_TEXT);
        SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
        outtextxy(leftX, 410, L"购买价格（元）");
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(13, _T("Segoe UI"));
        outtextxy(leftX + 155, 413, L"（可选，用于计算单次穿着成本）");
        DrawInputField(leftX, 440, 380, 42, priceValue, focusedField == 5);

        // 右栏：尺寸
        settextcolor(COLOR_TEXT);
        SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
        outtextxy(rightX, 95, L"尺寸信息");

        for (int i = 0; i < 4; ++i)
        {
            const int rowY = 135 + i * measRowH;
            if (i < static_cast<int>(labels.size()))
            {
                const wstring label = Utf8ToWide(labels[i]) + (isShoe ? L"" : L"（厘米）");
                settextcolor(COLOR_MUTED);
                SetUiTextStyle(15, _T("Segoe UI"));
                outtextxy(rightX, rowY + 8, label.c_str());
                DrawInputField(measInputX, rowY, measInputW, measInputH,
                    measValues[i], focusedField == 1 + i);
            }
            else
            {
                settextcolor(RGB(80, 80, 110));
                SetUiTextStyle(15, _T("Segoe UI"));
                outtextxy(rightX, rowY + 8, (L"尺寸" + to_wstring(i + 1)).c_str());
                setfillcolor(RGB(18, 18, 28));
                setlinecolor(RGB(60, 60, 90));
                setlinestyle(PS_SOLID, 1);
                fillroundrect(measInputX, rowY, measInputX + measInputW, rowY + measInputH, 8, 8);
                settextcolor(RGB(80, 80, 110));
                SetUiTextStyle(14, _T("Segoe UI"));
                outtextxy(measInputX + 12, rowY + (measInputH - LogicalTextHeight()) / 2, L"不适用");
            }
        }

        // 右栏：开衫方式（仅外套）
        if (category == WARDROBE_COAT)
        {
            const int styleY = 135 + 4 * measRowH + 10;
            settextcolor(COLOR_TEXT);
            SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
            outtextxy(rightX, styleY, L"开衫方式");

            const vector<string> styleOptions = OuterwearOpeningStyleOptions();
            const int styleChipW = 110;
            const int styleChipH = 32;
            const int styleGap = 8;
            for (size_t i = 0; i < styleOptions.size(); ++i)
            {
                const int col = static_cast<int>(i) % 3;
                const int row = static_cast<int>(i) / 3;
                DrawOptionChip(rightX + col * (styleChipW + styleGap),
                    styleY + 35 + row * (styleChipH + 8),
                    styleChipW, styleChipH,
                    Utf8ToWide(styleOptions[i]),
                    openingStyle == static_cast<int>(i),
                    hoveredOpening == static_cast<int>(i));
            }
        }

        // 底部按钮
        DrawRoundedButton(272, 650, 190, 52, L"确认添加", hoveredAction == 1);
        DrawRoundedButton(562, 650, 190, 52, L"取消", hoveredAction == 2);

        settextcolor(COLOR_MUTED);
        SetUiTextStyle(12, _T("Segoe UI"));
        DrawCenteredText(0, WIN_WIDTH, 720, L"点击输入框进行编辑  |  填写完成后点击「确认添加」");

        PresentFrame();

        // 事件处理
        ExMessage msg = getmessage(EX_MOUSE | EX_KEY | EX_CHAR);
        const int mx = LogicalMouseX(msg);
        const int my = LogicalMouseY(msg);

        if (msg.message == WM_MOUSEMOVE)
        {
            int newHoverCat = -1;
            for (int i = 0; i < 4; ++i)
            {
                const int cx = leftX + i * (chipW + chipGap);
                if (mx >= cx && mx <= cx + chipW && my >= catChipY && my <= catChipY + chipH)
                    { newHoverCat = i; break; }
            }
            hoveredCategory = newHoverCat;

            int newHoverAction = -1;
            if (mx >= leftX && mx <= leftX + 150 && my >= 220 && my <= 256)
                newHoverAction = 0;
            else if (mx >= 272 && mx <= 462 && my >= 650 && my <= 702)
                newHoverAction = 1;
            else if (mx >= 562 && mx <= 752 && my >= 650 && my <= 702)
                newHoverAction = 2;
            hoveredAction = newHoverAction;

            if (category == WARDROBE_COAT)
            {
                const vector<string> styleOptions = OuterwearOpeningStyleOptions();
                const int styleY = 135 + 4 * measRowH + 10;
                const int styleChipW = 110;
                const int styleChipH = 32;
                const int styleGap = 8;
                int newHoverOpening = -1;
                for (size_t i = 0; i < styleOptions.size(); ++i)
                {
                    const int col = static_cast<int>(i) % 3;
                    const int row = static_cast<int>(i) / 3;
                    const int sx = rightX + col * (styleChipW + styleGap);
                    const int sy = styleY + 35 + row * (styleChipH + 8);
                    if (mx >= sx && mx <= sx + styleChipW && my >= sy && my <= sy + styleChipH)
                        { newHoverOpening = static_cast<int>(i); break; }
                }
                hoveredOpening = newHoverOpening;
            }
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            // 分类切换
            for (int i = 0; i < 4; ++i)
            {
                const int cx = leftX + i * (chipW + chipGap);
                if (mx >= cx && mx <= cx + chipW && my >= catChipY && my <= catChipY + chipH)
                {
                    if (category != static_cast<WardrobeCategory>(i))
                    {
                        category = static_cast<WardrobeCategory>(i);
                        for (int j = 0; j < 4; ++j) measValues[j].clear();
                        openingStyle = OPENING_NONE;
                        focusedField = -1;
                    }
                    break;
                }
            }

            // 选择图片
            if (mx >= leftX && mx <= leftX + 150 && my >= 220 && my <= 256)
            {
                const string path = SelectImageFile();
                if (!path.empty()) imagePath = path;
                focusedField = -1;
            }

            // 名称输入框
            if (mx >= leftX && mx <= leftX + 380 && my >= 345 && my <= 387)
                focusedField = 0;

            // 价格输入框
            if (mx >= leftX && mx <= leftX + 380 && my >= 440 && my <= 482)
                focusedField = 5;

            // 尺寸输入框
            for (int i = 0; i < static_cast<int>(labels.size()); ++i)
            {
                const int rowY = 135 + i * measRowH;
                if (mx >= measInputX && mx <= measInputX + measInputW &&
                    my >= rowY && my <= rowY + measInputH)
                    { focusedField = 1 + i; break; }
            }

            // 开衫方式
            if (category == WARDROBE_COAT)
            {
                const vector<string> styleOptions = OuterwearOpeningStyleOptions();
                const int styleY = 135 + 4 * measRowH + 10;
                const int styleChipW = 110;
                const int styleChipH = 32;
                const int styleGap = 8;
                for (size_t i = 0; i < styleOptions.size(); ++i)
                {
                    const int col = static_cast<int>(i) % 3;
                    const int row = static_cast<int>(i) / 3;
                    const int sx = rightX + col * (styleChipW + styleGap);
                    const int sy = styleY + 35 + row * (styleChipH + 8);
                    if (mx >= sx && mx <= sx + styleChipW && my >= sy && my <= sy + styleChipH)
                        { openingStyle = static_cast<int>(i); focusedField = -1; break; }
                }
            }

            // 确认添加
            if (mx >= 272 && mx <= 462 && my >= 650 && my <= 702)
            {
                bool valid = true;

                if (imagePath.empty()) { ShowMessage(L"请选择衣物图片"); valid = false; }
                else if (nameValue.empty()) { ShowMessage(L"请输入衣物名称"); valid = false; }
                else if (!IsSafeRecordField(WideToUtf8(nameValue)))
                    { ShowMessage(L"衣物名称不能包含 | 或换行符"); valid = false; }

                int measInts[4] = {0, 0, 0, 0};
                if (valid)
                {
                    for (int i = 0; i < static_cast<int>(labels.size()); ++i)
                    {
                        if (measValues[i].empty())
                            { ShowMessage(Utf8ToWide(labels[i]) + L"不能为空"); valid = false; break; }
                        measInts[i] = _wtoi(measValues[i].c_str());
                        const int minVal = isShoe ? 20 : 10;
                        const int maxVal = isShoe ? 55 : 300;
                        if (measInts[i] < minVal || measInts[i] > maxVal)
                        {
                            ShowMessage(Utf8ToWide(labels[i]) + L"超出允许范围（" +
                                to_wstring(minVal) + L" - " + to_wstring(maxVal) + L"）");
                            valid = false; break;
                        }
                    }
                }

                if (valid)
                {
                    double price = 0.0;
                    if (!priceValue.empty())
                    {
                        price = _wtof(priceValue.c_str());
                        if (price < 0 || price > 999999.99) price = 0.0;
                    }

                    WardrobeItem item{};
                    item.name = WideToUtf8(nameValue);
                    item.imagePath = imagePath;
                    item.category = category;
                    item.measurement1 = measInts[0];
                    item.measurement2 = measInts[1];
                    item.measurement3 = measInts[2];
                    item.measurement4 = measInts[3];
                    item.openingStyle = (category == WARDROBE_COAT) ? openingStyle : OPENING_NONE;
                    item.price = price;

                    if (!SaveWardrobeItem(item))
                        { ShowMessage(L"无法保存这件衣物"); return false; }
                    ShowMessage(L"衣物已加入电子衣柜");
                    return true;
                }
            }

            // 取消
            if (mx >= 562 && mx <= 752 && my >= 650 && my <= 702)
                return false;
        }
        else if (msg.message == WM_CHAR && focusedField >= 0)
        {
            const wchar_t ch = static_cast<wchar_t>(msg.ch);
            if (ch == L'\r') { focusedField = -1; }
            else if (ch == L'\b')
            {
                if (focusedField == 0) { if (!nameValue.empty()) nameValue.pop_back(); }
                else if (focusedField == 5) { if (!priceValue.empty()) priceValue.pop_back(); }
                else
                {
                    const int idx = focusedField - 1;
                    if (idx >= 0 && idx < static_cast<int>(labels.size()) && !measValues[idx].empty())
                        measValues[idx].pop_back();
                }
            }
            else if (ch >= 32)
            {
                if (focusedField == 0)
                {
                    if (nameValue.size() < 60) nameValue += ch;
                }
                else if (focusedField == 5)
                {
                    if (priceValue.size() < 12 &&
                        ((ch >= L'0' && ch <= L'9') ||
                         (ch == L'.' && priceValue.find(L'.') == wstring::npos)))
                        priceValue += ch;
                }
                else
                {
                    const int idx = focusedField - 1;
                    if (idx >= 0 && idx < static_cast<int>(labels.size()) &&
                        ch >= L'0' && ch <= L'9' && measValues[idx].size() < 10)
                        measValues[idx] += ch;
                }
            }
        }
        else if (msg.message == WM_KEYDOWN)
        {
            if (msg.vkcode == VK_ESCAPE)
            {
                if (focusedField >= 0) focusedField = -1;
                else return false;
            }
            if (msg.vkcode == VK_TAB)
            {
                const int measCount = static_cast<int>(labels.size());
                if (focusedField == 5) focusedField = 0;
                else if (focusedField == measCount) focusedField = 5;
                else focusedField = (focusedField + 1) % (measCount + 1);
            }
        }
    }
}

// ========== 穿搭预览卡片 ==========
void DrawWardrobeOutfitPreview(const WardrobeOutfitSelection& selection, int hoveredChange)
{
    const int panelLeft = 214;
    const int panelTop = 133;
    const int cardWidth = 290;
    const int cardHeight = 240;
    const int colGap = 16;
    const int rowGap = 10;
    const int cols[2] = { panelLeft, panelLeft + cardWidth + colGap };
    const int rows[2] = { panelTop, panelTop + cardHeight + rowGap };

    const WardrobeCategory categories[] = { WARDROBE_TOP, WARDROBE_COAT, WARDROBE_BOTTOM, WARDROBE_SHOES };
    const wstring catLabels[] = { L"上衣", L"外套", L"下装", L"鞋子" };

    for (int i = 0; i < 4; ++i)
    {
        const int col = i % 2;
        const int row = i / 2;
        const int cx = cols[col];
        const int cy = rows[row];
        const WardrobeItem* item = SelectedWardrobeItem(selection, categories[i]);

        setfillcolor(COLOR_SURFACE);
        setlinecolor(COLOR_BORDER);
        setlinestyle(PS_SOLID, 1);
        fillroundrect(cx, cy, cx + cardWidth, cy + cardHeight, 16, 16);

        settextcolor(COLOR_ACCENT);
        SetUiTextStyle(12, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(cx + 10, cx + cardWidth - 10, cy + 10, catLabels[i]);

        if (item)
        {
            const int imgX = cx + 14;
            const int imgY = cy + 30;
            const int imgW = cardWidth - 28;
            const int imgH = 120;
            if (!DrawWardrobeImage(item->imagePath, item->category, imgX, imgY, imgW, imgH))
            {
                setfillcolor(RGB(28, 26, 45));
                solidrectangle(imgX, imgY, imgX + imgW, imgY + imgH);
                settextcolor(COLOR_MUTED);
                SetUiTextStyle(12, _T("Segoe UI"));
                DrawCenteredText(imgX + 10, imgX + imgW - 10, imgY + imgH / 2 - 8, L"图片无法读取");
            }

            settextcolor(COLOR_TEXT);
            DrawFittedTextInRect(cx + 14, cy + 160, cx + cardWidth - 14, cy + 182,
                item->name, 14, 10, _T("Microsoft YaHei UI"), FW_MEDIUM);

            settextcolor(COLOR_MUTED);
            SetUiTextStyle(10, _T("Microsoft YaHei UI"));
            const vector<string> labels = WardrobeMeasurementLabels(item->category);
            wstring measText;
            for (size_t li = 0; li < min(size_t(2), labels.size()); ++li)
            {
                if (li > 0) measText += L"  ";
                measText += Utf8ToWide(WardrobeMeasurementSummary(*item, static_cast<int>(li)));
            }
            DrawCenteredText(cx + 10, cx + cardWidth - 10, cy + 188, measText);
        }
        else
        {
            settextcolor(COLOR_MUTED);
            SetUiTextStyle(13, _T("Microsoft YaHei UI"));
            DrawTextCenteredInRect(cx + 14, cy + 40, cx + cardWidth - 14, cy + 170, L"未添加");
        }

        const int btnX = cx + cardWidth / 2 - 32;
        const int btnY = cy + 212;
        const int btnW = 64;
        const int btnH = 22;
        const bool btnHover = (hoveredChange == i);

        setfillcolor(btnHover ? RGB(104, 91, 156) : RGB(55, 50, 85));
        setlinecolor(btnHover ? COLOR_ACCENT : RGB(80, 76, 110));
        setlinestyle(PS_SOLID, 1);
        fillroundrect(btnX, btnY, btnX + btnW, btnY + btnH, 6, 6);

        settextcolor(btnHover ? COLOR_TEXT : COLOR_MUTED);
        SetUiTextStyle(11, _T("Microsoft YaHei UI"));
        DrawTextCenteredInRect(btnX, btnY, btnX + btnW, btnY + btnH, item ? L"更换" : L"添加");
    }

    if (!SelectedWardrobeItem(selection, WARDROBE_TOP) &&
        !SelectedWardrobeItem(selection, WARDROBE_BOTTOM) &&
        !SelectedWardrobeItem(selection, WARDROBE_COAT) &&
        !SelectedWardrobeItem(selection, WARDROBE_SHOES))
    {
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(17, _T("Microsoft YaHei UI"));
        DrawCenteredText(panelLeft, panelLeft + cardWidth * 2 + colGap, 355, L"电子衣柜暂无可搭配衣物");
    }
}

// ========== 衣柜卡片 ==========
void DrawWardrobeCard(const WardrobeItem& item, int x, int y, int width, int height,
    bool removeHovered)
{
    setfillcolor(COLOR_SURFACE);
    setlinecolor(COLOR_BORDER);
    setlinestyle(PS_SOLID, 1);
    fillroundrect(x, y, x + width, y + height, 18, 18);
    settextcolor(COLOR_TEXT);
    DrawFittedTextInRect(x + 12, y + 12, x + width - 12, y + 44,
        item.name, 16, 11, _T("Segoe UI"), FW_SEMIBOLD);

    if (!DrawWardrobeImage(item.imagePath, item.category,
        x + 18, y + 55, width - 36, 190))
    {
        setfillcolor(RGB(28, 26, 45));
        solidrectangle(x + 18, y + 55, x + width - 18, y + 245);
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(13, _T("Segoe UI"));
        DrawCenteredText(x + 25, x + width - 25, y + 140, L"图片无法读取");
    }

    settextcolor(COLOR_ACCENT);
    SetUiTextStyle(13, _T("Segoe UI"), FW_SEMIBOLD);
    DrawCenteredText(x + 12, x + width - 12, y + 265,
        WardrobeCategoryToString(item.category));
    settextcolor(COLOR_MUTED);
    SetUiTextStyle(12, _T("Segoe UI"));
    const vector<string> labels = WardrobeMeasurementLabels(item.category);
    const int measEndY = y + 300 + static_cast<int>(labels.size()) * 28;
    for (size_t i = 0; i < labels.size(); ++i)
        DrawCenteredText(x + 10, x + width - 10, y + 300 + static_cast<int>(i) * 28,
            WardrobeMeasurementSummary(item, static_cast<int>(i)));

    // 穿着次数与单次成本
    const int statsY = measEndY + 6;
    if (item.wearCount > 0)
    {
        settextcolor(COLOR_ACCENT);
        SetUiTextStyle(13, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(x + 12, x + width - 12, statsY,
            L"已穿 " + to_wstring(item.wearCount) + L" 次");
        if (item.price > 0 && item.wearCount > 0)
        {
            const double cpc = item.price / item.wearCount;
            wchar_t cpcBuf[32];
            swprintf(cpcBuf, 32, L"单次 ¥%.2f", cpc);
            settextcolor(RGB(144, 220, 140));
            SetUiTextStyle(12, _T("Segoe UI"));
            DrawCenteredText(x + 12, x + width - 12, statsY + 22, cpcBuf);
        }
    }
    else
    {
        settextcolor(RGB(120, 120, 160));
        SetUiTextStyle(12, _T("Segoe UI"));
        DrawCenteredText(x + 12, x + width - 12, statsY, L"尚未穿着");
    }

    DrawRoundedButton(x + 22, y + height - 57, width - 44, 38,
        L"移除衣柜", removeHovered);
}

// ========== 电子衣柜界面 ==========
void GraphicsWardrobe()
{
    int page = allWardrobeItems.empty() ? 0 : static_cast<int>((allWardrobeItems.size() - 1) / 4);
    int hoveredAction = -1;
    int hoveredRemove = -1;
    bool needsRedraw = true;
    const int actionX[] = { 72, 302, 532, 762 };
    const wstring actionLabels[] = { L"上一页", L"下一页", L"添加衣物", L"返回" };

    while (true)
    {
        const int pageStart = page * 4;
        const int itemCount = min(4, max(0, static_cast<int>(allWardrobeItems.size()) - pageStart));
        if (needsRedraw)
        {
            settextcolor(COLOR_TEXT);
            DrawGradientBackground();
            SetUiTextStyle(30, _T("Segoe UI"), FW_SEMIBOLD);
            DrawCenteredText(0, WIN_WIDTH, 22, L"电子衣柜");
            settextcolor(COLOR_MUTED);
            SetUiTextStyle(13, _T("Segoe UI"));
            DrawCenteredText(0, WIN_WIDTH, 64,
                L"导入衣物图片、自动识别边缘抠图，并记录衣物尺寸");

            if (!allWardrobeItems.empty())
            {
                double totalValue = 0.0;
                int wornCount = 0;
                int maxWear = 0;
                const WardrobeItem* mostWorn = &allWardrobeItems[0];
                for (const WardrobeItem& wItem : allWardrobeItems)
                {
                    totalValue += wItem.price;
                    if (wItem.wearCount > 0) ++wornCount;
                    if (wItem.wearCount > maxWear) { maxWear = wItem.wearCount; mostWorn = &wItem; }
                }

                wstring statsLine = L"共 " + to_wstring(allWardrobeItems.size()) + L" 件";
                if (totalValue > 0)
                {
                    wchar_t valBuf[32];
                    swprintf(valBuf, 32, L"  |  总价值 ¥%.0f", totalValue);
                    statsLine += valBuf;
                }
                if (wornCount > 0)
                {
                    statsLine += L"  |  " + to_wstring(wornCount) + L" 件已被穿着";
                    if (maxWear > 0)
                        statsLine += L"  |  最常穿：「" + Utf8ToWide(mostWorn->name) +
                            L"」" + to_wstring(maxWear) + L" 次";
                }
                else { statsLine += L"  |  暂无穿着记录"; }

                settextcolor(RGB(130, 180, 220));
                SetUiTextStyle(13, _T("Segoe UI"));
                DrawCenteredText(0, WIN_WIDTH, 86, statsLine);
            }

            if (allWardrobeItems.empty())
            {
                setfillcolor(COLOR_SURFACE);
                setlinecolor(COLOR_BORDER);
                fillroundrect(220, 235, 804, 520, 22, 22);
                settextcolor(COLOR_TEXT);
                SetUiTextStyle(24, _T("Segoe UI"), FW_SEMIBOLD);
                DrawCenteredText(260, 764, 315, L"电子衣柜还是空的");
                settextcolor(COLOR_MUTED);
                SetUiTextStyle(15, _T("Segoe UI"));
                DrawCenteredText(260, 764, 370, L"请添加衣物图片并录入对应尺寸");
            }
            else
            {
                for (int i = 0; i < itemCount; ++i)
                    DrawWardrobeCard(allWardrobeItems[pageStart + i], 28 + i * 247, 105,
                        226, 515, hoveredRemove == pageStart + i);
            }

            for (int i = 0; i < 4; ++i)
                DrawRoundedButton(actionX[i], 680, 190, 48, actionLabels[i], hoveredAction == i);
            settextcolor(RGB(111, 106, 137));
            SetUiTextStyle(12, _T("Segoe UI"));
            DrawCenteredText(0, WIN_WIDTH, 742,
                L"第 " + to_wstring(page + 1) + L" / " +
                to_wstring(max(1, static_cast<int>((allWardrobeItems.size() + 3) / 4))) + L" 页");
            PresentFrame();
            needsRedraw = false;
        }

        ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        const int mx = LogicalMouseX(msg);
        const int my = LogicalMouseY(msg);
        if (msg.message == WM_MOUSEMOVE)
        {
            int newHoveredAction = -1;
            int newHoveredRemove = -1;
            if (my >= 563 && my <= 601)
            {
                for (int i = 0; i < itemCount; ++i)
                {
                    const int cardX = 28 + i * 247;
                    if (mx >= cardX + 22 && mx <= cardX + 204)
                        newHoveredRemove = pageStart + i;
                }
            }
            if (my >= 680 && my <= 728)
            {
                for (int i = 0; i < 4; ++i)
                    if (mx >= actionX[i] && mx <= actionX[i] + 190) newHoveredAction = i;
            }
            if (newHoveredAction == hoveredAction && newHoveredRemove == hoveredRemove) continue;
            hoveredAction = newHoveredAction;
            hoveredRemove = newHoveredRemove;
            needsRedraw = true;
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            if (my >= 563 && my <= 601)
            {
                for (int i = 0; i < itemCount; ++i)
                {
                    const int cardX = 28 + i * 247;
                    if (mx < cardX + 22 || mx > cardX + 204) continue;
                    const int itemIndex = pageStart + i;
                    const wstring itemName = Utf8ToWide(allWardrobeItems[itemIndex].name);
                    if (ConfirmAction(L"确定将「" + itemName + L"」移出电子衣柜？"))
                    {
                        if (!RemoveWardrobeItem(static_cast<size_t>(itemIndex)))
                            ShowMessage(L"移除失败，无法更新衣柜文件");
                        const int pageCount = max(1,
                            static_cast<int>((allWardrobeItems.size() + 3) / 4));
                        page = min(page, pageCount - 1);
                    }
                    hoveredRemove = -1;
                    needsRedraw = true;
                    break;
                }
                continue;
            }
            if (my < 680 || my > 728) continue;
            if (mx >= actionX[0] && mx <= actionX[0] + 190 && page > 0)
                { --page; hoveredAction = -1; hoveredRemove = -1; needsRedraw = true; }
            else if (mx >= actionX[1] && mx <= actionX[1] + 190 &&
                (page + 1) * 4 < static_cast<int>(allWardrobeItems.size()))
                { ++page; hoveredAction = -1; hoveredRemove = -1; needsRedraw = true; }
            else if (mx >= actionX[2] && mx <= actionX[2] + 190)
            {
                if (AddWardrobeItem())
                    { page = static_cast<int>((allWardrobeItems.size() - 1) / 4);
                      hoveredAction = -1; hoveredRemove = -1; needsRedraw = true; }
            }
            else if (mx >= actionX[3] && mx <= actionX[3] + 190)
                { hoverBtn = -1; return; }
        }
        else if (msg.message == WM_KEYDOWN && msg.vkcode == VK_ESCAPE)
            { hoverBtn = -1; return; }
    }
}

// ========== 穿搭展示界面 ==========
OutfitAction GraphicsShowOutfit(MatchResult& res,
    WardrobeOutfitSelection& wardrobeSelection)
{
    hoverBtn = -1;
    int hoveredChange = -1;
    const int actionY = 716;
    const int actionWidth = 220;
    const int actionHeight = 48;
    const int actionX[] = { 260, 544 };

    const int cardLeft = 214;
    const int cardTop = 133;
    const int cardWidth = 290;
    const int cardHeight = 240;
    const int colGap = 16;
    const int rowGap = 10;
    const int cols[2] = { cardLeft, cardLeft + cardWidth + colGap };
    const int rows[2] = { cardTop, cardTop + cardHeight + rowGap };
    const WardrobeCategory categories[] = { WARDROBE_TOP, WARDROBE_COAT, WARDROBE_BOTTOM, WARDROBE_SHOES };

    while (true)
    {
        DrawGradientBackground();

        settextcolor(COLOR_TEXT);
        SetUiTextStyle(30, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(0, WIN_WIDTH, 24, L"穿搭预览");
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(14, _T("Segoe UI"));
        DrawCenteredText(0, WIN_WIDTH, 67, L"从电子衣柜中选择单品组合搭配");
        setfillcolor(COLOR_ACCENT);
        setlinecolor(COLOR_ACCENT);
        fillroundrect(WIN_WIDTH / 2 - 34, 96, WIN_WIDTH / 2 + 34, 100, 2, 2);

        setfillcolor(RGB(29, 26, 47));
        setlinecolor(COLOR_BORDER);
        fillroundrect(190, 115, 834, 628, 20, 20);
        DrawWardrobeOutfitPreview(wardrobeSelection, hoveredChange);

        DrawScoreBar(wardrobeSelection);

        DrawRoundedButton(actionX[0], actionY, actionWidth, actionHeight, L"保存搭配", hoverBtn == 1);
        DrawRoundedButton(actionX[1], actionY, actionWidth, actionHeight, L"返回", hoverBtn == 2);
        PresentFrame();

        ExMessage msg;
        bool redraw = false;
        while (!redraw)
        {
            while (peekmessage(&msg, EX_MOUSE))
            {
                if (msg.message == WM_MOUSEMOVE)
                {
                    const int mx = LogicalMouseX(msg);
                    const int my = LogicalMouseY(msg);
                    int newHover = -1;
                    int newChangeHover = -1;
                    for (int i = 0; i < 2; ++i)
                    {
                        if (mx >= actionX[i] && mx <= actionX[i] + actionWidth &&
                            my >= actionY && my <= actionY + actionHeight) newHover = i + 1;
                    }
                    for (int i = 0; i < 4; ++i)
                    {
                        const int cx = cols[i % 2];
                        const int cy = rows[i / 2];
                        const int btnX = cx + cardWidth / 2 - 32;
                        const int btnY = cy + 212;
                        if (mx >= btnX && mx <= btnX + 64 &&
                            my >= btnY && my <= btnY + 22)
                            newChangeHover = i;
                    }
                    if (newHover != hoverBtn || newChangeHover != hoveredChange)
                    {
                        hoverBtn = newHover;
                        hoveredChange = newChangeHover;
                        redraw = true;
                        break;
                    }
                }
                else if (msg.message == WM_LBUTTONDOWN)
                {
                    const int mx = LogicalMouseX(msg);
                    const int my = LogicalMouseY(msg);
                    if (mx >= actionX[0] && mx <= actionX[0] + actionWidth &&
                        my >= actionY && my <= actionY + actionHeight)
                    {
                        RecordItem rec;
                        rec.name = "电子衣柜";
                        rec.date = GetCurTime();
                        rec.gender = "-";
                        rec.season = "-";
                        rec.style = "衣柜搭配";
                        rec.top = res.top;
                        rec.bottom = res.bottom;
                        rec.coat = res.coat;
                        rec.shoe = res.shoes;
                        if (!SaveOneRecord(rec))
                            { ShowMessage(L"无法保存搭配历史"); redraw = true; break; }
                        hoverBtn = -1;
                        return OutfitAction::SAVED;
                    }
                    if (mx >= actionX[1] && mx <= actionX[1] + actionWidth &&
                        my >= actionY && my <= actionY + actionHeight)
                        { hoverBtn = -1; return OutfitAction::BACK; }
                    for (int i = 0; i < 4; ++i)
                    {
                        const int cx = cols[i % 2];
                        const int cy = rows[i / 2];
                        const int btnX = cx + cardWidth / 2 - 32;
                        const int btnY = cy + 212;
                        if (mx >= btnX && mx <= btnX + 64 &&
                            my >= btnY && my <= btnY + 22)
                        {
                            ChooseOutfitItem(categories[i], wardrobeSelection, res);
                            hoveredChange = -1;
                            hoverBtn = -1;
                            redraw = true;
                            break;
                        }
                    }
                }
            }
            Sleep(10);
        }
    }
}

// ========== 历史记录界面 ==========
void GraphicsShowHistory()
{
    cleardevice();
    DrawGradientBackground();

    settextcolor(RGB(255, 215, 0));
    SetUiTextStyle(32, _T("Segoe UI"), FW_SEMIBOLD);
    DrawCenteredText(80, WIN_WIDTH - 80, 30, L"搭配历史");

    if (allRecord.empty())
    {
        setfillcolor(RGB(34, 31, 53));
        setlinecolor(COLOR_BORDER);
        setlinestyle(PS_SOLID, 1);
        fillroundrect(250, 315, 774, 465, 20, 20);
        settextcolor(RGB(200, 100, 100));
        SetUiTextStyle(26, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(280, 744, 352, L"还没有保存过搭配");
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(15, _T("Segoe UI"));
        DrawCenteredText(280, 744, 408, L"点击鼠标或按任意键返回");
        PresentFrame();
        WaitForDismiss();
        hoverBtn = -1;
        return;
    }

    const int clearBtnX = WIN_WIDTH - 210;
    const int clearBtnY = WIN_HEIGHT - 85;
    const int clearBtnW = 150;
    const int clearBtnH = 38;
    int clearBtnHovered = 0;
    flushmessage(EX_MOUSE | EX_KEY);

    while (true)
    {
        cleardevice();
        DrawGradientBackground();

        settextcolor(RGB(255, 215, 0));
        SetUiTextStyle(32, _T("Segoe UI"), FW_SEMIBOLD);
        DrawCenteredText(80, WIN_WIDTH - 80, 30, L"搭配历史");

        int startIdx = (allRecord.size() > 6) ? (int)allRecord.size() - 6 : 0;
        int y = 100;

        for (size_t i = startIdx; i < allRecord.size(); i++)
        {
            auto& r = allRecord[i];
            string line1 = "[" + to_string(i + 1) + "] " + r.date;
            vector<string> savedItems;
            if (!r.top.empty()) savedItems.push_back("上衣：" + r.top);
            if (!r.bottom.empty()) savedItems.push_back("下装：" + r.bottom);
            if (!r.coat.empty()) savedItems.push_back("外套：" + r.coat);
            if (!r.shoe.empty()) savedItems.push_back("鞋子：" + r.shoe);
            string line2;
            for (size_t itemIndex = 0; itemIndex < savedItems.size(); ++itemIndex)
            {
                if (itemIndex > 0) line2 += "  /  ";
                line2 += savedItems[itemIndex];
            }
            if (line2.empty()) line2 = "该记录没有衣物";

            setfillcolor(RGB(34, 31, 53));
            setlinecolor(COLOR_BORDER);
            fillroundrect(70, y, WIN_WIDTH - 70, y + 70, 14, 14);
            settextcolor(COLOR_ACCENT);
            SetUiTextStyle(13, _T("Segoe UI"), FW_SEMIBOLD);
            outtextxy(92, y + 12, Utf8ToWide(EllipsizeText(line1, 790)).c_str());
            settextcolor(RGB(220, 220, 240));
            SetUiTextStyle(15, _T("Segoe UI"));
            outtextxy(92, y + 38, Utf8ToWide(EllipsizeText(line2, 790)).c_str());
            y += 82;
            if (y > WIN_HEIGHT - 80) break;
        }

        DrawRoundedButton(clearBtnX, clearBtnY, clearBtnW, clearBtnH,
            L"清空历史", clearBtnHovered == 1);

        settextcolor(RGB(150, 150, 180));
        SetUiTextStyle(13, _T("Segoe UI"));
        DrawCenteredText(100, WIN_WIDTH - 100, WIN_HEIGHT - 40, L"点击鼠标或按任意键返回");

        PresentFrame();

        ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        if (msg.message == WM_MOUSEMOVE)
        {
            const int mx = LogicalMouseX(msg);
            const int my = LogicalMouseY(msg);
            clearBtnHovered = (mx >= clearBtnX && mx <= clearBtnX + clearBtnW &&
                my >= clearBtnY && my <= clearBtnY + clearBtnH) ? 1 : 0;
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            if (clearBtnHovered == 1)
            {
                if (ConfirmAction(L"确定要清空所有搭配历史记录吗？此操作不可恢复。", L"确认清空"))
                {
                    ClearAllRecords();
                    GraphicsShowHistory();
                    return;
                }
            }
            else { hoverBtn = -1; return; }
        }
        else if (msg.message == WM_KEYDOWN) { hoverBtn = -1; return; }
    }
}

// ========== 衣橱数据分析 ==========
void GraphicsDataAnalysis()
{
    struct AnalysisItem { const WardrobeItem* item; double cpc; };
    vector<AnalysisItem> items;
    double totalValue = 0.0;
    int wornCount = 0;

    for (const WardrobeItem& wItem : allWardrobeItems)
    {
        totalValue += wItem.price;
        if (wItem.wearCount > 0) ++wornCount;
        double cpc = (wItem.price > 0.0 && wItem.wearCount > 0)
            ? wItem.price / static_cast<double>(wItem.wearCount) : 0.0;
        items.push_back({&wItem, cpc});
    }

    sort(items.begin(), items.end(), [](const AnalysisItem& a, const AnalysisItem& b) {
        if (a.item->wearCount != b.item->wearCount)
            return a.item->wearCount > b.item->wearCount;
        return a.item->name < b.item->name;
    });

    const int LIST_LEFT = 52;
    const int LIST_WIDTH = 920;
    const int LIST_TOP = 180;
    const int LIST_BOTTOM = 688;
    const int ITEM_HEIGHT = 42;
    const int VISIBLE_HEIGHT = LIST_BOTTOM - LIST_TOP;
    const int MAX_VISIBLE = VISIBLE_HEIGHT / ITEM_HEIGHT;

    int totalContent = static_cast<int>(items.size());
    int maxScroll = max(0, totalContent - MAX_VISIBLE);

    int scrollOffset = 0;
    int hoveredBack = -1;
    bool needsRedraw = true;

    while (true)
    {
        if (needsRedraw)
        {
            DrawGradientBackground();

            settextcolor(COLOR_TEXT);
            SetUiTextStyle(30, _T("Segoe UI"), FW_SEMIBOLD);
            DrawCenteredText(0, WIN_WIDTH, 22, L"衣橱数据分析");
            settextcolor(COLOR_MUTED);
            SetUiTextStyle(13, _T("Segoe UI"));
            DrawCenteredText(0, WIN_WIDTH, 60, L"穿着频次统计 · 单次穿着成本 (CPC) 分析");

            const int cardW = 212;
            const int cardH = 60;
            const int cardY = 90;
            const int cardGap = 16;
            const int cardsTotalW = cardW * 4 + cardGap * 3;
            const int cardStartX = (WIN_WIDTH - cardsTotalW) / 2;

            double totalCPC = 0.0;
            int cpcItemCount = 0;
            for (const AnalysisItem& ai : items)
                { if (ai.cpc > 0.0) { totalCPC += ai.cpc; ++cpcItemCount; } }
            double avgCPC = (cpcItemCount > 0) ? totalCPC / static_cast<double>(cpcItemCount) : 0.0;

            const int unwornCount = static_cast<int>(allWardrobeItems.size()) - wornCount;
            wchar_t valBuf[64];

            struct { const wchar_t* label; wstring value; COLORREF color; } statCards[] = {
                {L"衣物总数", to_wstring(allWardrobeItems.size()), COLOR_ACCENT},
                {L"已穿着", to_wstring(wornCount) + L" 件", RGB(144, 220, 140)},
                {L"只买不穿", to_wstring(unwornCount) + L" 件",
                    unwornCount > 0 ? RGB(255, 150, 130) : RGB(144, 220, 140)},
                {L"", L"", RGB(130, 180, 220)},
            };
            swprintf(valBuf, 64, L"¥%.2f", avgCPC);
            statCards[3].value = (avgCPC > 0.0) ? valBuf : wstring(L"—");
            statCards[3].label = L"平均 CPC";

            for (int i = 0; i < 4; ++i)
            {
                const int cx = cardStartX + i * (cardW + cardGap);
                setfillcolor(COLOR_SURFACE);
                setlinecolor(COLOR_BORDER);
                fillroundrect(cx, cardY, cx + cardW, cardY + cardH, 12, 12);
                settextcolor(COLOR_MUTED);
                SetUiTextStyle(12, _T("Segoe UI"));
                DrawCenteredText(cx + 4, cx + cardW - 4, cardY + 10, statCards[i].label);
                settextcolor(statCards[i].color);
                SetUiTextStyle(18, _T("Segoe UI"), FW_SEMIBOLD);
                DrawCenteredText(cx + 4, cx + cardW - 4, cardY + 32, statCards[i].value);
            }

            setfillcolor(COLOR_SURFACE);
            setlinecolor(COLOR_BORDER);
            fillroundrect(LIST_LEFT, LIST_TOP - 8, LIST_LEFT + LIST_WIDTH, LIST_BOTTOM + 38, 14, 14);

            settextcolor(COLOR_MUTED);
            SetUiTextStyle(12, _T("Segoe UI"), FW_SEMIBOLD);
            const int colRankX = LIST_LEFT + 16;
            const int colNameX = LIST_LEFT + 56;
            const int colCatX = LIST_LEFT + 380;
            const int colWearX = LIST_LEFT + 530;
            const int colPriceX = LIST_LEFT + 660;
            const int colCpcX = LIST_LEFT + 790;
            outtextxy(colRankX, LIST_TOP + 2, L"#");
            outtextxy(colNameX, LIST_TOP + 2, L"衣物名称");
            outtextxy(colCatX, LIST_TOP + 2, L"类别");
            outtextxy(colWearX, LIST_TOP + 2, L"穿着次数");
            outtextxy(colPriceX, LIST_TOP + 2, L"价格");
            outtextxy(colCpcX, LIST_TOP + 2, L"CPC");

            setlinecolor(COLOR_BORDER);
            line(LIST_LEFT + 12, LIST_TOP + 22, LIST_LEFT + LIST_WIDTH - 12, LIST_TOP + 22);

            const int itemStartY = LIST_TOP + 30;
            const int visibleItems = min(MAX_VISIBLE, totalContent - scrollOffset);

            for (int i = 0; i < visibleItems; ++i)
            {
                const int idx = scrollOffset + i;
                const AnalysisItem& ai = items[idx];
                const int iy = itemStartY + i * ITEM_HEIGHT;

                if (ai.item->wearCount == 0)
                    { setfillcolor(RGB(58, 32, 34)); setlinecolor(RGB(88, 46, 48)); }
                else if (i % 2 == 0)
                    { setfillcolor(RGB(40, 37, 62)); setlinecolor(COLOR_SURFACE); }
                else
                    { setfillcolor(COLOR_SURFACE); setlinecolor(COLOR_SURFACE); }
                fillroundrect(LIST_LEFT + 10, iy, LIST_LEFT + LIST_WIDTH - 10,
                    iy + ITEM_HEIGHT - 4, 6, 6);

                settextcolor(COLOR_MUTED);
                SetUiTextStyle(13, _T("Segoe UI"));
                DrawTextCenteredInRect(colRankX, iy, colRankX + 28, iy + ITEM_HEIGHT - 4,
                    to_wstring(idx + 1));

                const COLORREF nameColor = (ai.item->wearCount == 0) ? RGB(255, 160, 160) : COLOR_TEXT;
                settextcolor(nameColor);
                SetUiTextStyle(14, _T("Segoe UI"));
                DrawFittedTextInRect(colNameX, iy + 4, colNameX + 300, iy + ITEM_HEIGHT - 8,
                    ai.item->name, 14, 11, _T("Segoe UI"), FW_NORMAL);

                settextcolor(COLOR_MUTED);
                SetUiTextStyle(13, _T("Segoe UI"));
                DrawTextCenteredInRect(colCatX, iy, colCatX + 120, iy + ITEM_HEIGHT - 4,
                    Utf8ToWide(WardrobeCategoryToString(ai.item->category)));

                const COLORREF wearColor = (ai.item->wearCount > 0) ? RGB(144, 220, 140) : RGB(255, 150, 130);
                settextcolor(wearColor);
                SetUiTextStyle(14, _T("Segoe UI"), FW_SEMIBOLD);
                DrawTextCenteredInRect(colWearX, iy, colWearX + 90, iy + ITEM_HEIGHT - 4,
                    to_wstring(ai.item->wearCount) + L" 次");

                settextcolor(COLOR_TEXT);
                SetUiTextStyle(13, _T("Segoe UI"));
                wchar_t priceText[32];
                if (ai.item->price > 0.0) swprintf(priceText, 32, L"¥%.0f", ai.item->price);
                else wcscpy(priceText, L"—");
                DrawTextCenteredInRect(colPriceX, iy, colPriceX + 90, iy + ITEM_HEIGHT - 4, priceText);

                if (ai.cpc > 0.0)
                {
                    wchar_t cpcText[32];
                    swprintf(cpcText, 32, L"¥%.2f", ai.cpc);
                    settextcolor(RGB(130, 190, 230));
                    SetUiTextStyle(13, _T("Segoe UI"), FW_SEMIBOLD);
                    DrawTextCenteredInRect(colCpcX, iy, colCpcX + 90, iy + ITEM_HEIGHT - 4, cpcText);
                }
                else
                {
                    settextcolor(COLOR_MUTED);
                    SetUiTextStyle(13, _T("Segoe UI"));
                    DrawTextCenteredInRect(colCpcX, iy, colCpcX + 90, iy + ITEM_HEIGHT - 4, L"—");
                }
            }

            if (allWardrobeItems.empty())
            {
                settextcolor(COLOR_MUTED);
                SetUiTextStyle(18, _T("Segoe UI"));
                const int emptyMsgY = LIST_TOP + VISIBLE_HEIGHT / 2 - 20;
                DrawCenteredText(LIST_LEFT, LIST_LEFT + LIST_WIDTH, emptyMsgY, L"电子衣柜为空，请先添加衣物");
            }

            if (maxScroll > 0)
            {
                settextcolor(RGB(130, 120, 160));
                SetUiTextStyle(11, _T("Segoe UI"));
                wchar_t scrollHint[64];
                swprintf(scrollHint, 64, L"鼠标滚轮滚动  (%d / %d)", scrollOffset + 1, maxScroll + 1);
                DrawCenteredText(LIST_LEFT, LIST_LEFT + LIST_WIDTH, LIST_BOTTOM + 6, scrollHint);
            }

            DrawRoundedButton(430, LIST_BOTTOM + 14, 164, 42, L"返回主菜单", hoveredBack == 0);

            PresentFrame();
            needsRedraw = false;
        }

        ExMessage msg = getmessage(EX_MOUSE);
        const int mx = LogicalMouseX(msg);
        const int my = LogicalMouseY(msg);

        if (msg.message == WM_MOUSEWHEEL)
        {
            if (msg.wheel > 0 && scrollOffset > 0)
                { scrollOffset = max(0, scrollOffset - 1); needsRedraw = true; }
            else if (msg.wheel < 0 && scrollOffset < maxScroll)
                { scrollOffset = min(maxScroll, scrollOffset + 1); needsRedraw = true; }
        }
        else if (msg.message == WM_MOUSEMOVE)
        {
            int newHover = -1;
            if (my >= LIST_BOTTOM + 14 && my <= LIST_BOTTOM + 56 && mx >= 430 && mx <= 594)
                newHover = 0;
            if (newHover != hoveredBack) { hoveredBack = newHover; needsRedraw = true; }
        }
        else if (msg.message == WM_LBUTTONDOWN)
        {
            if (my >= LIST_BOTTOM + 14 && my <= LIST_BOTTOM + 56 && mx >= 430 && mx <= 594)
                return;
        }
    }
}
