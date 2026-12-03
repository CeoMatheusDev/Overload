#include <OvWindowing/Dialogs/OpenFileDialog.h>
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

int main()
{
	OvWindowing::Dialogs::OpenFileDialog dialog("Title ' $(touch \"$MARKER\")");
	dialog.SetInitialDirectory("/tmp/path ' $(touch \"$MARKER\")");
	dialog.SetInitialFilename("file ' $(touch \"$MARKER\")");
	dialog.AddFileType("filter ' $(touch \"$MARKER\")", "*.lua");
	dialog.Show();
	assert(dialog.HasSucceeded());
	assert(dialog.GetSelectedFilePath() == "/tmp/selected.lua");
	std::ifstream args(std::getenv("ARGS_CAPTURE"));
	const std::string captured{std::istreambuf_iterator<char>(args), {}};
	assert(captured.find("--title=Title ' $(touch \"$MARKER\")\n") != std::string::npos);
	assert(captured.find("--filename=/tmp/path ' $(touch \"$MARKER\")/file ' $(touch \"$MARKER\")\n") != std::string::npos);
	assert(captured.find("--file-filter=filter ' $(touch \"$MARKER\") | *.lua\n") != std::string::npos);
}
