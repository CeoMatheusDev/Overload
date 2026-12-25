/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

#include <tinyxml2.h>

namespace OvCore::Helpers::XmlUtils
{
	/**
	* Reads a 64-bit unsigned integer stored as text in the given attribute.
	* tinyxml2 has no native unsigned 64-bit support, so the value is parsed manually
	* to preserve the full range of the GUIDs.
	* @param p_element
	* @param p_attributeName
	* @param p_value
	*/
	inline bool ReadUInt64(const tinyxml2::XMLElement& p_element, const char* p_attributeName, uint64_t& p_value)
	{
		const char* text = p_element.Attribute(p_attributeName);

		if (!text)
		{
			return false;
		}

		const std::string_view view{ text };
		const auto result = std::from_chars(view.data(), view.data() + view.size(), p_value);

		return result.ec == std::errc{} && result.ptr == view.data() + view.size();
	}

	/**
	* Reads a 64-bit unsigned integer stored as the text of the given element.
	* @param p_element
	* @param p_value
	*/
	inline bool ReadUInt64(const tinyxml2::XMLElement& p_element, uint64_t& p_value)
	{
		const char* text = p_element.GetText();

		if (!text)
		{
			return false;
		}

		const std::string_view view{ text };
		const auto result = std::from_chars(view.data(), view.data() + view.size(), p_value);

		return result.ec == std::errc{} && result.ptr == view.data() + view.size();
	}

	/**
	* Writes a 64-bit unsigned integer as text into the given attribute.
	* @param p_element
	* @param p_attributeName
	* @param p_value
	*/
	inline void WriteUInt64(tinyxml2::XMLElement& p_element, const char* p_attributeName, uint64_t p_value)
	{
		const std::string text = std::to_string(p_value);
		p_element.SetAttribute(p_attributeName, text.c_str());
	}

	/**
	* Returns the text of the given attribute, or the provided default value when the attribute is missing.
	* @param p_element
	* @param p_attributeName
	* @param p_defaultValue
	*/
	inline std::string ReadString(const tinyxml2::XMLElement& p_element, const char* p_attributeName, const std::string& p_defaultValue = {})
	{
		const char* text = p_element.Attribute(p_attributeName);
		return text ? std::string{ text } : p_defaultValue;
	}
}
