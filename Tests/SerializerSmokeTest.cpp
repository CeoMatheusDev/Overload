/**
* @project: Overload
* @licence: MIT
*
* Standalone smoke test for OvCore::Helpers::Serializer round-trips.
* Exercises: bit-exact float serialization (9 significant digits), vector/quaternion/matrix/color
* round-trips (including the alpha-channel regression), integer extremes, missing-element defaults
* of the returning overloads, null-node safety, and malformed uint64 content.
*
* Build (from repo root, --gc-sections drops the resource-manager sections of Serializer.cpp
* that this test does not exercise):
*
*   g++ -std=c++20 -O1 -pthread -ffunction-sections -fdata-sections \
*     -ISources/OvCore/include -ISources/OvMaths/include -ISources/OvTools/include \
*     -ISources/OvRendering/include -ISources/OvAudio/include -ISources/OvUI/include \
*     -ISources/OvPhysics/include -ISources/OvWindowing/include \
*     -IDependencies/tinyxml2/include -IDependencies/baregl/include \
*     -IDependencies/stb_image/include -IDependencies/freetype/include \
*     -IDependencies/assimp/include -IDependencies/soloud/include \
*     -IDependencies/glfw/include -IDependencies/ImGui/include \
*     Tests/SerializerSmokeTest.cpp \
*     Sources/OvCore/src/OvCore/Helpers/Serializer.cpp \
*     Sources/OvUI/src/OvUI/Types/Color.cpp \
*     $(find Sources/OvMaths/src -name '*.cpp') \
*     Dependencies/tinyxml2/src/tinyxml2.cpp \
*     -Wl,--gc-sections -o serializer_smoke_test
*
* Run: ./serializer_smoke_test   (exit code 0 = all checks passed)
*/

#include <bit>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>

#include <tinyxml2.h>

#include <OvCore/Helpers/Serializer.h>

using OvCore::Helpers::Serializer;

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool p_condition, const char* p_name)
	{
		++g_checks;
		if (!p_condition)
		{
			++g_failures;
			std::printf("FAIL %s\n", p_name);
		}
		else
		{
			std::printf("PASS %s\n", p_name);
		}
	}

	uint32_t FloatBits(float p_value) { return std::bit_cast<uint32_t>(p_value); }
	float BitsFloat(uint32_t p_bits) { return std::bit_cast<float>(p_bits); }

	/* Serializes through a document + printer, then re-parses it (full save/load cycle) */
	template<typename F>
	std::string SerializeWith(F p_fn)
	{
		tinyxml2::XMLDocument doc;
		tinyxml2::XMLElement* root = doc.NewElement("root");
		doc.InsertEndChild(root);
		p_fn(doc, root);

		tinyxml2::XMLPrinter printer;
		doc.Print(&printer);
		return printer.CStr();
	}

	struct Parsed
	{
		tinyxml2::XMLDocument doc;
		tinyxml2::XMLElement* root = nullptr;

		explicit Parsed(const std::string& p_xml)
			: root(nullptr)
		{
			doc.Parse(p_xml.c_str());
			root = doc.FirstChildElement("root");
		}
	};

	template<typename F>
	Parsed RoundTrip(F p_fn)
	{
		return Parsed(SerializeWith(p_fn));
	}

	bool FloatRoundTrips(float p_value)
	{
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeFloat(doc, root, "v", p_value);
		});
		float out = 0.0f;
		Serializer::DeserializeFloat(parsed.doc, parsed.root, "v", out);
		return FloatBits(out) == FloatBits(p_value);
	}
}

int main()
{
	/* ---- Float precision: tinyxml2's %.8g is lossy, Serializer must use %.9g ---- */
	{
		const float values[] = {
			0.1f, 1.0f / 3.0f, 123456.789f, 0.123456789f, 1e-30f, 3.4028235e38f,
			-98765.4321f, 0.0f, -0.0f, 1e-45f, 6.02214076e23f, 2.5f, -1.17549435e-38f
		};
		bool ok = true;
		for (float v : values)
			ok = ok && FloatRoundTrips(v);
		Check(ok, "Float round-trip bit-exact (fixed values)");
	}
	{
		uint32_t state = 0x12345678u;
		int failures = 0;
		for (int i = 0; i < 5000; ++i)
		{
			state = state * 1664525u + 1013904223u;
			const uint32_t exponent = (state >> 23) & 0xFFu;
			if (exponent == 0xFFu)
				continue; /* skip NaN/Inf bit patterns */
			if (!FloatRoundTrips(BitsFloat(state)))
			{
				if (failures == 0)
					std::printf("  first mismatch at bits 0x%08X\n", state);
				++failures;
			}
		}
		Check(failures == 0, "Float round-trip bit-exact (5000 random bit patterns)");
	}

	/* ---- Compound types ---- */
	{
		const OvMaths::FVector3 in(1.25f, -0.5f, 123456.789f);
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeVec3(doc, root, "v", in);
		});
		OvMaths::FVector3 out;
		Serializer::DeserializeVec3(parsed.doc, parsed.root, "v", out);
		Check(FloatBits(out.x) == FloatBits(in.x) && FloatBits(out.y) == FloatBits(in.y) && FloatBits(out.z) == FloatBits(in.z),
			"Vec3 round-trip bit-exact");
	}
	{
		const OvMaths::FVector2 in2(0.1f, -2.75f);
		const OvMaths::FVector4 in4(0.1f, 0.2f, 0.3f, 0.4f);
		const OvMaths::FQuaternion inQ(0.25f, -0.5f, 0.75f, 0.125f);
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeVec2(doc, root, "v2", in2);
			Serializer::SerializeVec4(doc, root, "v4", in4);
			Serializer::SerializeQuat(doc, root, "q", inQ);
		});
		OvMaths::FVector2 out2;
		OvMaths::FVector4 out4;
		OvMaths::FQuaternion outQ;
		Serializer::DeserializeVec2(parsed.doc, parsed.root, "v2", out2);
		Serializer::DeserializeVec4(parsed.doc, parsed.root, "v4", out4);
		Serializer::DeserializeQuat(parsed.doc, parsed.root, "q", outQ);
		Check(FloatBits(out2.x) == FloatBits(in2.x) && FloatBits(out2.y) == FloatBits(in2.y), "Vec2 round-trip bit-exact");
		Check(FloatBits(out4.x) == FloatBits(in4.x) && FloatBits(out4.y) == FloatBits(in4.y) &&
			FloatBits(out4.z) == FloatBits(in4.z) && FloatBits(out4.w) == FloatBits(in4.w), "Vec4 round-trip bit-exact");
		Check(FloatBits(outQ.x) == FloatBits(inQ.x) && FloatBits(outQ.y) == FloatBits(inQ.y) &&
			FloatBits(outQ.z) == FloatBits(inQ.z) && FloatBits(outQ.w) == FloatBits(inQ.w), "Quaternion round-trip bit-exact");
	}
	{
		OvMaths::FMatrix4 in;
		for (uint32_t i = 0; i < 16; ++i)
			in.data[i] = 0.1f * static_cast<float>(i + 1) - 3.0f;
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeMat4(doc, root, "m", in);
		});
		OvMaths::FMatrix4 out;
		Serializer::DeserializeMat4(parsed.doc, parsed.root, "m", out);
		bool ok = true;
		for (uint32_t i = 0; i < 16; ++i)
			ok = ok && (FloatBits(out.data[i]) == FloatBits(in.data[i]));
		Check(ok, "Mat4 round-trip bit-exact");
	}

	/* ---- Color (regression: alpha was deserialized from a "q" element instead of "a") ---- */
	{
		const OvUI::Types::Color in(0.1f, 0.2f, 0.3f, 0.25f);
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeColor(doc, root, "c", in);
		});
		OvUI::Types::Color out(0.0f, 0.0f, 0.0f, 0.0f);
		Serializer::DeserializeColor(parsed.doc, parsed.root, "c", out);
		Check(FloatBits(out.r) == FloatBits(in.r) && FloatBits(out.g) == FloatBits(in.g) &&
			FloatBits(out.b) == FloatBits(in.b) && FloatBits(out.a) == FloatBits(in.a),
			"Color round-trip incl. alpha (regression)");
	}
	{
		Parsed parsed("<root><c><r>0.1</r><g>0.2</g><b>0.3</b><q>0.25</q></c></root>");
		OvUI::Types::Color out(0.0f, 0.0f, 0.0f, 0.0f);
		Serializer::DeserializeColor(parsed.doc, parsed.root, "c", out);
		Check(out.a == 0.25f, "Color legacy <q> alpha fallback");
	}
	{
		Parsed parsed("<root><c><r>0.1</r><g>0.2</g><b>0.3</b><a>0.5</a><q>0.25</q></c></root>");
		OvUI::Types::Color out(0.0f, 0.0f, 0.0f, 0.0f);
		Serializer::DeserializeColor(parsed.doc, parsed.root, "c", out);
		Check(out.a == 0.5f, "Color <a> takes precedence over <q>");
	}
	{
		Parsed parsed("<root><c><r>0.1</r><g>0.2</g><b>0.3</b></c></root>");
		OvUI::Types::Color out(0.0f, 0.0f, 0.0f, 0.75f);
		Serializer::DeserializeColor(parsed.doc, parsed.root, "c", out);
		Check(out.a == 0.75f, "Color missing alpha keeps current value");
	}

	/* ---- Scalars ---- */
	{
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeDouble(doc, root, "d", 3.141592653589793);
			Serializer::SerializeInt(doc, root, "i", -2147483647 - 1);
			Serializer::SerializeUint32(doc, root, "u32", 4294967295u);
			Serializer::SerializeInt64(doc, root, "i64", INT64_MIN);
			Serializer::SerializeUInt64(doc, root, "u64", UINT64_MAX);
			Serializer::SerializeBoolean(doc, root, "b1", true);
			Serializer::SerializeBoolean(doc, root, "b0", false);
		});
		Check(Serializer::DeserializeDouble(parsed.doc, parsed.root, "d") == 3.141592653589793, "Double round-trip exact");
		Check(Serializer::DeserializeInt(parsed.doc, parsed.root, "i") == INT32_MIN, "Int round-trip (INT32_MIN)");
		Check(Serializer::DeserializeUint32(parsed.doc, parsed.root, "u32") == 4294967295u, "Uint32 round-trip (max)");
		Check(Serializer::DeserializeInt64(parsed.doc, parsed.root, "i64") == INT64_MIN, "Int64 round-trip (INT64_MIN)");
		Check(Serializer::DeserializeUInt64(parsed.doc, parsed.root, "u64") == UINT64_MAX, "UInt64 round-trip (max)");
		Check(Serializer::DeserializeBoolean(parsed.doc, parsed.root, "b1") == true, "Bool true round-trip");
		Check(Serializer::DeserializeBoolean(parsed.doc, parsed.root, "b0") == false, "Bool false round-trip");
	}
	{
		const std::string special = "a<b> & \"quoted\" 'apos' > end";
		Parsed parsed = RoundTrip([&](tinyxml2::XMLDocument& doc, tinyxml2::XMLNode* root) {
			Serializer::SerializeString(doc, root, "s", special);
			Serializer::SerializeString(doc, root, "empty", "");
		});
		Check(Serializer::DeserializeString(parsed.doc, parsed.root, "s") == special, "String with XML-special chars round-trip");
		Check(Serializer::DeserializeString(parsed.doc, parsed.root, "empty") == "", "Empty string round-trip");
	}

	/* ---- Returning overloads must yield defaults (not uninitialized memory) when the element is missing ---- */
	{
		Parsed parsed("<root></root>");
		bool ok = true;
		ok = ok && Serializer::DeserializeBoolean(parsed.doc, parsed.root, "missing") == false;
		ok = ok && Serializer::DeserializeFloat(parsed.doc, parsed.root, "missing") == 0.0f;
		ok = ok && Serializer::DeserializeDouble(parsed.doc, parsed.root, "missing") == 0.0;
		ok = ok && Serializer::DeserializeInt(parsed.doc, parsed.root, "missing") == 0;
		ok = ok && Serializer::DeserializeUint32(parsed.doc, parsed.root, "missing") == 0u;
		ok = ok && Serializer::DeserializeInt64(parsed.doc, parsed.root, "missing") == 0;
		ok = ok && Serializer::DeserializeUInt64(parsed.doc, parsed.root, "missing") == 0u;
		const OvMaths::FVector3 v = Serializer::DeserializeVec3(parsed.doc, parsed.root, "missing");
		ok = ok && v.x == 0.0f && v.y == 0.0f && v.z == 0.0f;
		Check(ok, "Returning overloads return defaults for missing elements");
	}

	/* ---- Null-node safety ---- */
	{
		tinyxml2::XMLDocument doc;
		tinyxml2::XMLElement* root = doc.NewElement("root");
		doc.InsertEndChild(root);

		float f = 42.0f;
		std::string str = "keep";
		OvMaths::FVector3 vec(1.0f, 2.0f, 3.0f);
		Serializer::DeserializeFloat(doc, nullptr, "x", f);
		Serializer::DeserializeString(doc, nullptr, "x", str);
		Serializer::DeserializeVec3(doc, nullptr, "x", vec);
		Check(f == 42.0f && str == "keep" && vec.x == 1.0f && vec.y == 2.0f && vec.z == 3.0f,
			"Deserialize with null node leaves outputs untouched");

		Serializer::SerializeString(doc, nullptr, "x", "y");
		Serializer::SerializeFloat(doc, nullptr, "x", 1.0f);
		Check(root->FirstChildElement() == nullptr, "Serialize with null node is a no-op (no crash)");
	}

	/* ---- Malformed uint64 content must not throw ---- */
	{
		const char* cases[] = {
			"<root><v>not_a_number</v></root>",
			"<root><v></v></root>",
			"<root><v>99999999999999999999999999999</v></root>",
			"<root><v>12x34</v></root>"
		};
		bool ok = true;
		for (int i = 0; i < 4; ++i)
		{
			Parsed parsed(cases[i]);
			uint64_t out = 777;
			try
			{
				Serializer::DeserializeUInt64(parsed.doc, parsed.root, "v", out);
			}
			catch (...)
			{
				ok = false;
			}
			/* "12x34" parses the leading 12 (stoull semantics); the others must leave the sentinel alone */
			ok = ok && (out == (i == 3 ? 12u : 777u));
		}
		Check(ok, "Malformed UInt64 content does not throw and preserves output");
	}

	std::printf("\n%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
