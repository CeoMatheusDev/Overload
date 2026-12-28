/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cmath>
#include <algorithm>

#include <OvCore/ECS/Components/CCanvas.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/Helpers/Serializer.h>
#include <OvUI/Widgets/Selection/ComboBox.h>

OvCore::ECS::Components::CCanvas::CCanvas(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

std::string OvCore::ECS::Components::CCanvas::GetName()
{
	return "Canvas";
}

std::string OvCore::ECS::Components::CCanvas::GetTypeName()
{
	return std::string{ ComponentTraits<CCanvas>::Name };
}

void OvCore::ECS::Components::CCanvas::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeInt(p_doc, p_node, "render_mode", static_cast<int>(m_renderMode));
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "reference_resolution", m_referenceResolution);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "match_width_or_height", m_matchWidthOrHeight);
	Helpers::Serializer::SerializeInt(p_doc, p_node, "sorting_order", m_sortingOrder);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "plane_distance", m_planeDistance);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "pixels_per_unit", m_pixelsPerUnit);
}

void OvCore::ECS::Components::CCanvas::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	int renderMode = static_cast<int>(m_renderMode);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "render_mode", renderMode);
	SetRenderMode(static_cast<ERenderMode>(std::clamp(renderMode, 0, 2)));

	OvMaths::FVector2 reference = m_referenceResolution;
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "reference_resolution", reference);
	SetReferenceResolution(reference);

	float match = m_matchWidthOrHeight;
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "match_width_or_height", match);
	SetMatchWidthOrHeight(match);

	int sortingOrder = m_sortingOrder;
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "sorting_order", sortingOrder);
	SetSortingOrder(sortingOrder);

	float planeDistance = m_planeDistance;
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "plane_distance", planeDistance);
	SetPlaneDistance(planeDistance);

	float pixelsPerUnit = m_pixelsPerUnit;
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "pixels_per_unit", pixelsPerUnit);
	SetPixelsPerUnit(pixelsPerUnit);
}

void OvCore::ECS::Components::CCanvas::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	Helpers::GUIDrawer::CreateTitle(p_root, "Render Mode");
	auto& renderMode = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(m_renderMode));
	renderMode.choices.emplace(0, "Screen Space - Overlay");
	renderMode.choices.emplace(1, "Screen Space - Camera");
	renderMode.choices.emplace(2, "World Space");
	renderMode.ValueChangedEvent += [this](int p_choice) { SetRenderMode(static_cast<ERenderMode>(p_choice)); };

	Helpers::GUIDrawer::DrawVec2(p_root, "Reference Resolution",
		[this]() { return m_referenceResolution; },
		[this](OvMaths::FVector2 p_value) { SetReferenceResolution(p_value); });

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Match Width Or Height",
		[this]() { return m_matchWidthOrHeight; },
		[this](float p_value) { SetMatchWidthOrHeight(p_value); }, 0.01f, 0.0f, 1.0f);

	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Sorting Order",
		[this]() { return m_sortingOrder; },
		[this](int p_value) { SetSortingOrder(p_value); });

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Plane Distance",
		[this]() { return m_planeDistance; },
		[this](float p_value) { SetPlaneDistance(p_value); }, 0.1f, 0.0f);

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Pixels Per Unit",
		[this]() { return m_pixelsPerUnit; },
		[this](float p_value) { SetPixelsPerUnit(p_value); }, 1.0f, 1.0f);
}

void OvCore::ECS::Components::CCanvas::SetRenderMode(ERenderMode p_mode)
{
	m_renderMode = p_mode;
}

void OvCore::ECS::Components::CCanvas::SetReferenceResolution(const OvMaths::FVector2& p_resolution)
{
	// A zero or negative resolution would make the scale factor undefined
	m_referenceResolution = { std::max(1.0f, p_resolution.x), std::max(1.0f, p_resolution.y) };
}

void OvCore::ECS::Components::CCanvas::SetMatchWidthOrHeight(float p_match)
{
	m_matchWidthOrHeight = std::clamp(p_match, 0.0f, 1.0f);
}

void OvCore::ECS::Components::CCanvas::SetSortingOrder(int p_sortingOrder)
{
	m_sortingOrder = p_sortingOrder;
}

void OvCore::ECS::Components::CCanvas::SetPlaneDistance(float p_planeDistance)
{
	m_planeDistance = std::max(0.0f, p_planeDistance);
}

void OvCore::ECS::Components::CCanvas::SetPixelsPerUnit(float p_pixelsPerUnit)
{
	m_pixelsPerUnit = std::max(1.0f, p_pixelsPerUnit);
}

void OvCore::ECS::Components::CCanvas::SetScreenSize(const OvMaths::FVector2& p_screenSize)
{
	m_screenSize = { std::max(1.0f, p_screenSize.x), std::max(1.0f, p_screenSize.y) };
}

OvCore::ECS::Components::CCanvas::ERenderMode OvCore::ECS::Components::CCanvas::GetRenderMode() const
{
	return m_renderMode;
}

const OvMaths::FVector2& OvCore::ECS::Components::CCanvas::GetReferenceResolution() const
{
	return m_referenceResolution;
}

float OvCore::ECS::Components::CCanvas::GetMatchWidthOrHeight() const
{
	return m_matchWidthOrHeight;
}

int OvCore::ECS::Components::CCanvas::GetSortingOrder() const
{
	return m_sortingOrder;
}

float OvCore::ECS::Components::CCanvas::GetPlaneDistance() const
{
	return m_planeDistance;
}

float OvCore::ECS::Components::CCanvas::GetPixelsPerUnit() const
{
	return m_pixelsPerUnit;
}

const OvMaths::FVector2& OvCore::ECS::Components::CCanvas::GetScreenSize() const
{
	return m_screenSize;
}

float OvCore::ECS::Components::CCanvas::GetScaleFactor() const
{
	if (m_renderMode == ERenderMode::WORLD_SPACE)
	{
		return 1.0f;
	}

	// Same scaler as Unity's "Scale With Screen Size": log-space blend of width and height ratios
	const float widthRatio = m_screenSize.x / m_referenceResolution.x;
	const float heightRatio = m_screenSize.y / m_referenceResolution.y;
	return std::exp2(std::lerp(std::log2(widthRatio), std::log2(heightRatio), m_matchWidthOrHeight));
}

OvMaths::FVector2 OvCore::ECS::Components::CCanvas::GetCanvasSize() const
{
	if (m_renderMode == ERenderMode::WORLD_SPACE)
	{
		return m_referenceResolution;
	}

	const float scale = GetScaleFactor();
	return { m_screenSize.x / scale, m_screenSize.y / scale };
}
