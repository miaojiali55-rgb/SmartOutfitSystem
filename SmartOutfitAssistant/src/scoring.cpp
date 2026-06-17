#include "scoring.h"
#include "engine.h"
#include <algorithm>
#include <cmath>

using namespace std;

// ========== 色彩空间转换 ==========
void RgbToHsl(COLORREF rgb, double& h, double& s, double& l)
{
    double r = GetRValue(rgb) / 255.0;
    double g = GetGValue(rgb) / 255.0;
    double b = GetBValue(rgb) / 255.0;
    double maxVal = r > g ? (r > b ? r : b) : (g > b ? g : b);
    double minVal = r < g ? (r < b ? r : b) : (g < b ? g : b);
    l = (maxVal + minVal) / 2.0;

    if (maxVal == minVal) { h = s = 0; return; }

    double d = maxVal - minVal;
    s = l > 0.5 ? d / (2.0 - maxVal - minVal) : d / (maxVal + minVal);

    if (maxVal == r) h = (g - b) / d + (g < b ? 6.0 : 0);
    else if (maxVal == g) h = (b - r) / d + 2.0;
    else h = (r - g) / d + 4.0;
    h /= 6.0;
}

// ========== 主色提取 ==========
COLORREF ExtractDominantColor(const string& imagePath)
{
    IMAGE img;
    if (loadimage(&img, Utf8ToWide(ResolveImagePath(imagePath)).c_str()) != 0) return RGB(128, 128, 128);

    DWORD* pixels = GetImageBuffer(&img);
    int w = img.getwidth();
    int h = img.getheight();
    if (!pixels || w <= 0 || h <= 0) return RGB(128, 128, 128);

    long long r = 0, g = 0, b = 0;
    int count = 0;
    const int startX = w / 5, endX = w * 4 / 5;
    const int startY = h / 5, endY = h * 4 / 5;
    const int step = max(1, min(w, h) / 25);

    for (int y = startY; y < endY; y += step)
    {
        for (int x = startX; x < endX; x += step)
        {
            DWORD pixel = pixels[y * w + x];
            r += GetRValue(pixel);
            g += GetGValue(pixel);
            b += GetBValue(pixel);
            count++;
        }
    }

    if (count == 0) return RGB(128, 128, 128);
    return RGB(static_cast<int>(r / count), static_cast<int>(g / count), static_cast<int>(b / count));
}

// ========== 两色协调度评分（0-100） ==========
int ColorHarmony(COLORREF c1, COLORREF c2)
{
    double h1, s1, l1, h2, s2, l2;
    RgbToHsl(c1, h1, s1, l1);
    RgbToHsl(c2, h2, s2, l2);

    const double hue1 = h1 * 360.0;
    const double hue2 = h2 * 360.0;

    double hueDist = fabs(hue1 - hue2);
    if (hueDist > 180.0) hueDist = 360.0 - hueDist;

    const bool neutral1 = (s1 < 0.08);
    const bool neutral2 = (s2 < 0.08);
    const double lightDiff = fabs(l1 - l2);

    // 双无彩色
    if (neutral1 && neutral2)
    {
        if (lightDiff > 0.55) return 95;
        if (lightDiff > 0.25) return 82;
        return 65;
    }

    // 单无彩色 + 有彩色
    if (neutral1 || neutral2)
    {
        const double sat = neutral1 ? s2 : s1;
        if (lightDiff > 0.45) return 94;
        if (lightDiff > 0.18) return 87;
        if (sat > 0.60) return 80;
        return 74;
    }

    // 双有彩色
    const double satAvg = (s1 + s2) / 2.0;
    const double satRatio = min(s1, s2) / max(max(s1, s2), 0.01);
    int score = 55;

    if (hueDist < 12.0)
    {
        if (satRatio > 0.65 && lightDiff > 0.20) score = 93;
        else if (lightDiff > 0.15 || satRatio > 0.45) score = 85;
        else score = 72;
    }
    else if (hueDist < 40.0)
    {
        score = 90;
        if (lightDiff > 0.35) score += 3;
        if (satRatio < 0.40) score -= 8;
    }
    else if (hueDist < 75.0)
    {
        score = 78;
        if (lightDiff > 0.40) score += 5;
        if (satRatio > 0.70) score += 3;
        if (satRatio < 0.30) score -= 10;
    }
    else if (hueDist < 120.0)
    {
        if (lightDiff > 0.50) score += 12;
        if (satAvg < 0.30) score += 8;
        if (satAvg > 0.70 && satRatio > 0.70) score -= 8;
    }
    else if (hueDist < 150.0)
    {
        score = 82;
        if (lightDiff > 0.30) score += 5;
        if (satRatio > 0.60) score += 3;
        if (satRatio < 0.35) score -= 8;
    }
    else
    {
        score = 88;
        if (satAvg > 0.80) score -= 10;
        if (satRatio < 0.45) score += 5;
        if (lightDiff > 0.45) score += 3;
    }

    if (lightDiff > 0.50) score = min(100, score + 4);
    else if (lightDiff < 0.08) score = max(20, score - 6);

    return max(20, min(100, score));
}

// ========== 比例评分 ==========
int CalculateProportionScore(const WardrobeOutfitSelection& selection)
{
    const WardrobeItem* top = SelectedWardrobeItem(selection, WARDROBE_TOP);
    const WardrobeItem* bottom = SelectedWardrobeItem(selection, WARDROBE_BOTTOM);
    const WardrobeItem* coat = SelectedWardrobeItem(selection, WARDROBE_COAT);

    if (!top || !bottom) return -1;

    int score = 55;
    double topLen = static_cast<double>(top->measurement1);
    double bottomLen = static_cast<double>(bottom->measurement1);

    if (bottomLen > 0)
    {
        double ratio = topLen / bottomLen;
        double diff = fabs(ratio - 0.667);
        if (diff <= 0.07) score += 22;
        else if (diff <= 0.15) score += 12;
        else if (diff <= 0.22) score += 0;
        else score -= 12;
    }

    if (coat)
    {
        double coatLen = static_cast<double>(coat->measurement1);
        if (coatLen > topLen + 8) score += 12;
        else if (coatLen > topLen) score += 6;
        else if (coatLen > topLen - 6) score += 0;
        else score -= 8;
    }
    else score += 5;

    const WardrobeItem* shoes = SelectedWardrobeItem(selection, WARDROBE_SHOES);
    if (shoes && bottomLen > 0)
    {
        double shoeRatio = shoes->measurement1 / bottomLen;
        if (shoeRatio > 0.10 && shoeRatio < 0.35) score += 6;
        else score -= 3;
    }

    return max(0, min(100, score));
}

// ========== 色彩评分 ==========
int CalculateColorScore(const WardrobeOutfitSelection& selection)
{
    struct ColoredItem { COLORREF color; WardrobeCategory category; };
    vector<ColoredItem> items;

    const WardrobeCategory cats[] = {WARDROBE_TOP, WARDROBE_BOTTOM, WARDROBE_COAT, WARDROBE_SHOES};
    for (int i = 0; i < 4; ++i)
    {
        const WardrobeItem* item = SelectedWardrobeItem(selection, cats[i]);
        if (item && !item->imagePath.empty())
            items.push_back({ExtractDominantColor(item->imagePath), cats[i]});
    }

    if (items.size() < 2) return -1;

    auto pairWeight = [](WardrobeCategory a, WardrobeCategory b) -> int {
        if ((a == WARDROBE_TOP && b == WARDROBE_BOTTOM) ||
            (b == WARDROBE_TOP && a == WARDROBE_BOTTOM))
            return 3;
        if (a == WARDROBE_COAT || b == WARDROBE_COAT)
            return 2;
        return 1;
    };

    int weightedSum = 0;
    int totalWeight = 0;
    vector<double> allHues;
    vector<double> allSats;

    for (size_t i = 0; i < items.size(); ++i)
    {
        double h, s, l;
        RgbToHsl(items[i].color, h, s, l);
        if (s >= 0.08) allHues.push_back(h * 360.0);
        allSats.push_back(s);

        for (size_t j = i + 1; j < items.size(); ++j)
        {
            const int w = pairWeight(items[i].category, items[j].category);
            weightedSum += ColorHarmony(items[i].color, items[j].color) * w;
            totalWeight += w;
        }
    }

    int score = weightedSum / totalWeight;

    if (allHues.size() >= 2)
    {
        double minHue = *min_element(allHues.begin(), allHues.end());
        double maxHue = *max_element(allHues.begin(), allHues.end());
        double spread = maxHue - minHue;
        if (spread > 180.0) spread = 360.0 - spread;

        if (spread < 40.0) score += 5;
        else if (spread > 150.0) score += 3;
        else if (spread < 90.0) score += 2;

        double avgSat = 0.0;
        for (double s : allSats) avgSat += s;
        avgSat /= allSats.size();
        const double minSat = *min_element(allSats.begin(), allSats.end());
        const double maxSat = *max_element(allSats.begin(), allSats.end());

        if (items.size() >= 3 && avgSat > 0.75) score -= 6;
        if (maxSat - minSat > 0.40) score += 3;
    }

    return max(10, min(100, score));
}

// ========== 评分显示 ==========
wstring ScoreToStars(int score)
{
    if (score < 0) return L"—";
    if (score >= 90) return L"★★★★★";
    if (score >= 78) return L"★★★★";
    if (score >= 62) return L"★★★";
    if (score >= 45) return L"★★";
    return L"★";
}

COLORREF ScoreColor(int score)
{
    if (score < 0) return COLOR_MUTED;
    if (score >= 78) return RGB(144, 220, 140);
    if (score >= 55) return COLOR_ACCENT;
    return RGB(220, 130, 110);
}

void DrawScoreBar(const WardrobeOutfitSelection& selection)
{
    const int barX = 190;
    const int barY = 634;
    const int barW = 644;
    const int barH = 66;

    setfillcolor(RGB(22, 20, 38));
    setlinecolor(COLOR_BORDER);
    setlinestyle(PS_SOLID, 2);
    fillroundrect(barX, barY, barX + barW, barY + barH, 14, 14);

    const int propScore = CalculateProportionScore(selection);
    const int colorScore = CalculateColorScore(selection);

    int overallScore = -1;
    if (propScore >= 0 && colorScore >= 0)
        overallScore = (propScore + colorScore) / 2;
    else if (propScore >= 0)
        overallScore = propScore;
    else if (colorScore >= 0)
        overallScore = colorScore;

    // 左: 综合评分
    const int leftW = 170;
    setfillcolor(RGB(30, 27, 50));
    setlinecolor(RGB(60, 55, 90));
    fillroundrect(barX + 10, barY + 7, barX + leftW, barY + barH - 7, 10, 10);

    settextcolor(COLOR_MUTED);
    SetUiTextStyle(12, _T("Microsoft YaHei UI"), FW_SEMIBOLD);
    DrawCenteredText(barX + 10, barX + leftW, barY + 10, L"综合");

    if (overallScore >= 0)
    {
        settextcolor(ScoreColor(overallScore));
        SetUiTextStyle(26, _T("Segoe UI"), FW_BOLD);
        DrawCenteredText(barX + 10, barX + leftW, barY + 26, to_wstring(overallScore));
    }
    else
    {
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(18, _T("Segoe UI"));
        DrawCenteredText(barX + 10, barX + leftW, barY + 28, L"—");
    }

    setfillcolor(COLOR_BORDER);
    solidrectangle(barX + leftW + 12, barY + 10, barX + leftW + 13, barY + barH - 10);

    // 中: 比例
    const int midX = barX + leftW + 26;
    const int midW = (barW - leftW - 72) / 2;

    settextcolor(COLOR_MUTED);
    SetUiTextStyle(13, _T("Microsoft YaHei UI"), FW_SEMIBOLD);
    outtextxy(midX, barY + 6, L"比例");

    if (propScore >= 0)
    {
        settextcolor(ScoreColor(propScore));
        SetUiTextStyle(22, _T("Segoe UI"), FW_BOLD);
        outtextxy(midX + 52, barY + 2, to_wstring(propScore).c_str());
        settextcolor(ScoreColor(propScore));
        SetUiTextStyle(10, _T("Segoe UI"));
        outtextxy(midX + 92, barY + 9, ScoreToStars(propScore).c_str());
    }
    else
    {
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(18, _T("Segoe UI"));
        outtextxy(midX + 52, barY + 5, L"—");
    }

    const int pbarY = barY + 36;
    const int pbarH = 14;
    setfillcolor(RGB(42, 38, 62));
    fillroundrect(midX, pbarY, midX + midW, pbarY + pbarH, 7, 7);
    if (propScore >= 0)
    {
        setfillcolor(ScoreColor(propScore));
        const int fillW = max(4, midW * propScore / 100);
        fillroundrect(midX, pbarY, midX + fillW, pbarY + pbarH, 7, 7);
    }

    // 右: 色彩
    const int rightX = midX + midW + 14;

    settextcolor(COLOR_MUTED);
    SetUiTextStyle(13, _T("Microsoft YaHei UI"), FW_SEMIBOLD);
    outtextxy(rightX, barY + 6, L"色彩");

    if (colorScore >= 0)
    {
        settextcolor(ScoreColor(colorScore));
        SetUiTextStyle(22, _T("Segoe UI"), FW_BOLD);
        outtextxy(rightX + 52, barY + 2, to_wstring(colorScore).c_str());
        settextcolor(ScoreColor(colorScore));
        SetUiTextStyle(10, _T("Segoe UI"));
        outtextxy(rightX + 92, barY + 9, ScoreToStars(colorScore).c_str());
    }
    else
    {
        settextcolor(COLOR_MUTED);
        SetUiTextStyle(18, _T("Segoe UI"));
        outtextxy(rightX + 52, barY + 5, L"—");
    }

    setfillcolor(RGB(42, 38, 62));
    fillroundrect(rightX, pbarY, rightX + midW, pbarY + pbarH, 7, 7);
    if (colorScore >= 0)
    {
        setfillcolor(ScoreColor(colorScore));
        const int fillW = max(4, midW * colorScore / 100);
        fillroundrect(rightX, pbarY, rightX + fillW, pbarY + pbarH, 7, 7);
    }
}

// ========== 选择辅助 ==========
const WardrobeItem* SelectedWardrobeItem(const WardrobeOutfitSelection& selection,
    WardrobeCategory category)
{
    int index = -1;
    if (category == WARDROBE_TOP) index = selection.top;
    else if (category == WARDROBE_BOTTOM) index = selection.bottom;
    else if (category == WARDROBE_COAT) index = selection.coat;
    else if (category == WARDROBE_SHOES) index = selection.shoes;
    if (index < 0 || index >= static_cast<int>(allWardrobeItems.size())) return nullptr;
    return &allWardrobeItems[index];
}

int GetSelectionIndex(const WardrobeOutfitSelection& selection, WardrobeCategory category)
{
    if (category == WARDROBE_TOP) return selection.top;
    if (category == WARDROBE_BOTTOM) return selection.bottom;
    if (category == WARDROBE_COAT) return selection.coat;
    if (category == WARDROBE_SHOES) return selection.shoes;
    return -1;
}

void SetSelectionIndex(WardrobeOutfitSelection& selection, WardrobeCategory category, int itemIndex)
{
    if (category == WARDROBE_TOP) selection.top = itemIndex;
    else if (category == WARDROBE_BOTTOM) selection.bottom = itemIndex;
    else if (category == WARDROBE_COAT) selection.coat = itemIndex;
    else if (category == WARDROBE_SHOES) selection.shoes = itemIndex;
}
