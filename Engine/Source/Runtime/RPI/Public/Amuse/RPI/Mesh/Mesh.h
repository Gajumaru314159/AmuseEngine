//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/Core/Geometry/Bounding.h>
#include <Amuse/Core/Template/Utility/Utility.h>
#include <Amuse/Core/Misc/Blob.h>
#include <Amuse/RHI/VertexLayout.h>
#include <Amuse/RPI/Material/Material.h>
#include <Amuse/RPI/Mesh/MeshPool.h>

namespace Amuse {

	//! @brief メッシュ生成時の描画セクション定義
	//! @ingroup AmuseRPI
	struct MeshSectionDesc {
		s32 material   = 0; //!< マテリアルインデックス
		s32 indexStart = 0; //!< インデックス開始位置
		s32 indexCount = 0; //!< インデックス数
		s32 baseVertex = 0; //!< ベース頂点
	};

	//! @brief CPUアクセス可能なメッシュデータ
	//! @ingroup AmuseRPI
	struct MeshLodSource {
		Vector<Vec3>			positions;		//!< 位置配列
		Vector<Vec3>			normals;		//!< 法線配列
		Vector<Vec3>			binormals;		//!< 従法線配列
		Vector<Vec3>			tangents;		//!< 接線配列
		Vector<Vec2>			uvs;			//!< UV 配列
		Vector<Color>			colors;			//!< 頂点色配列
		Vector<u32>				indices;		//!< インデックス配列
	};

	//! @brief メッシュ内のマテリアル割り当て範囲
	//! @ingroup AmuseRPI
	struct MeshSection {
		s32 material   = 0; //!< マテリアルインデックス
		s32 indexStart = 0; //!< インデックス開始位置
		s32 indexCount = 0; //!< インデックス数
		s32 baseVertex = 0; //!< ベース頂点
	};

	//! @brief 生成済みメッシュの LOD データ
	//! @ingroup AmuseRPI
	struct MeshLod {
		Ref<VertexLayout>		layout;			//!< 頂点レイアウト
		MeshBuffer				vertices;		//!< 頂点バッファ範囲
		MeshBuffer				indices;		//!< インデックスバッファ範囲
		Box						bounds;			//!< バウンズ
		Vector<MeshSection>		sections;		//!< 描画セクション
		UPtr<MeshLodSource>		source;			//!< 元データ	
	};

	//! @brief 描画用メッシュリソース
	//! @ingroup AmuseRPI
	class Mesh : public RefObject {
	public:
		static Ref<Mesh> Load(StringView path);
	public:
		Mesh(struct MeshBuilder&);
		~Mesh();
		const Vector<MeshLod>& getLods()const { return m_lods; }
		const Vector<Ref<Material>>& getMaterials()const { return m_materials; }
	private:
		Vector<MeshLod>			m_lods;
		Vector<Ref<Material>>	m_materials;
		Box						m_bounds;
	};




	//! @brief メッシュLODデータ構築ヘルパー
	//! @ingroup AmuseRPI
	struct MeshLodBuilder {
		// パック済み構築
		Blob					packed;			//!< パッキング済み頂点列
		Ref<VertexLayout>		layout;			//!< 頂点レイアウト

		// 非パック図済み構築
		Vector<Vec3>			positions;		//!< 位置配列
		Vector<Vec3>			normals;		//!< 法線配列
		Vector<Vec3>			binormals;		//!< 従法線配列
		Vector<Vec3>			tangents;		//!< 接線配列
		Vector<Vec2>			uvs;			//!< UV 配列
		Vector<Color>			colors;			//!< 頂点色配列
		
		// 共通設定
		Vector<u32>				indices;		//!< インデックス配列
		Box						bounds;			//!< バウンズ
		Vector<MeshSection>		sections;		//!< 描画セクション
		bool					accessable = false;
	};

	//! @brief メッシュデータ構築ヘルパー
	//! @ingroup AmuseRPI
	struct MeshBuilder {
		String					name;			//!< 名前
		Vector<MeshLodBuilder>	lods;			//!< LOD 定義
		Vector<Ref<Material>>	materials;		//!< マテリアル
		Box						bounds;			//!< バウンズ

		//! @brief Mesh を構築する
		Ref<Mesh> build();
		void clear();

		static Ref<Mesh> CreateBox(const Ref<Material>& material, Vec3 scale);
	};

}
