# ZuizuiEngine 統一コーディング規約（CODING_GUIDELINES.md）

本ドキュメントは `ZuizuiEngine`（`project/App`・`project/Engine`・`project/Editor`・`project/Scripts`）全体で書式・改行・コメント・命名のブレをなくすための統一基準です。機械的に強制できる項目はルート直下の [.editorconfig](.editorconfig) に反映されています。

---

## 1. 文字コード・改行・インデント

| 項目 | 統一ルール |
| :--- | :--- |
| **文字コード** | **署名なし UTF-8（BOM なし）**。新規追加・移動時は文字化けがないことを確認する |
| **改行コード** | **CRLF**（Windows / Visual Studio 標準へ統一） |
| **インデント** | **スペース 4 つ**（Tab 禁止） |
| **行末・末尾** | 行末の余分な空白なし（`.md` 除く）、ファイル末尾は改行 1 つで終える |
| **連続空行** | 関数間・処理ブロック間の空行は **1 行** を基本とし、**2 行以上の連続空行は禁止** |

---

## 2. 波括弧・改行タイミング・折り返し

- **波括弧 `{` 位置（K&R スタイル）**: 名前空間・クラス・関数・`if` / `for` / `while` / `switch` / ラムダすべて **同一行に `{`** を置く。
- **`if` 文の改行タイミング（案 A 統一基準）**:
  - **単純な 1 行早期リターン（ガード節）のみ 1 行記述を許容**:
    ```cpp
    if (!owner_) return;
    if (count <= 0) continue;
    ```
  - **上記以外の `if`（代入・関数呼び出し・複数条件・`else` 付き等）は必ず改行＋`{}` ブロックで記述する**:
    ```cpp
    if (isTargetHit) {
        ApplyDamage(damage);
    }
    ```
- **行長と折り返し**:
  - 1 行 **120 文字以内** を目安（**上限 140 文字**）。
  - 長い関数引数リスト・条件式はカンマまたは演算子の直後で改行し、引数の開始位置または +4 スペースで揃える。

---

## 3. 命名規則・型記法・定数

| 対象 | ルール | 例 |
| :--- | :--- | :--- |
| **クラス・構造体・`enum class`・関数** | `PascalCase` | `DrawRouteHudScript`, `ComputeMapFocusBoundsX()` |
| **ローカル変数・引数** | `camelCase` | `targetMouseX`, `areaLength` |
| **プライベートメンバ変数** | `camelCase_`（末尾アンダースコア、`m_` 禁止） | `routeMgr_`, `pulseAnimTimer_` |
| **静的メンバ変数** | `sPascalCase_` | `sInstance_`, `sActiveTraps_` |
| **定数（マジックナンバー禁止）** | `kPascalCase`（`constexpr`） | `kDefaultBulletSpeed`, `kMapPanelWidth` |
| **列挙型** | 原則 `enum class` を使用（非スコープ `enum` 禁止） | `enum class Phase { DrawRoute, Countdown, Play };` |
| **ポインタ・参照** | 型寄せ（`Type* name`, `Type& name`） | `GameObject* owner`, `const Vector3& pos` |
| **円周率** | `<numbers>` の `std::numbers::pi_v<float>` に統一（`3.14f` / `M_PI` 禁止） | `std::numbers::pi_v<float>` |
| **定数の配置** | 公開または複数関数共用 → ヘッダ内 `static constexpr`、`.cpp` 閉じた定数 → 無名 `namespace { constexpr ... }` | — |

---

## 4. ヘッダ・インクルード・プリプロセッサ・スクリプト登録

1. **ヘッダガード**: 全ヘッダ **1 行目に `#pragma once`** を置く。
2. **`#ifdef _USEIMGUI` の配置**: ファイル全体をガードする場合も必ず **`#pragma once` の直下** に `#ifdef _USEIMGUI` を置く。
3. **ImGui インクルード記法**: 必ず `#ifdef _USEIMGUI` 内で **`#include <imgui.h>`** に統一（`"externals/imgui/imgui.h"` / `"imgui.h"` / `"ImGuiManager.h"` 経由は禁止）。
4. **`#include` 順序**: ① 自クラス対応ヘッダ → ② プロジェクト内ヘッダ（`Scripts/` → `Editor/` → `Engine/` → `App/`） → ③ C++ 標準ライブラリ（`<...>`） → ④ `#ifdef _USEIMGUI` 内 `<imgui.h>`。
5. **`REGISTER_SCRIPT`**: `.cpp` の `#include` 群直後（ファイル先頭側）に **セミコロンなし** `REGISTER_SCRIPT(ClassName)` で記述する。

---

## 5. ドキュメントコメント規則（日本語 XML 統一）

- **公式フォーマット**: 全ヘッダで **日本語 XML ドキュメントコメント（`/// <summary>`）** を使用する（Doxygen `/** @brief */` や英語コメントは使用しない）。
- **必須記載対象**:
  - すべてのクラス・構造体・公開 `enum class` の直上
  - すべての公開メソッド（コンストラクタ／デストラクタおよび `IComponent` 標準ライフサイクル `Awake` / `Start` / `OnUpdate` / `Draw` / `DrawTransparent` / `Draw2D` / `OnDestroy` / `OnInspectorGUI` を除く）
- **配置場所**: ドキュメントコメントは **`.h`（宣言側）に記述** し、`.cpp` 側には処理の意図や制約を説明する簡潔な `//` コメントのみを書く。
- **鮮度維持**: 仕様変更（敵種別数・アルゴリズム・定数・描画方式等）を行った際は、同一変更内で古いコメントも必ず更新する。

---

## 6. ライフサイクル・描画・GPU リソース安全規約

- **半透明 3D 描画**: `Object3D_Alpha` や半透明パーティクルは `Draw()` ではなく **`DrawTransparent()`** に配置する。
- **GPU リソース解放**:
  - エンジン標準オブジェクトは `DeferredReleaseManager::Enqueue()` を基本とする。
  - スクリプトデストラクタ等で `dxCommon->FlushGPU()` が必要な場合は、必ず **`if (!GameObject::IsBatchGpuFlushed())`** でガードする。
- **ファイルサイズ目安**: 1 実装ファイル（`.cpp`）は **600〜700 行以下** を目安とし、複数責務が混在した場合は単一責任のヘルパー／サブモジュールへ分割する。
