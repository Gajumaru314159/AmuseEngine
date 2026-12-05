//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/RPI/Render/RenderScene.h>

namespace Amuse {

	struct DrawSingleParam {
		u32 vertexCount;
		u32 vertexOffset;
	};
	struct DrawInstancedParam {
		u32 instanceCount;
		u32 instanceOffset;
	};

	struct RenderIndexParam {
		u32 indexCount;
		u32 indexOffset;
		u32 vertexOffset;
	};


	// TODO 間接描画

	struct RenderPacket {
		Material* material;


		
	};

	struct RenderItem {
		// Geometry
		DrawInstancedParam param;
		Buffer* index;
		Buffer* vertex;

		// Sort
		f32 distance;

		// Pipeline(Draw/Dispatc)
		PipelineState* pipeline;
		DescriptorTable* descriptorTable;
		BlobView rootConstants;

		// Raster

	};

}
