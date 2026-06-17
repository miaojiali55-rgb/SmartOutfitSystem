#include "matting.h"
#include "engine.h"
#include <algorithm>
#include <cmath>
#include <queue>

using namespace std;

vector<CachedWardrobeRender> wardrobeRenderCache;

// ========== 颜色距离 ==========
int PixelColorDistance(DWORD first, DWORD second)
{
    const int redDiff = static_cast<int>(GetRValue(first)) - static_cast<int>(GetRValue(second));
    const int greenDiff = static_cast<int>(GetGValue(first)) - static_cast<int>(GetGValue(second));
    const int blueDiff = static_cast<int>(GetBValue(first)) - static_cast<int>(GetBValue(second));
    return static_cast<int>(sqrt(static_cast<double>(redDiff * redDiff +
        greenDiff * greenDiff + blueDiff * blueDiff)));
}

// ========== Sobel 边缘检测 ==========
vector<unsigned char> ComputeGradientMagnitude(const DWORD* pixels, int width, int height)
{
    vector<unsigned char> gradient(width * height, 0);

    for (int y = 1; y < height - 1; ++y)
    {
        for (int x = 1; x < width - 1; ++x)
        {
            auto gray = [&](int ox, int oy) {
                const DWORD p = pixels[(y + oy) * width + (x + ox)];
                return (static_cast<int>(GetRValue(p)) * 299 +
                    static_cast<int>(GetGValue(p)) * 587 +
                    static_cast<int>(GetBValue(p)) * 114) / 1000;
            };

            const int gx = gray(-1, -1) + 2 * gray(-1, 0) + gray(-1, 1)
                - gray(1, -1) - 2 * gray(1, 0) - gray(1, 1);
            const int gy = gray(-1, -1) + 2 * gray(0, -1) + gray(1, -1)
                - gray(-1, 1) - 2 * gray(0, 1) - gray(1, 1);

            const double magnitude = sqrt(static_cast<double>(gx * gx + gy * gy));
            gradient[y * width + x] = static_cast<unsigned char>(
                min(255.0, magnitude));
        }
    }

    return gradient;
}

// ========== 背景色估计 ==========
DWORD EstimateBorderBackground(const DWORD* pixels, int width, int height)
{
    const int binCount = 16 * 16 * 16;
    vector<int> counts(binCount, 0);
    vector<long long> redSums(binCount, 0);
    vector<long long> greenSums(binCount, 0);
    vector<long long> blueSums(binCount, 0);

    auto addPixel = [&](DWORD pixel)
    {
        const int red = GetRValue(pixel);
        const int green = GetGValue(pixel);
        const int blue = GetBValue(pixel);
        const int bin = (red / 16) * 256 + (green / 16) * 16 + blue / 16;
        ++counts[bin];
        redSums[bin] += red;
        greenSums[bin] += green;
        blueSums[bin] += blue;
    };

    for (int column = 0; column < width; ++column)
    {
        addPixel(pixels[column]);
        addPixel(pixels[(height - 1) * width + column]);
    }
    for (int row = 1; row < height - 1; ++row)
    {
        addPixel(pixels[row * width]);
        addPixel(pixels[row * width + width - 1]);
    }

    int dominantBin = 0;
    for (int index = 1; index < binCount; ++index)
    {
        if (counts[index] > counts[dominantBin]) dominantBin = index;
    }
    if (counts[dominantBin] == 0) return pixels[0];
    return RGB(static_cast<int>(redSums[dominantBin] / counts[dominantBin]),
        static_cast<int>(greenSums[dominantBin] / counts[dominantBin]),
        static_cast<int>(blueSums[dominantBin] / counts[dominantBin]));
}

// ========== 抠图策略 ==========
MattingStrategy StrategyForCategory(WardrobeCategory category, DWORD background)
{
    (void)category;
    (void)background;
    return { 56, 52, 108, 36, 2, 55 };
}

void KeepGarmentComponents(vector<unsigned char>& backgroundMask, int width, int height,
    int componentsToKeep)
{
    const int pixelCount = width * height;
    vector<unsigned char> visited(pixelCount, 0);
    vector<vector<int>> components;
    const int offsets[] = { -1, 1, -width, width };

    for (int start = 0; start < pixelCount; ++start)
    {
        if (backgroundMask[start] || visited[start]) continue;
        vector<int> component;
        queue<int> pending;
        pending.push(start);
        visited[start] = 1;
        while (!pending.empty())
        {
            const int index = pending.front();
            pending.pop();
            component.push_back(index);
            const int currentX = index % width;
            const int currentY = index / width;
            for (int offset : offsets)
            {
                const int next = index + offset;
                if (next < 0 || next >= pixelCount || visited[next] || backgroundMask[next])
                    continue;
                const int nextX = next % width;
                const int nextY = next / width;
                if (abs(nextX - currentX) + abs(nextY - currentY) != 1) continue;
                visited[next] = 1;
                pending.push(next);
            }
        }
        components.push_back(component);
    }

    sort(components.begin(), components.end(), [width, height](const vector<int>& first,
        const vector<int>& second)
    {
        auto score = [width, height](const vector<int>& component)
        {
            long long centerDistance = 0;
            for (int index : component)
            {
                centerDistance += abs(index % width - width / 2);
                centerDistance += abs(index / width - height / 2);
            }
            const long long centerBonus = component.empty() ? 0 :
                static_cast<long long>(width + height) * component.size() - centerDistance;
            return static_cast<long long>(component.size()) * 1000000 + centerBonus;
        };
        return score(first) > score(second);
    });

    backgroundMask.assign(pixelCount, 1);
    const int minimumArea = max(24, pixelCount / 2000);
    int kept = 0;
    for (const vector<int>& component : components)
    {
        if (kept >= componentsToKeep || static_cast<int>(component.size()) < minimumArea) break;
        for (int index : component) backgroundMask[index] = 0;
        ++kept;
    }
}

void RemoveCategoryArtifacts(vector<unsigned char>& backgroundMask, int width, int height,
    WardrobeCategory category)
{
    if (category != WARDROBE_BOTTOM) return;

    int left = width;
    int right = -1;
    int top = height;
    int bottom = -1;
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            if (backgroundMask[y * width + x]) continue;
            left = min(left, x);
            right = max(right, x);
            top = min(top, y);
            bottom = max(bottom, y);
        }
    }
    if (right <= left || bottom <= top) return;

    struct ForegroundRun { int left; int right; };

    const int garmentWidth = right - left + 1;
    const int centerX = (left + right) / 2;
    const int bridgeDistance = max(8, garmentWidth / 9);
    int crotchStart = top + (bottom - top) * 38 / 100;
    int centerGapRun = 0;
    for (int y = top + 20; y <= bottom; ++y)
    {
        if (backgroundMask[y * width + centerX])
        {
            ++centerGapRun;
            if (centerGapRun >= 8)
            {
                crotchStart = y - centerGapRun + 1;
                break;
            }
        }
        else { centerGapRun = 0; }
    }

    for (int y = top; y <= bottom; ++y)
    {
        vector<ForegroundRun> runs;
        int x = left;
        while (x <= right)
        {
            while (x <= right && backgroundMask[y * width + x]) ++x;
            if (x > right) break;
            const int runLeft = x;
            while (x <= right && !backgroundMask[y * width + x]) ++x;
            runs.push_back({ runLeft, x - 1 });
        }
        if (runs.empty()) continue;

        if (y < crotchStart)
        {
            int primary = 0;
            for (size_t index = 1; index < runs.size(); ++index)
            {
                const bool crossesCenter = runs[index].left <= centerX && runs[index].right >= centerX;
                const bool primaryCrossesCenter = runs[primary].left <= centerX && runs[primary].right >= centerX;
                const int runWidth = runs[index].right - runs[index].left;
                const int primaryWidth = runs[primary].right - runs[primary].left;
                if ((crossesCenter && !primaryCrossesCenter) ||
                    (crossesCenter == primaryCrossesCenter && runWidth > primaryWidth))
                    primary = static_cast<int>(index);
            }

            int silhouetteLeft = runs[primary].left;
            int silhouetteRight = runs[primary].right;
            bool expanded = true;
            while (expanded)
            {
                expanded = false;
                for (const ForegroundRun& run : runs)
                {
                    const int gap = run.right < silhouetteLeft ? silhouetteLeft - run.right - 1 :
                        run.left > silhouetteRight ? run.left - silhouetteRight - 1 : 0;
                    if (gap <= bridgeDistance &&
                        (run.right >= silhouetteLeft - bridgeDistance) &&
                        (run.left <= silhouetteRight + bridgeDistance))
                    {
                        const int oldLeft = silhouetteLeft;
                        const int oldRight = silhouetteRight;
                        silhouetteLeft = min(silhouetteLeft, run.left);
                        silhouetteRight = max(silhouetteRight, run.right);
                        expanded = expanded || oldLeft != silhouetteLeft || oldRight != silhouetteRight;
                    }
                }
            }
            for (int rowX = left; rowX <= right; ++rowX)
                backgroundMask[y * width + rowX] =
                    rowX >= silhouetteLeft && rowX <= silhouetteRight ? 0 : 1;
            continue;
        }

        int leftMin = width, leftMax = -1, rightMin = width, rightMax = -1;
        for (const ForegroundRun& run : runs)
        {
            if (run.left < centerX) { leftMin = min(leftMin, run.left); leftMax = max(leftMax, min(run.right, centerX - 1)); }
            if (run.right > centerX) { rightMin = min(rightMin, max(run.left, centerX + 1)); rightMax = max(rightMax, run.right); }
        }
        for (int rowX = left; rowX <= right; ++rowX)
        {
            const bool inLeftLeg = leftMax >= leftMin && rowX >= leftMin && rowX <= leftMax;
            const bool inRightLeg = rightMax >= rightMin && rowX >= rightMin && rowX <= rightMax;
            backgroundMask[y * width + rowX] = inLeftLeg || inRightLeg ? 0 : 1;
        }
    }

    vector<int> leftOuter(height, -1), leftInner(height, -1), rightInner(height, -1), rightOuter(height, -1);
    for (int y = top; y <= bottom; ++y)
    {
        for (int x = left; x <= right; ++x)
        {
            if (backgroundMask[y * width + x]) continue;
            if (leftOuter[y] < 0) leftOuter[y] = x;
            rightOuter[y] = x;
            if (x < centerX) leftInner[y] = x;
            else if (rightInner[y] < 0) rightInner[y] = x;
        }
    }

    auto medianEdge = [&](const vector<int>& edges, int row)
    {
        vector<int> values;
        for (int sampleY = max(top, row - 9); sampleY <= min(bottom, row + 9); ++sampleY)
            if (edges[sampleY] >= 0) values.push_back(edges[sampleY]);
        if (values.empty()) return edges[row];
        nth_element(values.begin(), values.begin() + values.size() / 2, values.end());
        return values[values.size() / 2];
    };

    vector<int> smoothLeftOuter = leftOuter, smoothLeftInner = leftInner;
    vector<int> smoothRightInner = rightInner, smoothRightOuter = rightOuter;
    for (int y = top; y <= bottom; ++y)
    {
        smoothLeftOuter[y] = medianEdge(leftOuter, y);
        smoothRightOuter[y] = medianEdge(rightOuter, y);
        if (y >= crotchStart)
        {
            smoothLeftInner[y] = medianEdge(leftInner, y);
            smoothRightInner[y] = medianEdge(rightInner, y);
        }
    }

    for (int y = top; y <= bottom; ++y)
    {
        for (int x = left; x <= right; ++x)
        {
            if (y < crotchStart)
            {
                backgroundMask[y * width + x] = x >= smoothLeftOuter[y] && x <= smoothRightOuter[y] ? 0 : 1;
            }
            else
            {
                const bool inLeftLeg = smoothLeftOuter[y] >= 0 && smoothLeftInner[y] >= 0 &&
                    x >= smoothLeftOuter[y] && x <= smoothLeftInner[y];
                const bool inRightLeg = smoothRightInner[y] >= 0 && smoothRightOuter[y] >= 0 &&
                    x >= smoothRightInner[y] && x <= smoothRightOuter[y];
                backgroundMask[y * width + x] = inLeftLeg || inRightLeg ? 0 : 1;
            }
        }
    }
}

bool BuildBackgroundMask(const DWORD* pixels, int width, int height,
    WardrobeCategory category, vector<unsigned char>& backgroundMask)
{
    if (width < 3 || height < 3) return false;
    const DWORD background = EstimateBorderBackground(pixels, width, height);
    const MattingStrategy strategy = StrategyForCategory(category, background);
    const vector<unsigned char> gradient = ComputeGradientMagnitude(pixels, width, height);
    backgroundMask.assign(width * height, 0);
    queue<int> pending;

    auto addSeed = [&](int index)
    {
        if (!backgroundMask[index] &&
            PixelColorDistance(pixels[index], background) <= strategy.seedDistance)
        {
            backgroundMask[index] = 1;
            pending.push(index);
        }
    };
    for (int column = 0; column < width; ++column)
    {
        addSeed(column);
        addSeed((height - 1) * width + column);
    }
    for (int row = 1; row < height - 1; ++row)
    {
        addSeed(row * width);
        addSeed(row * width + width - 1);
    }

    const int offsets[] = { -1, 1, -width, width };
    int backgroundPixelCount = 0;
    while (!pending.empty())
    {
        const int index = pending.front();
        pending.pop();
        ++backgroundPixelCount;
        const int currentX = index % width;
        const int currentY = index / width;
        for (int offset : offsets)
        {
            const int next = index + offset;
            if (next < 0 || next >= width * height || backgroundMask[next]) continue;
            const int nextX = next % width;
            const int nextY = next / width;
            if (abs(nextX - currentX) + abs(nextY - currentY) != 1) continue;

            if (gradient[next] >= strategy.edgeThreshold) continue;

            const int backgroundDistance = PixelColorDistance(pixels[next], background);
            const int localDistance = PixelColorDistance(pixels[next], pixels[index]);
            if (backgroundDistance <= strategy.directDistance ||
                (backgroundDistance <= strategy.adaptiveDistance &&
                    localDistance <= strategy.localDistance))
            {
                backgroundMask[next] = 1;
                pending.push(next);
            }
        }
    }

    const double removedRatio = static_cast<double>(backgroundPixelCount) / (width * height);
    if (removedRatio < 0.08 || removedRatio > 0.985) return false;
    KeepGarmentComponents(backgroundMask, width, height, strategy.componentsToKeep);
    RemoveCategoryArtifacts(backgroundMask, width, height, category);
    return true;
}

// ========== 缓存渲染 ==========
CachedWardrobeRender* FindCachedWardrobeRender(const string& imagePath,
    WardrobeCategory category, int width, int height)
{
    for (CachedWardrobeRender& cached : wardrobeRenderCache)
    {
        if (cached.imagePath == imagePath && cached.category == category &&
            cached.boxWidth == width && cached.boxHeight == height)
            return &cached;
    }
    return nullptr;
}

bool BlitCachedWardrobeRender(const CachedWardrobeRender& cached, int x, int y)
{
    if (!cached.image || cached.drawWidth <= 0 || cached.drawHeight <= 0 ||
        cached.foregroundMask.size() != static_cast<size_t>(cached.drawWidth * cached.drawHeight))
        return false;

    const int drawX = x + cached.offsetX;
    const int drawY = y + cached.offsetY;
    IMAGE composed(cached.drawWidth, cached.drawHeight);
    getimage(&composed, drawX, drawY, cached.drawWidth, cached.drawHeight);
    DWORD* composedPixels = GetImageBuffer(&composed);
    DWORD* cachedPixels = GetImageBuffer(cached.image.get());
    if (!composedPixels || !cachedPixels) return false;

    const int pixelCount = cached.drawWidth * cached.drawHeight;
    for (int index = 0; index < pixelCount; ++index)
    {
        if (cached.foregroundMask[index])
            composedPixels[index] = cachedPixels[index];
    }
    putimage(drawX, drawY, &composed);
    return true;
}

CachedWardrobeRender* BuildCachedWardrobeRender(const string& imagePath,
    WardrobeCategory category, int width, int height)
{
    IMAGE image;
    const string resolvedPath = ResolveImagePath(imagePath);
    const wstring widePath = Utf8ToWide(resolvedPath);
    if (loadimage(&image, widePath.c_str()) != 0) return nullptr;
    const int sourceWidth = image.getwidth();
    const int sourceHeight = image.getheight();
    if (sourceWidth <= 0 || sourceHeight <= 0) return nullptr;

    CachedWardrobeRender cached{};
    cached.imagePath = imagePath;
    cached.category = category;
    cached.boxWidth = width;
    cached.boxHeight = height;

    DWORD* sourcePixels = GetImageBuffer(&image);
    vector<unsigned char> backgroundMask;
    if (!sourcePixels || !BuildBackgroundMask(sourcePixels, sourceWidth, sourceHeight,
        category, backgroundMask))
    {
        cached.drawWidth = width;
        cached.drawHeight = height;
        cached.offsetX = 0;
        cached.offsetY = 0;
        cached.image = make_unique<IMAGE>();
        if (loadimage(cached.image.get(), widePath.c_str(), width, height, true) != 0)
            return nullptr;
        cached.foregroundMask.assign(width * height, 1);
        wardrobeRenderCache.push_back(std::move(cached));
        return &wardrobeRenderCache.back();
    }

    int minX = sourceWidth, minY = sourceHeight, maxX = -1, maxY = -1;
    for (int sourceY = 0; sourceY < sourceHeight; ++sourceY)
    {
        for (int sourceX = 0; sourceX < sourceWidth; ++sourceX)
        {
            if (backgroundMask[sourceY * sourceWidth + sourceX]) continue;
            minX = min(minX, sourceX);
            minY = min(minY, sourceY);
            maxX = max(maxX, sourceX);
            maxY = max(maxY, sourceY);
        }
    }
    if (maxX < minX || maxY < minY) return nullptr;

    const int marginX = max(2, (maxX - minX + 1) / 40);
    const int marginY = max(2, (maxY - minY + 1) / 40);
    minX = max(0, minX - marginX);
    minY = max(0, minY - marginY);
    maxX = min(sourceWidth - 1, maxX + marginX);
    maxY = min(sourceHeight - 1, maxY + marginY);
    const int cropWidth = maxX - minX + 1;
    const int cropHeight = maxY - minY + 1;
    const double scale = min(static_cast<double>(width - 8) / cropWidth,
        static_cast<double>(height - 8) / cropHeight);
    const int drawWidth = max(1, static_cast<int>(cropWidth * scale + 0.5));
    const int drawHeight = max(1, static_cast<int>(cropHeight * scale + 0.5));
    cached.drawWidth = drawWidth;
    cached.drawHeight = drawHeight;
    cached.offsetX = (width - drawWidth) / 2;
    cached.offsetY = (height - drawHeight) / 2;
    cached.image = make_unique<IMAGE>(drawWidth, drawHeight);
    cached.foregroundMask.assign(drawWidth * drawHeight, 0);

    DWORD* cachedPixels = GetImageBuffer(cached.image.get());
    if (!cachedPixels) return nullptr;
    for (int targetY = 0; targetY < drawHeight; ++targetY)
    {
        const int sourceY = minY + min(cropHeight - 1,
            static_cast<int>(static_cast<long long>(targetY) * cropHeight / drawHeight));
        for (int targetX = 0; targetX < drawWidth; ++targetX)
        {
            const int sourceX = minX + min(cropWidth - 1,
                static_cast<int>(static_cast<long long>(targetX) * cropWidth / drawWidth));
            const int sourceIndex = sourceY * sourceWidth + sourceX;
            if (!backgroundMask[sourceIndex])
            {
                const int targetIndex = targetY * drawWidth + targetX;
                cachedPixels[targetIndex] = sourcePixels[sourceIndex];
                cached.foregroundMask[targetIndex] = 1;
            }
        }
    }
    wardrobeRenderCache.push_back(std::move(cached));
    return &wardrobeRenderCache.back();
}

bool DrawWardrobeImage(const string& imagePath, WardrobeCategory category,
    int x, int y, int width, int height)
{
    CachedWardrobeRender* cached = FindCachedWardrobeRender(imagePath, category, width, height);
    if (!cached)
        cached = BuildCachedWardrobeRender(imagePath, category, width, height);
    return cached ? BlitCachedWardrobeRender(*cached, x, y) : false;
}
