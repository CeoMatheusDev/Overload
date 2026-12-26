/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "OvCore/ECS/Components/CPhysicalMeshCollider.h"

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Represent a physical object with a triangle mesh shape.
	* The shape is cooked from the meshes of the model rendered by the owner (CModelRenderer).
	* PhysX only supports triangle meshes as static geometry: a Physical Mesh is always static.
	*/
	class CPhysicalMesh : public CPhysicalMeshCollider
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalMesh(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;

	protected:
		virtual void ApplyGeometry(const Utils::MeshGeometry& p_geometry) override;
		virtual bool HasCookedGeometry() const override;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CPhysicalMesh>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CPhysicalMesh";
	};
}
