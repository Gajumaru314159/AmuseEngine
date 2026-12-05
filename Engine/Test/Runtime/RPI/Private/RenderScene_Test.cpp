//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <RPITest.h>
#include <Amuse/RPI/Material/MaterialShader.h>
#include <Amuse/RPI/Mesh/Mesh.h>
#include <Amuse/RPI/Render/RenderScene.h>
#include <Amuse/RPI/Render/RenderView.h>
#include <Amuse/RPI/Render/Pipeline/DefaultRenderPipeline.h>
#include <Amuse/RPI/Render/Feature/MeshRenderFeature.h>

using namespace Amuse;

TYPED_TEST(BindfullRPITest, RenderScene) {

	RenderScene scene;
	RenderView view(scene, "Test");

}

TYPED_TEST(BindfullRPITest, RenderScene2) {
	Logger logger;
	String shaderCode = R"(

	ByteAddressBuffer material:register(t0);
	ByteAddressBuffer global:register(t100);
	ByteAddressBuffer scene:register(t200);
	ByteAddressBuffer view:register(t300);


	struct VSInput {
		float3 position : POSITION;
	};
	struct VSOutput {
		float4 position : SV_POSITION;
	};
    VSOutput VS_Main(VSInput input) {
        VSOutput output;
        output.position = float4(input.position, 1.0);
        return output;
    }
    float4 PS_Main(VSOutput inpput) : SV_TARGET {
        return float4(1.0, 1.0, 1.0, 1.0);
    }
	)";

	MaterialShaderDesc shaderDesc{
		.passes {
			{
				.name = "EarlyZ",
				.vs = Shader::CompileVS(shaderCode)	,
				.layout = {
					InputLayout(Semantic::Position, ElementType::Float, 3)
				},
				.depth = TextureFormat::D32,
			},
			{
				.name = "Opaque",
				.vs = Shader::CompileVS(shaderCode)	,
				.ps = Shader::CompilePS(shaderCode),
				.layout = {
					InputLayout(Semantic::Position, ElementType::Float, 3)
				},
				.colors = { TextureFormat::RGBA8 },
				.depth = TextureFormat::D32,
			},
		}
	};


	Ref<MaterialShader> shader = MaterialShader::Create(shaderDesc);
	Ref<Material> material = Material::Create(shader);

	RenderScene scene;
	RenderView view(scene, "Test");

	scene.setPipeline(0, DefaultRenderPipeline::Create());

	auto feature = scene.findFeature<MeshRenderFeature>();

	MeshBuilder builder {
		.name = "Triangle",
		.lods = {{
			.positions = { Vec3(0,0,0), Vec3(1,0,0), Vec3(0,1,0) },
			.indices = { 0,1,2 },
			.sections = {{ 0, 0, 3, 0 }},
		}},
		.materials = { material },
	};
	Ref<Mesh> mesh = builder.build();

	auto proxy = feature->addMesh(mesh, Matrix::Identity);

	// Loop
	for (s32 i = 0; i < 10; ++i) {
		Graphics::Instance().update();
	}

	feature->removeMesh(proxy);

	for (s32 i = 0; i < 1; ++i) {
		Graphics::Instance().update();
	}

}


TYPED_TEST(BindlessRPITest, RenderScene2) {
	Logger logger;
	String shaderCode = R"(
	struct BufferHandle {
		uint type;
		uint index;
		uint reserved0;
		uint reserved1;
	};

	struct PushConstant {
		BufferHandle ParamHandle;
		BufferHandle Param2Handle;
	};

	#if defined(VULKAN)

	[[vk::push_constant]]
	PushConstant g_pushConstant;

	#elif defined(D3D)

	ConstantBuffer<PushConstant> g_pushConstant: register(b0);

	#endif


	struct VSInput {
		float3 position : POSITION;
	};
	struct VSOutput {
		float4 position : SV_POSITION;
	};
    VSOutput VS_Main(VSInput input) {
        VSOutput output;
        output.position = float4(input.position, 1.0);
        return output;
    }
    float4 PS_Main(VSOutput inpput) : SV_TARGET {
        return float4(1.0, 1.0, 1.0, 1.0);
    }
	)";

	// ウィンドウ生成
	auto window = Window::Create(WindowDesc{ .title = "MaterialBlock Bindfull", .show = true });

	MaterialShaderDesc shaderDesc{
		.passes {
			{
				.name = "EarlyZ",
				.vs = Shader::CompileVS(shaderCode)	,
				.layout = {
					InputLayout(Semantic::Position, ElementType::Float, 3)
				},
				.depth = TextureFormat::D32,
			},
			{
				.name = "Opaque",
				.vs = Shader::CompileVS(shaderCode)	,
				.ps = Shader::CompilePS(shaderCode),
				.layout = {
					InputLayout(Semantic::Position, ElementType::Float, 3)
				},
				.colors = { TextureFormat::RGBA8 },
				.depth = TextureFormat::D32,
			},
		}
	};


	Ref<MaterialShader> shader = MaterialShader::Create(shaderDesc);
	Ref<Material> material = Material::Create(shader);

	RenderScene scene;
	RenderView view(scene, "Test");
	view.get<OutputViewData>().swapchain = SwapChain::Create({ .name = "MainDisplay", .window = window });


	auto feature = scene.findFeature<MeshRenderFeature>();

	auto mesh = MeshBuilder::CreateBox(material, Vec3(1.0f));

	auto proxy = feature->addMesh(mesh, Matrix::Identity);

	// Loop
	for (s32 i = 0; i < 10; ++i) {
		Graphics::Instance().update();
	}

	feature->removeMesh(proxy);

	for (s32 i = 0; i < 1; ++i) {
		Graphics::Instance().update();
	}

}
