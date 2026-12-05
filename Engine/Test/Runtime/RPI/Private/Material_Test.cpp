//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <RPITest.h>
#include <Amuse/RPI/Material/Material.h>
#include <Amuse/RPI/Material/MaterialShader.h>
#include <Amuse/RPI/Render/Feature/MaterialRenderFeature.h>
#include <Amuse/RPI/Render/Pipeline/DefaultRenderPipeline.h>

TYPED_TEST(BindlessRPITest, MaterialCreate) {

	Vector<Vec3> verticesSource { {0,0,0},{1,0,0},{0,1,0} };
	u16 indicesSource[]{ 0,1,2 };
	Ref<Buffer> vertices = Buffer::CreateVertex("", verticesSource);
	Ref<Buffer> indices = Buffer::CreateIndex("", indicesSource);

	String code = R"(
struct VsIn {
  float4 pos	:POSITION;
};
struct PsIn {
  float4 pos	:SV_POSITION;
};
struct PsOut {
  float4 color	:SV_TARGET0;
};
// エントリ
PsIn VS_Main(VsIn i) {
    PsIn o;
    o.pos = i.pos;
    return o;
}
PsOut PS_Main(PsIn i){	
    PsOut o;
    o.color = float4(1,1,1,1);
    return o;
}
	)";

	// Shaderのリフレクションがあれば自動生成できるが常に使えるとは限らないため手動で設定する
	Vector<InputLayout> layout{
		InputLayout(Semantic::Position	,ElementType::Float,3),
	};

	MaterialShaderDesc desc{
		.textures {
			"BaseColor",
			"Normal",
		},
		.scalars {
			"Speed",
			"Power",
		},
		.passes {
			{
				.name = "Masked",
				.vs = Shader::CompileVS(code),
				.layout = layout,
				.depth { TextureFormat::D32 },
			},
			{
				.name = "Opaque",
				.vs = Shader::CompileVS(code),
				.ps = Shader::CompilePS(code),
				.layout = layout,
				.colors { TextureFormat::RGBA8 },
				.depth { TextureFormat::D32 },
			},
		}
	};

	Ref<MaterialShader> shader = MaterialShader::Create(desc);
	Ref<Material> material0 = Material::Create(shader);
	Ref<Material> material1 = Material::Create(desc);

	material0->setScalar("Speed", 1.0f);
	material0->setVector("BaseColor", Color(1.0f, 0.0f, 0.0f, 1.0f));


	// ここから下は定型コードなので改善の余地がある
	RenderScene scene;
	scene.setPipeline(0, DefaultRenderPipeline::Create());
	RenderView view(scene, "Main");



	Ref<VertexLayout> vlayout = VertexLayout::Create(
		VertexLayoutDesc{
			.attributes {
				VertexAttribute(Semantic::Position,0,ElementType::Float,3)
			},
			.vertexStride = sizeof(Vec3)
		}
	);
	EXPECT_TRUE(vlayout != nullptr);

	{

		if (auto feature = scene.findFeature<MaterialRenderFeature>()) {

			MaterialDrawPacket packet[1] = { {
				.material = material0,
				.layout = vlayout,
				.vertices = vertices,
				.indices = indices,
				.args = {
					.startVertex = 0,
					.startIndex = 0,
					.indexCount = 3,
					.startInstance = 0,
					.instanceCount = 1,
				},
			} };

			feature->addDrawPackets(&view, packet);

		}
		


	}


}

