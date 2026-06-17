#ifndef MATTING_H
#define MATTING_H

#include "graphics_core.h"
#include "types.h"
#include <vector>
#include <memory>
#include <string>

// ========== 缓存渲染结构 ==========
struct CachedWardrobeRender
{
    std::string imagePath;
    WardrobeCategory category;
    int boxWidth = 0;
    int boxHeight = 0;
    int drawWidth = 0;
    int drawHeight = 0;
    int offsetX = 0;
    int offsetY = 0;
    std::unique_ptr<IMAGE> image;
    std::vector<unsigned char> foregroundMask;
};

extern std::vector<CachedWardrobeRender> wardrobeRenderCache;

// ========== 图像抠图 ==========
int PixelColorDistance(DWORD first, DWORD second);
std::vector<unsigned char> ComputeGradientMagnitude(const DWORD* pixels, int width, int height);
DWORD EstimateBorderBackground(const DWORD* pixels, int width, int height);

struct MattingStrategy
{
    int seedDistance;
    int directDistance;
    int adaptiveDistance;
    int localDistance;
    int componentsToKeep;
    int edgeThreshold;
};

MattingStrategy StrategyForCategory(WardrobeCategory category, DWORD background);
void KeepGarmentComponents(std::vector<unsigned char>& backgroundMask, int width, int height,
    int componentsToKeep);
void RemoveCategoryArtifacts(std::vector<unsigned char>& backgroundMask, int width, int height,
    WardrobeCategory category);
bool BuildBackgroundMask(const DWORD* pixels, int width, int height,
    WardrobeCategory category, std::vector<unsigned char>& backgroundMask);

// ========== 衣柜图片渲染 ==========
CachedWardrobeRender* FindCachedWardrobeRender(const std::string& imagePath,
    WardrobeCategory category, int width, int height);
bool BlitCachedWardrobeRender(const CachedWardrobeRender& cached, int x, int y);
CachedWardrobeRender* BuildCachedWardrobeRender(const std::string& imagePath,
    WardrobeCategory category, int width, int height);
bool DrawWardrobeImage(const std::string& imagePath, WardrobeCategory category,
    int x, int y, int width, int height);

#endif
