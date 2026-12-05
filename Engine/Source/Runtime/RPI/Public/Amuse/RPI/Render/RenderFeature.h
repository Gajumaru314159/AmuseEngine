//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/RPI/Forward.h>

namespace Amuse {

	//! @brief      描画機能
	//! @details    O3DEでいうところのFeatureProcessor。
	//!				初期状態は非アクティブです。
	//! @ref 		RenderFeature
	//! @ingroup AmuseRPI
	class RenderFeature {
	public:
		//! @brief 更新コンテキスト
		struct UpdateContext {
			RenderScene* scene; //!< 描画シーン
			Span<RenderView*> views; //!< 描画ビュー
		};
	public:

		//! @brief RTTI 情報を宣言する
		AMUSE_RTTI();

		//! @brief デストラクタ
		virtual ~RenderFeature(){}

		//! @brief      更新	
		//! @details	ゲームスレッドから実行されます。ゲームスレッド用のデータからレンダースレッドに向けたコピーを生成します。
		virtual void update(UpdateContext& context) {}

	};

}
