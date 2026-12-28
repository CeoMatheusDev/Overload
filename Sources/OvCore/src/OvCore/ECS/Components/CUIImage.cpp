/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Components/CUIImage.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/Helpers/Serializer.h>

OvCore::ECS::Components::CUIImage::CUIImage(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

std::string OvCore::ECS::Components::CUIImage::GetName()
{
	return "UI Image";
}

std::string OvCore::ECS::Components::CUIImage::GetTypeName()
{
	return std::string{ ComponentTraits<CUIImage>::Name };
}

void OvCore::ECS::Components::CUIImage::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeColor(p_doc, p_node, "color", m_color);
	Helpers::Serializer::SerializeTexture(p_doc, p_node, "texture", m_texture);
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "raycast_target", m_raycastTarget);
}

void OvCore::ECS::Components::CUIImage::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	// Missing keys keep their defaults, so older scenes stay loadable
	OvUI::Types::Color color = m_color;
	Helpers::Serializer::DeserializeColor(p_doc, p_node, "color", color);
	SetColor(color);

	OvRendering::Resources::Texture* texture = m_texture;
	Helpers::Serializer::DeserializeTexture(p_doc, p_node, "texture", texture);
	SetTexture(texture);

	bool raycastTarget = m_raycastTarget;
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "raycast_target", raycastTarget);
	SetRaycastTarget(raycastTarget);
}

void OvCore::ECS::Components::CUIImage::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	Helpers::GUIDrawer::DrawColor(p_root, "Color",
		[this]() { return m_color; },
		[this](OvUI::Types::Color p_value) { SetColor(p_value); },
		true);

	Helpers::GUIDrawer::DrawTexture(p_root, "Texture", m_texture);

	Helpers::GUIDrawer::DrawBoolean(p_root, "Raycast Target",
		[this]() { return m_raycastTarget; },
		[this](bool p_value) { SetRaycastTarget(p_value); });
}

void OvCore::ECS::Components::CUIImage::SetColor(const OvUI::Types::Color& p_color)
{
	m_color = p_color;
}

void OvCore::ECS::Components::CUIImage::SetTexture(OvRendering::Resources::Texture* p_texture)
{
	m_texture = p_texture;
}

void OvCore::ECS::Components::CUIImage::SetRaycastTarget(bool p_raycastTarget)
{
	m_raycastTarget = p_raycastTarget;
}

const OvUI::Types::Color& OvCore::ECS::Components::CUIImage::GetColor() const
{
	return m_color;
}

OvRendering::Resources::Texture* OvCore::ECS::Components::CUIImage::GetTexture() const
{
	return m_texture;
}

bool OvCore::ECS::Components::CUIImage::IsRaycastTarget() const
{
	return m_raycastTarget;
}
