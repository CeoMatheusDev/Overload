/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Components/CRectTransform.h>
#include <OvCore/ECS/Components/CCanvas.h>
#include <OvCore/ECS/Actor.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/Helpers/Serializer.h>

namespace
{
	constexpr float kDegreesToRadians = 0.01745329251994329577f;

	bool SameVector(const OvMaths::FVector2& p_a, const OvMaths::FVector2& p_b)
	{
		return p_a.x == p_b.x && p_a.y == p_b.y;
	}
}

OvCore::ECS::Components::CRectTransform::CRectTransform(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

std::string OvCore::ECS::Components::CRectTransform::GetName()
{
	return "Rect Transform";
}

std::string OvCore::ECS::Components::CRectTransform::GetTypeName()
{
	return std::string{ ComponentTraits<CRectTransform>::Name };
}

void OvCore::ECS::Components::CRectTransform::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "anchor_min", m_spec.anchorMin);
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "anchor_max", m_spec.anchorMax);
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "pivot", m_spec.pivot);
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "anchored_position", m_spec.anchoredPosition);
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "size_delta", m_spec.sizeDelta);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "rotation", m_rotationDegrees);
	Helpers::Serializer::SerializeVec2(p_doc, p_node, "scale", m_scale);
}

void OvCore::ECS::Components::CRectTransform::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	// Missing keys keep their defaults, so older scenes stay loadable
	UI::RectSpec spec = m_spec;
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "anchor_min", spec.anchorMin);
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "anchor_max", spec.anchorMax);
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "pivot", spec.pivot);
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "anchored_position", spec.anchoredPosition);
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "size_delta", spec.sizeDelta);
	float rotation = m_rotationDegrees;
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "rotation", rotation);
	OvMaths::FVector2 scale = m_scale;
	Helpers::Serializer::DeserializeVec2(p_doc, p_node, "scale", scale);

	m_spec = spec;
	m_rotationDegrees = rotation;
	m_scale = scale;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	Helpers::GUIDrawer::DrawVec2(p_root, "Anchor Min",
		[this]() { return m_spec.anchorMin; },
		[this](OvMaths::FVector2 p_value) { SetAnchorMin(p_value); }, 0.01f, 0.0f, 1.0f);

	Helpers::GUIDrawer::DrawVec2(p_root, "Anchor Max",
		[this]() { return m_spec.anchorMax; },
		[this](OvMaths::FVector2 p_value) { SetAnchorMax(p_value); }, 0.01f, 0.0f, 1.0f);

	Helpers::GUIDrawer::DrawVec2(p_root, "Pivot",
		[this]() { return m_spec.pivot; },
		[this](OvMaths::FVector2 p_value) { SetPivot(p_value); }, 0.01f, 0.0f, 1.0f);

	Helpers::GUIDrawer::DrawVec2(p_root, "Anchored Position",
		[this]() { return m_spec.anchoredPosition; },
		[this](OvMaths::FVector2 p_value) { SetAnchoredPosition(p_value); });

	Helpers::GUIDrawer::DrawVec2(p_root, "Size Delta",
		[this]() { return m_spec.sizeDelta; },
		[this](OvMaths::FVector2 p_value) { SetSizeDelta(p_value); });

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Rotation",
		[this]() { return m_rotationDegrees; },
		[this](float p_value) { SetLocalRotation(p_value); });

	Helpers::GUIDrawer::DrawVec2(p_root, "Scale",
		[this]() { return m_scale; },
		[this](OvMaths::FVector2 p_value) { SetLocalScale(p_value); }, 0.01f);
}

void OvCore::ECS::Components::CRectTransform::SetAnchorMin(const OvMaths::FVector2& p_anchorMin)
{
	if (SameVector(m_spec.anchorMin, p_anchorMin)) return;
	m_spec.anchorMin = p_anchorMin;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetAnchorMax(const OvMaths::FVector2& p_anchorMax)
{
	if (SameVector(m_spec.anchorMax, p_anchorMax)) return;
	m_spec.anchorMax = p_anchorMax;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetPivot(const OvMaths::FVector2& p_pivot)
{
	if (SameVector(m_spec.pivot, p_pivot)) return;
	m_spec.pivot = p_pivot;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetAnchoredPosition(const OvMaths::FVector2& p_anchoredPosition)
{
	if (SameVector(m_spec.anchoredPosition, p_anchoredPosition)) return;
	m_spec.anchoredPosition = p_anchoredPosition;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetSizeDelta(const OvMaths::FVector2& p_sizeDelta)
{
	if (SameVector(m_spec.sizeDelta, p_sizeDelta)) return;
	m_spec.sizeDelta = p_sizeDelta;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetOffsets(const OvMaths::FVector2& p_offsetMin, const OvMaths::FVector2& p_offsetMax)
{
	UI::RectSpec spec = m_spec;
	UI::RectLayout::SetOffsets(spec, p_offsetMin, p_offsetMax);
	SetAnchoredPosition(spec.anchoredPosition);
	SetSizeDelta(spec.sizeDelta);
}

void OvCore::ECS::Components::CRectTransform::SetLocalRotation(float p_degrees)
{
	if (m_rotationDegrees == p_degrees) return;
	m_rotationDegrees = p_degrees;
	++m_layoutVersion;
}

void OvCore::ECS::Components::CRectTransform::SetLocalScale(const OvMaths::FVector2& p_scale)
{
	if (SameVector(m_scale, p_scale)) return;
	m_scale = p_scale;
	++m_layoutVersion;
}

const OvCore::UI::RectSpec& OvCore::ECS::Components::CRectTransform::GetSpec() const
{
	return m_spec;
}

float OvCore::ECS::Components::CRectTransform::GetLocalRotation() const
{
	return m_rotationDegrees;
}

const OvMaths::FVector2& OvCore::ECS::Components::CRectTransform::GetLocalScale() const
{
	return m_scale;
}

OvCore::UI::ResolvedRect OvCore::ECS::Components::CRectTransform::GetResolvedRect() const
{
	// Parent size: the parent rectangle if any, otherwise the size of the nearest canvas
	OvMaths::FVector2 parentSize{ 0.0f, 0.0f };
	if (const CRectTransform* parentRect = GetParentRect())
	{
		parentSize = parentRect->GetResolvedRect().size;
	}
	else if (const CCanvas* canvas = FindCanvas())
	{
		parentSize = canvas->GetCanvasSize();
	}

	// Pull-based cache: recompute only when the local layout or the parent size changed
	if (m_cachedVersion != m_layoutVersion || !SameVector(m_cachedParentSize, parentSize))
	{
		m_resolved = UI::RectLayout::Resolve(m_spec, parentSize);
		m_cachedParentSize = parentSize;
		m_cachedVersion = m_layoutVersion;
	}

	return m_resolved;
}

OvMaths::FMatrix4 OvCore::ECS::Components::CRectTransform::GetLocalMatrix() const
{
	return UI::RectLayout::BuildLocalMatrix(GetResolvedRect(), m_spec.pivot, m_rotationDegrees * kDegreesToRadians, m_scale);
}

const OvCore::ECS::Components::CRectTransform* OvCore::ECS::Components::CRectTransform::GetParentRect() const
{
	if (const Actor* parent = owner.GetParent())
	{
		return parent->GetComponent<CRectTransform>();
	}

	return nullptr;
}

const OvCore::ECS::Components::CCanvas* OvCore::ECS::Components::CRectTransform::FindCanvas() const
{
	for (const Actor* current = &owner; current; current = current->GetParent())
	{
		if (const CCanvas* canvas = current->GetComponent<CCanvas>())
		{
			return canvas;
		}
	}

	return nullptr;
}
