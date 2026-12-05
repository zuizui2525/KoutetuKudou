#pragma once
#include <string>
#include <vector>

/// <summary>
/// ヘルプマニュアルのタブインデックス定数
/// </summary>
namespace HelpTabIndex {
    constexpr int kShortcuts    = 0; // ショートカット一覧
    constexpr int kScene        = 1; // シーン＆ヒエラルキー
    constexpr int kPrefab       = 2; // プレハブ＆アセット管理
    constexpr int kComponents   = 3; // コンポーネント機能一覧
    constexpr int kScripting    = 4; // スクリプト開発ガイド
    constexpr int kAnimation    = 5; // アニメーション＆3D形状
    constexpr int kParticles    = 6; // エフェクト＆パーティクル
    constexpr int kArchitecture = 7; // エンジン設計＆アーキテクチャ
    constexpr int kWindows      = 8; // 全ウィンドウ操作マニュアル
}

/// <summary>
/// 検索スコアリング用定数
/// 優先順位: タイトル (最優先) ＞ 見出し (中優先) ＞ 本文 (通常)
/// </summary>
namespace HelpSearchScore {
    constexpr int kTitleExact     = 1000; // タイトル完全一致
    constexpr int kTitlePartial   = 500;  // タイトル部分一致
    constexpr int kHeadingExact   = 200;  // 見出し完全一致
    constexpr int kHeadingPartial = 100;  // 見出し部分一致
    constexpr int kKeywordExact   = 80;   // キーワード完全一致
    constexpr int kKeywordPartial = 40;   // キーワード部分一致
    constexpr int kBodyExact      = 30;   // 本文完全一致
    constexpr int kBodyPartial    = 10;   // 本文部分一致
}

/// <summary>
/// マッチ箇所の種別
/// </summary>
enum class HelpMatchType {
    Title,   // タイトル一致（最上位表示）
    Heading, // 見出し一致（中位表示）
    Body     // 本文一致（通常表示）
};

/// <summary>
/// 1セクション（見出し ＋ 本文）
/// </summary>
struct HelpSection {
    std::string heading;               // 見出し（機能・小項目名）
    std::string body;                  // 本文（詳細な説明・手順・API）
    std::vector<std::string> keywords; // セクション独自のキーワード
};

/// <summary>
/// 1つのヘルプ記事（タイトル ＋ 複数の見出し・本文セクション）
/// </summary>
struct HelpArticle {
    std::string id;                    // 一意識別ID
    std::string title;                 // タイトル（大テーマ）
    std::string category;              // カテゴリ名
    int targetTabIndex;                // 所属タブインデックス (HelpTabIndex)
    std::vector<HelpSection> sections; // 見出しと本文のリスト
    std::vector<std::string> keywords; // 記事全体のキーワード
};

/// <summary>
/// 検索結果構造体
/// </summary>
struct HelpSearchResult {
    const HelpArticle* article = nullptr;
    const HelpSection* section = nullptr;
    int score = 0;
    HelpMatchType matchType = HelpMatchType::Body;
    std::string matchedSnippet; // マッチ箇所周辺の抜粋
};

/// <summary>
/// ヘルプデータベースおよび検索エンジンクラス
/// </summary>
class EngineHelpDatabase {
public:
    static constexpr size_t kSnippetContextChars = 32; // 前後抜粋文字数
    static constexpr size_t kMaxSearchResults = 20;    // 最大検索候補表示数

    /// <summary>
    /// 大文字小文字を無視した小文字化ヘルパー（ASCIIのみ安全変換、UTF-8マルチバイトは維持）
    /// </summary>
    static std::string ToLower(const std::string& str);

    /// <summary>
    /// マッチ箇所周辺の抜粋スニペットを生成します。
    /// </summary>
    static std::string MakeSnippet(const std::string& text, size_t matchPos, size_t matchLen);

    /// <summary>
    /// 検索処理（タイトル ＞ 見出し ＞ 本文 の優先順位でソート）を実行します。
    /// </summary>
    static std::vector<HelpSearchResult> Search(const std::string& query, bool exactMatch);

    /// <summary>
    /// 全ヘルプ記事データの取得（タイトル・見出し・本文の3層構造化）
    /// </summary>
    static const std::vector<HelpArticle>& GetAllArticles();
};
