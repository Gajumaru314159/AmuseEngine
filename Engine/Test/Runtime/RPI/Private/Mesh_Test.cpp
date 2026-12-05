//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <RPITest.h>
#include <Amuse/RPI/Mesh/Mesh.h>

using namespace Amuse;

TYPED_TEST(BindfullRPITest, MeshCreate) {

	MeshBuilder builder{ .name = "TestMesh" };
	for (s32 i = 0; i < 3; ++i) {
		auto& lod = builder.lods.emplace_back();
		lod.positions = { Vec3(0,0,0), Vec3(1,0,0), Vec3(0,1,0) };
		lod.indices = { 0,1,2 };
		lod.sections = { { 0, 0, 3, 0 } };
	}

	Ref<Mesh> mesh = builder.build();

	EXPECT_EQ(mesh->getLods().size(), 3);
	EXPECT_EQ(mesh->getMaterials().size(), 0);

	for (s32 i = 0; i < 3; ++i) {
		auto& lod = mesh->getLods().at(i);
		EXPECT_TRUE(lod.layout != nullptr);
		EXPECT_GT(lod.vertices.size, 0);
		EXPECT_GT(lod.indices.size, 0);
		EXPECT_EQ(lod.sections.size(), 1);
		EXPECT_EQ(lod.sections[0].material, 0);
	}

}


TYPED_TEST(BindfullRPITest, MeshCreateDirect) {

	struct Vertex {
		Vec2 position;
	};
	Vertex vertices[] = { {},{},{} };

	VertexLayoutDesc desc{
		.attributes {
			VertexAttribute(Semantic::Position,0,ElementType::Float,2)
		}
	};

	Ref<Material> material;

	MeshBuilder builder{
		.name = "TestMesh",
		.lods {
			{
				.packed = Blob(vertices,sizeof(Vertex) * std::size(vertices)),
				.layout = VertexLayout::Create(desc),
				.indices = { 0,1,2 },
				.sections = { { 0, 0, 3, 0 } },
			}
		},
		.materials {
			material,
		}
	};

	[[maybe_unused]] Ref<Mesh> mesh = builder.build();
}



TYPED_TEST(BindfullRPITest, MeshCreateByInitializerList) {

	Ref<Material> material;

	MeshBuilder builder{
		.name = "TestMesh",
		.lods {
			{
				.positions = { Vec3(0,0,0), Vec3(1,0,0), Vec3(0,1,0) },
				.normals = { Vec3(0,0,1), Vec3(0,0,1), Vec3(0,0,1) },
				.uvs = { Vec2(0,0), Vec2(1,0), Vec2(0,1) },
				.colors = { Color(1,0,0,1), Color(0,1,0,1), Color(0,0,1,1) },
				.indices = { 0,1,2 },
				.sections = { { 0, 0, 3, 0 } },
			},
			{
				.positions = { Vec3(0,0,0), Vec3(1,0,0), Vec3(0,1,0) },
				.normals = { Vec3(0,0,1), Vec3(0,0,1), Vec3(0,0,1) },
				.uvs = { Vec2(0,0), Vec2(1,0), Vec2(0,1) },
				.colors = { Color(1,0,0,1), Color(0,1,0,1), Color(0,0,1,1) },
				.indices = { 0,1,2 },
				.sections = { { 1, 0, 3, 0 } },
			},
			{
				.positions = { Vec3(0,0,0), Vec3(1,0,0), Vec3(0,1,0) },
				.normals = { Vec3(0,0,1), Vec3(0,0,1), Vec3(0,0,1) },
				.uvs = { Vec2(0,0), Vec2(1,0), Vec2(0,1) },
				.colors = { Color(1,0,0,1), Color(0,1,0,1), Color(0,0,1,1) },
				.indices = { 0,1,2 },
				.sections = { { 2, 0, 3, 0 } },
			},
		},
		.materials {
			material,
			material,
			material,
		}
	};

	[[maybe_unused]]Ref<Mesh> mesh = builder.build();
}
