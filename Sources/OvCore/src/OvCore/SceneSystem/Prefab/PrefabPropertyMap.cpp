/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <string_view>
#include <vector>

#include <tinyxml2.h>

#include <OvCore/SceneSystem/Prefab/PrefabPropertyMap.h>

namespace
{
	constexpr std::string_view kIndexPrefix = "[";
	constexpr std::string_view kIndexSuffix = "]";
	constexpr std::string_view kTextSuffix = "#text";
	constexpr size_t kIndexPadding = 4;

	std::string TrimValue(const std::string& p_value)
	{
		const auto first = p_value.find_first_not_of(" \t\r\n");

		if (first == std::string::npos)
		{
			return {};
		}

		const auto last = p_value.find_last_not_of(" \t\r\n");
		return p_value.substr(first, last - first + 1);
	}

	std::string FormatIndex(size_t p_index)
	{
		std::string result = std::to_string(p_index);

		while (result.size() < kIndexPadding)
		{
			result.insert(result.begin(), '0');
		}

		return result;
	}

	std::string PrefixPath(const std::string& p_prefix, const std::string& p_name)
	{
		return p_prefix.empty() ? p_name : p_prefix + "." + p_name;
	}

	struct PathSegment
	{
		std::string name;
		bool hasIndex = false;
		size_t index = 0;
	};

	std::vector<PathSegment> SplitPath(const std::string& p_path)
	{
		std::vector<PathSegment> segments;
		size_t start = 0;

		while (start <= p_path.size())
		{
			const auto end = p_path.find('.', start);
			const std::string part = p_path.substr(start, end == std::string::npos ? std::string::npos : end - start);

			PathSegment segment;
			const auto indexStart = part.find(kIndexPrefix);

			if (indexStart != std::string::npos && part.ends_with(kIndexSuffix))
			{
				segment.name = part.substr(0, indexStart);
				segment.hasIndex = true;

				const auto indexText = part.substr(indexStart + 1, part.size() - indexStart - 2);

				try
				{
					segment.index = static_cast<size_t>(std::stoul(indexText));
				}
				catch (...)
				{
					segment.hasIndex = false;
				}
			}
			else
			{
				segment.name = part;
			}

			segments.push_back(std::move(segment));

			if (end == std::string::npos)
			{
				break;
			}

			start = end + 1;
		}

		return segments;
	}

	size_t CountChildren(const tinyxml2::XMLElement& p_element, const std::string& p_name)
	{
		size_t count = 0;

		for (const auto* child = p_element.FirstChildElement(); child; child = child->NextSiblingElement())
		{
			if (p_name == child->Name())
			{
				++count;
			}
		}

		return count;
	}

	tinyxml2::XMLElement* GetOrCreateChild(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_parent, const PathSegment& p_segment)
	{
		std::vector<tinyxml2::XMLElement*> matches;

		for (auto* child = p_parent.FirstChildElement(p_segment.name.c_str());
			child;
			child = child->NextSiblingElement(p_segment.name.c_str()))
		{
			matches.push_back(child);
		}

		const size_t targetIndex = p_segment.hasIndex ? p_segment.index : 0;

		while (matches.size() <= targetIndex)
		{
			auto* created = p_doc.NewElement(p_segment.name.c_str());
			p_parent.InsertEndChild(created);
			matches.push_back(created);
		}

		return matches[targetIndex];
	}
}

OvCore::SceneSystem::PrefabPropertyMap OvCore::SceneSystem::ToPropertyMap(const tinyxml2::XMLElement& p_element)
{
	PrefabPropertyMap properties;
	ToPropertyMap(p_element, {}, properties);
	return properties;
}

void OvCore::SceneSystem::ToPropertyMap(
	const tinyxml2::XMLElement& p_element,
	const std::string& p_prefix,
	PrefabPropertyMap& p_properties
)
{
	for (const auto* attribute = p_element.FirstAttribute(); attribute; attribute = attribute->Next())
	{
		p_properties[PrefixPath(p_prefix, "@" + std::string{ attribute->Name() })] = attribute->Value();
	}

	std::vector<std::string> childNames;

	for (const auto* child = p_element.FirstChildElement(); child; child = child->NextSiblingElement())
	{
		if (std::find(childNames.begin(), childNames.end(), child->Name()) == childNames.end())
		{
			childNames.emplace_back(child->Name());
		}
	}

	for (const auto& childName : childNames)
	{
		std::vector<const tinyxml2::XMLElement*> matchingChildren;

		for (const auto* child = p_element.FirstChildElement(childName.c_str()); child; child = child->NextSiblingElement(childName.c_str()))
		{
			matchingChildren.push_back(child);
		}

		for (size_t index = 0; index < matchingChildren.size(); ++index)
		{
			std::string childPath = PrefixPath(p_prefix, childName);

			if (matchingChildren.size() > 1)
			{
				childPath += std::string{ kIndexPrefix } + FormatIndex(index) + std::string{ kIndexSuffix };
			}

			ToPropertyMap(*matchingChildren[index], childPath, p_properties);
		}
	}

	const char* text = p_element.GetText();
	const bool hasChildren = p_element.FirstChildElement() != nullptr;
	const bool hasAttributes = p_element.FirstAttribute() != nullptr;

	if (text)
	{
		const std::string trimmed = TrimValue(text);
		const bool isLeaf = !hasChildren;

		if (isLeaf && !hasAttributes)
		{
			/* A simple text node: the path of the element holds the value */
			if (!p_prefix.empty())
			{
				p_properties[p_prefix] = trimmed;
			}
		}
		else
		{
			p_properties[PrefixPath(p_prefix, std::string{ kTextSuffix })] = trimmed;
		}
	}
	else if (!hasChildren && !hasAttributes && !p_prefix.empty())
	{
		/* An empty element still matters: it means "this node exists" */
		p_properties[p_prefix] = "";
	}
}

void OvCore::SceneSystem::FromPropertyMap(
	const PrefabPropertyMap& p_properties,
	tinyxml2::XMLDocument& p_doc,
	tinyxml2::XMLElement& p_element
)
{
	p_element.DeleteChildren();

	for (const auto& [path, value] : p_properties)
	{
		if (path == "#text")
		{
			p_element.SetText(value.c_str());
			continue;
		}

		const auto segments = SplitPath(path);

		if (segments.empty())
		{
			continue;
		}

		tinyxml2::XMLElement* current = &p_element;
		bool isText = false;

		for (size_t index = 0; index < segments.size(); ++index)
		{
			if (segments[index].name == kTextSuffix)
			{
				isText = true;
				break;
			}

			if (segments[index].name.starts_with("@"))
			{
				current->SetAttribute(segments[index].name.substr(1).c_str(), value.c_str());
				current = nullptr;
				break;
			}

			current = GetOrCreateChild(p_doc, *current, segments[index]);

			if (!current)
			{
				break;
			}
		}

		if (!current)
		{
			continue;
		}

		if (isText)
		{
			current->SetText(value.c_str());
		}
		else if (!value.empty())
		{
			current->SetText(value.c_str());
		}
	}
}

const std::string* OvCore::SceneSystem::FindProperty(const PrefabPropertyMap& p_properties, const std::string& p_path)
{
	const auto found = p_properties.find(p_path);
	return found != p_properties.end() ? &found->second : nullptr;
}
