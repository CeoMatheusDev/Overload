/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <OvCore/ECS/Components/CUIText.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/Helpers/Serializer.h>
#include <OvCore/UI/UIFont.h>

OvCore::ECS::Components::CUIText::CUIText(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

std::string OvCore::ECS::Components::CUIText::GetName()
{
	return "UI Text";
}

std::string OvCore::ECS::Components::CUIText::GetTypeName()
{
	return std::string{ ComponentTraits<CUIText>::Name };
}

void OvCore::ECS::Components::CUIText::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeString(p_doc, p_node, "text", m_text);
	Helpers::Serializer::SerializeString(p_doc, p_node, "font", m_fontPath);
	Helpers::Serializer::SerializeUint32(p_doc, p_node, "size", m_pixelSize);
	Helpers::Serializer::SerializeColor(p_doc, p_node, "color", m_color);
	Helpers::Serializer::SerializeInt(p_doc, p_node, "alignment", static_cast<int>(m_alignment));
}

void OvCore::ECS::Components::CUIText::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	// Missing keys keep their defaults, so older scenes stay loadable
	std::string text = m_text;
	Helpers::Serializer::DeserializeString(p_doc, p_node, "text", text);
	SetText(text);

	std::string fontPath = m_fontPath;
	Helpers::Serializer::DeserializeString(p_doc, p_node, "font", fontPath);
	SetFontPath(fontPath);

	uint32_t pixelSize = m_pixelSize;
	Helpers::Serializer::DeserializeUint32(p_doc, p_node, "size", pixelSize);
	SetPixelSize(pixelSize);

	OvUI::Types::Color color = m_color;
	Helpers::Serializer::DeserializeColor(p_doc, p_node, "color", color);
	SetColor(color);

	int alignment = static_cast<int>(m_alignment);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "alignment", alignment);
	SetAlignment(static_cast<UI::ETextAlignment>(std::clamp(alignment, 0, 2)));
}

void OvCore::ECS::Components::CUIText::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	Helpers::GUIDrawer::DrawString(p_root, "Text",
		[this]() { return m_text; },
		[this](std::string p_value) { SetText(p_value); });
	Helpers::GUIDrawer::DrawString(p_root, "Font",
		[this]() { return m_fontPath; },
		[this](std::string p_value) { SetFontPath(p_value); });
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Size",
		[this]() { return static_cast<int>(m_pixelSize); },
		[this](int p_value) { SetPixelSize(static_cast<uint32_t>(p_value)); },
		1.0f, 1, static_cast<int>(UI::UIFont::kMaxPixelSize));
	Helpers::GUIDrawer::DrawColor(p_root, "Color",
		[this]() { return m_color; },
		[this](OvUI::Types::Color p_value) { SetColor(p_value); },
		true);
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Alignment (0 left, 1 center, 2 right)",
		[this]() { return static_cast<int>(m_alignment); },
		[this](int p_value) { SetAlignment(static_cast<UI::ETextAlignment>(std::clamp(p_value, 0, 2))); },
		1.0f, 0, 2);
}

void OvCore::ECS::Components::CUIText::SetText(const std::string& p_text)
{
	m_text = p_text;
}

void OvCore::ECS::Components::CUIText::SetFontPath(const std::string& p_fontPath)
{
	m_fontPath = p_fontPath;
}

void OvCore::ECS::Components::CUIText::SetPixelSize(uint32_t p_pixelSize)
{
	m_pixelSize = std::clamp<uint32_t>(p_pixelSize, 1, UI::UIFont::kMaxPixelSize);
}

void OvCore::ECS::Components::CUIText::SetColor(const OvUI::Types::Color& p_color)
{
	m_color = p_color;
}

void OvCore::ECS::Components::CUIText::SetAlignment(UI::ETextAlignment p_alignment)
{
	m_alignment = p_alignment;
}

const std::string& OvCore::ECS::Components::CUIText::GetText() const
{
	return m_text;
}

const std::string& OvCore::ECS::Components::CUIText::GetFontPath() const
{
	return m_fontPath;
}

uint32_t OvCore::ECS::Components::CUIText::GetPixelSize() const
{
	return m_pixelSize;
}

const OvUI::Types::Color& OvCore::ECS::Components::CUIText::GetColor() const
{
	return m_color;
}

OvCore::UI::ETextAlignment OvCore::ECS::Components::CUIText::GetAlignment() const
{
	return m_alignment;
}
