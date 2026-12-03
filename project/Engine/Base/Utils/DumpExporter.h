#pragma once
#include <Windows.h>
#include <dbghelp.h>

/// <summary>
/// 未処理例外発生時にクラッシュダンプ（.dmp）を書き出す SEH 例外フィルタ関数
/// </summary>
/// <param name="exception">発生した例外情報</param>
/// <returns>例外ハンドラの処理結果（EXCEPTION_EXECUTE_HANDLER）</returns>
LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);
