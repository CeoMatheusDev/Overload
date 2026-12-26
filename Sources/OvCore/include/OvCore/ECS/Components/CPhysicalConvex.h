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
	* Represent a physical object with a convex mesh shape.
	* The convex hull is cooked from the points of the meshes of the model rendered by the owner.
	* Unlike triangle meshes, convex meshes can be simulated as dynamic bodies.
	*/
	class CPhysicalConvex : public CPhysicalMeshCollider
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalConvex(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

	protected:
		virtual void ApplyGeometry(const Utils::MeshGeometry& p_geometry) override;
		virtual bool HasCookedGeometry() const override;

		/**
		* Uses the cooked hull instead of the source mesh to draw the wireframe
		*/
		virtual void BuildWireframe(const Utils::MeshGeometry& p_geometry) override;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CPhysicalConvex>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CPhysicalConvex";
	};
}
