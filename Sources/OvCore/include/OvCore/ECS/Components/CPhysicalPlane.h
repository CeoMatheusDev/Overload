/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "OvCore/ECS/Components/AComponent.h"

#include "OvCore/ECS/Components/CPhysicalObject.h"

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Represent a physical object with an infinite static plane shape
	* (normal = local +Y). The plane is always immovable, regardless of the
	* mass setting: it is the standard ground-plane collider.
	*/
	class CPhysicalPlane : public CPhysicalObject
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalPlane(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Defines how the component should be drawn in the inspector.
		* Mass/friction-style properties inherited from CPhysicalObject do
		* affect the plane's contacts (friction, bounciness), but the plane
		* itself never moves: only trigger/kinematic-relevant properties
		* plus friction/bounciness are shown.
		* @param p_root
		*/
		virtual void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CPhysicalPlane>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CPhysicalPlane";
	};
}
