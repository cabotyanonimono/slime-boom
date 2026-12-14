#pragma once
// プロジェクト共通マクロ。
// 使うファイルで #include "SlimeBoom/Utils/macros.h" すること（強制インクルードはしていない）。
// include し忘れると #ifdef SB_xxx が黙って偽になるので注意。
// 変更すると include しているファイルだけが再コンパイルされる。
//   ・名前は必ず SB_ で始める
//   ・重いヘッダー（windows.h など）はここで include しないこと。
// 現在の利用箇所: main.cpp

#ifndef SB_EDIT
#define SB_EDIT
#endif
