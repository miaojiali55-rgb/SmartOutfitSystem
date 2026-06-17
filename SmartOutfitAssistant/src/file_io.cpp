#include "engine.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>

using namespace std;
namespace fs = std::filesystem;

// ========== 全局数据 ==========
vector<RecordItem> allRecord;
vector<WardrobeItem> allWardrobeItems;

namespace
{
fs::path dataDirectory = fs::current_path();

fs::path DataFilePath(const char* fileName)
{
    return dataDirectory / fileName;
}

string MakeSafeFileName(string name)
{
    const string invalidChars = "<>:\":/\\|?*";
    for (char& c : name)
    {
        if (invalidChars.find(c) != string::npos || static_cast<unsigned char>(c) < 32)
            c = '_';
    }
    return name.empty() ? "user" : name;
}
}

// ========== 路径转换 ==========
string ResolveImagePath(const string& storedPath)
{
    if (storedPath.empty()) return "";

    const fs::path path = fs::u8path(storedPath);

    // 已是绝对路径且存在 → 直接使用（兼容旧数据）
    if (path.is_absolute())
    {
        error_code ec;
        if (fs::exists(path, ec) && !ec) return storedPath;
        // 绝对路径失效 → 用文件名在 dataDirectory 及其子目录下查找
        fs::path filename = path.filename();
        fs::path fallback = dataDirectory / filename;
        if (fs::exists(fallback, ec) && !ec) return fallback.u8string();
        ec.clear();
        for (const auto& entry : fs::directory_iterator(dataDirectory, ec))
        {
            if (!entry.is_directory()) continue;
            fallback = entry.path() / filename;
            error_code ec2;
            if (fs::exists(fallback, ec2) && !ec2) return fallback.u8string();
        }
        return storedPath;
    }

    // 相对路径 → 对 dataDirectory 解析
    error_code ec;
    fs::path resolved = dataDirectory / path;
    if (fs::exists(resolved, ec) && !ec) return resolved.u8string();
    return resolved.u8string();
}

string MakePathRelative(const string& absolutePath)
{
    if (absolutePath.empty()) return "";

    const fs::path absPath = fs::u8path(absolutePath);
    error_code ec;
    fs::path relativePath = fs::relative(absPath, dataDirectory, ec);
    if (ec) return absolutePath;
    return relativePath.u8string();
}

// ========== 数据目录 ==========
void SetDataDirectory(const string& directory)
{
    if (directory.empty()) return;
    dataDirectory = fs::u8path(directory);
    error_code error;
    fs::create_directories(dataDirectory, error);
}

string GetCurTime()
{
    time_t now = time(0);
    struct tm timeInfo;
    char buf[64];
    localtime_s(&timeInfo, &now);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeInfo);
    return string(buf);
}

// ========== 搭配记录 ==========
void LoadRecordFromFile()
{
    allRecord.clear();
    ifstream fin(DataFilePath("wear_record.txt"));
    if (!fin.is_open()) return;
    string line;
    while (getline(fin, line))
    {
        RecordItem tmp;
        vector<string> splitData;
        string temp;
        for (char c : line)
        {
            if (c == '|')
            {
                splitData.push_back(temp);
                temp.clear();
            }
            else temp += c;
        }
        splitData.push_back(temp);
        if (splitData.size() != 9) continue;
        tmp.name = splitData[0];
        tmp.date = splitData[1];
        tmp.gender = splitData[2];
        tmp.season = splitData[3];
        tmp.style = splitData[4];
        tmp.top = splitData[5];
        tmp.bottom = splitData[6];
        tmp.coat = splitData[7];
        tmp.shoe = splitData[8];
        allRecord.push_back(tmp);
    }
    fin.close();
}

bool SaveOneRecord(const RecordItem& item)
{
    const string* fields[] = {
        &item.name, &item.date, &item.gender, &item.season, &item.style,
        &item.top, &item.bottom, &item.coat, &item.shoe
    };
    for (const string* field : fields)
    {
        if (!IsSafeRecordField(*field)) return false;
    }

    ofstream fout(DataFilePath("wear_record.txt"), ios::app);
    if (!fout.is_open()) return false;

    fout << item.name << "|" << item.date << "|"
        << item.gender << "|" << item.season << "|" << item.style << "|"
        << item.top << "|" << item.bottom << "|" << item.coat << "|" << item.shoe << endl;
    if (!fout.good()) return false;

    allRecord.push_back(item);

    // 更新衣柜中对应衣物的穿着次数
    const string* wornNames[] = {&item.top, &item.bottom, &item.coat, &item.shoe};
    for (const string* name : wornNames)
    {
        if (name->empty()) continue;
        for (WardrobeItem& wItem : allWardrobeItems)
        {
            if (wItem.name == *name)
            {
                ++wItem.wearCount;
                break;
            }
        }
    }

    return true;
}

bool ClearAllRecords()
{
    allRecord.clear();

    for (WardrobeItem& item : allWardrobeItems)
        item.wearCount = 0;

    ofstream fout(DataFilePath("wear_record.txt"), ios::trunc);
    if (!fout.is_open()) return false;
    fout.close();
    return fout.good();
}

// ========== 电子衣柜 ==========
bool ValidateWardrobeItem(const WardrobeItem& item)
{
    if (item.name.empty() || item.imagePath.empty() ||
        !IsSafeRecordField(item.name) || !IsSafeRecordField(item.imagePath) ||
        item.category < WARDROBE_TOP || item.category > WARDROBE_COAT)
        return false;

    if (item.category == WARDROBE_SHOES)
        return item.measurement1 >= 20 && item.measurement1 <= 55;

    const int values[] = {
        item.measurement1, item.measurement2, item.measurement3, item.measurement4
    };
    for (int value : values)
    {
        if (value < 10 || value > 300) return false;
    }
    return true;
}

void LoadWardrobeFromFile()
{
    allWardrobeItems.clear();
    ifstream fin(DataFilePath("wardrobe_items.txt"));
    if (!fin.is_open()) return;

    string line;
    while (getline(fin, line))
    {
        vector<string> fields;
        string field;
        stringstream stream(line);
        while (getline(stream, field, '|')) fields.push_back(field);
        if (fields.size() < 8 || fields.size() > 10) continue;

        WardrobeItem item{};
        item.name = fields[0];
        item.imagePath = fields[1];
        item.category = static_cast<WardrobeCategory>(atoi(fields[2].c_str()));
        item.measurement1 = atoi(fields[3].c_str());
        item.measurement2 = atoi(fields[4].c_str());
        item.measurement3 = atoi(fields[5].c_str());
        item.measurement4 = atoi(fields[6].c_str());
        if (fields[7] != "1" || !ValidateWardrobeItem(item)) continue;
        if (fields.size() >= 9)
            item.openingStyle = atoi(fields[8].c_str());
        else if (item.category == WARDROBE_COAT)
            item.openingStyle = OPENING_CARDIGAN;
        else
            item.openingStyle = OPENING_NONE;
        if (fields.size() >= 10)
            item.price = atof(fields[9].c_str());
        allWardrobeItems.push_back(item);
    }
}

bool SaveWardrobeItem(const WardrobeItem& item)
{
    if (!ValidateWardrobeItem(item)) return false;
    ofstream fout(DataFilePath("wardrobe_items.txt"), ios::app);
    if (!fout.is_open()) return false;
    fout << item.name << '|' << item.imagePath << '|'
        << static_cast<int>(item.category) << '|'
        << item.measurement1 << '|' << item.measurement2 << '|'
        << item.measurement3 << '|' << item.measurement4 << "|1|"
        << item.openingStyle << '|' << item.price << '\n';
    if (!fout.good()) return false;
    allWardrobeItems.push_back(item);
    return true;
}

bool RemoveWardrobeItem(size_t index)
{
    if (index >= allWardrobeItems.size()) return false;

    const fs::path target = DataFilePath("wardrobe_items.txt");
    const fs::path temporary = DataFilePath("wardrobe_items.tmp");
    const fs::path backup = DataFilePath("wardrobe_items.bak");
    ofstream fout(temporary, ios::trunc);
    if (!fout.is_open()) return false;
    for (size_t itemIndex = 0; itemIndex < allWardrobeItems.size(); ++itemIndex)
    {
        if (itemIndex == index) continue;
        const WardrobeItem& item = allWardrobeItems[itemIndex];
        fout << item.name << '|' << item.imagePath << '|'
            << static_cast<int>(item.category) << '|'
            << item.measurement1 << '|' << item.measurement2 << '|'
            << item.measurement3 << '|' << item.measurement4 << "|1|"
            << item.openingStyle << '\n';
    }
    fout.close();
    if (!fout.good())
    {
        error_code cleanupError;
        fs::remove(temporary, cleanupError);
        return false;
    }

    error_code error;
    fs::remove(backup, error);
    error.clear();
    const bool hadTarget = fs::exists(target, error) && !error;
    if (hadTarget)
    {
        fs::rename(target, backup, error);
        if (error)
        {
            fs::remove(temporary, error);
            return false;
        }
    }

    error.clear();
    fs::rename(temporary, target, error);
    if (error)
    {
        if (hadTarget)
        {
            error_code restoreError;
            fs::rename(backup, target, restoreError);
        }
        fs::remove(temporary, error);
        return false;
    }

    fs::remove(backup, error);
    allWardrobeItems.erase(allWardrobeItems.begin() + static_cast<ptrdiff_t>(index));
    return true;
}

void ComputeWardrobeWearCounts()
{
    for (WardrobeItem& item : allWardrobeItems)
        item.wearCount = 0;

    for (const RecordItem& record : allRecord)
    {
        const string* wornItems[] = {&record.top, &record.bottom, &record.coat, &record.shoe};
        for (const string* wornName : wornItems)
        {
            if (wornName->empty()) continue;
            for (WardrobeItem& wardrobeItem : allWardrobeItems)
            {
                if (wardrobeItem.name == *wornName)
                {
                    ++wardrobeItem.wearCount;
                    break;
                }
            }
        }
    }
}

