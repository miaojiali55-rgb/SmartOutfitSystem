#ifndef ENGINE_H
#define ENGINE_H

#include "types.h"

// ========== 工具函数 ==========
void InitRandom();

// ========== 枚举转字符串 ==========
std::string WardrobeCategoryToString(WardrobeCategory category);
std::vector<std::string> OuterwearOpeningStyleOptions();
std::vector<std::string> WardrobeMeasurementLabels(WardrobeCategory category);

// ========== 路径转换 ==========
std::string ResolveImagePath(const std::string& storedPath);
std::string MakePathRelative(const std::string& absolutePath);

// ========== 文件操作 ==========
bool IsSafeRecordField(const std::string& value);
void SetDataDirectory(const std::string& directory);
std::string GetCurTime();
void LoadRecordFromFile();
bool SaveOneRecord(const RecordItem& item);
bool ClearAllRecords();
void LoadWardrobeFromFile();
bool SaveWardrobeItem(const WardrobeItem& item);
bool RemoveWardrobeItem(size_t index);
bool ValidateWardrobeItem(const WardrobeItem& item);
void ComputeWardrobeWearCounts();

#endif
