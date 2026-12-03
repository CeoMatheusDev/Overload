#include <OvTools/Utils/PathParser.h>
#include <OvTools/Utils/Shell.h>
#include <OvTools/Utils/SizeConverter.h>

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>

int main()
{
	using OvTools::Utils::PathParser;
	using OvTools::Utils::SizeConverter;
	using U = SizeConverter::ESizeUnit;
	using T = PathParser::EFileType;
	for (auto type : {T::MODEL, T::TEXTURE, T::SHADER, T::SHADER_PART, T::MATERIAL,
		T::SOUND, T::SCENE, T::PREFAB, T::SCRIPT, T::FONT, T::UNKNOWN})
		assert(PathParser::StringToFileType(PathParser::FileTypeToString(type)) == type);

	assert(PathParser::GetFileType("tone.flac") == T::SOUND);
	assert(PathParser::GetFileType("tone.FLAC") == T::SOUND);

	for (auto [bytes, unit] : {std::pair{0.0f, U::BYTE}, {999.0f, U::BYTE},
		{1000.0f, U::BYTE}, {1023.0f, U::BYTE}, {1024.0f, U::KILO_BYTE},
		{1048576.0f, U::MEGA_BYTE}, {-1024.0f, U::KILO_BYTE}, {0.5f, U::BYTE}})
	{
		const auto [value, actualUnit] = SizeConverter::ConvertToOptimalUnit(bytes, U::BYTE);
		assert(actualUnit == unit);
		assert(std::fabs(SizeConverter::Convert(value, unit, U::BYTE) - bytes) < 0.01f);
	}

#ifndef _WIN32
	// Exercise a real shell: metacharacters must be passed literally, not expanded.
	const std::string input = "apostrophe ' $(printf injected) `printf injected` \" $HOME";
	const auto cmd = "printf %s " + OvTools::Utils::QuoteShellArgument(input);
	FILE* pipe = popen(cmd.c_str(), "r");
	assert(pipe);
	std::string output;
	char buffer[128];
	while (fgets(buffer, sizeof(buffer), pipe)) output += buffer;
	assert(pclose(pipe) == 0);
	assert(output == input);
#endif
}
