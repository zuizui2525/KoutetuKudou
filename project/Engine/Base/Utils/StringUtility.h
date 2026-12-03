#pragma once
#include <string>
#include <Windows.h>

/// <summary>
/// UTF-8 文字列（std::string）をワイド文字列（std::wstring）へ変換します。
/// </summary>
std::wstring ConvertString(const std::string& str);

/// <summary>
/// ワイド文字列（std::wstring）を UTF-8 文字列（std::string）へ変換します。
/// </summary>
std::string ConvertString(const std::wstring& str);

/// <summary>
/// HRESULT エラーコードに対応するフォーマット済みエラーメッセージ文字列を取得します。
/// </summary>
std::wstring GetErrorMessage(HRESULT hr);
