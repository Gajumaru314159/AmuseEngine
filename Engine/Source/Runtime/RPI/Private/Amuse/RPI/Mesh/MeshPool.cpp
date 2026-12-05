//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <Amuse/RPI/Mesh/MeshPool.h>

namespace Amuse {

	MeshPool* MeshPool::s_instance = nullptr;

	MeshBufferAllocator::MeshBufferAllocator(const BufferDesc& desc)
		: m_desc(desc)
	{
		m_data.resize(static_cast<size_t>(desc.size));
	}

	//! @brief データを格納する範囲を割り当てる
	MeshBuffer MeshBufferAllocator::allocate(BlobView data)
	{
		if (data.empty()) {
			return {};
		}

		MeshBuffer result{
			.start = m_allocator.allocate(static_cast<s32>(data.size())),
			.size = static_cast<s32>(data.size()),
		};
		const size_t requiredSize = static_cast<size_t>(result.start + result.size);

		if (!m_buffer) {
			if (m_data.size() < requiredSize) {
				m_data.resize(requiredSize);
				m_desc.size = requiredSize;
			}
			std::memcpy(m_data.data() + result.start, data.data(), data.size());
			m_buffer = Buffer::Create(m_desc, BlobView(m_data));
		} else if (m_data.size() < requiredSize) {
			size_t newSize = std::max<size_t>(m_data.size(), 1);
			while (newSize < requiredSize) {
				newSize *= 2;
			}
			m_data.resize(newSize);
			m_desc.size = newSize;
			std::memcpy(m_data.data() + result.start, data.data(), data.size());
			m_buffer = Buffer::Create(m_desc, BlobView(m_data));
		} else {
			std::memcpy(m_data.data() + result.start, data.data(), data.size());
			m_buffer->update(
				[this](void* destination) {
					std::memcpy(destination, m_data.data(), m_data.size());
				}
			);
		}

		return result;
	}

	//! @brief 割り当て済み範囲を解放する
	void MeshBufferAllocator::deallocate(MeshBuffer& allocation)
	{
		if (allocation.size != 0) {
			m_allocator.free(allocation.start, allocation.size);
			allocation = {};
			if (m_allocator.allocatedSize() == 0) {
				m_allocator.reset();
				m_buffer = nullptr;
			}
		}
	}

	//! @brief シングルトンインスタンスを取得する
	MeshPool* MeshPool::Get() noexcept
	{
		return s_instance;
	}

	//! @brief シングルトンインスタンスを取得する
	MeshPool& MeshPool::Instance() noexcept
	{
		assert(s_instance);
		return *s_instance;
	}

	//! @brief コンストラクタ
	MeshPool::MeshPool()
		: vertices(BufferDesc::Vertex<byte>(1024 * 1024))
		, indices(BufferDesc::Index<u16>(1024 * 1024))
	{
		assert(s_instance == nullptr);
		s_instance = this;
	}

	//! @brief デストラクタ
	MeshPool::~MeshPool()
	{
		assert(s_instance == this);
		s_instance = nullptr;
	}

}
