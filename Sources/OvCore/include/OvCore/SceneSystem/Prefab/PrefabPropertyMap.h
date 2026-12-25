/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <map>
#include <string>

namespace tinyxml2
{
	class XMLDocument;
	class XMLElement;
}

namespace OvCore::SceneSystem
{
	/**
	* A flat representation of a serialized object.
	*
	* Every value is addressed by a path, which makes it possible to compare two versions of the same
	* object, to override a single property of a prefab node and to restore it later without knowing
	* anything about the component that owns it.
	*
	* Path syntax:
	* - "position"          -> text of the <position> element
	* - "position.x"        -> text of the <x> element inside <position>
	* - "@enabled"          -> "enabled" attribute
	* - "materials[0000]"   -> first <materials> element (Indexes are zero padded to keep the order)
	* - "uniforms.#text"    -> text of an element that also has attributes or children
	*/
	using PrefabPropertyMap = std::map<std::string, std::string>;

	/**
	* Flattens the given element (and its children) into a property map.
	* @param p_element
	*/
	PrefabPropertyMap ToPropertyMap(const tinyxml2::XMLElement& p_element);

	/**
	* Flattens the given element into the given property map, prefixing every path with the given prefix.
	* @param p_element
	* @param p_prefix
	* @param p_properties (Output)
	*/
	void ToPropertyMap(const tinyxml2::XMLElement& p_element, const std::string& p_prefix, PrefabPropertyMap& p_properties);

	/**
	* Rebuilds the content of the given element from a property map.
	* Children are recreated in path order, which keeps repeated elements in the right order.
	* Existing children of the given element are removed first.
	* @param p_properties
	* @param p_doc
	* @param p_element
	*/
	void FromPropertyMap(const PrefabPropertyMap& p_properties, tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_element);

	/**
	* Returns the property path of the given value, or an empty string when the property does not exist.
	* @param p_properties
	* @param p_path
	*/
	const std::string* FindProperty(const PrefabPropertyMap& p_properties, const std::string& p_path);
}
