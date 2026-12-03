#include <OvEditor/Utils/ProjectManagement.h>
#include <OvTools/Utils/SystemCalls.h>
#include <OvDebug/Assertion.h>
#include <cstdlib>

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

// Registry functions are not exercised; avoid reading the user's app-data directory.
std::string OvTools::Utils::SystemCalls::GetPathToAppdata() { return "/tmp"; }
void OvDebug::_Assert(const char*, std::string_view, const std::source_location&) { std::abort(); }

int main(int argc, char** argv)
{
    assert(argc == 2);
    namespace fs = std::filesystem;
    namespace project = OvEditor::Utils::ProjectManagement;
    const fs::path root = argv[1];

    assert(!project::IsValidProjectDirectory({}));
    assert(!project::IsValidProjectDirectory(root / "missing"));
    const fs::path ordinaryFile = root / "regular-file";
    std::ofstream(ordinaryFile) << "not a directory";
    assert(!project::IsValidProjectDirectory(ordinaryFile));
    assert(!project::IsValidProjectDirectory(root));
    assert(!project::CreateProject({}));
    assert(!project::CreateProject(root));
    assert(!project::CreateProject(ordinaryFile));
    assert(!project::CreateProject(root / "missing-parent" / "project"));

    const fs::path folder = root / "A project with spaces";
    assert(project::CreateProject(folder / ""));
    assert(fs::is_directory(folder / "Assets"));
    assert(fs::is_regular_file(folder / "A project with spaces.ovproject"));
    assert(project::IsValidProjectDirectory(folder));
    assert(project::GetProjectFile(folder) == folder / "A project with spaces.ovproject");
    assert(!project::CreateProject(folder));
    assert(project::IsValidProjectDirectory(folder / ""));
    fs::remove(folder / "A project with spaces.ovproject");
    assert(!project::IsValidProjectDirectory(folder));
    fs::create_directory(folder / "not-a-project.ovproject");
    assert(!project::IsValidProjectDirectory(folder));
    std::cout << "Project management regression tests passed.\n";
}
