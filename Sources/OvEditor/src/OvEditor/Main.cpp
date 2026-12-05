/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <exception>
#include <filesystem>

#include <OvEditor/Core/Application.h>
#include <OvEditor/Core/ProjectHub.h>
#include <OvEditor/Settings/EditorSettings.h>
#include <OvEditor/Utils/FileSystem.h>
#include <OvEditor/Utils/ProjectManagement.h>

#include <OvRendering/Utils/Defines.h>
#include <OvRendering/Utils/ResourceTracking.h>

#include <OvTools/Profiling/TracyAllocators.h>
#include <OvTools/Utils/String.h>
#include <OvTools/Utils/Shell.h>

#include <OvDebug/Logger.h>

#ifdef _WIN32
#undef APIENTRY
#include "Windows.h"
#else
#include <cstdlib>
#include <unistd.h>
#include <limits.h>
#endif

FORCE_DEDICATED_GPU

namespace
{
	/**
	* When Overload is launched from a project file, we should consider the executable path as
	* the current working directory
	* @param p_executablePath
	*/
	void UpdateWorkingDirectory(const std::string& p_executablePath)
	{
#ifdef _WIN32
		if (!IsDebuggerPresent())
#endif
		{
#ifndef _WIN32
            char result[PATH_MAX];
            ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
            if (count > 0) {
                result[count] = '\0';
                std::filesystem::path exePath(result);
                std::filesystem::path parentPath = exePath.parent_path();
                if (std::filesystem::exists(parentPath)) {
                    std::filesystem::current_path(parentPath);
                }
            }
#else
			std::filesystem::current_path(OvTools::Utils::PathParser::GetContainingFolder(p_executablePath));
#endif
		}
	}

	bool TryRun(const std::filesystem::path& projectPath)
	{
		OVLOG_INFO("TryRun: Starting application with project: " + projectPath.string());
		const auto errorEvent = [](OvWindowing::Context::EDeviceError, std::string errMsg) {
			errMsg = "Overload requires OpenGL 4.5 or newer.\r\n" + errMsg;
#ifdef _WIN32
			MessageBox(0, errMsg.c_str(), "Overload", MB_OK | MB_ICONSTOP);
#else
			// Use zenity for error message on Linux
			std::string command = "zenity --error --title=Overload --text=" + OvTools::Utils::QuoteShellArgument(errMsg) + " 2>/dev/null";
			std::system(command.c_str());
#endif
		};

		std::unique_ptr<OvEditor::Core::Application> app;

		const auto listenerId = OvWindowing::Context::Device::ErrorEvent += errorEvent;
		try
		{
			OVLOG_INFO("TryRun: Creating Application...");
			app = std::make_unique<OvEditor::Core::Application>(projectPath);
			OVLOG_INFO("TryRun: Application created, entering Run()...");
			app->Run();
			OVLOG_INFO("TryRun: Application Run() completed");
		}
		catch (const std::exception& error)
		{
			OVLOG_ERROR("TryRun: Exception caught: " + std::string(error.what()));
		}
		catch (...)
		{
			OVLOG_ERROR("TryRun: Unknown exception caught");
		}
		OvWindowing::Context::Device::ErrorEvent -= listenerId;

		if (app)
		{
			OVLOG_INFO("TryRun: Application ran successfully");
			return true;
		}

		OVLOG_ERROR("TryRun: Application pointer is null");
		return false;
	}
}

int main(int argc, char** argv)
{
	UpdateWorkingDirectory(argv[0]);

	OvEditor::Settings::EditorSettings::Load();
	OvRendering::Utils::ResourceTracking::TrackResources();

#ifndef WIN32
	if (std::system("command -v zenity >/dev/null 2>&1") != 0) {
		OVLOG_ERROR("Zenity is required to run Overload!");
	}
#endif

	std::optional<std::filesystem::path> projectPath;

	if (argc < 2)
	{
		// No project file given as argument ==> Open the ProjectHub
		try
		{
			OvEditor::Core::ProjectHub hub;

			if (auto result = hub.Run())
			{
				projectPath = result->projectPath;
			}
		}
		catch (const std::exception& error)
		{
			OVLOG_ERROR(error.what());
			return EXIT_FAILURE;
		}
	}
	else
	{
		// Project file given as argument ==> Open the project
		projectPath = argv[1];
	}

	if (projectPath)
	{
		if (!OvEditor::Utils::ProjectManagement::IsValidProjectDirectory(projectPath.value()))
		{
			// Invalid project path
			return EXIT_FAILURE;
		}

		// Make sure the project is registered in the project registry
		OvEditor::Utils::ProjectManagement::RegisterProject(projectPath.value());

		if (!TryRun(projectPath.value()))
		{
			return EXIT_FAILURE;
		}
	}

	return EXIT_SUCCESS;
}

#ifdef _WIN32
#ifndef _DEBUG
INT WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, INT nCmdShow)
{
	main(__argc, __argv);
}
#endif
#endif