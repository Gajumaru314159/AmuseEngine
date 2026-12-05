//***********************************************************
//! @file
//! @author		Gajumaru
//***********************************************************
#pragma once
#include <Amuse/Core/Core.h>
#include <Amuse/Engine/System/SystemAccess.h>
#include <Amuse/Engine/Engine.h>
#include <entt/entt.hpp>

#include <Amuse/RPI/Mesh/Mesh.h>

namespace Amuse {

	struct MeshRenderSystem {
		static SystemAccess Access;

		static void Update(entt::registry& world) {
			auto meshes = world.view<const MeshComponent>();

			for (auto [entity,mesh] : meshes.each()) {
				mesh.mesh;
			}
		}
	};

}