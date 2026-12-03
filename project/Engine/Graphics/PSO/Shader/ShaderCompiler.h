#pragma once
#include <Windows.h>
#include <dxcapi.h>
#include <wrl.h>
#include <string>
#include <ostream>

/// <summary>
/// DXC を用いた HLSL シェーダーのコンパイル処理を提供するユーティリティクラス
/// </summary>
class ShaderCompiler {
public:
    /// <summary>
    /// 指定された HLSL ファイルをコンパイルしてシェーダーバイナリを返します。
    /// </summary>
    /// <param name="os">ログ出力先のストリーム</param>
    /// <param name="filePath">HLSL ファイルへのパス</param>
    /// <param name="profile">コンパイルに使用するプロファイル (例: L"vs_6_0", L"ps_6_0")</param>
    /// <param name="dxcUtils">IDxcUtils インスタンス</param>
    /// <param name="dxcCompiler">IDxcCompiler3 インスタンス</param>
    /// <param name="includeHandler">IDxcIncludeHandler インスタンス</param>
    /// <returns>コンパイル済みのシェーダーバイナリ（IDxcBlob）</returns>
    static Microsoft::WRL::ComPtr<IDxcBlob> Compile(
        std::ostream& os,
        const std::wstring& filePath,
        const wchar_t* profile,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);
};
