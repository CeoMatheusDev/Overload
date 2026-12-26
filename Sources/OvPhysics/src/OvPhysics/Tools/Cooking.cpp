/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <PxPhysics.h>
#include <cooking/PxCooking.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Tools/Conversion.h>
#include <OvPhysics/Tools/Cooking.h>

namespace
{
	std::vector<physx::PxVec3> ToPxPoints(const std::vector<OvMaths::FVector3>& p_vertices)
	{
		std::vector<physx::PxVec3> points;
		points.reserve(p_vertices.size());

		for (const auto& vertex : p_vertices)
			points.emplace_back(OvPhysics::Tools::Conversion::ToPxVector3(vertex));

		return points;
	}
}

physx::PxTriangleMesh* OvPhysics::Tools::Cooking::CreateTriangleMesh
(
	physx::PxPhysics& p_physics,
	const physx::PxTolerancesScale& p_tolerancesScale,
	const std::vector<OvMaths::FVector3>& p_vertices,
	const std::vector<std::uint32_t>& p_indices
)
{
	if (p_vertices.empty() || p_indices.size() < 3 || p_indices.size() % 3 != 0)
	{
		OVLOG_ERROR("Cannot cook a triangle mesh without a valid triangle list");
		return nullptr;
	}

	/* Out of range indices would make the cooking fail (or worse) */
	const std::uint32_t vertexCount = static_cast<std::uint32_t>(p_vertices.size());

	if (std::any_of(p_indices.begin(), p_indices.end(), [vertexCount](std::uint32_t p_index) { return p_index >= vertexCount; }))
	{
		OVLOG_ERROR("Cannot cook a triangle mesh with out of range indices");
		return nullptr;
	}

	const std::vector<physx::PxVec3> points = ToPxPoints(p_vertices);

	physx::PxTriangleMeshDesc description;
	description.points.count = static_cast<physx::PxU32>(points.size());
	description.points.stride = sizeof(physx::PxVec3);
	description.points.data = points.data();
	description.triangles.count = static_cast<physx::PxU32>(p_indices.size() / 3);
	description.triangles.stride = 3 * sizeof(std::uint32_t);
	description.triangles.data = p_indices.data();

	physx::PxCookingParams cookingParams(p_tolerancesScale);

	/* The engine never queries per triangle data, so the remap table can be skipped */
	cookingParams.suppressTriangleMeshRemapTable = true;

	physx::PxTriangleMesh* triangleMesh = ::PxCreateTriangleMesh
	(
		cookingParams,
		description,
		p_physics.getPhysicsInsertionCallback(),
		nullptr
	);

	if (!triangleMesh)
		OVLOG_ERROR("Failed to cook a triangle mesh");

	return triangleMesh;
}

physx::PxConvexMesh* OvPhysics::Tools::Cooking::CreateConvexMesh
(
	physx::PxPhysics& p_physics,
	const physx::PxTolerancesScale& p_tolerancesScale,
	const std::vector<OvMaths::FVector3>& p_vertices
)
{
	if (p_vertices.size() < 4)
	{
		OVLOG_ERROR("Cannot cook a convex mesh with less than 4 points");
		return nullptr;
	}

	const std::vector<physx::PxVec3> points = ToPxPoints(p_vertices);

	physx::PxConvexMeshDesc description;
	description.points.count = static_cast<physx::PxU32>(points.size());
	description.points.stride = sizeof(physx::PxVec3);
	description.points.data = points.data();
	description.flags = physx::PxConvexFlag::eCOMPUTE_CONVEX;

	physx::PxCookingParams cookingParams(p_tolerancesScale);

	physx::PxConvexMesh* convexMesh = ::PxCreateConvexMesh
	(
		cookingParams,
		description,
		p_physics.getPhysicsInsertionCallback(),
		nullptr
	);

	if (!convexMesh)
		OVLOG_ERROR("Failed to cook a convex mesh");

	return convexMesh;
}
