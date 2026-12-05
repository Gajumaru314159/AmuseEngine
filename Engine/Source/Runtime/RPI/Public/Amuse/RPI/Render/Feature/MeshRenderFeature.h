//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/RPI/Render/RenderFeature.h>
#include <Amuse/RPI/Render/RenderView.h>
#include <Amuse/Core/Allocator/Utility/SpanAllocator.h>
#include "MaterialRenderFeature.h"
#include "Amuse/Core/Geometry/Bounding.h"
#include "Amuse/RPI/Material/Material.h"
#include "Amuse/RPI/Mesh/Mesh.h"
#include "Amuse/RHI/Buffer.h"
#include "Amuse/RHI/CommandList.h"

namespace Amuse
{

	template <class T>
	//! @brief CPU 側の疎配列領域を GPU バッファへアップロードするバッファ
	//! @ingroup AmuseRPI
	class SparseUploadBuffer
	{
	public:
		//! @brief SparseUploadBuffer の割り当て範囲
		class Handle
		{
		public:
			//! @brief 割り当て範囲を Span として取得する
			Span<T> view()
			{
				return {m_cpu.begin() + m_start, m_cpu.begin() + m_start + m_count};
			}
			//! @brief 要素へアクセスする
			T &operator[](size_t index)
			{
				return m_cpu[index];
			}
			//! @brief 要素へアクセスする
			const T &operator[](size_t index) const
			{
				return m_cpu[index];
			}

		private:
			Vector<T> &m_cpu;
			s32 m_start;
			s32 m_count;
		};

	public:
		//! @brief 指定要素数の領域を確保する
		Handle alloc(s32 size)
		{
			Handle handle{m_cpu, m_allocator.alloc(size), size};
			if (m_cpu.size() < m_allocator.maxSize())
				m_cpu.resize(m_allocator.maxSize());
			return handle;
		}
		//! @brief 確保済み領域を解放する
		void free(Handle &handle)
		{
			m_allocator.free(handle.m_start, handle.m_count);
			handle.m_start = 0;
			handle.m_count = 0;
		}
		//! @brief GPU バッファ容量を CPU 側容量に合わせる
		void reserve()
		{
			m_cpu.resize(m_allocator.maxSize());
			if (!m_gpu || m_gpu->getDesc().size < m_cpu.size() * sizeof(T))
			{
				m_gpu = Buffer::Create(BufferDesc::Structured<T>(m_cpu.size()));
			}
		}

	private:
		Vector<T> m_cpu;
		Ref<Buffer> m_gpu;
		SpanAllocator m_allocator;
	};

	//! @brief 同一描画単位を識別するキー
	//! @ingroup AmuseRPI
	struct MeshUnitKey
	{
		Ref<Mesh> mesh;							 //!< メッシュ
		Vector<Ref<Material>> overrideMaterials; //!< 上書きマテリアル

		//! @brief キーの等価性を判定する
		bool operator==(const MeshUnitKey &rhs) const
		{
			if (mesh != rhs.mesh)
				return false;
			return overrideMaterials == rhs.overrideMaterials;
		}
	};
	//! @brief MeshUnitKey 用ハッシュ
	//! @ingroup AmuseRPI
	struct MeshUnitKeyHasher
	{
		//! @brief MeshUnitKey のハッシュ値を計算する
		size_t operator()(const MeshUnitKey &key) const
		{
			size_t hash = Hash::Combine(reinterpret_cast<size_t>(key.mesh.get()));
			for (const auto &material : key.overrideMaterials)
			{
				Hash::Append(hash, reinterpret_cast<size_t>(material.get()));
			}
			return hash;
		}
	};

	//! @brief シーン内に配置されたメッシュインスタンス
	//! @ingroup AmuseRPI
	struct MeshProxy
	{
		MeshUnitKey key; //!< 描画単位キー
		s32 gindex;		 //!< グローバルインデックス
		s32 uindex;		 //!< ユニット内インデックス
	};

	//! @brief      マテリアル描画機能
	//! @ingroup AmuseRPI
	class MeshRenderFeature : public RenderFeature
	{
	public:
		//! @brief メッシュ更新コマンド種別
		//! @ingroup AmuseRPI
		enum class MeshCommandType
		{
			Add,
			Remove,
			Update
		};
		//! @brief メッシュ更新コマンド
		//! @ingroup AmuseRPI
		struct MeshCommand
		{
			MeshCommandType type;	 //!< コマンド種別
			MeshProxy *proxy;		 //!< 対象プロキシ
			Matrix matrix;			 //!< ワールド行列
			Vector<Matrix> matrices; //!< ワールド行列
			Bounds bounds;			 //!< 境界ボックス
		};

	public:
		//! @brief RTTI 情報を宣言する
		AMUSE_RTTI2;

		//! @brief シーン用メッシュ描画機能を生成する
		explicit MeshRenderFeature(RenderScene &scene)
		{
		}

		//! @brief メッシュコマンドを処理して描画パケットを構築する
		void update(UpdateContext &context);

		//! @brief メッシュインスタンスを追加する
		MeshProxy *addMesh(const Ref<Mesh> &mesh, const Matrix &matrix)
		{
			auto proxy = new MeshProxy();
			proxy->key.mesh = mesh;

			auto &command = m_commands.emplace_back();
			command.type = MeshCommandType::Add;
			command.proxy = proxy;
			command.matrix = matrix;

			return proxy;
		}
		//! @brief メッシュインスタンスの変換を更新する
		void updateTransform(MeshProxy *proxy, const Matrix &matrix)
		{
			auto &command = m_commands.emplace_back();
			command.type = MeshCommandType::Update;
			command.proxy = proxy;
			command.matrix = matrix;
		}
		void removeMesh(MeshProxy *proxy)
		{
			auto &command = m_commands.emplace_back();
			command.type = MeshCommandType::Remove;
			command.proxy = proxy;
		}

	private:
		void processCommands(UpdateContext &context);
		void buildPackets(UpdateContext &context);

	private:
		//! @ingroup AmuseRPI
		struct MeshUnit
		{
			Vector<MeshProxy *> proxies; //!< 所属プロキシ
		};
		//! @brief RenderView ごとのメッシュ描画データ
		struct MeshViewData
		{
			//! @brief CPU 側メッシュ描画データ
			//! @ingroup AmuseRPI
			struct CPUData
			{
				//! @brief メッシュ単位の CPU 描画データ
				struct Unit
				{
					//! @brief LOD ごとのインスタンス範囲
					struct LOD
					{
						Vector<s32> instances; //!< インスタンスインデックス
						s32 instanceStart;	   //!< インスタンス開始位置
						s32 instanceCount;	   //!< インスタンス数
					};
					Vector<LOD> lods; //!< LOD 一覧
				};
				HashMap<MeshUnitKey, Unit, MeshUnitKeyHasher> units; //!< メッシュ単位データ
				Vector<bool> culls;									 //!< カリング結果
				Vector<s8> lods;									 //!< 選択 LOD
				Vector<s32> instances;								 //!< インスタンス一覧
				Vector<MaterialDrawPacket> packets;					 //!< 描画パケット
			} cpu;

			//! @brief GPU 側メッシュ描画データ
			//! @ingroup AmuseRPI
			struct GPUData
			{
				Ref<Buffer> instances; //!< インスタンスバッファ

				//! @brief CPU 側データを GPU バッファへ反映する
				void update(const CPUData &cpu);
			} gpu;
		};

	private:
		Vector<MeshCommand> m_commands;

		// パック済み配列
		Vector<MeshProxy*> m_proxies;
		Vector<Matrix> m_matrices;
		Vector<Bounds> m_bounds;

		Ref<Buffer> m_matrixBuffer;

		SparseUploadBuffer<u32> m_instances;

		HashMap<MeshUnitKey, MeshUnit, MeshUnitKeyHasher> m_units;
	};

}
