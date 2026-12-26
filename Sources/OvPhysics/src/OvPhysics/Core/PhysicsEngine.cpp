/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>
#include <utility>

#include <PxPhysicsAPI.h>
#include <extensions/PxDefaultAllocator.h>
#include <extensions/PxDefaultCpuDispatcher.h>
#include <extensions/PxDefaultErrorCallback.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Entities;
using namespace OvPhysics::Tools;

namespace
{
	constexpr physx::PxU32 kMaxRaycastHits = 16;
}

OvPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings & p_settings)
{
	m_allocator = new physx::PxDefaultAllocator();
	m_errorCallback = new physx::PxDefaultErrorCallback();

	m_foundation = ::PxCreateFoundation(PX_PHYSICS_VERSION, *m_allocator, *m_errorCallback);

	if (!m_foundation)
	{
		OVLOG_ERROR("Failed to create the PhysX foundation");
		return;
	}

	const physx::PxTolerancesScale tolerancesScale;

	m_physics = ::PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, tolerancesScale, false, nullptr);

	if (!m_physics)
	{
		OVLOG_ERROR("Failed to create the PhysX physics SDK");
		return;
	}

	m_dispatcher = physx::PxDefaultCpuDispatcherCreate(0);

	physx::PxSceneDesc sceneDesc(tolerancesScale);
	sceneDesc.gravity = Conversion::ToPxVector3(p_settings.gravity);
	sceneDesc.cpuDispatcher = m_dispatcher;
	sceneDesc.filterShader = &PhysicsEngine::SimulationFilterShader;
	sceneDesc.simulationEventCallback = this;
	sceneDesc.flags |= physx::PxSceneFlag::eENABLE_CCD;

	m_scene = m_physics->createScene(sceneDesc);

	if (!m_scene)
	{
		OVLOG_ERROR("Failed to create the PhysX scene");
		return;
	}

	PhysicalObject::s_physics = m_physics;

	ListenToPhysicalObjects();
}

OvPhysics::Core::PhysicsEngine::~PhysicsEngine()
{
	PhysicalObject::s_physics = nullptr;

	if (m_scene)
	{
		m_scene->release();
		m_scene = nullptr;
	}

	if (m_physics)
	{
		m_physics->release();
		m_physics = nullptr;
	}

	if (m_dispatcher)
	{
		m_dispatcher->release();
		m_dispatcher = nullptr;
	}

	if (m_foundation)
	{
		m_foundation->release();
		m_foundation = nullptr;
	}

	delete m_errorCallback;
	delete m_allocator;
}

void OvPhysics::Core::PhysicsEngine::PreUpdate()
{
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(), std::mem_fn(&PhysicalObject::UpdatePhysicsTransform));
}

void OvPhysics::Core::PhysicsEngine::PostUpdate()
{
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(), std::mem_fn(&PhysicalObject::UpdateFTransform));

	TriggerStayEvents();
}

bool OvPhysics::Core::PhysicsEngine::Update(float p_deltaTime)
{
	if (!m_scene || p_deltaTime <= 0.0f)
		return false;

	PreUpdate();

	++m_currentFrame;

	m_scene->simulate(p_deltaTime);

	if (m_scene->fetchResults(true))
	{
		PostUpdate();
		return true;
	}

	return false;
}

std::optional<RaycastHit> OvPhysics::Core::PhysicsEngine::Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance)
{
	if (!m_scene)
		return {};

	physx::PxVec3 origin = Conversion::ToPxVector3(p_origin);
	physx::PxVec3 direction = Conversion::ToPxVector3(p_direction);

	const float directionLength = direction.magnitude();

	if (directionLength == 0.0f)
		return {};

	direction /= directionLength;

	physx::PxRaycastHit hits[kMaxRaycastHits];
	physx::PxRaycastBuffer raycastBuffer(hits, kMaxRaycastHits);

	m_scene->raycast
	(
		origin,
		direction,
		p_distance * directionLength,
		raycastBuffer,
		physx::PxHitFlag::eDEFAULT,
		physx::PxQueryFilterData()
	);

	if (!raycastBuffer.hasAnyHits())
		return {};

	RaycastHit resultHit;

	const physx::PxRaycastHit& firstHit = raycastBuffer.getAnyHit(0);
	resultHit.FirstResultObject = FindPhysicalObject(firstHit.actor);

	for (physx::PxU32 i = 0; i < raycastBuffer.getNbAnyHits(); ++i)
	{
		if (PhysicalObject* object = FindPhysicalObject(raycastBuffer.getAnyHit(i).actor))
			resultHit.ResultObjects.push_back(object);
	}

	return resultHit;
}

void OvPhysics::Core::PhysicsEngine::SetGravity(const OvMaths::FVector3 & p_gravity)
{
	if (m_scene)
		m_scene->setGravity(Conversion::ToPxVector3(p_gravity));
}

OvMaths::FVector3 OvPhysics::Core::PhysicsEngine::GetGravity() const
{
	return m_scene ? Conversion::ToOvVector3(m_scene->getGravity()) : OvMaths::FVector3::Zero;
}

void OvPhysics::Core::PhysicsEngine::ListenToPhysicalObjects()
{
	PhysicalObject::CreatedEvent += [this](PhysicalObject& p_toConsider) { Consider(p_toConsider); };
	PhysicalObject::DestroyedEvent += [this](PhysicalObject& p_toUnconsider) { Unconsider(p_toUnconsider); };

	PhysicalObject::ConsiderEvent += [this](physx::PxRigidActor& p_toConsider) { Consider(p_toConsider); };
	PhysicalObject::UnconsiderEvent += [this](physx::PxRigidActor& p_toUnconsider) { Unconsider(p_toUnconsider); };
}

void OvPhysics::Core::PhysicsEngine::Consider(PhysicalObject& p_toConsider)
{
	m_physicalObjects.push_back(std::ref(p_toConsider));
}

void OvPhysics::Core::PhysicsEngine::Unconsider(PhysicalObject& p_toUnconsider)
{
	{
		auto found = std::find_if(m_physicalObjects.begin(), m_physicalObjects.end(), [&p_toUnconsider](std::reference_wrapper<PhysicalObject> element)
			{
				return std::addressof(p_toUnconsider) == std::addressof(element.get());
			});

		if (found != m_physicalObjects.end())
			m_physicalObjects.erase(found);
	}

	{
		for (auto it = m_triggerEvents.begin(); it != m_triggerEvents.end();)
		{
			if (it->second.first == std::addressof(p_toUnconsider) || it->second.second == std::addressof(p_toUnconsider))
				it = m_triggerEvents.erase(it);
			else
				++it;
		}
	}
}

void OvPhysics::Core::PhysicsEngine::Consider(physx::PxRigidActor& p_toConsider)
{
	if (!m_scene)
		return;

	m_scene->addActor(p_toConsider);

	if (p_toConsider.userData)
		m_actorToPhysicalObject[static_cast<physx::PxActor*>(&p_toConsider)] = static_cast<PhysicalObject*>(p_toConsider.userData);
}

void OvPhysics::Core::PhysicsEngine::Unconsider(physx::PxRigidActor& p_toUnconsider)
{
	if (m_scene)
		m_scene->removeActor(p_toUnconsider);

	m_actorToPhysicalObject.erase(static_cast<physx::PxActor*>(&p_toUnconsider));
}

PhysicalObject* OvPhysics::Core::PhysicsEngine::FindPhysicalObject(physx::PxActor* p_actor) const
{
	if (!p_actor)
		return nullptr;

	const auto found = m_actorToPhysicalObject.find(p_actor);
	return found != m_actorToPhysicalObject.end() ? found->second : nullptr;
}

void OvPhysics::Core::PhysicsEngine::TriggerStayEvents()
{
	for (auto& [key, contact] : m_triggerEvents)
	{
		(void)key;

		if (contact.lastFrame != m_currentFrame)
		{
			if (contact.first->IsTrigger())
				contact.first->TriggerStayEvent.Invoke(*contact.second);

			if (contact.second->IsTrigger())
				contact.second->TriggerStayEvent.Invoke(*contact.first);

			contact.lastFrame = m_currentFrame;
		}
	}
}

void OvPhysics::Core::PhysicsEngine::onConstraintBreak(physx::PxConstraintInfo* p_constraints, physx::PxU32 p_count)
{
	PX_UNUSED(p_constraints);
	PX_UNUSED(p_count);
}

void OvPhysics::Core::PhysicsEngine::onWake(physx::PxActor** p_actors, physx::PxU32 p_count)
{
	PX_UNUSED(p_actors);
	PX_UNUSED(p_count);
}

void OvPhysics::Core::PhysicsEngine::onSleep(physx::PxActor** p_actors, physx::PxU32 p_count)
{
	PX_UNUSED(p_actors);
	PX_UNUSED(p_count);
}

void OvPhysics::Core::PhysicsEngine::onContact(const physx::PxContactPairHeader& p_pairHeader, const physx::PxContactPair* p_pairs, physx::PxU32 p_nbPairs)
{
	if (p_nbPairs == 0)
		return;

	PhysicalObject* object0 = FindPhysicalObject(p_pairHeader.actors[0]);
	PhysicalObject* object1 = FindPhysicalObject(p_pairHeader.actors[1]);

	if (!object0 || !object1 || object0 == object1)
		return;

	/* Trigger pairs are reported through onTrigger */
	if (object0->IsTrigger() || object1->IsTrigger())
		return;

	for (physx::PxU32 i = 0; i < p_nbPairs; ++i)
	{
		const physx::PxPairFlags events = p_pairs[i].events;

		if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_FOUND))
		{
			object0->CollisionStartEvent.Invoke(*object1);
			object1->CollisionStartEvent.Invoke(*object0);

			object0->CollisionStayEvent.Invoke(*object1);
			object1->CollisionStayEvent.Invoke(*object0);
		}
		else if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS))
		{
			object0->CollisionStayEvent.Invoke(*object1);
			object1->CollisionStayEvent.Invoke(*object0);
		}

		if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_LOST))
		{
			object0->CollisionStopEvent.Invoke(*object1);
			object1->CollisionStopEvent.Invoke(*object0);
		}
	}
}

void OvPhysics::Core::PhysicsEngine::onTrigger(physx::PxTriggerPair* p_pairs, physx::PxU32 p_count)
{
	for (physx::PxU32 i = 0; i < p_count; ++i)
	{
		const physx::PxTriggerPair& pair = p_pairs[i];

		PhysicalObject* triggerObject = FindPhysicalObject(pair.triggerActor);
		PhysicalObject* otherObject = FindPhysicalObject(pair.otherActor);

		if (!triggerObject || !otherObject)
			continue;

		const std::uintptr_t address0 = reinterpret_cast<std::uintptr_t>(triggerObject);
		const std::uintptr_t address1 = reinterpret_cast<std::uintptr_t>(otherObject);
		const auto key = std::make_pair(std::min(address0, address1), std::max(address0, address1));

		if (pair.status == physx::PxPairFlag::eNOTIFY_TOUCH_FOUND)
		{
			TriggerContact& contact = m_triggerEvents[key];

			if (contact.first == nullptr)
			{
				contact.first = address0 < address1 ? triggerObject : otherObject;
				contact.second = address0 < address1 ? otherObject : triggerObject;

				if (triggerObject->IsTrigger())
				{
					triggerObject->TriggerStartEvent.Invoke(*otherObject);
					triggerObject->TriggerStayEvent.Invoke(*otherObject);
				}

				if (otherObject->IsTrigger())
				{
					otherObject->TriggerStartEvent.Invoke(*triggerObject);
					otherObject->TriggerStayEvent.Invoke(*triggerObject);
				}
			}

			contact.lastFrame = m_currentFrame;
		}
		else if (pair.status == physx::PxPairFlag::eNOTIFY_TOUCH_LOST)
		{
			if (triggerObject->IsTrigger())
				triggerObject->TriggerStopEvent.Invoke(*otherObject);

			if (otherObject->IsTrigger())
				otherObject->TriggerStopEvent.Invoke(*triggerObject);

			m_triggerEvents.erase(key);
		}
	}
}

void OvPhysics::Core::PhysicsEngine::onAdvance(const physx::PxRigidBody* const* p_bodyBuffer, const physx::PxTransform* p_poseBuffer, physx::PxU32 p_count)
{
	PX_UNUSED(p_bodyBuffer);
	PX_UNUSED(p_poseBuffer);
	PX_UNUSED(p_count);
}

physx::PxFilterFlags OvPhysics::Core::PhysicsEngine::SimulationFilterShader
(
	physx::PxFilterObjectAttributes p_attributes0, physx::PxFilterData p_filterData0,
	physx::PxFilterObjectAttributes p_attributes1, physx::PxFilterData p_filterData1,
	physx::PxPairFlags& p_pairFlags, const void* p_constantBlock, physx::PxU32 p_constantBlockSize)
{
	PX_UNUSED(p_filterData0);
	PX_UNUSED(p_filterData1);
	PX_UNUSED(p_constantBlock);
	PX_UNUSED(p_constantBlockSize);

	/* Triggers are reported through onTrigger */
	if (physx::PxFilterObjectIsTrigger(p_attributes0) || physx::PxFilterObjectIsTrigger(p_attributes1))
	{
		p_pairFlags = physx::PxPairFlag::eTRIGGER_DEFAULT;
		return physx::PxFilterFlags();
	}

	p_pairFlags = physx::PxPairFlag::eSOLVE_CONTACT
		| physx::PxPairFlag::eDETECT_DISCRETE_CONTACT
		| physx::PxPairFlag::eDETECT_CCD_CONTACT
		| physx::PxPairFlag::eNOTIFY_TOUCH_FOUND
		| physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS
		| physx::PxPairFlag::eNOTIFY_TOUCH_LOST;

	return physx::PxFilterFlags();
}
