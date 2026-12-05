//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#include <Amuse/RPI/Material/MaterialShader.h>
#include <Amuse/RPI/Material/MaterialSystem.h>
#include <Amuse/Core/Thread/ScopeLock.h>
#include <Amuse/RHI/PipelineState.h>
#include <Amuse/RHI/RootSignature.h>
#include <Amuse/RHI/Types/BindlessHandle.h>
#include <Amuse/RHI/RHI.h>

namespace Amuse {


	Ref<MaterialShader> MaterialShader::Create(const MaterialShaderDesc& desc) {
		return new MaterialShader(desc);
	}

	MaterialShader::MaterialShader(const MaterialShaderDesc& desc) {
		m_desc = desc;

		bool isBindless = Device::Instance().getConfig().enableBindless;

		m_blockDesc.name = desc.name;
		m_blockDesc.textures = desc.textures;
		m_blockDesc.buffers = desc.buffers;
		m_blockDesc.matrices = desc.matrices;
		m_blockDesc.vectors = desc.vectors;
		m_blockDesc.scalars = desc.scalars;
		m_blockDesc.integers = desc.integers;
		if (!isBindless) {
			m_blockDesc.layout = MaterialBlock::CreateLayout(m_blockDesc,0);
		}

		auto& layouts = MaterialSystem::Instance().getLayouts();

		RootSignatureDesc rdesc;
		rdesc.name = desc.name;
		if (Device::Instance().getConfig().enableBindless) {
			rdesc.constants.set(sizeof(BindlessHandle) * 4, 0);
			rdesc.flags = RootSignatureFlag::EnableBindless;
		} else {
			rdesc.layouts = { m_blockDesc.layout, layouts.global, layouts.scene, layouts.view };
		}

		for (auto [index, pass] : Indexed(m_desc.passes)) {
			m_passMap.emplace(pass.name,index);
		}


		m_signature = RootSignature::Create(rdesc);
	}

	bool MaterialShader::prepare(const Ref<VertexLayout>& layout) {

		if (!layout) return false;

		PipelineKey key;
		key.layout = layout;

		for (auto& pass : m_desc.passes) {
			key.pass = pass.name;
			createPipeline(key, pass, layout);
		}

		return true;
	}

	Ref<PipelineState> MaterialShader::getPipeline(const Ref<VertexLayout>& layout, StringView passName) {

		if (!layout) return nullptr;

		// パス名からパスを取得
		auto passItr = m_passMap.find(passName);

		if (passItr == m_passMap.end()) {
			LOG_ERROR("PipelineStateの生成に失敗。{}は{}に登録されていないMaterialPassです。", passName, m_desc.name);
			return nullptr;
		}

		const auto& pass = m_desc.passes.at(passItr->second);

		// PipelineKeyからPipelineを取得

		PipelineKey key{
			String(passName),
			layout
		};

		return createPipeline(key, pass, layout);
	}

	//! @brief PipelineStateを作成 
	Ref<PipelineState> MaterialShader::createPipeline(const PipelineKey& key, const MaterialShaderPass& pass, const Ref<VertexLayout>& vertexLayout) {
		// 既に作成済み
		{
			ScopeLock lock(m_pipelinesLock);
			if (auto found = m_pipelines.find(key); found != m_pipelines.end()) {
				return found->second;
			}
		}

		// PipelineStateを作成
		PipelineStateDesc desc;
		desc.name = m_desc.name;
		desc.colors = pass.colors;
		desc.depth = pass.depth;
		desc.rootSignature = m_signature;
		desc.vertexLayout = vertexLayout;
		desc.vs = pass.vs;
		desc.ps = pass.ps;
		desc.sample = pass.sample;
		desc.blend = pass.blend;
		desc.rasterizer = pass.rasterizer;
		desc.depthStencil = pass.depthStencil;

		Ref<PipelineState> pipeline = PipelineState::Create(desc);

		if (!pipeline) {
			return nullptr;
		}

		// マップに登録
		{
			ScopeLock lock(m_pipelinesLock);
			m_pipelines[key] = pipeline;
		}

		return pipeline;
	}


}
