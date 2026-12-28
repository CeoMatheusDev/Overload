/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <OvCore/UI/UICanvasCollector.h>
#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CCanvas.h>
#include <OvCore/ECS/Components/CRectTransform.h>
#include <OvCore/ECS/Components/CUIImage.h>
#include <OvCore/ECS/Components/CUIText.h>
#include <OvCore/UI/UITextLayout.h>
#include <OvRendering/Resources/Texture.h>

namespace OvCore::UI
{
namespace
{
	uint32_t PackColor(const OvUI::Types::Color& p_color)
	{
		auto channel = [](float p_value)
		{
			return static_cast<uint32_t>(std::clamp(p_value, 0.0f, 1.0f) * 255.0f + 0.5f);
		};

		// Layout expected by UIVertex: R in the lowest byte, A in the highest
		return channel(p_color.r) | (channel(p_color.g) << 8) | (channel(p_color.b) << 16) | (channel(p_color.a) << 24);
	}

	// Composes the local matrices of the rect ancestors of p_actor, from the actor up to (and including) the canvas
	OvMaths::FMatrix4 ComputeCanvasMatrix(const OvCore::ECS::Actor& p_actor, const OvCore::ECS::Actor& p_canvasActor)
	{
		OvMaths::FMatrix4 matrix = OvMaths::FMatrix4::Identity;

		for (const OvCore::ECS::Actor* current = &p_actor; current; current = current->GetParent())
		{
			if (const auto* rect = current->GetComponent<OvCore::ECS::Components::CRectTransform>())
			{
				matrix = rect->GetLocalMatrix() * matrix;
			}

			if (current == &p_canvasActor)
			{
				break;
			}
		}

		return matrix;
	}

	void AppendText(ECS::Actor& p_actor, ECS::Actor& p_canvasActor, UIBatchBuilder& p_builder, const UIFontResolver& p_resolveFont)
	{
		const auto* text = p_actor.GetComponent<ECS::Components::CUIText>();
		const auto* rect = p_actor.GetComponent<ECS::Components::CRectTransform>();
		if (!text || !rect || text->GetText().empty() || !p_resolveFont)
		{
			return;
		}

		const UIFontHandle handle = p_resolveFont(text->GetFontPath(), text->GetPixelSize());
		if (!handle.font)
		{
			return;
		}

		const auto& color = text->GetColor();
		const OvMaths::FMatrix4 transform = ComputeCanvasMatrix(p_actor, p_canvasActor);

		for (UIQuad quad : UITextLayout::Build(*handle.font, text->GetText(), rect->GetResolvedRect().size, text->GetAlignment(), PackColor(color), handle.textureKey))
		{
			quad.transform = transform;
			p_builder.AddQuad(quad);
		}
	}

	void AppendImages(ECS::Actor& p_actor, ECS::Actor& p_canvasActor, UIBatchBuilder& p_builder, const UIFontResolver& p_resolveFont)
	{
		// An inactive actor hides its whole subtree
		if (!p_actor.IsActive())
		{
			return;
		}

		if (auto* image = p_actor.GetComponent<ECS::Components::CUIImage>())
		{
			if (auto* rect = p_actor.GetComponent<ECS::Components::CRectTransform>())
			{
				UIQuad quad;
				quad.rect = ResolvedRect{ OvMaths::FVector2{ 0.0f, 0.0f }, rect->GetResolvedRect().size };
				quad.transform = ComputeCanvasMatrix(p_actor, p_canvasActor);
				quad.color = PackColor(image->GetColor());

				if (auto* texture = image->GetTexture())
				{
					// Texture identity is the GPU texture (see UIQuad::textureKey)
					quad.textureKey = reinterpret_cast<uint64_t>(&texture->GetTexture());
				}

				p_builder.AddQuad(quad);
			}
		}

		AppendText(p_actor, p_canvasActor, p_builder, p_resolveFont);

		for (ECS::Actor* child : p_actor.GetChildren())
		{
			AppendImages(*child, p_canvasActor, p_builder, p_resolveFont);
		}
	}
}
}

void OvCore::UI::BuildCanvasFrame(ECS::Actor& p_canvasActor, UIBatchBuilder& p_builder, const UIFontResolver& p_resolveFont)
{
	const auto* canvas = p_canvasActor.GetComponent<ECS::Components::CCanvas>();

	// Always start a new frame, so a stale frame is never drawn when the actor has no canvas
	p_builder.Begin(canvas ? canvas->GetCanvasSize() : OvMaths::FVector2{ 1.0f, 1.0f });

	if (!canvas)
	{
		return;
	}

	if (!p_canvasActor.IsActive())
	{
		return;
	}

	for (ECS::Actor* child : p_canvasActor.GetChildren())
	{
		AppendImages(*child, p_canvasActor, p_builder, p_resolveFont);
	}
}
