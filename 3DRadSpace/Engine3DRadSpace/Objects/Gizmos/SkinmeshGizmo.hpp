#pragma once
#include "Gizmo.hpp"
#include "../Impl/Skinmesh.hpp"
#include "../../Graphics/IRasterizerState.hpp"
#include "../../Graphics/IDepthStencilState.hpp"

namespace Engine3DRadSpace::Objects::Gizmos
{
	template<>
	class E3DRSP_OBJECTS_GIZMOS_EXPORT Gizmo<Skinmesh> final: public IGizmo
	{
		bool _wasLoaded = false;
		std::unique_ptr<Graphics::IRasterizerState> _wireframe_RasterizerState;
		std::unique_ptr<Graphics::IDepthStencilState> _depthStencilState;
		Graphics::Effect* _highlightEffect;
	public:
		Gizmo();

		void Draw3D() override;
		void Draw2D() override;
		void Load() override;
		void Load(const std::filesystem::path& path) override;
		void Update() override;

		~Gizmo() = default;
	};
}