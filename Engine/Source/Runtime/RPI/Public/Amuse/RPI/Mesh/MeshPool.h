//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/Core/Allocator/Utility/SpanAllocator.h>
#include <Amuse/Core/Misc/BlobView.h>
#include <Amuse/RHI/Buffer.h>

namespace Amuse {

	//! @brief メッシュプール内の割り当て範囲
	//! @ingroup AmuseRPI
	struct MeshBuffer
	{
		s32 start = 0; //!< バッファ内の開始バイト
		s32 size = 0; //!< バッファ内のサイズ
	};

	//! @brief メッシュ用共有 GPU バッファのアロケータ
	//! @ingroup AmuseRPI
	class MeshBufferAllocator
	{
	public:
		//! @brief バッファ定義を指定して生成する
		explicit MeshBufferAllocator(const BufferDesc& desc);

		//! @brief データを格納する範囲を割り当てる
		MeshBuffer allocate(BlobView data);

		//! @brief 割り当て済み範囲を解放する
		void deallocate(MeshBuffer& allocation);

		//! @brief 共有 GPU バッファを取得する
		const Ref<Buffer>& getBuffer() const { return m_buffer; }

	private:
		SpanAllocator m_allocator;
		Blob m_data;
		Ref<Buffer> m_buffer;
		BufferDesc m_desc;
	};

	//! @brief メッシュ用共有 GPU バッファプール
	//! @ingroup AmuseRPI
	class MeshPool
	{
	public:
		//! @brief シングルトンインスタンスを取得する
		//! @details インスタンスが生成されていない場合は nullptr を返す。
		static MeshPool* Get() noexcept;

		//! @brief シングルトンインスタンスを取得する
		//! @details インスタンスが生成済みである必要がある。
		static MeshPool& Instance() noexcept;

		//! @brief コンストラクタ
		MeshPool();

		//! @brief デストラクタ
		~MeshPool();

	public:
		MeshBufferAllocator vertices; //!< 共有頂点バッファ
		MeshBufferAllocator indices; //!< 共有インデックスバッファ

	private:
		static MeshPool* s_instance;
	};

}
