/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <PxPhysicsAPI.h>
#include <characterkinematic/PxControllerManager.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/CharacterController.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;

namespace
{
	/**
	* Scene queries (Used by the character controller) do not go through the simulation filter
	* shader of the scene, so the collision layers are applied here instead.
	* Shapes store their layer as a single bit in word0 and the mask of the layers they may
	* interact with in word1 (see PhysicalObject::ApplyCollisionFilter).
	*/
	class CharacterLayerFilter : public physx::PxQueryFilterCallback
	{
	public:
		physx::PxQueryHitType::Enum preFilter
		(
			const physx::PxFilterData& p_filterData,
			const physx::PxShape* p_shape,
			const physx::PxRigidActor* p_actor,
			physx::PxHitFlags& p_queryFlags
		) override
		{
			PX_UNUSED(p_actor);
			PX_UNUSED(p_queryFlags);

			if (!p_shape)
				return physx::PxQueryHitType::eNONE;

			/* A character is never blocked by a trigger */
			if (p_shape->getFlags().isSet(physx::PxShapeFlag::eTRIGGER_SHAPE))
				return physx::PxQueryHitType::eNONE;

			const physx::PxFilterData shapeFilterData = p_shape->getQueryFilterData();

			/* ... nor by another character (Two characters walk through each other) */
			if ((shapeFilterData.word2 & OvPhysics::Entities::CharacterController::kFilterFlag) != 0)
				return physx::PxQueryHitType::eNONE;

			if ((p_filterData.word0 & shapeFilterData.word1) == 0 || (shapeFilterData.word0 & p_filterData.word1) == 0)
				return physx::PxQueryHitType::eNONE;

			return physx::PxQueryHitType::eBLOCK;
		}

		physx::PxQueryHitType::Enum postFilter
		(
			const physx::PxFilterData& p_filterData,
			const physx::PxQueryHit& p_hit,
			const physx::PxShape* p_shape,
			const physx::PxRigidActor* p_actor
		) override
		{
			PX_UNUSED(p_filterData);
			PX_UNUSED(p_hit);
			PX_UNUSED(p_shape);
			PX_UNUSED(p_actor);

			return physx::PxQueryHitType::eBLOCK;
		}
	};

	CharacterLayerFilter g_characterLayerFilter;
}

physx::PxScene* OvPhysics::Entities::CharacterController::s_scene = nullptr;
physx::PxControllerManager* OvPhysics::Entities::CharacterController::s_controllerManager = nullptr;
OvPhysics::Settings::CollisionMatrix OvPhysics::Entities::CharacterController::s_collisionMatrix;
std::vector<OvPhysics::Entities::CharacterController*> OvPhysics::Entities::CharacterController::s_controllers;

OvPhysics::Entities::CharacterController::CharacterController(const Settings::CharacterControllerSettings& p_settings) :
	m_settings(p_settings)
{
	CreateController();

	s_controllers.push_back(this);
}

OvPhysics::Entities::CharacterController::~CharacterController()
{
	s_controllers.erase(std::remove(s_controllers.begin(), s_controllers.end(), this), s_controllers.end());

	ReleaseController();
}

bool OvPhysics::Entities::CharacterController::CreateController()
{
	ReleaseController();

	if (!s_controllerManager)
	{
		OVLOG_ERROR("PhysX controller manager is not available, CharacterController cannot be created");
		return false;
	}

	if (!m_material)
	{
		m_material = s_scene->getPhysics().createMaterial(0.5f, 0.5f, 0.0f);

		if (!m_material)
		{
			OVLOG_ERROR("Failed to create the PhysX material of a CharacterController");
			return false;
		}
	}

	physx::PxCapsuleControllerDesc description;
	description.radius = std::max(m_settings.radius, 0.01f);
	description.height = std::max(m_settings.height, 0.01f);
	description.position = physx::PxExtendedVec3(m_position.x, m_position.y, m_position.z);
	description.upDirection = physx::PxVec3(0.0f, 1.0f, 0.0f);
	description.slopeLimit = std::cos(std::clamp(m_settings.slopeLimit, 0.0f, 89.0f) * 3.14159265358979f / 180.0f);
	description.stepOffset = m_settings.stepOffset;
	description.contactOffset = m_settings.contactOffset;
	description.density = m_settings.density;
	description.material = m_material;
	description.nonWalkableMode = physx::PxControllerNonWalkableMode::ePREVENT_CLIMBING;
	description.climbingMode = physx::PxCapsuleClimbingMode::eCONSTRAINED;

	if (!description.isValid())
	{
		OVLOG_ERROR("Invalid PhysX character controller description");
		return false;
	}

	m_controller = static_cast<physx::PxCapsuleController*>(s_controllerManager->createController(description));

	if (!m_controller)
	{
		OVLOG_ERROR("Failed to create the PhysX character controller");
		return false;
	}

	m_controller->setPosition(physx::PxExtendedVec3(m_position.x, m_position.y, m_position.z));

	ApplyFilterData();

	return true;
}

/*
* The controller is moved through scene queries, which do not go through the simulation filter
* shader of the scene, so the collision layer of a character used to only live in its settings.
* Giving the shape of the controller a real filter data makes it a regular physical object for
* the queries (Its layer and mask are readable by anything filtering the scene), while the
* character flag tells the simulation filter shader that its pairs must be discarded.
*/
void OvPhysics::Entities::CharacterController::ApplyFilterData()
{
	if (!m_controller)
		return;

	physx::PxRigidActor* actor = m_controller->getActor();

	if (!actor || actor->getNbShapes() == 0)
		return;

	physx::PxShape* shape = nullptr;

	if (actor->getShapes(&shape, 1) != 1 || !shape)
		return;

	const std::uint32_t layer = std::min<std::uint32_t>(m_settings.layer, Settings::CollisionMatrix::kMaxLayers - 1);

	physx::PxFilterData filterData;
	filterData.word0 = 1u << layer;
	filterData.word1 = s_collisionMatrix.GetCollisionMask(layer);
	filterData.word2 = kFilterFlag;
	filterData.word3 = 0;

	shape->setSimulationFilterData(filterData);
	shape->setQueryFilterData(filterData);
}

const std::vector<OvPhysics::Entities::CharacterController*>& OvPhysics::Entities::CharacterController::GetControllers()
{
	return s_controllers;
}

physx::PxRigidActor* OvPhysics::Entities::CharacterController::GetActor() const
{
	return m_controller ? m_controller->getActor() : nullptr;
}

void OvPhysics::Entities::CharacterController::RefilterControllers()
{
	for (CharacterController* controller : s_controllers)
		if (controller)
			controller->ApplyFilterData();
}

void OvPhysics::Entities::CharacterController::ReleaseController()
{
	if (m_controller)
	{
		/* The position has to survive the destruction so that the controller can be recreated */
		const physx::PxExtendedVec3& position = m_controller->getPosition();
		m_position = OvMaths::FVector3(static_cast<float>(position.x), static_cast<float>(position.y), static_cast<float>(position.z));

		m_controller->release();
		m_controller = nullptr;
	}
}

void OvPhysics::Entities::CharacterController::RecreateController()
{
	const bool wasGrounded = m_grounded;

	m_grounded = false;

	if (!CreateController())
		OVLOG_ERROR("Failed to recreate a CharacterController");

	m_grounded = wasGrounded;
}

bool OvPhysics::Entities::CharacterController::Move(const OvMaths::FVector3& p_displacement, float p_deltaTime)
{
	if (!m_enabled || !m_controller)
		return false;

	/* The collision layer of the character is applied through the query filter data, so that the
	 * controller respects the collision matrix like every other physical object */
	const std::uint32_t layer = std::min<std::uint32_t>(m_settings.layer, Settings::CollisionMatrix::kMaxLayers - 1);

	physx::PxFilterData filterData;
	filterData.word0 = 1u << layer;
	filterData.word1 = s_collisionMatrix.GetCollisionMask(layer);
	filterData.word2 = 0;
	filterData.word3 = 0;

	physx::PxControllerFilters filters(&filterData, &g_characterLayerFilter);

	const float deltaTime = std::max(p_deltaTime, 0.0f);

	/* Gravity (And jumps) are handled by the controller, the caller only drives the horizontal move */
	if (!m_grounded)
		m_verticalVelocity += m_settings.gravity * deltaTime;

	physx::PxVec3 displacement = Conversion::ToPxVector3(p_displacement);
	displacement.y += m_verticalVelocity * deltaTime;

	const physx::PxControllerCollisionFlags flags = m_controller->move
	(
		displacement,
		0.001f,
		deltaTime,
		filters
	);

	m_grounded = flags.isSet(physx::PxControllerCollisionFlag::eCOLLISION_DOWN);

	/* A character going down and colliding with the ground stops falling */
	if (m_grounded && m_verticalVelocity < 0.0f)
		m_verticalVelocity = 0.0f;

	const physx::PxExtendedVec3& position = m_controller->getPosition();
	m_position = OvMaths::FVector3(static_cast<float>(position.x), static_cast<float>(position.y), static_cast<float>(position.z));

	return m_grounded;
}

void OvPhysics::Entities::CharacterController::SetPosition(const OvMaths::FVector3& p_position)
{
	m_position = p_position;

	if (m_controller)
		m_controller->setPosition(physx::PxExtendedVec3(p_position.x, p_position.y, p_position.z));
}

OvMaths::FVector3 OvPhysics::Entities::CharacterController::GetPosition() const
{
	return m_position;
}

bool OvPhysics::Entities::CharacterController::Jump()
{
	if (!m_enabled || !m_grounded)
		return false;

	m_verticalVelocity = std::sqrt(2.0f * std::abs(m_settings.gravity) * std::max(m_settings.jumpHeight, 0.0f));
	m_grounded = false;

	return true;
}

void OvPhysics::Entities::CharacterController::SetEnabled(bool p_enabled)
{
	if (m_enabled == p_enabled)
		return;

	m_enabled = p_enabled;

	if (m_enabled)
		CreateController();
	else
		ReleaseController();
}

bool OvPhysics::Entities::CharacterController::IsEnabled() const
{
	return m_enabled;
}

bool OvPhysics::Entities::CharacterController::IsGrounded() const
{
	return m_grounded;
}

float OvPhysics::Entities::CharacterController::GetVerticalVelocity() const
{
	return m_verticalVelocity;
}

float OvPhysics::Entities::CharacterController::GetRadius() const
{
	return m_settings.radius;
}

float OvPhysics::Entities::CharacterController::GetHeight() const
{
	return m_settings.height;
}

float OvPhysics::Entities::CharacterController::GetSlopeLimit() const
{
	return m_settings.slopeLimit;
}

float OvPhysics::Entities::CharacterController::GetStepOffset() const
{
	return m_settings.stepOffset;
}

float OvPhysics::Entities::CharacterController::GetGravity() const
{
	return m_settings.gravity;
}

float OvPhysics::Entities::CharacterController::GetJumpHeight() const
{
	return m_settings.jumpHeight;
}

float OvPhysics::Entities::CharacterController::GetSpeed() const
{
	return m_settings.speed;
}

std::uint32_t OvPhysics::Entities::CharacterController::GetLayer() const
{
	return m_settings.layer;
}

void OvPhysics::Entities::CharacterController::SetRadius(float p_radius)
{
	if (m_settings.radius != p_radius)
	{
		m_settings.radius = std::max(p_radius, 0.01f);
		RecreateController();
	}
}

void OvPhysics::Entities::CharacterController::SetHeight(float p_height)
{
	if (m_settings.height != p_height)
	{
		m_settings.height = std::max(p_height, 0.01f);
		RecreateController();
	}
}

void OvPhysics::Entities::CharacterController::SetSlopeLimit(float p_slopeLimit)
{
	if (m_settings.slopeLimit != p_slopeLimit)
	{
		m_settings.slopeLimit = std::clamp(p_slopeLimit, 0.0f, 89.0f);
		RecreateController();
	}
}

void OvPhysics::Entities::CharacterController::SetStepOffset(float p_stepOffset)
{
	if (m_settings.stepOffset != p_stepOffset)
	{
		m_settings.stepOffset = p_stepOffset;

		if (m_controller)
			m_controller->setStepOffset(m_settings.stepOffset);
	}
}

void OvPhysics::Entities::CharacterController::SetGravity(float p_gravity)
{
	m_settings.gravity = p_gravity;
}

void OvPhysics::Entities::CharacterController::SetJumpHeight(float p_jumpHeight)
{
	m_settings.jumpHeight = std::max(p_jumpHeight, 0.0f);
}

void OvPhysics::Entities::CharacterController::SetSpeed(float p_speed)
{
	m_settings.speed = std::max(p_speed, 0.0f);
}

void OvPhysics::Entities::CharacterController::SetLayer(std::uint32_t p_layer)
{
	m_settings.layer = std::min<std::uint32_t>(p_layer, Settings::CollisionMatrix::kMaxLayers - 1);

	ApplyFilterData();
}
