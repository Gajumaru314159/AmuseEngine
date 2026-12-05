//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <Amuse/RPI/Mesh/Mesh.h>
#include <Amuse/RPI/Material/Material.h>
#include <Amuse/RHI/Texture.h>
#include <Amuse/RHI/Buffer.h>

#include <Amuse/RPI/Mesh/MeshImport.h>
#include <ufbx.h>
#include <memory>


namespace Amuse {

	//! @brief ufbxで最初の描画可能なメッシュとマテリアルを読み込む
	Ref<Mesh> Mesh::Load(StringView path) {
		ufbx_load_opts opts{};
		opts.load_external_files = true;
		opts.ignore_missing_external_files = true;
		ufbx_error error{};
		std::unique_ptr<ufbx_scene, decltype(&ufbx_free_scene)> scene(
			ufbx_load_file_len(path.data(), path.size(), &opts, &error), &ufbx_free_scene);
		if (!scene) {
			char message[1024]{};
			ufbx_format_error(message, sizeof(message), &error);
			LOG_ERROR("Failed to load {}: {}", path, message);
			return nullptr;
		}
		const ufbx_mesh* mesh = nullptr;
		for (auto candidate : scene->meshes) {
			if (candidate->num_triangles > 0) {
				mesh = candidate;
				break;
			}
		}
		if (!mesh) {
			LOG_WARNING("No triangle mesh found in {}", path);
			return nullptr;
		}

		String directory = Path::Parent(path);
		Map<String, Ref<Texture>, std::less<>> textures;
		Vector<Ref<Material>> materials;

		// ファイルテクスチャを解決し、同じ画像の重複読み込みを避ける
		auto loadTexture = [&](const ufbx_texture* texture) -> Ref<Texture> {
			if (!texture) return nullptr;
			for (auto file : texture->file_textures) {
				for (auto filename : { file->filename, file->relative_filename, file->absolute_filename }) {
					if (filename.length == 0) continue;
					String fullPath(filename.data, filename.length);
					if (!File::Exists(fullPath) && Path::IsRelative(fullPath)) {
						fullPath = Path::Combine(directory, fullPath);
					}
					if (!File::Exists(fullPath)) continue;
					if (auto it = textures.find(fullPath); it != textures.end()) return it->second;
					if (auto loaded = Texture::Load(fullPath)) {
						textures[fullPath] = loaded;
						return loaded;
					}
				}
			}
			return nullptr;
		};

		// マテリアル未指定のファイルにも既定のマテリアルを用意する
		for (size_t i = 0; i < std::max(size_t(1), scene->materials.count); ++i) {
			const ufbx_material* m = scene->materials.count ? scene->materials[i] : nullptr;
			MaterialShaderDesc desc;
			desc.name = path;
			desc.textures = { "Main", "Normal", "Params" };
			desc.matrices = { "Matrix" };
			desc.vectors = { "Color" };
			{
				auto code = File::ReadAllText("Assets/Shader/GraphicTest.hlsl");
				AMUSE_ASSERT(code, "ファイル読み込み失敗");
				auto& shaders = desc.passes.emplace_back();
				shaders.name = "Opaque";
				shaders.depthStencil.depth.enable = true;
				shaders.depthStencil.depth.func = ComparisonFunc::GreaterEqual;
				shaders.colors = { TextureFormat::RGBA8, TextureFormat::RGBA8, TextureFormat::RGBA8 };
				shaders.depth = TextureFormat::D32;
				shaders.vs = Shader::CompileVS(code.value());
				shaders.ps = Shader::CompilePS(code.value());
				shaders.layout = {
					{Semantic::Position, ElementType::Float, 4},
					{Semantic::Normal, ElementType::Float, 3},
					{Semantic::Tangent, ElementType::Float, 3},
					{Semantic::TexCoord, ElementType::Float, 2},
				};
			}
			{
				auto code = File::ReadAllText("Assets/Shader/EarlyZ.hlsl");
				AMUSE_ASSERT(code, "ファイル読み込み失敗");
				auto& shaders = desc.passes.emplace_back();
				shaders.name = "EarlyZ";
				shaders.depthStencil.depth.enable = true;
				shaders.depth = TextureFormat::D32;
				shaders.vs = Shader::CompileVS(code.value());
				shaders.ps = Shader::CompilePS(code.value());
				shaders.layout = { {Semantic::Position, ElementType::Float, 4} };
			}
			auto material = Material::Create(desc);
			material->setMatrix("Matrix", Matrix::Identity);

			Ref<Texture> mainTexture;
			Ref<Texture> normalTexture;
			Color color = Color::White;
			if (m) {
				mainTexture = loadTexture(m->pbr.base_color.texture);
				if (!mainTexture) mainTexture = loadTexture(m->fbx.diffuse_color.texture);
				if (!mainTexture) mainTexture = loadTexture(m->fbx.emission_color.texture);
				normalTexture = loadTexture(m->pbr.normal_map.texture);
				if (!normalTexture) normalTexture = loadTexture(m->fbx.normal_map.texture);
				const auto& baseColor = m->pbr.base_color.has_value ? m->pbr.base_color : m->fbx.diffuse_color;
				if (baseColor.has_value) {
					auto c = baseColor.value_vec4;
					color = Color(c.x, c.y, c.z, baseColor.value_components == 4 ? c.w : 1);
				}
			}
			material->setTexture("Main", mainTexture ? mainTexture : Texture::White());
			material->setTexture("Normal", normalTexture ? normalTexture : Texture::White());
			material->setTexture("Params", Texture::Black());
			material->setVector("Color", color);
			materials.push_back(material);
		}

		MeshBuilder builder;
		builder.name = String(path);
		builder.lods.push_back(Detail::ImportMesh(*mesh));
		builder.materials = std::move(materials);
		builder.bounds = builder.lods.front().bounds;
		return builder.build();
	}

	static Pair<Ref<VertexLayout>, Blob> CreateVertexLayoutAndBufferFromMeshLodBuilder(const MeshLodBuilder& lod) {

#define ADD_ATTRIBUTE(member,semantic,type,dimension,index) \
			if(!lod.member.empty()) { \
				layoutDesc.attributes.emplace_back(semantic,layoutDesc.vertexStride,type,dimension,index);\
				layoutDesc.vertexStride += sizeof(Vec4);\
			}

		VertexLayoutDesc layoutDesc;
		ADD_ATTRIBUTE(positions, Semantic::Position, ElementType::Float, 3, 0);
		ADD_ATTRIBUTE(normals, Semantic::Normal, ElementType::Float, 3, 0);
		ADD_ATTRIBUTE(binormals, Semantic::Binormal, ElementType::Float, 3, 0);
		ADD_ATTRIBUTE(tangents, Semantic::Tangent, ElementType::Float, 3, 0);
		ADD_ATTRIBUTE(uvs, Semantic::TexCoord, ElementType::Float, 2, 0);
		ADD_ATTRIBUTE(colors, Semantic::Color, ElementType::Float, 4, 0);
#undef ADD_ATTRIBUTE
		
		auto vertexCount = lod.positions.size();
		auto stride = layoutDesc.vertexStride;

		Blob vertexData(stride * vertexCount);
		{
			void* ptr = vertexData.data();

			size_t offset = 0;

#define			UPLOAD_ELEMENT(member)\
				{\
					using type = std::remove_const_t<decltype(lod.member)::value_type>;\
					if (!lod.member.empty()) {\
						if (lod.member.size() != vertexCount) {\
							LOG_WARNING("{}の頂点数が一致していません", #member);\
						} else {\
							for (size_t i = 0; i < vertexCount; ++i) { \
								*GetOffsetPtr<type>(ptr, i * stride  + offset) = lod.member[i]; \
							}\
						}\
						offset+=sizeof(Vec4);\
					}\
				}

			UPLOAD_ELEMENT(positions);
			UPLOAD_ELEMENT(normals);
			UPLOAD_ELEMENT(binormals);
			UPLOAD_ELEMENT(tangents);
			UPLOAD_ELEMENT(uvs);
			UPLOAD_ELEMENT(colors);

#undef UPLOAD_ELEMENT
		}

		return {VertexLayout::Create(layoutDesc), vertexData};
	}

	Mesh::Mesh(MeshBuilder& builder) {
		m_materials = std::move(builder.materials);
		m_bounds = builder.bounds;

		for (auto& lod : builder.lods) {

			if (lod.layout) {

				m_lods.emplace_back(
					MeshLod{
						.layout = lod.layout,
						.vertices = MeshPool::Instance().vertices.allocate(lod.packed),
						.indices = MeshPool::Instance().indices.allocate(lod.indices),
						.bounds = lod.bounds,
						.sections = std::move(lod.sections),
						.source = nullptr
					}
				);

			} else {

				auto [layout, vertices] = CreateVertexLayoutAndBufferFromMeshLodBuilder(lod);

				m_lods.emplace_back(
					MeshLod{
						.layout = layout,
						.vertices = MeshPool::Instance().vertices.allocate(vertices),
						.indices = MeshPool::Instance().indices.allocate(lod.indices),
						.bounds = lod.bounds.empty() ? Amuse::Box(lod.positions) : lod.bounds,
						.sections = std::move(lod.sections),
						.source = lod.accessable ? std::make_unique<MeshLodSource>(
							MeshLodSource{
								.positions = std::move(lod.positions),
								.normals = std::move(lod.normals),
								.binormals = std::move(lod.binormals),
								.tangents = std::move(lod.tangents),
								.uvs = std::move(lod.uvs),
								.colors = std::move(lod.colors),
								.indices = std::move(lod.indices)
							}
						) : nullptr
					}
				);

			}

		}

		if (builder.bounds.empty()) {
			for (auto& lod : m_lods) {
				m_bounds += lod.bounds.min();
				m_bounds += lod.bounds.max();
			}
		}

	}


	Ref<Mesh> MeshBuilder::build() {
		return new Mesh(*this);
	}

	void MeshBuilder::clear() {
		name.clear();
		lods.clear();
		materials.clear();
		bounds = Amuse::Box{};
	}	

	Mesh::~Mesh()
	{
		auto& pool = MeshPool::Instance();
		for (auto& lod : m_lods) {
			pool.vertices.deallocate(lod.vertices);
			pool.indices.deallocate(lod.indices);
		}
	}


	Ref<Mesh> MeshBuilder::CreateBox(const Ref<Material>& material, Vec3 scale) {

		scale *= 0.5f;

		//     7────────6
		//    /│       /│
		//   / │      / │
		//  4────────5  │
		//  │  3─────│──2
		//  │ /      │ /
		//  │/       │/
		//  0────────1
		MeshBuilder builder{
			.name = "Cube",
			.lods {{
				.positions {
					{-scale.x,-scale.y,-scale.z}, // 0
					{+scale.x,-scale.y,-scale.z}, // 1
					{+scale.x,-scale.y,+scale.z}, // 2
					{-scale.x,-scale.y,+scale.z}, // 3
					{-scale.x,+scale.y,-scale.z}, // 4
					{+scale.x,+scale.y,-scale.z}, // 5
					{+scale.x,+scale.y,+scale.z}, // 6
					{-scale.x,+scale.y,+scale.z}, // 7
				},
				.indices {
					3,7,4, 3,4,0, // -X
					1,5,6, 1,6,2, // +X
					0,4,5, 0,5,1, // -Y
					2,6,7, 2,7,3, // +Y
					0,1,2, 0,2,3, // -Z
					4,7,6, 4,6,5, // +Z
				},
				.sections {
					{ 0, 0, 36, 0 }
				},
			}},
			.materials {
				material
			}
		};

		return builder.build();
	}
}
