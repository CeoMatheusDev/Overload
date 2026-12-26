/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <OvMaths/FVector3.h>

#include "OvCore/ECS/Components/CPhysicalObject.h"
#include "OvCore/Utils/MeshGeometry.h"

namespace OvRendering::Resources { class Model; }
namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Base class of the colliders cooked from the meshes of the model rendered by the owner.
	* The collision geometry is taken from the CModelRenderer of the owner, so this component
	* can safely be added before the model is assigned: the cooking is done lazily.
	* This class is not meant to be added to an actor, use CPhysicalMesh or CPhysicalConvex.
	*/
	class CPhysicalMeshCollider : public CPhysicalObject
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalMeshCollider(ECS::Actor& p_owner);

		/**
		* Returns the index of the mesh used by the collider (-1 means every mesh of the model)
		*/
		int GetMeshIndex() const;

		/**
		* Defines the index of the mesh used by the collider (-1 means every mesh of the model)
		* @param p_meshIndex
		*/
		void SetMeshIndex(int p_meshIndex);

		/**
		* Returns the model the collision geometry is cooked from (Or nullptr)
		*/
		OvRendering::Resources::Model* GetSourceModel() const;

		/**
		* Returns true if the collider has a usable cooked geometry
		*/
		bool HasCollisionMesh() const;

		/**
		* Returns the number of triangles of the collision geometry
		*/
		std::uint32_t GetTriangleCount() const;

		/**
		* Returns the radius of the bounding sphere of the collision geometry
		*/
		float GetBoundingRadius() const;

		/**
		* Returns the triangle list of the collision geometry (3 vertices per triangle)
		* expressed in the local space of the model. Used to draw the collider wireframe.
		*/
		const std::vector<OvMaths::FVector3>& GetWireframeVertices() const;

		/**
		* Cooks the collision geometry when the model, the mesh index or the collider changed.
		* Returns true if the collider has a usable cooked geometry.
		* @param p_force Force the cooking even if the geometry is up to date
		*/
		bool UpdateCollisionMesh(bool p_force = false);

		virtual void OnAwake() override;

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;

	protected:
		/**
		* Cooks and applies the given geometry to the underlying physical object
		* @param p_geometry
		*/
		virtual void ApplyGeometry(const Utils::MeshGeometry& p_geometry) = 0;

		/**
		* Returns true if the underlying physical object owns a cooked geometry
		*/
		virtual bool HasCookedGeometry() const = 0;

		/**
		* Fills the wireframe cache from the source geometry.
		* Colliders whose cooked shape differs from the source mesh (convex hull) override it.
		* @param p_geometry
		*/
		virtual void BuildWireframe(const Utils::MeshGeometry& p_geometry);

	protected:
		/**
		* Recomputes the bounding radius from the wireframe vertices
		*/
		void UpdateBoundingRadius();

		std::uint32_t m_triangleCount = 0;
		float m_boundingRadius = 0.0f;
		std::vector<OvMaths::FVector3> m_wireframeVertices;

	private:
		void ResetCachedGeometry();
		void DrawMeshSelection(OvUI::Internal::WidgetContainer& p_root);

	private:
		int m_meshIndex = -1;
		int m_cookedMeshIndex = -1;
		OvRendering::Resources::Model* m_sourceModel = nullptr;
		bool m_cooked = false;
	};
}
