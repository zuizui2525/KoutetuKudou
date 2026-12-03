#pragma once

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif

#include <dinput.h>
#include <wrl.h>
#include <Windows.h>

/// <summary>
/// DirectInput 8 によるキーボードおよびマウスのトリガー／長押し／リリース・移動量を管理する入力クラス
/// </summary>
class Input {
public:
    Input();
    ~Input();

    /// <summary>
    /// DirectInput デバイス（キーボードおよびマウス）を初期化します。
    /// </summary>
    void Initialize();

    /// <summary>
    /// 毎フレームのキーボード・マウス入力状態を取得し、前フレーム履歴を更新します。
    /// </summary>
    void Update();

    /// <summary>
    /// 指定キー（DIK_*）が今フレームで押された瞬間（トリガー）であるかを取得します。
    /// </summary>
    bool Trigger(BYTE key) const;

    /// <summary>
    /// 指定キー（DIK_*）が現在押下中であるかを取得します。
    /// </summary>
    bool Press(BYTE key) const;

    /// <summary>
    /// 指定キー（DIK_*）が今フレームで離された瞬間（リリース）であるかを取得します。
    /// </summary>
    bool Release(BYTE key) const;

    /// <summary>
    /// 指定マウスボタン（0: 左 / 1: 右 / 2: 中）が今フレームで押された瞬間であるかを取得します。
    /// </summary>
    bool MouseTrigger(int button) const;

    /// <summary>
    /// 指定マウスボタン（0: 左 / 1: 右 / 2: 中）が現在押下中であるかを取得します。
    /// </summary>
    bool MousePress(int button) const;

    /// <summary>
    /// 指定マウスボタン（0: 左 / 1: 右 / 2: 中）が今フレームで離された瞬間であるかを取得します。
    /// </summary>
    bool MouseRelease(int button) const;

    /// <summary>
    /// 前フレームからのマウスX軸相対移動量を取得します。
    /// </summary>
    float GetMouseDeltaX() const { return static_cast<float>(mouseState_.lX); }

    /// <summary>
    /// 前フレームからのマウスY軸相対移動量を取得します。
    /// </summary>
    float GetMouseDeltaY() const { return static_cast<float>(mouseState_.lY); }

    /// <summary>
    /// 前フレームからのマウスホイール回転量を取得します。
    /// </summary>
    float GetMouseWheel() const { return static_cast<float>(mouseState_.lZ); }

private:
    Microsoft::WRL::ComPtr<IDirectInput8> directInput_;
    Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_;
    Microsoft::WRL::ComPtr<IDirectInputDevice8> mouse_;

    BYTE key_[256]{};     // 現在のキー状態
    BYTE preKey_[256]{};  // 1フレーム前のキー状態

    DIMOUSESTATE2 mouseState_{};     // 現在のマウス状態
    DIMOUSESTATE2 preMouseState_{};  // 1フレーム前のマウス状態
};
