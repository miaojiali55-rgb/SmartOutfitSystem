#ifndef UI_WIDGETS_H
#define UI_WIDGETS_H

#include "graphics_core.h"
#include <string>
#include <vector>
#include <commdlg.h>

// ========== UI 组件 ==========
void DrawRoundedButton(int x, int y, int w, int h, const std::wstring& text, bool isHover);
void DrawOptionChip(int x, int y, int w, int h, const std::wstring& text, bool selected, bool hovered);
void DrawInputField(int x, int y, int w, int h, const std::wstring& value, bool focused);

// ========== 对话框 ==========
void ShowMessage(const std::wstring& msg);
void ShowMessage(const std::string& msg);
bool ConfirmAction(const std::wstring& message, const std::wstring& confirmLabel = L"确认移除");

// ========== 输入 ==========
void WaitForDismiss();
std::string SelectImageFile();
int SelectMenu(const std::vector<std::wstring>& options, const std::wstring& title);

#endif
