//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <Amuse/RPI/FrameGraph/FG.h>
#include <Amuse/RPI/Material/Material.h>
#include <Amuse/RPI/Material/MaterialSystem.h>
#include <Amuse/RPI/Mesh/Mesh.h>
#include <Amuse/RPI/Render/Pass/DeferredPass.h>
#include <Amuse/RPI/Render/RenderView.h>
#include <Amuse/RHI/CommandList.h>
#include <Amuse/RHI/RenderTexture.h>
#include <Amuse/RHI/Shader.h>
namespace Amuse {


	DeferredPass::DeferredPass() {

		MeshBuilder builder {
			.name = "FullScreen",
			.lods = {{
				.positions = {
					Vec3(-1,1,0),
					Vec3(1,1,0),
					Vec3(-1,-1,0),
					Vec3(1,-1,0),
				},
				.uvs = {
					Vec2(0,0),
					Vec2(1,0),
					Vec2(0,1),
					Vec2(1,1),
				},
				.indices = {
					0,1,2,
					1,3,2
				},
				.sections = {{ 0, 0, 6, 0 }},
			}},
		};
		m_mesh = builder.build();

	}

	DeferredPass::Output DeferredPass::render(FG& fg, RenderView& view, const Input& input)const {
		auto& data = view.get<DeferredData>();
		if (!data.material) {
			data.material = [&] {
				
				auto code = File::ReadAllText("../Shaders/DeferredLight.hlsl");
				AMUSE_ASSERT(code, "ファイル読み込み失敗");

				MaterialShaderDesc desc{
					.name = "DeferredLight",
					.textures { "Main" ,"Normal","Params", "Depth" },
					.integers { "GBuffer" },
					.passes {
						{
							.name = "PostProcess",
							.vs = Shader::CompileVS(code.value()),
							.ps = Shader::CompilePS(code.value()),
							.layout = {
								{Semantic::Position,ElementType::Float,4},
							},
							.colors = { TextureFormat::RGBA8 },
						}
					}
				};

				return Material::Create(desc);
			}();
		}

		return fg.addPass<Output>(
			"DeferredPass",
			[&](FGBuilder& builder, Output& output) {
				output.albedo = builder.read(input.albedo);
				output.normal = builder.read(input.normal);
				output.params = builder.read(input.params);
				output.depth = builder.read(input.depth);

				RenderTextureDesc desc = fg.getTextureDesc(input.albedo);
				{
					desc.name = "Color";
					desc.format = TextureFormat::RGBA8;
					desc.clear.color = Color::Black;
					output.color = builder.write(builder.create(desc));
				}
			},
			[&](const Output& output, FGResources& resources, Ref<CommandList>& cmdList) {

				cmdList->pushMarker("Deferred Lighting");

				auto albedo = resources.getTexture(output.albedo);
				auto normal = resources.getTexture(output.normal);
				auto params = resources.getTexture(output.params);
				auto depth = resources.getTexture(output.depth);
				data.material->setTexture("Main", albedo);
				data.material->setTexture("Normal", normal);
				data.material->setTexture("Params", params);
				data.material->setTexture("Depth", depth);

				BeginPassParam param;
				param.colors.emplace_back(resources.getTexture(output.color), RenderPassBeforeAccessType::Clear, RenderPassAfterAccessType::Preserve);

				cmdList->beginRenderPass(param);

				// NOTE: Mesh以外でも描画したい...
				MaterialBlockSet blocks(view);
				data.material->record(cmdList, blocks, m_mesh, 0, "PostProcess");

				cmdList->endRenderPass();

				cmdList->popMarker();

			}
		);

	}

}
