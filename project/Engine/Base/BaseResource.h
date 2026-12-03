#pragma once

class Zuizui;
class Input;
class CameraManager;
class LightManager;
class TextureManager;
class ModelManager;

/// <summary>
/// エンジン本体（Zuizui）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class EngineResource {
public:
    /// <summary>
    /// 共有する Zuizui エンジン参照を登録します。
    /// </summary>
    static void SetEngine(Zuizui* engine) { sEngine = engine; }

    /// <summary>
    /// 登録済みの Zuizui エンジン参照を取得します。
    /// </summary>
    static Zuizui* GetEngine();
protected:
    static Zuizui* sEngine;
};

/// <summary>
/// 入力システム（Input）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class InputResource {
public:
    /// <summary>
    /// 共有する Input 参照を登録します。
    /// </summary>
    static void SetInput(Input* input) { sInput = input; }

    /// <summary>
    /// 登録済みの Input 参照を取得します。
    /// </summary>
    static Input* GetInput();
protected:
    static Input* sInput;
};

/// <summary>
/// テクスチャマネージャ（TextureManager）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class TextureResource {
public:
    /// <summary>
    /// 共有する TextureManager 参照を登録します。
    /// </summary>
    static void SetTextureManager(TextureManager* texMgr) { sTexMgr = texMgr; }

    /// <summary>
    /// 登録済みの TextureManager 参照を取得します。
    /// </summary>
    static TextureManager* GetTextureManager();
protected:
    static TextureManager* sTexMgr;
};

/// <summary>
/// カメラマネージャ（CameraManager）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class CameraResource {
public:
    /// <summary>
    /// 共有する CameraManager 参照を登録します。
    /// </summary>
    static void SetCameraManager(CameraManager* cameraMgr) { sCameraMgr = cameraMgr; }

    /// <summary>
    /// 登録済みの CameraManager 参照を取得します。
    /// </summary>
    static CameraManager* GetCameraManager();
protected:
    static CameraManager* sCameraMgr;
};

/// <summary>
/// ライトマネージャ（LightManager）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class LightResource {
public:
    /// <summary>
    /// 共有する LightManager 参照を登録します。
    /// </summary>
    static void SetLightManager(LightManager* lightMgr) { sLightMgr = lightMgr; }

    /// <summary>
    /// 登録済みの LightManager 参照を取得します。
    /// </summary>
    static LightManager* GetLightManager();
protected:
    static LightManager* sLightMgr;
};

/// <summary>
/// モデルマネージャ（ModelManager）への静的参照を保持・提供するリソース基底クラス
/// </summary>
class ModelResource {
public:
    /// <summary>
    /// 共有する ModelManager 参照を登録します。
    /// </summary>
    static void SetModelManager(ModelManager* modelMgr) { sModelMgr = modelMgr; }

    /// <summary>
    /// 登録済みの ModelManager 参照を取得します。
    /// </summary>
    static ModelManager* GetModelManager();
protected:
    static ModelManager* sModelMgr;
};

/// <summary>
/// 2D 描画オブジェクト用リソース基底（エンジン・テクスチャ・カメラ）
/// </summary>
class Base2D : public EngineResource, public TextureResource, public CameraResource {};

/// <summary>
/// 3D 描画オブジェクト用リソース基底（エンジン・テクスチャ・カメラ・ライト）
/// </summary>
class Base3D : public EngineResource, public TextureResource, public CameraResource, public LightResource {};

/// <summary>
/// モデル描画オブジェクト用リソース基底（モデルマネージャ参照）
/// </summary>
class BaseModel : public ModelResource {};
