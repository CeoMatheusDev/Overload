/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

// Minimal Luau binding layer used by Overload. It replaces sol2: Luau does not
// expose luaL_ref-style userdata uservalues nor support the __gc metamethod, so
// engine types are registered as tagged userdata holding a pointer to the
// native object, with a destructor attached through lua_newuserdatadtor.

#include <lua.h>
#include <lualib.h>

#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace OvCore::Scripting::Luau
{
	/**
	* Header stored at the beginning of every userdata created by the binding
	* layer. "dtor" is null for references (the engine owns the object) and
	* points to a deleter for values (a copy is owned by Lua).
	*/
	struct UserdataHeader
	{
		void* ptr = nullptr;
		// Optional object owning "ptr" (e.g. a std::shared_ptr kept alive by
		// the userdata). When null, "dtor" receives "ptr" instead.
		void* owner = nullptr;
		void (*dtor)(void*) = nullptr;
	};

	// ---------------------------------------------------------------------
	// Type traits
	// ---------------------------------------------------------------------

	template<typename T>
	struct IsStdString : std::false_type {};
	template<>
	struct IsStdString<std::string> : std::true_type {};

	template<typename T>
	struct IsOptional : std::false_type {};
	template<typename T>
	struct IsOptional<std::optional<T>> : std::true_type {};

	template<typename T>
	struct IsStdVector : std::false_type {};
	template<typename T, typename A>
	struct IsStdVector<std::vector<T, A>> : std::true_type {};

	template<typename T>
	struct IsSharedPtr : std::false_type {};
	template<typename T>
	struct IsSharedPtr<std::shared_ptr<T>> : std::true_type {};

	template<typename T>
	struct IsReferenceWrapper : std::false_type {};
	template<typename T>
	struct IsReferenceWrapper<std::reference_wrapper<T>> : std::true_type {};

	template<typename T>
	struct IsNativeValue : std::bool_constant<
		IsStdString<T>::value ||
		IsOptional<T>::value ||
		IsStdVector<T>::value ||
		IsSharedPtr<T>::value ||
		IsReferenceWrapper<T>::value> {};

	template<typename T>
	struct IsBindableClass : std::bool_constant<
		std::is_class_v<T> && !IsNativeValue<T>::value> {};

	template<typename T>
	struct IsMemberPointer : std::false_type {};
	template<typename R, typename C, typename... A>
	struct IsMemberPointer<R(C::*)(A...)> : std::true_type {};
	template<typename R, typename C, typename... A>
	struct IsMemberPointer<R(C::*)(A...) const> : std::true_type {};

	template<typename F>
	struct FunctionTraits;

	template<typename R, typename... A>
	struct FunctionTraits<R(*)(A...)>
	{
		using Ret = R;
		using Args = std::tuple<A...>;
	};

	template<typename R, typename C, typename... A>
	struct FunctionTraits<R(C::*)(A...)>
	{
		using Ret = R;
		using Args = std::tuple<A...>;
		using Class = C;
	};

	template<typename R, typename C, typename... A>
	struct FunctionTraits<R(C::*)(A...) const>
	{
		using Ret = R;
		using Args = std::tuple<A...>;
		using Class = C;
	};

	template<typename F, typename = void>
	struct CallableTraits : FunctionTraits<F>
	{
	};

	template<typename R, typename... A>
	struct CallableTraits<R(*)(A...), void> : FunctionTraits<R(*)(A...)>
	{
	};

	template<typename F>
	struct CallableTraits<F, std::void_t<decltype(&F::operator())>>
		: FunctionTraits<decltype(&F::operator())>
	{
	};

	/**
	* Set of callables exposed as a single Lua function. The first candidate
	* whose parameter types and arity match the call is used, mirroring the
	* sol::overload behaviour the previous bindings relied on.
	*/
	template<typename... Fs>
	struct OverloadSet
	{
		using Tuple = std::tuple<Fs...>;
		Tuple fns;
	};

	template<typename T>
	struct IsOverloadSet : std::false_type {};
	template<typename... Fs>
	struct IsOverloadSet<OverloadSet<Fs...>> : std::true_type {};

	template<typename... Fs>
	OverloadSet<std::decay_t<Fs>...> Overload(Fs&&... p_fns)
	{
		return { std::tuple<std::decay_t<Fs>...>{ std::forward<Fs>(p_fns)... } };
	}

	// ---------------------------------------------------------------------
	// Type names and metatables (implemented in LuauBinding.cpp)
	// ---------------------------------------------------------------------

	template<typename T>
	const char*& TypeNameStorage()
	{
		static const char* name = nullptr;
		return name;
	}

	template<typename T>
	const char* TypeName()
	{
		const char* name = TypeNameStorage<T>();
		return name ? name : "userdata";
	}

	/**
	* Returns true when the value at p_index is a userdata whose metatable is
	* p_type or one of its registered bases.
	*/
	bool HasUserdataBase(lua_State* p_state, int p_index, const char* p_type);

	/**
	* Pushes the metatable registered for p_type.
	*/
	void PushMetatable(lua_State* p_state, const char* p_type);

	void PushReference(lua_State* p_state, void* p_ptr, const char* p_type);
	void PushOwnedValue(lua_State* p_state, void* p_ptr, const char* p_type, void (*p_dtor)(void*));
	/**
	* Pushes a reference to p_ptr while keeping p_owner alive alongside the
	* userdata. The destructor receives p_owner, not p_ptr.
	*/
	void PushOwnedReference(lua_State* p_state, void* p_ptr, void* p_owner, const char* p_type,
		void (*p_dtor)(void*));

	/**
	* Assigns the metatable registered for T to the userdata at p_index.
	*/
	template<typename T>
	void SetMetatable(lua_State* p_state, int p_index)
	{
		PushMetatable(p_state, TypeName<T>());
		if (lua_istable(p_state, -1))
			lua_setmetatable(p_state, p_index);
		else
			lua_pop(p_state, 1);
	}

	/**
	* Checks that the value at p_index is a T (or a registered derived type)
	* and returns the pointer stored in the userdata.
	*/
	template<typename T>
	T* Check(lua_State* p_state, int p_index)
	{
		const char* name = TypeName<T>();

		if (lua_type(p_state, p_index) != LUA_TUSERDATA)
			luaL_typeerrorL(p_state, p_index, name);

		if (!HasUserdataBase(p_state, p_index, name))
			luaL_typeerrorL(p_state, p_index, name);

		auto* header = static_cast<UserdataHeader*>(lua_touserdata(p_state, p_index));
		return static_cast<T*>(header->ptr);
	}

	/**
	* Returns true when the value at p_index is exactly a T (ignoring bases).
	*/
	template<typename T>
	bool Is(lua_State* p_state, int p_index)
	{
		if (lua_type(p_state, p_index) != LUA_TUSERDATA)
			return false;

		if (!lua_getmetatable(p_state, p_index))
			return false;

		lua_getfield(p_state, -1, "__type");
		const char* typeName = lua_tostring(p_state, -1);
		const bool matches = typeName && std::strcmp(typeName, TypeName<T>()) == 0;
		lua_pop(p_state, 2);
		return matches;
	}

	/**
	* Reads a T stored in a userdata.
	*/
	template<typename T>
	T& To(lua_State* p_state, int p_index)
	{
		return *Check<T>(p_state, p_index);
	}

	// ---------------------------------------------------------------------
	// Push helpers
	// ---------------------------------------------------------------------

	template<typename T>
	void PushValue(lua_State* p_state, T&& p_value);

	template<typename T>
	void PushRef(lua_State* p_state, const T* p_ptr);

	template<typename R, typename V>
	int EmitReturn(lua_State* p_state, V&& p_value);

	template<typename T>
	void PushValueImpl(lua_State* p_state, T&& p_value)
	{
		using U = std::remove_cv_t<std::remove_reference_t<T>>;

		if constexpr (std::is_same_v<U, bool>)
		{
			lua_pushboolean(p_state, p_value);
		}
		else if constexpr (std::is_enum_v<U>)
		{
			lua_pushinteger(p_state, static_cast<int>(p_value));
		}
		else if constexpr (std::is_same_v<U, int64_t> || std::is_same_v<U, uint64_t>)
		{
			lua_pushinteger64(p_state, static_cast<int64_t>(p_value));
		}
		else if constexpr (std::is_integral_v<U>)
		{
			lua_pushinteger(p_state, static_cast<int>(p_value));
		}
		else if constexpr (std::is_floating_point_v<U>)
		{
			lua_pushnumber(p_state, static_cast<double>(p_value));
		}
		else if constexpr (IsStdString<U>::value)
		{
			lua_pushlstring(p_state, p_value.data(), p_value.size());
		}
		else if constexpr (std::is_same_v<U, const char*> || std::is_same_v<U, char*>)
		{
			if (p_value)
				lua_pushstring(p_state, p_value);
			else
				lua_pushnil(p_state);
		}
		else if constexpr (IsOptional<U>::value)
		{
			if (p_value.has_value())
				PushValue(p_state, *p_value);
			else
				lua_pushnil(p_state);
		}
		else if constexpr (IsReferenceWrapper<U>::value)
		{
			PushRef(p_state, std::addressof(p_value.get()));
		}
		else if constexpr (IsStdVector<U>::value)
		{
			using Element = typename U::value_type;
			lua_createtable(p_state, static_cast<int>(p_value.size()), 0);
			int index = 1;
			for (const auto& element : p_value)
			{
				PushValue(p_state, element);
				lua_rawseti(p_state, -2, index++);
			}
		}
		else if constexpr (IsSharedPtr<U>::value)
		{
			if (p_value)
				PushRef(p_state, p_value.get());
			else
				lua_pushnil(p_state);
		}
		else if constexpr (std::is_pointer_v<U>)
		{
			if (p_value)
				PushReference(p_state, const_cast<void*>(static_cast<const void*>(p_value)),
					TypeName<std::remove_cv_t<std::remove_pointer_t<U>>>());
			else
				lua_pushnil(p_state);
		}
		else
		{
			static_assert(std::is_class_v<U>, "Unsupported value type for Luau binding");
			auto* copy = new U(std::forward<T>(p_value));
			PushOwnedValue(p_state, copy, TypeName<U>(), [](void* p_data) { delete static_cast<U*>(p_data); });
		}
	}

	template<typename T>
	void PushValue(lua_State* p_state, T&& p_value)
	{
		PushValueImpl<T>(p_state, std::forward<T>(p_value));
	}

	template<typename T>
	void PushRef(lua_State* p_state, const T* p_ptr)
	{
		PushReference(p_state, const_cast<T*>(p_ptr), TypeName<T>());
	}

	/**
	* Pushes a Lua-owned copy of p_value.
	*/
	template<typename T>
	void PushOwned(lua_State* p_state, T p_value)
	{
		PushValue(p_state, std::move(p_value));
	}

	// ---------------------------------------------------------------------
	// Argument storage / reading
	// ---------------------------------------------------------------------

	template<typename T>
	struct ArgStorage
	{
		using U = std::remove_cv_t<std::remove_reference_t<T>>;
		using type = std::conditional_t<
			std::is_reference_v<T> && std::is_class_v<U> && !IsNativeValue<U>::value,
			U*,
			U>;
	};

	template<typename A, typename S>
	decltype(auto) Unwrap(S& p_storage)
	{
		if constexpr (std::is_reference_v<A> && std::is_pointer_v<S>)
			return static_cast<std::remove_reference_t<A>&>(*p_storage);
		else
			return (p_storage);
	}

	template<typename T>
	typename ArgStorage<T>::type ReadArg(lua_State* p_state, int p_index)
	{
		using U = std::remove_cv_t<std::remove_reference_t<T>>;

		if constexpr (IsOptional<U>::value)
		{
			if (lua_isnoneornil(p_state, p_index))
				return U{};
			return U(ReadArg<typename U::value_type>(p_state, p_index));
		}
		else if constexpr (IsStdString<U>::value)
		{
			size_t length = 0;
			const char* value = luaL_checklstring(p_state, p_index, &length);
			return U(value, length);
		}
		else if constexpr (std::is_same_v<U, const char*>)
		{
			return luaL_checkstring(p_state, p_index);
		}
		else if constexpr (std::is_same_v<U, char*>)
		{
			return const_cast<char*>(luaL_checkstring(p_state, p_index));
		}
		else if constexpr (std::is_same_v<U, bool>)
		{
			return static_cast<bool>(luaL_checkboolean(p_state, p_index));
		}
		else if constexpr (std::is_enum_v<U>)
		{
			return static_cast<U>(luaL_checkinteger(p_state, p_index));
		}
		else if constexpr (std::is_same_v<U, int64_t> || std::is_same_v<U, uint64_t>)
		{
			return static_cast<U>(luaL_checkinteger64(p_state, p_index));
		}
		else if constexpr (std::is_integral_v<U>)
		{
			if constexpr (std::is_unsigned_v<U>)
				return static_cast<U>(luaL_checkunsigned(p_state, p_index));
			else
				return static_cast<U>(luaL_checkinteger(p_state, p_index));
		}
		else if constexpr (std::is_floating_point_v<U>)
		{
			return static_cast<U>(luaL_checknumber(p_state, p_index));
		}
		else if constexpr (std::is_pointer_v<U>)
		{
			if (lua_isnoneornil(p_state, p_index))
				return static_cast<U>(nullptr);
			using Pointed = std::remove_cv_t<std::remove_pointer_t<U>>;
			return static_cast<U>(Check<Pointed>(p_state, p_index));
		}
		else if constexpr (std::is_reference_v<T>)
		{
			return Check<U>(p_state, p_index);
		}
		else
		{
			return *Check<U>(p_state, p_index);
		}
	}

	// ---------------------------------------------------------------------
	// Overload matching
	// ---------------------------------------------------------------------

	template<typename A>
	constexpr bool IsRequiredArg()
	{
		using U = std::remove_cv_t<std::remove_reference_t<A>>;
		return !IsOptional<U>::value;
	}

	template<typename A>
	bool ArgMatches(lua_State* p_state, int p_index)
	{
		using U = std::remove_cv_t<std::remove_reference_t<A>>;

		if constexpr (IsOptional<U>::value)
		{
			return lua_isnoneornil(p_state, p_index) ||
				ArgMatches<typename U::value_type>(p_state, p_index);
		}
		else if constexpr (std::is_same_v<U, bool>)
		{
			return lua_type(p_state, p_index) == LUA_TBOOLEAN;
		}
		else if constexpr (std::is_enum_v<U> || std::is_arithmetic_v<U>)
		{
			return lua_isnumber(p_state, p_index) != 0;
		}
		else if constexpr (std::is_same_v<U, std::string> ||
			std::is_same_v<U, const char*> || std::is_same_v<U, char*>)
		{
			return lua_type(p_state, p_index) == LUA_TSTRING;
		}
		else if constexpr (std::is_pointer_v<U>)
		{
			if (lua_isnoneornil(p_state, p_index))
				return true;
			using Pointed = std::remove_cv_t<std::remove_pointer_t<U>>;
			return lua_type(p_state, p_index) == LUA_TUSERDATA &&
				HasUserdataBase(p_state, p_index, TypeName<Pointed>());
		}
		else if constexpr (std::is_class_v<U>)
		{
			return lua_type(p_state, p_index) == LUA_TUSERDATA &&
				HasUserdataBase(p_state, p_index, TypeName<U>());
		}
		else
		{
			return true;
		}
	}

	template<typename... A>
	bool MatchesArgs(lua_State* p_state, int p_first, std::tuple<A...>*)
	{
		const int actual = lua_gettop(p_state) - p_first + 1;
		constexpr int total = static_cast<int>(sizeof...(A));
		constexpr int required = (0 + ... + (IsRequiredArg<A>() ? 1 : 0));

		if (actual < required || actual > total)
			return false;

		bool matches = true;
		int index = 0;
		(void)std::initializer_list<int>{
			(matches = matches && (index >= actual || ArgMatches<A>(p_state, p_first + index)),
				++index, 0)...
		};
		return matches;
	}

	template<typename F>
	bool MatchesCallable(lua_State* p_state, int p_first)
	{
		using Args = typename CallableTraits<F>::Args;
		return MatchesArgs(p_state, p_first, static_cast<Args*>(nullptr));
	}

	// ---------------------------------------------------------------------
	// Function thunks
	// ---------------------------------------------------------------------

	template<typename F, typename R, typename... A, size_t... I>
	int CallFreeTuple(lua_State* p_state, F& p_fn, int p_first, std::tuple<A...>*,
		std::index_sequence<I...>)
	{
		using Storage = std::tuple<typename ArgStorage<A>::type...>;
		Storage args{ ReadArg<A>(p_state, p_first + static_cast<int>(I))... };

		if constexpr (std::is_void_v<R>)
		{
			std::apply([&](auto&... values) { p_fn(Unwrap<A>(values)...); }, args);
			return 0;
		}
		else
		{
			decltype(auto) result = std::apply(
				[&](auto&... values) -> decltype(auto) { return p_fn(Unwrap<A>(values)...); },
				args
			);
			return EmitReturn<R>(p_state, std::forward<decltype(result)>(result));
		}
	}

	template<typename F>
	int CallFree(lua_State* p_state, F& p_fn, int p_first)
	{
		using Traits = CallableTraits<F>;
		using Args = typename Traits::Args;
		using R = typename Traits::Ret;
		return CallFreeTuple<F, R>(p_state, p_fn, p_first, static_cast<Args*>(nullptr),
			std::make_index_sequence<std::tuple_size_v<Args>>{});
	}

	template<typename F, typename C, typename R, typename... A, size_t... I>
	int CallMemberTuple(lua_State* p_state, C* p_self, F& p_fn, int p_first, std::tuple<A...>*,
		std::index_sequence<I...>)
	{
		using Storage = std::tuple<typename ArgStorage<A>::type...>;
		Storage args{ ReadArg<A>(p_state, p_first + static_cast<int>(I))... };

		if constexpr (std::is_void_v<R>)
		{
			std::apply([&](auto&... values) { std::invoke(p_fn, p_self, Unwrap<A>(values)...); }, args);
			return 0;
		}
		else
		{
			decltype(auto) result = std::apply(
				[&](auto&... values) -> decltype(auto) {
					return std::invoke(p_fn, p_self, Unwrap<A>(values)...);
				},
				args
			);
			return EmitReturn<R>(p_state, std::forward<decltype(result)>(result));
		}
	}

	template<typename F>
	int CallMember(lua_State* p_state, F& p_fn, int p_first)
	{
		using Traits = FunctionTraits<F>;
		using C = typename Traits::Class;
		using Args = typename Traits::Args;
		using R = typename Traits::Ret;
		C* self = Check<C>(p_state, 1);
		return CallMemberTuple<F, C, R>(p_state, self, p_fn, p_first, static_cast<Args*>(nullptr),
			std::make_index_sequence<std::tuple_size_v<Args>>{});
	}

	template<typename F>
	int InvokeCallable(lua_State* p_state, F& p_fn, int p_first)
	{
		if constexpr (IsMemberPointer<F>::value)
			return CallMember(p_state, p_fn, p_first);
		else
			return CallFree(p_state, p_fn, p_first);
	}

	template<typename F>
	int FreeThunk(lua_State* p_state)
	{
		auto* fn = static_cast<F*>(lua_tolightuserdata(p_state, lua_upvalueindex(1)));
		return CallFree(p_state, *fn, 1);
	}

	template<typename F>
	int MemberThunk(lua_State* p_state)
	{
		auto* fn = static_cast<F*>(lua_tolightuserdata(p_state, lua_upvalueindex(1)));
		return CallMember(p_state, *fn, 2);
	}

	template<typename Set, size_t... I>
	int TryOverloads(lua_State* p_state, Set& p_set, int p_first, std::index_sequence<I...>)
	{
		int result = -1;
		bool matched = false;

		(void)std::initializer_list<int>{
			(matched = matched || [&]() {
				auto& fn = std::get<I>(p_set.fns);
				if (MatchesCallable<std::decay_t<decltype(fn)>>(p_state, p_first))
				{
					result = InvokeCallable(p_state, fn, p_first);
					return true;
				}
				return false;
			}(), 0)...
		};

		if (!matched)
		{
			luaL_error(p_state, "no matching overload");
			return 0;
		}

		return result;
	}

	template<typename Set>
	int OverloadThunk(lua_State* p_state)
	{
		auto* set = static_cast<Set*>(lua_tolightuserdata(p_state, lua_upvalueindex(1)));
		using First = std::tuple_element_t<0, typename Set::Tuple>;
		constexpr int first = IsMemberPointer<First>::value ? 2 : 1;
		return TryOverloads(p_state, *set, first,
			std::make_index_sequence<std::tuple_size_v<typename Set::Tuple>>{});
	}

	/**
	* Pushes a Lua callable wrapping any supported C++ callable.
	* Member function pointers receive the object as their first argument.
	*/
	template<typename F>
	void PushCallable(lua_State* p_state, F p_fn)
	{
		using Stored = std::decay_t<F>;
		auto* heap = new Stored(std::move(p_fn));
		lua_pushlightuserdata(p_state, heap);

		if constexpr (IsOverloadSet<Stored>::value)
			lua_pushcclosure(p_state, &OverloadThunk<Stored>, "overload", 1);
		else if constexpr (IsMemberPointer<Stored>::value)
			lua_pushcclosure(p_state, &MemberThunk<Stored>, "method", 1);
		else
			lua_pushcclosure(p_state, &FreeThunk<Stored>, "function", 1);
	}

	// ---------------------------------------------------------------------
	// Return emission
	// ---------------------------------------------------------------------

	template<typename R, typename V>
	int EmitReturn(lua_State* p_state, V&& p_value)
	{
		using U = std::remove_cv_t<std::remove_reference_t<R>>;

		if constexpr (std::is_reference_v<R> && IsBindableClass<U>::value)
			PushRef<U>(p_state, std::addressof(p_value));
		else if constexpr (IsSharedPtr<U>::value)
		{
			if (p_value)
			{
				using Pointee = std::remove_cv_t<typename U::element_type>;
				auto* holder = new U(std::forward<V>(p_value));
				PushOwnedReference(p_state, holder->get(), holder, TypeName<Pointee>(),
					[](void* p_data) { delete static_cast<U*>(p_data); });
			}
			else
			{
				lua_pushnil(p_state);
			}
		}
		else
			PushValue(p_state, std::forward<V>(p_value));

		return 1;
	}

	// ---------------------------------------------------------------------
	// Field helpers
	// ---------------------------------------------------------------------

	template<typename T>
	struct IsWritableField : std::bool_constant<
		!IsStdVector<T>::value &&
		!IsOptional<T>::value &&
		!IsSharedPtr<T>::value &&
		!IsReferenceWrapper<T>::value> {};

	template<typename C, typename M>
	int FieldGetThunk(lua_State* p_state)
	{
		using MemberPtr = M C::*;
		auto* member = static_cast<MemberPtr*>(lua_tolightuserdata(p_state, lua_upvalueindex(1)));
		C* self = Check<C>(p_state, 1);
		M& value = self->**member;

		if constexpr (std::is_pointer_v<M>)
			PushValue(p_state, value);
		else if constexpr (IsBindableClass<M>::value)
			PushRef<M>(p_state, std::addressof(value));
		else
			PushValue(p_state, value);

		return 1;
	}

	template<typename C, typename M>
	int FieldSetThunk(lua_State* p_state)
	{
		using MemberPtr = M C::*;
		auto* member = static_cast<MemberPtr*>(lua_tolightuserdata(p_state, lua_upvalueindex(1)));
		C* self = Check<C>(p_state, 1);
		self->**member = ReadArg<M>(p_state, 2);
		return 0;
	}

	// ---------------------------------------------------------------------
	// Class builder
	// ---------------------------------------------------------------------

	class ClassBuilderBase
	{
	protected:
		lua_State* m_state = nullptr;
		const char* m_name = nullptr;
		const char* m_baseName = nullptr;
		int m_classRef = LUA_NOREF;
		int m_methodsRef = LUA_NOREF;
		int m_gettersRef = LUA_NOREF;
		int m_settersRef = LUA_NOREF;
		int m_metasRef = LUA_NOREF;
		int m_ctorRef = LUA_NOREF;
		bool m_registered = false;

	protected:
		ClassBuilderBase(lua_State* p_state, const char* p_name, const char* p_baseName);
		~ClassBuilderBase();
		ClassBuilderBase(const ClassBuilderBase&) = delete;
		ClassBuilderBase& operator=(const ClassBuilderBase&) = delete;

		void Register();

		/**
		* Stores the value at the top of the stack in the registry table p_ref
		* under p_name, then pops that value.
		*/
		void StoreIn(int p_ref, const char* p_name);

		/**
		* Stores a C function (without upvalues) as the type constructor.
		*/
		void SetCtor(lua_CFunction p_thunk);
	};

	template<typename C>
	class ClassBuilder : public ClassBuilderBase
	{
	public:
		ClassBuilder(lua_State* p_state, const char* p_name, const char* p_baseName = nullptr) :
			ClassBuilderBase(p_state, p_name, p_baseName)
		{
			TypeNameStorage<C>() = p_name;
		}

		/**
		* Registers a member function, static function or lambda.
		*/
		template<typename F>
		ClassBuilder& Method(const char* p_name, F p_fn)
		{
			PushCallable(m_state, std::move(p_fn));
			StoreIn(m_methodsRef, p_name);
			return *this;
		}

		/**
		* Registers a raw C function as a method.
		*/
		ClassBuilder& Method(const char* p_name, lua_CFunction p_thunk)
		{
			lua_pushcfunction(m_state, p_thunk, p_name);
			StoreIn(m_methodsRef, p_name);
			return *this;
		}

		/**
		* Registers a getter (and, when possible, a setter) for a member.
		*/
		template<typename M>
		ClassBuilder& Field(const char* p_name, M C::*p_member)
		{
			using MemberPtr = M C::*;

			auto* getter = new MemberPtr(p_member);
			lua_pushlightuserdata(m_state, getter);
			lua_pushcclosure(m_state, (&FieldGetThunk<C, M>), p_name, 1);
			StoreIn(m_gettersRef, p_name);

			if constexpr (IsWritableField<M>::value)
			{
				auto* setter = new MemberPtr(p_member);
				lua_pushlightuserdata(m_state, setter);
				lua_pushcclosure(m_state, (&FieldSetThunk<C, M>), p_name, 1);
				StoreIn(m_settersRef, p_name);
			}

			return *this;
		}

		/**
		* Registers a value or function on the type table (e.g. Vector3.Zero()).
		*/
		template<typename F>
		ClassBuilder& Static(const char* p_name, F p_fn)
		{
			lua_getref(m_state, m_classRef);
			const int tableIndex = lua_absindex(m_state, -1);
			PushCallable(m_state, std::move(p_fn));
			lua_setfield(m_state, tableIndex, p_name);
			lua_pop(m_state, 1);
			return *this;
		}

		/**
		* Registers a metamethod (e.g. "__add").
		*/
		template<typename F>
		ClassBuilder& Meta(const char* p_name, F p_fn)
		{
			PushCallable(m_state, std::move(p_fn));
			StoreIn(m_metasRef, p_name);
			return *this;
		}

		/**
		* Registers the constructor. The function receives constructor
		* arguments directly (no self) and must push a new value.
		*/
		ClassBuilder& Ctor(lua_CFunction p_thunk)
		{
			SetCtor(p_thunk);
			return *this;
		}
	};

	template<typename C>
	ClassBuilder<C> Class(lua_State* p_state, const char* p_name, const char* p_baseName = nullptr)
	{
		return ClassBuilder<C>(p_state, p_name, p_baseName);
	}

	/**
	* Registers a class without any exposed member. Useful for engine owned
	* types that are only passed around by scripts (models, textures, ...).
	*/
	template<typename C>
	void RegisterOpaque(lua_State* p_state, const char* p_name)
	{
		Class<C>(p_state, p_name);
		// The temporary builder registers the metatable when it goes out of
		// scope at the end of the full expression.
	}

	// ---------------------------------------------------------------------
	// Miscellaneous helpers
	// ---------------------------------------------------------------------

	/**
	* Creates a global table and lets the caller fill it.
	*/
	void PushTable(lua_State* p_state, const char* p_name);

	/**
	* Sets a callable field on the table at p_index.
	*/
	template<typename F>
	void SetField(lua_State* p_state, int p_index, const char* p_name, F p_fn)
	{
		p_index = lua_absindex(p_state, p_index);
		PushCallable(p_state, std::move(p_fn));
		lua_setfield(p_state, p_index, p_name);
	}

	/**
	* Sets a global callable.
	*/
	template<typename F>
	void SetGlobal(lua_State* p_state, const char* p_name, F p_fn)
	{
		PushCallable(p_state, std::move(p_fn));
		lua_setglobal(p_state, p_name);
	}

	/**
	* Registers a global enum table (Name.VALUE = integer).
	*/
	template<typename E>
	void RegisterEnum(lua_State* p_state, const char* p_name,
		std::initializer_list<std::pair<const char*, E>> p_values)
	{
		lua_newtable(p_state);
		for (const auto& [name, value] : p_values)
		{
			lua_pushinteger(p_state, static_cast<int>(value));
			lua_setfield(p_state, -2, name);
		}
		lua_setglobal(p_state, p_name);
	}
}
