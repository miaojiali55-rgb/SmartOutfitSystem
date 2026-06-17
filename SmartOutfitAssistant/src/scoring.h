#ifndef SCORING_H
#define SCORING_H

#include "graphics_core.h"
#include "types.h"
#include <string>
#include <vector>

// ========== 色彩分析 ==========
void RgbToHsl(COLORREF rgb, double& h, double& s, double& l);
COLORREF ExtractDominantColor(const std::string& imagePath);
int ColorHarmony(COLORREF c1, COLORREF c2);

// ========== 搭配评分 ==========
struct WardrobeOutfitSelection
{
    int top = -1;
    int bottom = -1;
    int coat = -1;
    int shoes = -1;
};

int CalculateProportionScore(const WardrobeOutfitSelection& selection);
int CalculateColorScore(const WardrobeOutfitSelection& selection);
std::wstring ScoreToStars(int score);
COLORREF ScoreColor(int score);
void DrawScoreBar(const WardrobeOutfitSelection& selection);

const WardrobeItem* SelectedWardrobeItem(const WardrobeOutfitSelection& selection,
    WardrobeCategory category);
int GetSelectionIndex(const WardrobeOutfitSelection& selection, WardrobeCategory category);
void SetSelectionIndex(WardrobeOutfitSelection& selection, WardrobeCategory category, int itemIndex);

#endif
