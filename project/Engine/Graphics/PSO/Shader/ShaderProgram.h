#pragma once
#include <wrl.h>
#include <dxcapi.h>
#include <string>
#include <d3d12.h>

/// <summary>
/// 頂点・ピクセル・コンピュートシェーダーのコンパイル済みバイナリをまとめて保持するクラス
/// </summary>
class ShaderProgram {
public:
    ShaderProgram() = default;
    ~ShaderProgram() = default;

    /// <summary>頂点シェーダー（VS）をコンパイルして保持します。</summary>
    bool CompileVS(
        const std::wstring& filepath,
        IDxcUtils* utils,
        IDxcCompiler3* compiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>ピクセルシェーダー（PS）をコンパイルして保持します。</summary>
    bool CompilePS(
        const std::wstring& filepath,
        IDxcUtils* utils,
        IDxcCompiler3* compiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>コンピュートシェーダー（CS）をコンパイルして保持します。</summary>
    bool CompileCS(
        const std::wstring& filepath,
        IDxcUtils* utils,
        IDxcCompiler3* compiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>PSO 設定用の頂点シェーダーバイトコードを取得します。</summary>
    D3D12_SHADER_BYTECODE GetVS() const;
    /// <summary>PSO 設定用のピクセルシェーダーバイトコードを取得します。</summary>
    D3D12_SHADER_BYTECODE GetPS() const;
    /// <summary>PSO 設定用のコンピュートシェーダーバイトコードを取得します。</summary>
    D3D12_SHADER_BYTECODE GetCS() const;

    /// <summary>頂点シェーダーの生の IDxcBlob を取得します。</summary>
    IDxcBlob* GetVSBlob() const { return vs_.Get(); }
    /// <summary>ピクセルシェーダーの生の IDxcBlob を取得します。</summary>
    IDxcBlob* GetPSBlob() const { return ps_.Get(); }
    /// <summary>コンピュートシェーダーの生の IDxcBlob を取得します。</summary>
    IDxcBlob* GetCSBlob() const { return cs_.Get(); }

private:
    Microsoft::WRL::ComPtr<IDxcBlob> vs_;
    Microsoft::WRL::ComPtr<IDxcBlob> ps_;
    Microsoft::WRL::ComPtr<IDxcBlob> cs_;
};
