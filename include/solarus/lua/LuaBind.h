/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef SOLARUS_LUA_BIND_H
#define SOLARUS_LUA_BIND_H

#include "solarus/lua/LuaContext.h"
#include <cstring>

namespace Solarus {

namespace LuaBind {

/**
 * \brief Disables C to Lua conversion when used as a return value.
 *
 * Used with LuaToC functions, if this is their return type then the usual
 * conversion of return type to Lua type will not take place. Instead the
 * values already on the stack will be used.
 */
struct OnStack {
  int count;
};

/**
 * \brief Represents a Lua nil value.
 */
struct Nil {};

/**
 * @brief Metafunction used to specify the marchalling of types that need repetitive conversion from-to-lua but aren't exportable
 *
 * Implementers must provide:
 *
 * Two static methods to marchal the argument/return type from/to the lua stack
 * - static T check_arg(lua_State * L, int index, const CheckContext& c);
 * - static void push(lua_State * L, const T& value);
 */
template<typename T>
struct Marshalling;

/**
 * \brief Class for constructing complex context information for error message.
 */
struct CheckContext {
  [[noreturn]] virtual void error(lua_State* L, const std::string& message) const = 0;
};

/**
 * @brief error free function, work around [[noreturn]] being only for free functions
 *
 * Calls ctx.error
 *
 * @param ctx a Context
 * @param L the lua state
 * @param sindex the stack index of the marshalling error
 * @param message the error message
 */
[[noreturn]] void error(const CheckContext& ctx, lua_State* L, int sindex, const std::string & message);

/**
 * @brief type_error free function, work around [[noreturn]] being only for free functions
 * @param ctx a Context
 * @param L the lua state
 * @param sindex the stack index of the marshalling error
 * @param type_name the name of the expected type
 */
[[noreturn]] void type_error(const CheckContext& ctx, lua_State* L, int sindex, const std::string& type_name);

/**
 * @brief Strong type asking a callback as argument
 *
 * Will use LuaTools::check_function
 */
struct Callback : public ScopedLuaRef{
    Callback(const ScopedLuaRef& ref) : ScopedLuaRef(ref) {}
    Callback(ScopedLuaRef&& ref) : ScopedLuaRef(std::move(ref)){}
    Callback() = default;
    Callback(Callback&&) = default;
    Callback(const Callback&) = default;
};

/**
 * \brief Wraps a C function so that it can be called from Lua.
 *
 * This is not a generic wrapper and is tied to the engine. The wrapping
 * roughly consists of three parts:
 *
 * 1.  Performs the boundary handling, which updates information inside
 *     LuaContext and prepares to handle any errors that may occur.
 * 2.  Read arguments from Lua and passes them to the wrapped function.
 * 3.  Push the return values from the wrapped function to Lua.
 *
 * The interface is based around types with direct Lua representations,
 * here called compatable types. These types are:
 * +   Reprsentations of Lua's primitive types: bool, int, double,
 *     const char * (or std::string) and Nil.
 * +   Enumerations with EnumInfoTraits defined.
 * +   The userdata types, repersented by a reference to ExportableToLua
 *     or one of its child types.
 * +   An optional version of one of the above.
 *     For primitive types and enumerations, wrap the type in std::optional.
 *     For userdata types, replace the reference with a pointer.
 *
 * The function should take compatable types as arguments. The wrapper will
 * read the Lua stack to get the arguments, causing an error in Lua if that
 * cannot be done. The optional types accept nil or none as a no-value
 * alternative, except for booleans where only none can be used.
 *
 * The first argument may be lua_State * or LuaContext &, in which case
 * the current context is passed. Instead the function can be a method,
 * in which case the receiver must be a userdata type.
 *
 * For the return type we expand compatable types to return compatable types:
 * +   Any compatable type.
 * +   unsigned int or std::optional<unsigned int>
 * +   A std::vector of a return compatable type.
 * +   A std::map from a return compatable type to another.
 *
 * The return type may be a return compatable type, a tuple of return
 * compatable types, void or OnStack.
 * The first three handle most cases where you want to return a fixed number
 * of return compatable types to Lua, the wrapper will handle the conversion.
 * For more complex cases, set up the stack with the return values and then
 * return an OnStack value containing the number of values to return.
 *
 * This can completely automate the interaction with Lua in some simple cases.
 * In the remaining cases, get a lua_State * or LuaContext & argument and, if
 * necessary, return an OnStack value. This allows for direct interaction
 * with the Lua stack.
 *
 * \param func_name A callable that matches the described requirements.
 * \return A lua_CFunction, that runs the provided function from Lua.
 */
#define LUA_TO_C_BIND(func_name) \
  ::Solarus::LuaBind::Private::LuaToC<decltype(func_name)>::call<func_name>

/**
 * \brief Wraps an overloaded C function so that it can be called from Lua.
 * \param func_type A callable type acceptable to LUA_TO_C_BIND.
 * \param func_name A callable of func_type.
 * \return A lua_CFunction, that runs the provided function from Lua.
 */
#define LUA_TO_C_BIND_AS(func_type, func_name) \
  ::Solarus::LuaBind::Private::LuaToC<func_type>::call<func_name>

/**
 * \brief Binds a C++ event handler for registration in an entity event table.
 *
 * The C→Lua counterpart of LUA_TO_C_BIND. Use it in an EntityEventReg
 * initialiser list, exactly as LUA_TO_C_BIND is used in a luaL_Reg list:
 *
 *   { "on_open_failed", C_TO_LUA_BIND(on_open_failed) }
 *
 * The result is an EntityEventPlaceholder (a common function-pointer type).
 * fire_entity_event<Entity, Args...> casts it back to the exact original
 * function type before calling, so the dispatch is fully type-safe.
 *
 * \param func_name A static event-handler function.
 * \return An EntityEventPlaceholder storing the function's address.
 */
#define C_TO_LUA_BIND(func_name) \
  reinterpret_cast<::Solarus::LuaContext::EntityEventPlaceholder>(func_name)

}

}

#include "solarus/lua/LuaBind.inl"

namespace Solarus {

/**
 * \brief Calls a Lua event on an entity through the registered handler.
 *
 * Looks up the event in the registry (populated by register_entity_events()).
 * If not registered — because the event was gated behind a quest-format check
 * that was not met — returns false immediately.
 *
 * The stored EntityEventPlaceholder is cast back to the exact original function
 * type `bool(*)(LuaContext&, Entity&, Args&...)` before calling, so dispatch is
 * fully type-safe: a type mismatch would be a compile error at the call site.
 *
 * \param entity_type Registry key (the entity's EntityType).
 * \param event_name  Lua method name to call (e.g. "on_open_failed").
 * \param entity      The entity on which the event is fired.
 * \param args        Additional typed C++ arguments for the event handler.
 * \return true if the event was registered, defined in Lua, and called.
 */
template<typename Entity, typename... Args>
bool LuaContext::fire_entity_event(
    EntityType entity_type,
    const char* event_name,
    Entity& entity,
    Args&... args
) {
  auto type_it = entity_events_.find(entity_type);
  if (type_it == entity_events_.end()) {
    return false;
  }
  for (const EntityEventReg& reg : type_it->second) {
    if (std::strcmp(reg.name, event_name) == 0) {
      using FnType = bool(*)(LuaContext&, Entity&, Args&...);
      auto fn = reinterpret_cast<FnType>(reg.handler);
      return fn(*this, entity, args...);
    }
  }
  return false;
}

template<typename... Args>
bool LuaContext::call_lua_event(
    const char* event_name,
    ExportableToLua& self,
    Args&&... args
) {
  if (!userdata_has_field(self, event_name)) {
    return false;
  }
  check_callback_thread();
  LuaBind::Private::push_any(current_l, self);
  if (!find_method(event_name)) {
    // find_method restores the stack on failure; just pop the original self.
    lua_pop(current_l, 1);
    return false;
  }
  // Stack: [..., self, method, self_copy]
  (LuaBind::Private::push_any(current_l, std::forward<Args>(args)), ...);
  call_function(1 + static_cast<int>(sizeof...(Args)), 0, event_name);
  // Stack: [..., self]
  lua_pop(current_l, 1);
  return true;
}

/**
 * \brief Calls an event of the object on top of the stack and reports
 * whether the script handled it.
 *
 * This is the typed replacement for the hand-written
 * find_method() / push / call_function() / lua_toboolean() sequences used by
 * input and control events, which must tell the engine whether the event
 * should stop being propagated.
 *
 * The object stays on top of the stack, like before the call.
 *
 * \param event_name Name of the Lua method to call (e.g. "on_key_pressed").
 * \param args Typed arguments to give to the event, after the object itself.
 * \return \c true if the event was handled and should stop being propagated.
 * This is the case when the script returned a true value, and also when the
 * script raised an error, to avoid propagating an event that a broken script
 * could not process.
 * Returns \c false if the object has no such method.
 */
template<typename... Args>
bool LuaContext::call_handled_event(
    const char* event_name,
    Args&&... args
) {
  check_callback_thread();
  if (!find_method(event_name)) {
    return false;
  }
  // Stack: [..., self, method, self_copy]
  (LuaBind::Private::push_any(current_l, std::forward<Args>(args)), ...);
  if (!call_function(1 + static_cast<int>(sizeof...(Args)), 1, event_name)) {
    // Something was wrong in the script: don't propagate the event.
    return true;
  }
  // Stack: [..., self, result]
  const bool handled = lua_toboolean(current_l, -1);
  lua_pop(current_l, 1);
  return handled;
}

}  // namespace Solarus

#endif
