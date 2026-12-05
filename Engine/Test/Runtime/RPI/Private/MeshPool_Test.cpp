//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <RPITest.h>
#include <Amuse/RPI/Mesh/MeshPool.h>

using namespace Amuse;

TEST(MeshPoolTest, Lifetime)
{
	EXPECT_EQ(MeshPool::Get(), nullptr);

	{
		MeshPool pool;
		EXPECT_EQ(MeshPool::Get(), &pool);
		EXPECT_EQ(&MeshPool::Instance(), &pool);
	}

	EXPECT_EQ(MeshPool::Get(), nullptr);
}
