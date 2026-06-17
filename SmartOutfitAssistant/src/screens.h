#ifndef SCREENS_H
#define SCREENS_H

#include "ui_widgets.h"
#include "matting.h"
#include "scoring.h"
#include "engine.h"

// ========== 全局状态 ==========
extern int hoverBtn;

enum class OutfitAction
{
    SAVED,
    BACK
};

// ========== 衣柜穿搭选择 ==========
int PickWardrobeItem(WardrobeCategory category, int previousIndex = -1);
void SyncMatchResultWithWardrobe(MatchResult& result, const WardrobeOutfitSelection& selection);
void ApplyWardrobeToMatch(MatchResult& result, WardrobeOutfitSelection& selection, bool avoidPrevious);
bool ChooseOutfitItem(WardrobeCategory category, WardrobeOutfitSelection& selection, MatchResult& result);

// ========== 辅助函数 ==========
std::string WardrobeMeasurementSummary(const WardrobeItem& item, int index);

// ========== 绘制函数 ==========
void DrawWardrobeOutfitPreview(const WardrobeOutfitSelection& selection, int hoveredChange = -1);
void DrawWardrobeCard(const WardrobeItem& item, int x, int y, int width, int height, bool removeHovered);

// ========== 界面屏幕 ==========
bool AddWardrobeItem();
void GraphicsWardrobe();
OutfitAction GraphicsShowOutfit(MatchResult& res, WardrobeOutfitSelection& wardrobeSelection);
void GraphicsShowHistory();
void GraphicsDataAnalysis();

#endif
