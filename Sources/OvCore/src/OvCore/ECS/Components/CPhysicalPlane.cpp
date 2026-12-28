/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalPlane.h>

#include <OvPhysics/Entities/PhysicalPlane.h>

#include <OvUI/Widgets/Selection/ComboBox.h>

using namespace OvPhysics::Entities;

OvCore::ECS::Components::CPhysicalPlane::CPhysicalPlane(ECS::Actor & p_owner) :
	CPhysicalObject(p_owner)
{
	m_physicalObject = std::make_unique<PhysicalPlane>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string OvCore::ECS::Components::CPhysicalPlane::GetName()
{
	return "Physical Plane";
}

std::string OvCore::ECS::Components::CPhysicalPlane::GetTypeName()
{
	return std::string{ComponentTraits<CPhysicalPlane>::Name};
}

void OvCore::ECS::Components::CPhysicalPlane::OnInspector(OvUI::Internal::WidgetContainer & p_root)
{
	/* The plane is always immovable: mass, damping, factors and gravity
	 * scale have no effect on it, so only the meaningful properties are
	 * exposed (friction/bounciness still shape the contacts). */
	Helpers::GUIDrawer::DrawBoolean(p_root, "Trigger", std::bind(&CPhysicalPlane::IsTrigger, this), std::bind(&CPhysicalPlane::SetTrigger, this, std::placeholders::_1));
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bounciness", std::bind(&CPhysicalPlane::GetBounciness, this), std::bind(&CPhysicalPlane::SetBounciness, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Friction", std::bind(&CPhysicalPlane::GetFriction, this), std::bind(&CPhysicalPlane::SetFriction, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Collision Group", [this]() { return GetCollisionGroup(); }, [this](int p_group) { SetCollisionGroup(p_group); }, 1, 0, 65535);
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Collision Mask", [this]() { return GetCollisionMask(); }, [this](int p_mask) { SetCollisionMask(p_mask); }, 1, -1, 65535);

	Helpers::GUIDrawer::CreateTitle(p_root, "Collision Mode");
	auto& collisionMode = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(GetCollisionDetectionMode()));
	collisionMode.choices.emplace(0, "Discrete");
	collisionMode.choices.emplace(1, "Continuous");
	collisionMode.ValueChangedEvent += [this](int p_choice)
	{
		SetCollisionDetectionMode(static_cast<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>(p_choice));
	};
}
