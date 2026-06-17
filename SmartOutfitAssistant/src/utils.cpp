#include "engine.h"
#include <ctime>

// ========== 随机数初始化 ==========
void InitRandom()
{
    srand((unsigned)time(nullptr));
}

// ========== 安全校验 ==========
bool IsSafeRecordField(const std::string& value)
{
    return value.find('|') == std::string::npos &&
        value.find('\n') == std::string::npos && value.find('\r') == std::string::npos;
}

// ========== 枚举转字符串 ==========
std::string WardrobeCategoryToString(WardrobeCategory category)
{
    switch (category)
    {
    case WARDROBE_TOP: return "上衣";
    case WARDROBE_BOTTOM: return "裤子";
    case WARDROBE_SHOES: return "鞋子";
    case WARDROBE_COAT: return "外套";
    default: return "未知";
    }
}

std::vector<std::string> OuterwearOpeningStyleOptions()
{
    return { "不开衫", "开衫V领", "西装翻领", "拉链半开", "卫衣半拉链" };
}

std::vector<std::string> WardrobeMeasurementLabels(WardrobeCategory category)
{
    switch (category)
    {
    case WARDROBE_TOP:
        return { "衣长", "胸围", "肩宽", "袖长" };
    case WARDROBE_BOTTOM:
        return { "裤长", "臀围", "腰围", "裤脚围" };
    case WARDROBE_SHOES:
        return { "鞋码" };
    case WARDROBE_COAT:
        return { "衣长", "胸围", "下摆围", "后中袖长" };
    default:
        return {};
    }
}
