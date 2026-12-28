/**
* @project: Overload
* @licence: MIT
*
* Smoke test for the runtime UI foundation: CCanvas, CRectTransform, CUIImage and canvas frame collection.
* Exercises canvas scaling across resolutions, anchored/nested layout, multiple canvases with
* sorting order, the resolve cache, serialization round-trips, loading of scenes without UI data,
* and safe removal of a canvas that still has child rectangles.
*
* Build (from repo root, after `make OvCore config=debug_x64` built the static libraries in Bin/Debug):
*   clang++ -std=c++20 -O1 -g -fsanitize=undefined <include dirs of OvCore and its dependencies> \
*     Tests/UICanvasSmokeTest.cpp -o ui_canvas_smoke_test \
*     <all static libraries under Bin/Debug> -lpthread -ldl -lm
* The OvCore sources are compiled with the same UBSan runtime (zig's clang), so -fsanitize=undefined is required at link time.
* Run: ./ui_canvas_smoke_test   (exit code 0 = all checks passed)
*/

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <tinyxml2.h>

#include <OvCore/SceneSystem/Scene.h>
#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CCanvas.h>
#include <OvCore/ECS/Components/CRectTransform.h>
#include <OvCore/ECS/Components/CUIImage.h>
#include <OvCore/UI/UIBatch.h>
#include <OvCore/UI/UICanvasCollector.h>
#include <OvCore/UI/UIFont.h>
#include <OvCore/ECS/Components/CUIText.h>

using namespace OvCore::ECS;
using namespace OvCore::ECS::Components;
using V2 = OvMaths::FVector2;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool Near(float p_a, float p_b) { return std::fabs(p_a - p_b) < 1e-3f; }
static bool NearV(const V2& p_a, const V2& p_b) { return Near(p_a.x, p_b.x) && Near(p_a.y, p_b.y); }

static void StretchWithMargin(CRectTransform& p_rect, float p_margin)
{
	p_rect.SetAnchorMin({ 0.0f, 0.0f });
	p_rect.SetAnchorMax({ 1.0f, 1.0f });
	p_rect.SetOffsets({ p_margin, p_margin }, { -p_margin, -p_margin });
}

static void TestCanvasScaling()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("Canvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	auto& rect = canvasActor.AddComponent<CRectTransform>();
	StretchWithMargin(rect, 0.0f);

	// Reference 1920x1080, match 0.5, screen 3840x2160 -> scale 2, canvas 1920x1080
	canvas.SetReferenceResolution({ 1920.0f, 1080.0f });
	canvas.SetMatchWidthOrHeight(0.5f);
	canvas.SetScreenSize({ 3840.0f, 2160.0f });
	CHECK(Near(canvas.GetScaleFactor(), 2.0f));
	CHECK(NearV(canvas.GetCanvasSize(), V2(1920.0f, 1080.0f)));
	CHECK(NearV(rect.GetResolvedRect().size, V2(1920.0f, 1080.0f)));

	// Match width (0): 1280x1024 screen -> scale 2/3, canvas 1920x1536
	canvas.SetMatchWidthOrHeight(0.0f);
	canvas.SetScreenSize({ 1280.0f, 1024.0f });
	CHECK(Near(canvas.GetScaleFactor(), 1280.0f / 1920.0f));
	CHECK(NearV(rect.GetResolvedRect().size, V2(1920.0f, 1536.0f)));

	// Match height (1): 1280x720 screen -> canvas height stays 1080
	canvas.SetMatchWidthOrHeight(1.0f);
	canvas.SetScreenSize({ 1280.0f, 720.0f });
	CHECK(Near(canvas.GetCanvasSize().y, 1080.0f));

	// World space ignores the screen: canvas is the reference resolution, scale 1
	canvas.SetRenderMode(CCanvas::ERenderMode::WORLD_SPACE);
	CHECK(Near(canvas.GetScaleFactor(), 1.0f));
	CHECK(NearV(rect.GetResolvedRect().size, V2(1920.0f, 1080.0f)));
}

static void TestAnchorsAndNesting()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("Canvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	canvas.SetRenderMode(CCanvas::ERenderMode::SCREEN_SPACE_OVERLAY);
	canvas.SetReferenceResolution({ 800.0f, 600.0f });
	canvas.SetMatchWidthOrHeight(0.0f);
	auto& rootRect = canvasActor.AddComponent<CRectTransform>();
	StretchWithMargin(rootRect, 10.0f);

	// Stretched panel inside the canvas, then a centered 100x50 child inside the panel
	Actor& panel = scene.CreateActor("Panel");
	panel.SetParent(canvasActor);
	auto& panelRect = panel.AddComponent<CRectTransform>();
	StretchWithMargin(panelRect, 20.0f);

	Actor& button = scene.CreateActor("Button");
	button.SetParent(panel);
	auto& buttonRect = button.AddComponent<CRectTransform>();
	buttonRect.SetAnchorMin({ 0.5f, 0.5f });
	buttonRect.SetAnchorMax({ 0.5f, 0.5f });
	buttonRect.SetPivot({ 0.5f, 0.5f });
	buttonRect.SetSizeDelta({ 100.0f, 50.0f });
	buttonRect.SetAnchoredPosition({ 0.0f, 0.0f });

	canvas.SetScreenSize({ 800.0f, 600.0f });
	// Min is expressed in the parent's space: root sits at 10 inside the canvas, panel at 20 inside the root
	CHECK(NearV(rootRect.GetResolvedRect().min, V2(10.0f, 10.0f)));
	CHECK(NearV(rootRect.GetResolvedRect().size, V2(780.0f, 580.0f)));
	CHECK(NearV(panelRect.GetResolvedRect().size, V2(740.0f, 540.0f)));
	CHECK(NearV(panelRect.GetResolvedRect().min, V2(20.0f, 20.0f)));

	// Centered child: 740/2 - 50 = 320 on x, 540/2 - 25 = 245 on y, relative to the panel
	auto buttonRes = buttonRect.GetResolvedRect();
	CHECK(NearV(buttonRes.size, V2(100.0f, 50.0f)));
	CHECK(NearV(buttonRes.min, V2(320.0f, 245.0f)));

	// Resize: screen 1000x500 with match width -> canvas 800x400. The centered button keeps its size
	// and stays centered in the stretched panel
	canvas.SetScreenSize({ 1000.0f, 500.0f });
	CHECK(NearV(canvas.GetCanvasSize(), V2(800.0f, 400.0f)));
	CHECK(NearV(rootRect.GetResolvedRect().size, V2(780.0f, 380.0f)));
	CHECK(NearV(panelRect.GetResolvedRect().size, V2(740.0f, 340.0f)));
	CHECK(NearV(buttonRect.GetResolvedRect().size, V2(100.0f, 50.0f)));
	CHECK(NearV(buttonRect.GetResolvedRect().min, V2(320.0f, 145.0f)));
}

static void TestMultipleCanvasesAndSorting()
{
	OvCore::SceneSystem::Scene scene;
	std::vector<CCanvas*> canvases;
	std::vector<Actor*> actors;
	const int orders[] = { 5, -1, 2 };
	for (int order : orders)
	{
		Actor& actor = scene.CreateActor("Canvas");
		auto& canvas = actor.AddComponent<CCanvas>();
		canvas.SetSortingOrder(order);
		canvas.SetReferenceResolution({ 640.0f, 480.0f });
		canvas.SetScreenSize({ 640.0f, 480.0f });
		actor.AddComponent<CRectTransform>();
		canvases.push_back(&canvas);
		actors.push_back(&actor);
	}

	std::sort(canvases.begin(), canvases.end(), [](const CCanvas* a, const CCanvas* b) { return a->GetSortingOrder() < b->GetSortingOrder(); });
	CHECK(canvases[0]->GetSortingOrder() == -1);
	CHECK(canvases[1]->GetSortingOrder() == 2);
	CHECK(canvases[2]->GetSortingOrder() == 5);

	// Each canvas resolves its own hierarchy independently: a child under the last canvas
	// resolves against that canvas only
	Actor& child = scene.CreateActor("Child");
	child.SetParent(*actors[2]);
	auto& childRect = child.AddComponent<CRectTransform>();
	StretchWithMargin(childRect, 0.0f);
	// actors[] keeps creation order; canvases[] was re-sorted, so compare against the actor's own canvas
	CHECK(childRect.FindCanvas() == actors[2]->GetComponent<CCanvas>());
	// The parent actor has its own default RectTransform (100x100): it takes precedence over the canvas
	CHECK(NearV(childRect.GetResolvedRect().size, V2(100.0f, 100.0f)));
}

static void TestCacheInvalidation()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("Canvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	canvas.SetReferenceResolution({ 800.0f, 600.0f });
	canvas.SetMatchWidthOrHeight(0.0f);
	canvas.SetScreenSize({ 800.0f, 600.0f });
	auto& rect = canvasActor.AddComponent<CRectTransform>();
	StretchWithMargin(rect, 0.0f);

	CHECK(NearV(rect.GetResolvedRect().size, V2(800.0f, 600.0f)));
	// Same inputs must give the same cached result
	CHECK(NearV(rect.GetResolvedRect().size, V2(800.0f, 600.0f)));

	// Local change invalidates the cache
	rect.SetSizeDelta({ -100.0f, 0.0f });
	CHECK(NearV(rect.GetResolvedRect().size, V2(700.0f, 600.0f)));

	// Parent-size change (aspect change: canvas becomes 800x400) invalidates the cache
	canvas.SetScreenSize({ 1000.0f, 500.0f });
	CHECK(NearV(rect.GetResolvedRect().size, V2(700.0f, 400.0f)));
}

static void TestSerializationRoundTrip()
{
	tinyxml2::XMLDocument doc;
	auto* root = doc.NewElement("actors");
	doc.InsertFirstChild(root);

	{
		OvCore::SceneSystem::Scene source;
		Actor& canvasActor = source.CreateActor("Canvas");
		auto& canvas = canvasActor.AddComponent<CCanvas>();
		canvas.SetRenderMode(CCanvas::ERenderMode::SCREEN_SPACE_CAMERA);
		canvas.SetReferenceResolution({ 1280.0f, 720.0f });
		canvas.SetMatchWidthOrHeight(0.25f);
		canvas.SetSortingOrder(7);
		canvas.SetPlaneDistance(3.5f);
		canvas.SetPixelsPerUnit(64.0f);
		auto& rect = canvasActor.AddComponent<CRectTransform>();
		rect.SetAnchorMin({ 0.1f, 0.2f });
		rect.SetAnchorMax({ 0.9f, 0.8f });
		rect.SetPivot({ 0.25f, 0.75f });
		rect.SetAnchoredPosition({ 12.0f, -4.0f });
		rect.SetSizeDelta({ 33.0f, 21.0f });
		rect.SetLocalRotation(45.0f);
		rect.SetLocalScale({ 2.0f, 0.5f });

		canvasActor.OnSerialize(doc, root);
	}

	{
		OvCore::SceneSystem::Scene target;
		Actor& loaded = target.CreateActor("placeholder");
		auto* node = root->FirstChildElement("actor");
		CHECK(node != nullptr);
		loaded.OnDeserialize(doc, node);

		auto* canvas = loaded.GetComponent<CCanvas>();
		auto* rect = loaded.GetComponent<CRectTransform>();
		CHECK(canvas != nullptr && rect != nullptr);
		if (canvas && rect)
		{
			CHECK(canvas->GetRenderMode() == CCanvas::ERenderMode::SCREEN_SPACE_CAMERA);
			CHECK(NearV(canvas->GetReferenceResolution(), V2(1280.0f, 720.0f)));
			CHECK(Near(canvas->GetMatchWidthOrHeight(), 0.25f));
			CHECK(canvas->GetSortingOrder() == 7);
			CHECK(Near(canvas->GetPlaneDistance(), 3.5f));
			CHECK(Near(canvas->GetPixelsPerUnit(), 64.0f));

			CHECK(NearV(rect->GetSpec().anchorMin, V2(0.1f, 0.2f)));
			CHECK(NearV(rect->GetSpec().anchorMax, V2(0.9f, 0.8f)));
			CHECK(NearV(rect->GetSpec().pivot, V2(0.25f, 0.75f)));
			CHECK(NearV(rect->GetSpec().anchoredPosition, V2(12.0f, -4.0f)));
			CHECK(NearV(rect->GetSpec().sizeDelta, V2(33.0f, 21.0f)));
			CHECK(Near(rect->GetLocalRotation(), 45.0f));
			CHECK(NearV(rect->GetLocalScale(), V2(2.0f, 0.5f)));
		}
	}
}

static void TestLegacySceneWithoutUI()
{
	// A scene written before UI existed has no rect/canvas components and must still load
	const char* legacy =
		"<actor><name>Legacy</name><tag>Untagged</tag><active>1</active><id>1</id><guid>1</guid>"
		"<prefab_source></prefab_source><prefab_node_guid>0</prefab_node_guid><parent>-1</parent>"
		"<components><component><type>class OvCore::ECS::Components::CTransform</type>"
		"<data></data></component></components></actor>";

	tinyxml2::XMLDocument doc;
	CHECK(doc.Parse(legacy) == tinyxml2::XML_SUCCESS);
	OvCore::SceneSystem::Scene scene;
	Actor& actor = scene.CreateActor("placeholder");
	actor.OnDeserialize(doc, doc.FirstChildElement("actor"));
	CHECK(actor.GetComponent<CRectTransform>() == nullptr);
	CHECK(actor.GetComponent<CCanvas>() == nullptr);
}

static void TestSafeRemoval()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("Canvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	canvas.SetReferenceResolution({ 800.0f, 600.0f });
	canvas.SetMatchWidthOrHeight(0.0f);
	canvas.SetScreenSize({ 800.0f, 600.0f });
	auto& canvasRect = canvasActor.AddComponent<CRectTransform>();
	StretchWithMargin(canvasRect, 0.0f);

	Actor& child = scene.CreateActor("Child");
	child.SetParent(canvasActor);
	auto& childRect = child.AddComponent<CRectTransform>();
	StretchWithMargin(childRect, 0.0f);
	CHECK(NearV(childRect.GetResolvedRect().size, V2(800.0f, 600.0f)));

	// Removing the canvas must not leave dangling references: the child resolves against nothing
	CHECK(canvasActor.RemoveComponent(canvas));
	CHECK(canvasActor.GetComponent<CCanvas>() == nullptr);
	CHECK(childRect.FindCanvas() == nullptr);
	CHECK(NearV(childRect.GetResolvedRect().size, V2(0.0f, 0.0f)));

	// Removing the parent rect detaches the child from it without crashing
	CHECK(canvasActor.RemoveComponent(canvasRect));
	CHECK(childRect.GetParentRect() == nullptr);
	CHECK(NearV(childRect.GetResolvedRect().size, V2(0.0f, 0.0f)));
}

static void TestCanvasFrameCollection()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("Canvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	canvas.SetReferenceResolution({ 800.0f, 600.0f });
	canvas.SetMatchWidthOrHeight(0.0f);
	canvas.SetScreenSize({ 800.0f, 600.0f });
	auto& canvasRect = canvasActor.AddComponent<CRectTransform>();
	StretchWithMargin(canvasRect, 0.0f);

	// Centered 100x50 image: x in [350, 450], y in [275, 325] of an 800x600 canvas
	Actor& image = scene.CreateActor("Image");
	image.SetParent(canvasActor);
	auto& imageRect = image.AddComponent<CRectTransform>();
	imageRect.SetAnchorMin({ 0.5f, 0.5f });
	imageRect.SetAnchorMax({ 0.5f, 0.5f });
	imageRect.SetSizeDelta({ 100.0f, 50.0f });
	auto& redImage = image.AddComponent<CUIImage>();
	redImage.SetColor({ 1.0f, 0.0f, 0.0f, 1.0f });

	// Panel stretched with margin 20, with a stretched image inside it (nested transform)
	Actor& panel = scene.CreateActor("Panel");
	panel.SetParent(canvasActor);
	StretchWithMargin(panel.AddComponent<CRectTransform>(), 20.0f);
	Actor& inner = scene.CreateActor("Inner");
	inner.SetParent(panel);
	StretchWithMargin(inner.AddComponent<CRectTransform>(), 0.0f);
	inner.AddComponent<CUIImage>().SetColor({ 0.0f, 0.0f, 1.0f, 1.0f });

	OvCore::UI::UIBatchBuilder frame;
	OvCore::UI::BuildCanvasFrame(canvasActor, frame);
	CHECK(frame.QuadCount() == 2);
	CHECK(frame.Vertices().size() == 8);
	CHECK(frame.Batches().size() == 1 && frame.Batches()[0].indexCount == 12);

	const auto& v = frame.Vertices();
	// First quad: the centered image (traversal order = child order)
	CHECK(Near(v[0].x, -0.125f) && Near(v[0].y, -50.0f / 600.0f));
	CHECK(Near(v[2].x, 0.125f) && Near(v[2].y, 50.0f / 600.0f));
	CHECK(v[0].color == 0xFF0000FFu); // opaque red, R in the lowest byte
	// Second quad: the nested image covers the panel [20, 780] x [20, 580]
	CHECK(Near(v[4].x, 20.0f / 800.0f * 2.0f - 1.0f) && Near(v[4].y, 20.0f / 600.0f * 2.0f - 1.0f));
	CHECK(Near(v[6].x, 780.0f / 800.0f * 2.0f - 1.0f) && Near(v[6].y, 580.0f / 600.0f * 2.0f - 1.0f));
	CHECK(v[4].color == 0xFFFF0000u); // opaque blue

	// Inactive images are skipped
	image.SetActive(false);
	OvCore::UI::BuildCanvasFrame(canvasActor, frame);
	CHECK(frame.QuadCount() == 1);

	// Deactivating an ancestor hides the whole subtree, including active images
	image.SetActive(true);
	panel.SetActive(false);
	OvCore::UI::BuildCanvasFrame(canvasActor, frame);
	CHECK(frame.QuadCount() == 1);
	panel.SetActive(true);

	// An actor without a canvas yields an empty frame, never a stale one
	Actor& plain = scene.CreateActor("Plain");
	OvCore::UI::BuildCanvasFrame(plain, frame);
	CHECK(frame.QuadCount() == 0 && frame.Vertices().empty());
}

static void TestTextFrame()
{
	OvCore::SceneSystem::Scene scene;
	Actor& canvasActor = scene.CreateActor("TextCanvas");
	auto& canvas = canvasActor.AddComponent<CCanvas>();
	canvas.SetReferenceResolution({ 800.0f, 600.0f });
	canvas.SetMatchWidthOrHeight(0.0f);
	canvas.SetScreenSize({ 800.0f, 600.0f });
	StretchWithMargin(canvasActor.AddComponent<CRectTransform>(), 0.0f);

	// Text box of 200x50 centered in the canvas: x in [300, 500], y in [275, 325]
	Actor& label = scene.CreateActor("Label");
	label.SetParent(canvasActor);
	auto& labelRect = label.AddComponent<CRectTransform>();
	labelRect.SetAnchorMin({ 0.5f, 0.5f });
	labelRect.SetAnchorMax({ 0.5f, 0.5f });
	labelRect.SetSizeDelta({ 200.0f, 50.0f });
	auto& text = label.AddComponent<CUIText>();
	text.SetFontPath("Resources/Engine/Fonts/Roboto-Regular.ttf");
	text.SetPixelSize(32);
	text.SetText("AB");

	auto font = OvCore::UI::UIFont::Load("Resources/Engine/Fonts/Roboto-Regular.ttf", 32);
	CHECK(font != nullptr);
	if (!font) return;

	// Fake atlas identity, so the test does not need a GPU texture
	const OvCore::UI::UIFontResolver resolver = [&](const std::string& p_path, uint32_t p_size) -> OvCore::UI::UIFontHandle
	{
		if (p_path == "Resources/Engine/Fonts/Roboto-Regular.ttf" && p_size == 32)
		{
			return { font.get(), 7 };
		}
		return {};
	};

	OvCore::UI::UIBatchBuilder frame;
	OvCore::UI::BuildCanvasFrame(canvasActor, frame, resolver);
	CHECK(frame.QuadCount() == 2);
	CHECK(frame.Batches().size() == 1 && frame.Batches()[0].textureKey == 7);

	// Without a resolver, text is skipped
	OvCore::UI::BuildCanvasFrame(canvasActor, frame);
	CHECK(frame.QuadCount() == 0);

	// An unresolved font skips the text too
	OvCore::UI::BuildCanvasFrame(canvasActor, frame, [](const std::string&, uint32_t) { return OvCore::UI::UIFontHandle{}; });
	CHECK(frame.QuadCount() == 0);

	// Every glyph vertex stays inside the text box (small tolerance for bearings)
	OvCore::UI::BuildCanvasFrame(canvasActor, frame, resolver);
	const float minX = (300.0f - 2.0f) / 800.0f * 2.0f - 1.0f, maxX = (500.0f + 2.0f) / 800.0f * 2.0f - 1.0f;
	const float minY = (275.0f - 2.0f) / 600.0f * 2.0f - 1.0f, maxY = (325.0f + 2.0f) / 600.0f * 2.0f - 1.0f;
	bool inside = !frame.Vertices().empty();
	for (const auto& v : frame.Vertices()) inside = inside && v.x >= minX && v.x <= maxX && v.y >= minY && v.y <= maxY;
	CHECK(inside);

	// Inactive text is skipped
	label.SetActive(false);
	OvCore::UI::BuildCanvasFrame(canvasActor, frame, resolver);
	CHECK(frame.QuadCount() == 0);
}

int main()
{
	TestCanvasScaling();
	TestAnchorsAndNesting();
	TestMultipleCanvasesAndSorting();
	TestCacheInvalidation();
	TestSerializationRoundTrip();
	TestLegacySceneWithoutUI();
	TestSafeRemoval();
	TestCanvasFrameCollection();
	TestTextFrame();

	std::printf("%d/%d checks passed\n", g_checks - g_failures, g_checks);
	return g_failures == 0 ? 0 : 1;
}
