/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <string>

#include <OvMaths/FVector2.h>
#include <OvMaths/FVector3.h>
#include <OvMaths/FVector4.h>
#include <OvMaths/FMatrix3.h>
#include <OvMaths/FMatrix4.h>
#include <OvMaths/FQuaternion.h>

#include <OvCore/Scripting/Lua/LuauBinding.h>

namespace
{
	using namespace OvMaths;
	using OvCore::Scripting::Luau::Overload;
	using OvCore::Scripting::Luau::TypeName;

	// Type(...) goes through the class table's __call, which receives the
	// class table itself as first argument. Type.new(...) does not.
	void StripClassArgument(lua_State* p_state)
	{
		if (lua_istable(p_state, 1))
			lua_remove(p_state, 1);
	}

	int Vector2Ctor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FVector2());
			return 1;
		case 2:
			OvCore::Scripting::Luau::PushValue(p_state, FVector2(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2))));
			return 1;
		default:
			luaL_error(p_state, "Vector2 expects 0 or 2 arguments"); return 0;
		}
	}

	int Vector3Ctor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FVector3());
			return 1;
		case 3:
			OvCore::Scripting::Luau::PushValue(p_state, FVector3(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2)),
				static_cast<float>(luaL_checknumber(p_state, 3))));
			return 1;
		default:
			luaL_error(p_state, "Vector3 expects 0 or 3 arguments"); return 0;
		}
	}

	int Vector4Ctor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FVector4());
			return 1;
		case 4:
			OvCore::Scripting::Luau::PushValue(p_state, FVector4(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2)),
				static_cast<float>(luaL_checknumber(p_state, 3)),
				static_cast<float>(luaL_checknumber(p_state, 4))));
			return 1;
		default:
			luaL_error(p_state, "Vector4 expects 0 or 4 arguments"); return 0;
		}
	}

	int Matrix3Ctor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FMatrix3());
			return 1;
		case 1:
			OvCore::Scripting::Luau::PushValue(p_state, FMatrix3(
				static_cast<float>(luaL_checknumber(p_state, 1))));
			return 1;
		case 9:
			OvCore::Scripting::Luau::PushValue(p_state, FMatrix3(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2)),
				static_cast<float>(luaL_checknumber(p_state, 3)),
				static_cast<float>(luaL_checknumber(p_state, 4)),
				static_cast<float>(luaL_checknumber(p_state, 5)),
				static_cast<float>(luaL_checknumber(p_state, 6)),
				static_cast<float>(luaL_checknumber(p_state, 7)),
				static_cast<float>(luaL_checknumber(p_state, 8)),
				static_cast<float>(luaL_checknumber(p_state, 9))));
			return 1;
		default:
			luaL_error(p_state, "Matrix3 expects 0, 1 or 9 arguments"); return 0;
		}
	}

	int Matrix4Ctor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FMatrix4());
			return 1;
		case 16:
			OvCore::Scripting::Luau::PushValue(p_state, FMatrix4(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2)),
				static_cast<float>(luaL_checknumber(p_state, 3)),
				static_cast<float>(luaL_checknumber(p_state, 4)),
				static_cast<float>(luaL_checknumber(p_state, 5)),
				static_cast<float>(luaL_checknumber(p_state, 6)),
				static_cast<float>(luaL_checknumber(p_state, 7)),
				static_cast<float>(luaL_checknumber(p_state, 8)),
				static_cast<float>(luaL_checknumber(p_state, 9)),
				static_cast<float>(luaL_checknumber(p_state, 10)),
				static_cast<float>(luaL_checknumber(p_state, 11)),
				static_cast<float>(luaL_checknumber(p_state, 12)),
				static_cast<float>(luaL_checknumber(p_state, 13)),
				static_cast<float>(luaL_checknumber(p_state, 14)),
				static_cast<float>(luaL_checknumber(p_state, 15)),
				static_cast<float>(luaL_checknumber(p_state, 16))));
			return 1;
		default:
			luaL_error(p_state, "Matrix4 expects 0 or 16 arguments"); return 0;
		}
	}

	int QuaternionCtor(lua_State* p_state)
	{
		StripClassArgument(p_state);
		switch (lua_gettop(p_state))
		{
		case 0:
			OvCore::Scripting::Luau::PushValue(p_state, FQuaternion());
			return 1;
		case 1:
			if (lua_type(p_state, 1) == LUA_TUSERDATA)
				OvCore::Scripting::Luau::PushValue(p_state,
					FQuaternion(*OvCore::Scripting::Luau::Check<FVector3>(p_state, 1)));
			else
				OvCore::Scripting::Luau::PushValue(p_state,
					FQuaternion(static_cast<float>(luaL_checknumber(p_state, 1))));
			return 1;
		case 4:
			OvCore::Scripting::Luau::PushValue(p_state, FQuaternion(
				static_cast<float>(luaL_checknumber(p_state, 1)),
				static_cast<float>(luaL_checknumber(p_state, 2)),
				static_cast<float>(luaL_checknumber(p_state, 3)),
				static_cast<float>(luaL_checknumber(p_state, 4))));
			return 1;
		default:
			luaL_error(p_state, "Quaternion expects 0, 1 or 4 arguments"); return 0;
		}
	}
}

void BindLuaMath(lua_State* p_luaState)
{
	using namespace OvMaths;
	using OvCore::Scripting::Luau::Class;

	// Vector2
	Class<FVector2>(p_luaState, "Vector2")
		.Ctor(&Vector2Ctor)
		.Meta("__add", &FVector2::operator+)
		.Meta("__sub", static_cast<FVector2(FVector2::*)(const FVector2&) const>(&FVector2::operator-))
		.Meta("__unm", static_cast<FVector2(FVector2::*)() const>(&FVector2::operator-))
		.Meta("__mul", &FVector2::operator*)
		.Meta("__div", &FVector2::operator/)
		.Meta("__tostring", [](const FVector2& target) {
			return "(" + std::to_string(target.x) + "," + std::to_string(target.y) + ")";
		})
		.Field("x", &FVector2::x)
		.Field("y", &FVector2::y)
		.Static("One", []() { return FVector2::One; })
		.Static("Zero", []() { return FVector2::Zero; })
		.Method("Length", &FVector2::Length)
		.Method("Dot", &FVector2::Dot)
		.Method("Normalize", &FVector2::Normalize)
		.Method("Lerp", &FVector2::Lerp)
		.Method("AngleBetween", &FVector2::AngleBetween);

	// Vector3
	Class<FVector3>(p_luaState, "Vector3")
		.Ctor(&Vector3Ctor)
		.Meta("__add", &FVector3::operator+)
		.Meta("__sub", static_cast<FVector3(FVector3::*)(const FVector3&) const>(&FVector3::operator-))
		.Meta("__unm", static_cast<FVector3(FVector3::*)() const>(&FVector3::operator-))
		.Meta("__mul", Overload(
			static_cast<FVector3(FVector3::*)(float) const>(&FVector3::operator*),
			static_cast<FVector3(FVector3::*)(const FVector3&) const>(&FVector3::operator*)))
		.Meta("__div", &FVector3::operator/)
		.Meta("__tostring", [](const FVector3& target) {
			return "(" + std::to_string(target.x) + "," + std::to_string(target.y) + "," + std::to_string(target.z) + ")";
		})
		.Field("x", &FVector3::x)
		.Field("y", &FVector3::y)
		.Field("z", &FVector3::z)
		.Static("One", []() { return FVector3::One; })
		.Static("Zero", []() { return FVector3::Zero; })
		.Static("Forward", []() { return FVector3::Forward; })
		.Static("Up", []() { return FVector3::Up; })
		.Static("Right", []() { return FVector3::Right; })
		.Static("Backward", []() { return -FVector3::Forward; })
		.Static("Down", []() { return -FVector3::Up; })
		.Static("Left", []() { return -FVector3::Right; })
		.Method("Length", &FVector3::Length)
		.Method("Dot", &FVector3::Dot)
		.Method("Cross", &FVector3::Cross)
		.Method("Normalize", &FVector3::Normalize)
		.Method("Lerp", &FVector3::Lerp)
		.Method("AngleBetween", &FVector3::AngleBetween)
		.Method("Distance", &FVector3::Distance);

	// Vector4
	Class<FVector4>(p_luaState, "Vector4")
		.Ctor(&Vector4Ctor)
		.Meta("__add", &FVector4::operator+)
		.Meta("__sub", static_cast<FVector4(FVector4::*)(const FVector4&) const>(&FVector4::operator-))
		.Meta("__unm", static_cast<FVector4(FVector4::*)() const>(&FVector4::operator-))
		.Meta("__mul", &FVector4::operator*)
		.Meta("__div", &FVector4::operator/)
		.Meta("__tostring", [](const FVector4& target) {
			return "(" + std::to_string(target.x) + "," + std::to_string(target.y) + "," +
				std::to_string(target.z) + "," + std::to_string(target.w) + ")";
		})
		.Field("x", &FVector4::x)
		.Field("y", &FVector4::y)
		.Field("z", &FVector4::z)
		.Field("w", &FVector4::w)
		.Static("One", []() { return FVector4::One; })
		.Static("Zero", []() { return FVector4::Zero; })
		.Method("Length", &FVector4::Length)
		.Method("Dot", &FVector4::Dot)
		.Method("Normalize", &FVector4::Normalize)
		.Method("Lerp", &FVector4::Lerp);

	// Matrix3
	Class<FMatrix3>(p_luaState, "Matrix3")
		.Ctor(&Matrix3Ctor)
		.Meta("__add", &FMatrix3::operator+)
		.Meta("__sub", &FMatrix3::operator-)
		.Meta("__mul", Overload(
			static_cast<FMatrix3(FMatrix3::*)(float) const>(&FMatrix3::operator*),
			static_cast<FVector3(FMatrix3::*)(const FVector3&) const>(&FMatrix3::operator*),
			static_cast<FMatrix3(FMatrix3::*)(const FMatrix3&) const>(&FMatrix3::operator*)))
		.Meta("__div", Overload(
			static_cast<FMatrix3(FMatrix3::*)(float) const>(&FMatrix3::operator/),
			static_cast<FMatrix3(FMatrix3::*)(const FMatrix3&) const>(&FMatrix3::operator/)))
		.Meta("__tostring", [](const FMatrix3&) { return std::string("Can't show matrix as string for now"); })
		.Static("Identity", []() { return FMatrix3::Identity; })
		.Method("IsIdentity", &FMatrix3::IsIdentity)
		.Method("Determinant", &FMatrix3::Determinant)
		.Method("Transpose", &FMatrix3::Transpose)
		.Method("Cofactor", &FMatrix3::Cofactor)
		.Method("Minor", &FMatrix3::Minor)
		.Method("Adjoint", &FMatrix3::Adjoint)
		.Method("Inverse", &FMatrix3::Inverse)
		.Method("Translation", &FMatrix3::Translation)
		.Method("Translate", &FMatrix3::Translate)
		.Method("Rotation", &FMatrix3::Rotation)
		.Method("Rotate", &FMatrix3::Rotate)
		.Method("Scaling", &FMatrix3::Scaling)
		.Method("Scale", &FMatrix3::Scale)
		.Method("GetRow", &FMatrix3::GetRow)
		.Method("GetColumn", &FMatrix3::GetColumn)
		.Method("Get", [](FMatrix3& target, int row, int col) { return target(row, col); })
		.Method("Set", [](FMatrix3& target, int row, int col, float value) { target(row, col) = value; });

	// Matrix4
	Class<FMatrix4>(p_luaState, "Matrix4")
		.Ctor(&Matrix4Ctor)
		.Meta("__add", &FMatrix4::operator+)
		.Meta("__sub", Overload(
			static_cast<FMatrix4(FMatrix4::*)(float) const>(&FMatrix4::operator-),
			static_cast<FMatrix4(FMatrix4::*)(const FMatrix4&) const>(&FMatrix4::operator-)))
		.Meta("__mul", Overload(
			static_cast<FMatrix4(FMatrix4::*)(float) const>(&FMatrix4::operator*),
			static_cast<FVector4(FMatrix4::*)(const FVector4&) const>(&FMatrix4::operator*),
			static_cast<FMatrix4(FMatrix4::*)(const FMatrix4&) const>(&FMatrix4::operator*)))
		.Meta("__div", Overload(
			static_cast<FMatrix4(FMatrix4::*)(float) const>(&FMatrix4::operator/),
			static_cast<FMatrix4(FMatrix4::*)(const FMatrix4&) const>(&FMatrix4::operator/)))
		.Meta("__tostring", [](const FMatrix4&) { return std::string("Can't show matrix as string for now"); })
		.Static("Identity", []() { return FMatrix4::Identity; })
		.Method("IsIdentity", &FMatrix4::IsIdentity)
		.Method("Determinant", &FMatrix4::Determinant)
		.Method("Transpose", &FMatrix4::Transpose)
		.Method("Minor", &FMatrix4::GetMinor)
		.Method("Inverse", &FMatrix4::Inverse)
		.Method("Translation", &FMatrix4::Translation)
		.Method("Translate", &FMatrix4::Translate)
		.Method("RotationOnAxisX", &FMatrix4::RotationOnAxisX)
		.Method("RotateOnAxisX", &FMatrix4::RotateOnAxisX)
		.Method("RotationOnAxisY", &FMatrix4::RotationOnAxisY)
		.Method("RotateOnAxisY", &FMatrix4::RotateOnAxisY)
		.Method("RotationOnAxisZ", &FMatrix4::RotationOnAxisZ)
		.Method("RotateOnAxisZ", &FMatrix4::RotateOnAxisZ)
		.Method("RotationYXZ", &FMatrix4::RotationYXZ)
		.Method("RotateYXZ", &FMatrix4::RotateYXZ)
		.Method("Rotation", &FMatrix4::Rotation)
		.Method("Rotate", &FMatrix4::Rotate)
		.Method("Scaling", &FMatrix4::Scaling)
		.Method("Scale", &FMatrix4::Scale)
		.Method("GetRow", &FMatrix4::GetRow)
		.Method("GetColumn", &FMatrix4::GetColumn)
		.Method("CreatePerspective", &FMatrix4::CreatePerspective)
		.Method("CreateView", &FMatrix4::CreateView)
		.Method("CreateFrustum", &FMatrix4::CreateFrustum)
		.Method("Get", [](FMatrix4& target, int row, int col) { return target(row, col); })
		.Method("Set", [](FMatrix4& target, int row, int col, float value) { target(row, col) = value; });

	// Quaternion
	Class<FQuaternion>(p_luaState, "Quaternion")
		.Ctor(&QuaternionCtor)
		.Meta("__add", &FQuaternion::operator+)
		.Meta("__sub", &FQuaternion::operator-)
		.Meta("__div", &FQuaternion::operator/)
		.Meta("__mul", Overload(
			static_cast<FQuaternion(FQuaternion::*)(const float) const>(&FQuaternion::operator*),
			static_cast<FQuaternion(FQuaternion::*)(const FQuaternion&) const>(&FQuaternion::operator*),
			static_cast<FMatrix3(FQuaternion::*)(const FMatrix3&) const>(&FQuaternion::operator*),
			static_cast<FVector3(FQuaternion::*)(const FVector3&) const>(&FQuaternion::operator*)))
		.Meta("__tostring", [](const FQuaternion& target) {
			return "(" + std::to_string(target.x) + "," + std::to_string(target.y) + "," +
				std::to_string(target.z) + "," + std::to_string(target.w) + ")";
		})
		.Method("IsIdentity", &FQuaternion::IsIdentity)
		.Method("IsPure", &FQuaternion::IsPure)
		.Method("IsNormalized", &FQuaternion::IsNormalized)
		.Method("Dot", &FQuaternion::DotProduct)
		.Method("Normalize", &FQuaternion::Normalize)
		.Method("Length", &FQuaternion::Length)
		.Method("LengthSquare", &FQuaternion::LengthSquare)
		.Method("GetAngle", &FQuaternion::GetAngle)
		.Method("GetRotationAxis", &FQuaternion::GetRotationAxis)
		.Method("Inverse", &FQuaternion::Inverse)
		.Method("Conjugate", &FQuaternion::Conjugate)
		.Method("Square", &FQuaternion::Square)
		.Method("GetAxisAndAngle", &FQuaternion::GetAxisAndAngle)
		.Method("AngularDistance", &FQuaternion::AngularDistance)
		.Method("Lerp", &FQuaternion::Lerp)
		.Method("Slerp", &FQuaternion::Slerp)
		.Method("Nlerp", &FQuaternion::Nlerp)
		.Method("RotatePoint", Overload(
			static_cast<FVector3(*)(const FVector3&, const FQuaternion&)>(&FQuaternion::RotatePoint),
			static_cast<FVector3(*)(const FVector3&, const FQuaternion&, const FVector3&)>(&FQuaternion::RotatePoint)))
		.Method("EulerAngles", &FQuaternion::EulerAngles)
		.Method("ToMatrix3", &FQuaternion::ToMatrix3)
		.Method("ToMatrix4", &FQuaternion::ToMatrix4)
		.Field("x", &FQuaternion::x)
		.Field("y", &FQuaternion::y)
		.Field("z", &FQuaternion::z)
		.Field("w", &FQuaternion::w);
}
