/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <OvCore/BuildSystem/BuildContext.h>

namespace OvCore::BuildSystem
{
	/**
	* A single step of the build pipeline.
	* Stages are independent: they only communicate through the BuildContext, which makes
	* the pipeline extensible (A game can insert its own stage without touching the others).
	*/
	class IBuildStage
	{
	public:
		virtual ~IBuildStage() = default;

		/**
		* Returns the display name of the stage
		*/
		virtual std::string GetName() const = 0;

		/**
		* Executes the stage. Returns false to stop the pipeline.
		* @param p_context
		*/
		virtual bool Execute(BuildContext& p_context) = 0;
	};

	/**
	* Runs a sequence of build stages and produces a standalone, self-describing build folder.
	*
	* Default pipeline:
	* 1. Validate the project and the asset database
	* 2. Prepare the output folder and the runtime settings
	* 3. Stage the project assets
	* 4. Stage the engine assets
	* 5. Stage the engine binaries and rename the executable
	* 6. Write the build manifest
	* 7. Verify the produced build
	*/
	class BuildPipeline
	{
	public:
		BuildPipeline() = default;

		/**
		* Appends a stage to the pipeline
		* @param p_stage
		*/
		BuildPipeline& AddStage(std::unique_ptr<IBuildStage> p_stage);

		/**
		* Returns the name of every stage, in execution order
		*/
		std::vector<std::string> GetStageNames() const;

		/**
		* Executes the pipeline.
		* The report is always filled, even on failure, and is written to the output folder
		* when the corresponding setting is enabled.
		* @param p_context
		*/
		bool Run(BuildContext& p_context) const;

		/**
		* Creates a pipeline with the default stages
		*/
		static BuildPipeline CreateDefault();

		/**
		* Returns the current time as an ISO-8601 UTC string
		*/
		static std::string GetCurrentTimestamp();

	private:
		std::vector<std::unique_ptr<IBuildStage>> m_stages;
	};
}
