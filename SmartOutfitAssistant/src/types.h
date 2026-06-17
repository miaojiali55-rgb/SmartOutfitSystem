#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <vector>

// ========== 枚举 ==========
enum WardrobeCategory { WARDROBE_TOP, WARDROBE_BOTTOM, WARDROBE_SHOES, WARDROBE_COAT };
enum OuterwearOpeningStyle { OPENING_NONE = 0, OPENING_CARDIGAN, OPENING_BLAZER, OPENING_ZIPUP, OPENING_HOODIE };

// ========== 数据结构 ==========
struct MatchResult
{
    std::string top;
    std::string bottom;
    std::string coat;
    std::string shoes;
    std::string suggest;
};

struct RecordItem
{
    std::string name;
    std::string date;
    std::string gender;
    std::string season;
    std::string style;
    std::string top;
    std::string bottom;
    std::string coat;
    std::string shoe;
};

struct WardrobeItem
{
    std::string name;
    std::string imagePath;
    WardrobeCategory category;
    int measurement1;
    int measurement2;
    int measurement3;
    int measurement4;
    int openingStyle;
    double price;
    int wearCount;
};

// 全局数据
extern std::vector<RecordItem> allRecord;
extern std::vector<WardrobeItem> allWardrobeItems;

#endif
