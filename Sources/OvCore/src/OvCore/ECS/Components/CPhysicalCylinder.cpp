/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalCylinder.h>

#include <OvPhysics/Entities/PhysicalCylinder.h>
#include <OvUI/Widgets/Drags/DragFloat.h>

using namespace OvPhysics::Entities;

OvCore::ECS::Components::CPhysicalCylinder::CPhysicalCylinder(ECS::Actor & p_owner) :
	CPhysicalObject(p_owner)
{
	m_physicalObject = std::make_unique<PhysicalCylinder>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string OvCore::ECS::Components::CPhysicalCylinder::GetName()
{
	return "Physical Cylinder";
}

std::string OvCore::ECS::Components::CPhysicalCylinder::GetTypeName()
{
	return std::string{ComponentTraits<CPhysicalCylinder>::Name};
}

void OvCore::ECS::Components::CPhysicalCylinder::SetRadius(float p_radius)
{
	GetPhysicalObjectAs<PhysicalCylinder>().SetRadius(p_radius);
}

void OvCore::ECS::Components::CPhysicalCylinder::SetHeight(float p_height)
{
	GetPhysicalObjectAs<PhysicalCylinder>().SetHeight(p_height);
}

float OvCore::ECS::Components::CPhysicalCylinder::GetRadius() const
{
	return GetPhysicalObjectAs<PhysicalCylinder>().GetRadius();
}

float OvCore::ECS::Components::CPhysicalCylinder::GetHeight() const
{
	return GetPhysicalObjectAs<PhysicalCylinder>().GetHeight();
}

void OvCore::ECS::Components::CPhysicalCylinder::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CPhysicalObject::OnSerialize(p_doc, p_node);

	Helpers::Serializer::SerializeFloat(p_doc, p_node, "radius", GetRadius());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "height", GetHeight());
}

void OvCore::ECS::Components::CPhysicalCylinder::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CPhysicalObject::OnDeserialize(p_doc, p_node);

	float radius = GetRadius();
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "radius", radius);
	SetRadius(radius);

	float height = GetHeight();
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "height", height);
	SetHeight(height);
}

void OvCore::ECS::Components::CPhysicalCylinder::OnInspector(OvUI::Internal::WidgetContainer & p_root)
{
	CPhysicalObject::OnInspector(p_root);

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Radius", std::bind(&CPhysicalCylinder::GetRadius, this), std::bind(&CPhysicalCylinder::SetRadius, this, std::placeholders::_1), 0.1f, 0.f, 100000.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Height", std::bind(&CPhysicalCylinder::GetHeight, this), std::bind(&CPhysicalCylinder::SetHeight, this, std::placeholders::_1), 0.1f, 0.f, 100000.f);
}
