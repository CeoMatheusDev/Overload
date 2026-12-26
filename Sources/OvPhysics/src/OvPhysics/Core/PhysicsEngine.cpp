/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>
#include <utility>

#include <PxPhysicsAPI.h>
#include <characterkinematic/PxControllerManager.h>
#include <extensions/PxDefaultAllocator.h>
#include <extensions/PxDefaultCpuDispatcher.h>
#include <extensions/PxDefaultErrorCallback.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/CharacterController.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Entities;
using namespace OvPhysics::Tools;

namespace
{
	/*
	* PhysX reports raycast hits as they are found, which means that they are neither ordered
	* along the ray nor limited to a reasonable amount. This callback collects every hit so
	* that the engine can sort them by distance instead of relying on a fixed size buffer
	* (PxRaycastBuffer), which used to silently drop the hits beyond its capacity.
	*/
	class RaycastCollector final : public physx::PxRaycastCallback
	{
	public:
		explicit RaycastCollector(std::vector<physx::PxRaycastHit>& p_hits) :
			physx::PxRaycastCallback(m_batch, kBatchSize),
			m_hits(p_hits)
		{
		}

		/*
		* Involved whenever a batch of touching hits is ready. PhysX only reports touching hits
		* (instead of a single blocking one) when the callback exposes a non-empty touch buffer,
		* which is why the callback keeps its own batch.
		*/
		physx::PxAgain processTouches(const physx::PxRaycastHit* p_buffer, physx::PxU32 p_nbHits) override
		{
			m_hits.insert(m_hits.end(), p_buffer, p_buffer + p_nbHits);
			return true;
		}

	private:
		static constexpr physx::PxU32 kBatchSize = 32;

		physx::PxRaycastHit m_batch[kBatchSize];
		std::vector<physx::PxRaycastHit>& m_hits;
	};

	/*
	* A character controller is not simulated (See CharacterController::kFilterFlag), so the
	* engine looks for the triggers it overlaps itself. Only the trigger shapes sharing a
	* collision layer with the character are kept: the collision matrix applies to the
	* characters exactly like it does for the physical objects.
	*/
	class CharacterOverlapFilter final : public physx::PxQueryFilterCallback
	{
	public:
		explicit CharacterOverlapFilter(const physx::PxRigidActor& p_characterActor) :
			m_characterActor(p_characterActor)
		{
		}

		physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData& p_filterData, const physx::PxShape* p_shape, const physx::PxRigidActor* p_actor, physx::PxHitFlags&) override
		{
			if (!p_shape || !p_actor || p_actor == std::addressof(m_characterActor))
				return physx::PxQueryHitType::eNONE;

			/* A character only activates triggers */
			if (!p_shape->getFlags().isSet(physx::PxShapeFlag::eTRIGGER_SHAPE))
				return physx::PxQueryHitType::eNONE;

			const physx::PxFilterData triggerFilterData = p_shape->getQueryFilterData();

			if ((p_filterData.word0 & triggerFilterData.word1) == 0 || (triggerFilterData.word0 & p_filterData.word1) == 0)
				return physx::PxQueryHitType::eNONE;

			return physx::PxQueryHitType::eTOUCH;
		}

		physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&, const physx::PxQueryHit&, const physx::PxShape*, const physx::PxRigidActor*) override
		{
			return physx::PxQueryHitType::eTOUCH;
		}

	private:
		const physx::PxRigidActor& m_characterActor;
	};

	/*
	* PhysX reports the contact points of a pair in the order they have been generated. The
	* strongest one (The one with the biggest impulse) is the most interesting one to report
	* to the game, so it is the one exposed through the ContactInfo of both objects.
	*/
	/*
	* Collects every shape found by an overlap query. PhysX would use a fixed size buffer
	* (PxOverlapBuffer) otherwise, silently dropping the shapes beyond its capacity.
	*/
	class OverlapCollector final : public physx::PxOverlapCallback
	{
	public:
		explicit OverlapCollector(std::vector<physx::PxOverlapHit>& p_hits) :
			physx::PxOverlapCallback(m_batch, kBatchSize),
			m_hits(p_hits)
		{
		}

		physx::PxAgain processTouches(const physx::PxOverlapHit* p_buffer, physx::PxU32 p_nbHits) override
		{
			m_hits.insert(m_hits.end(), p_buffer, p_buffer + p_nbHits);
			return true;
		}

	private:
		static constexpr physx::PxU32 kBatchSize = 32;

		physx::PxOverlapHit m_batch[kBatchSize];
		std::vector<physx::PxOverlapHit>& m_hits;
	};

	/*
	* PhysX does not generate pairs between two trigger shapes. The engine therefore queries
	* the overlaps of every trigger shape and keeps only the trigger shapes of other actors
	* that share a collision layer with the queried one.
	*/
	class TriggerQueryFilter final : public physx::PxQueryFilterCallback
	{
	public:
		TriggerQueryFilter(const physx::PxShape& p_source, const physx::PxRigidActor& p_actor) :
			m_source(p_source),
			m_actor(p_actor)
		{
		}

		physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData& p_filterData, const physx::PxShape* p_shape, const physx::PxRigidActor* p_actor, physx::PxHitFlags&) override
		{
			if (!p_shape || !p_actor || p_shape == std::addressof(m_source) || p_actor == std::addressof(m_actor))
				return physx::PxQueryHitType::eNONE;

			if (!p_shape->getFlags().isSet(physx::PxShapeFlag::eTRIGGER_SHAPE))
				return physx::PxQueryHitType::eNONE;

			const physx::PxFilterData otherFilterData = p_shape->getQueryFilterData();

			if ((p_filterData.word0 & otherFilterData.word1) == 0 || (otherFilterData.word0 & p_filterData.word1) == 0)
				return physx::PxQueryHitType::eNONE;

			return physx::PxQueryHitType::eTOUCH;
		}

		physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&, const physx::PxQueryHit&, const physx::PxShape*, const physx::PxRigidActor*) override
		{
			return physx::PxQueryHitType::eTOUCH;
		}

	private:
		const physx::PxShape& m_source;
		const physx::PxRigidActor& m_actor;
	};

	/*
	* PhysX reports the contact points of a pair in the order they have been generated. The
	* strongest one (The one with the biggest impulse) is the most interesting one to report
	* to the game, so it is the one exposed through the ContactInfo of both objects.
	*/
	void ExtractContact(const physx::PxContactPair& p_pair, ContactInfo& p_contact0, ContactInfo& p_contact1)
	{
		physx::PxContactPairPoint points[8];

		const physx::PxU32 count = p_pair.extractContacts(points, 8);

		if (count == 0)
			return;

		physx::PxU32 best = 0;
		float bestImpulse = -1.0f;

		for (physx::PxU32 i = 0; i < count; ++i)
		{
			const float impulse = points[i].impulse.magnitudeSquared();

			if (impulse > bestImpulse)
			{
				bestImpulse = impulse;
				best = i;
			}
		}

		/* The normal of a contact point goes from the second shape to the first one */
		const physx::PxVec3 position = points[best].position;
		const physx::PxVec3 normal = points[best].normal;
		const physx::PxVec3 impulse = points[best].impulse;

		p_contact0.position = Conversion::ToOvVector3(position);
		p_contact0.normal = Conversion::ToOvVector3(normal);
		p_contact0.impulse = Conversion::ToOvVector3(impulse);
		p_contact0.separation = points[best].separation;

		p_contact1.position = p_contact0.position;
		p_contact1.normal = -p_contact0.normal;
		p_contact1.impulse = -p_contact0.impulse;
		p_contact1.separation = p_contact0.separation;
	}
}

OvPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings & p_settings) :
	m_collisionMatrix(p_settings.collisionMatrix),
	m_fixedTimeStep(p_settings.fixedTimeStep > 0.0f ? p_settings.fixedTimeStep : (1.0f / 60.0f)),
	m_maxSubSteps(std::max<std::uint32_t>(p_settings.maxSubSteps, 1))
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

	/* The character controllers (PhysX CCT) are created through a controller manager owned by the scene */
	m_controllerManager = ::PxCreateControllerManager(*m_scene);

	if (!m_controllerManager)
		OVLOG_ERROR("Failed to create the PhysX controller manager");

	PhysicalObject::s_physics = m_physics;
	PhysicalObject::s_tolerancesScale = tolerancesScale;
	PhysicalObject::s_collisionMatrix = m_collisionMatrix;

	Entities::CharacterController::s_scene = m_scene;
	Entities::CharacterController::s_controllerManager = m_controllerManager;
	Entities::CharacterController::s_collisionMatrix = m_collisionMatrix;

	ListenToPhysicalObjects();
}

OvPhysics::Core::PhysicsEngine::~PhysicsEngine()
{
	PhysicalObject::s_physics = nullptr;
	PhysicalObject::s_collisionMatrix = Settings::CollisionMatrix{};

	Entities::CharacterController::s_scene = nullptr;
	Entities::CharacterController::s_controllerManager = nullptr;
	Entities::CharacterController::s_collisionMatrix = Settings::CollisionMatrix{};

	/* The controller manager has to be released before the scene it belongs to */
	if (m_controllerManager)
	{
		m_controllerManager->release();
		m_controllerManager = nullptr;
	}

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
	/* The objects are copied, since applying the transform of an object can wake up listeners
	 * that create or destroy other physical objects */
	for (PhysicalObject* object : GetAlivePhysicalObjects())
		if (IsPhysicalObjectAlive(object))
			object->UpdateFTransform();

	/* Trigger/trigger pairs are detected after the simulation, before the stay events */
	TriggerTriggerEvents();

	/* PhysX never simulates the pairs of a character, so its trigger overlaps are queried */
	CharacterTriggerEvents();

	TriggerStayEvents();

	/* The listeners run here, once the engine is done touching its own containers */
	DispatchEvents();
}

std::uint32_t OvPhysics::Core::PhysicsEngine::Update(float p_deltaTime)
{
	if (!m_scene || p_deltaTime <= 0.0f)
		return 0;

	/*
	* The frame time is accumulated and consumed with fixed steps, like Bullet's
	* stepSimulation(dt, 10) used to do. Feeding PhysX with the frame time directly would make
	* the simulation depend on the frame rate, and therefore break the "fixed" update contract.
	*/
	m_accumulator += p_deltaTime;

	std::uint32_t stepCount = 0;

	while (m_accumulator >= m_fixedTimeStep && stepCount < m_maxSubSteps)
	{
		PreUpdate();

		++m_currentFrame;

		m_scene->simulate(m_fixedTimeStep);

		if (!m_scene->fetchResults(true))
			break;

		PostUpdate();

		m_accumulator -= m_fixedTimeStep;
		++stepCount;
	}

	/* The simulation cannot keep up with the frame rate: drop the remaining time instead of
	 * simulating more and more steps every frame (spiral of death) */
	if (stepCount == m_maxSubSteps)
		m_accumulator = 0.0f;

	return stepCount;
}

float OvPhysics::Core::PhysicsEngine::GetFixedTimeStep() const
{
	return m_fixedTimeStep;
}

void OvPhysics::Core::PhysicsEngine::SetFixedTimeStep(float p_fixedTimeStep)
{
	if (p_fixedTimeStep <= 0.0f)
		return;

	m_fixedTimeStep = p_fixedTimeStep;
	m_accumulator = 0.0f;
}

std::optional<RaycastHit> OvPhysics::Core::PhysicsEngine::Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance)
{
	if (!m_scene)
		return {};

	const physx::PxVec3 origin = Conversion::ToPxVector3(p_origin);
	physx::PxVec3 direction = Conversion::ToPxVector3(p_direction);

	const float directionLength = direction.magnitude();

	if (directionLength == 0.0f)
		return {};

	direction /= directionLength;

	std::vector<physx::PxRaycastHit> hits;
	RaycastCollector collector(hits);

	m_scene->raycast
	(
		origin,
		direction,
		p_distance * directionLength,
		collector,
		physx::PxHitFlag::eDEFAULT,
		physx::PxQueryFilterData()
	);

	if (hits.empty())
		return {};

	/* PhysX does not guarantee any particular order, so the closest hit has to be searched */
	std::sort(hits.begin(), hits.end(), [](const physx::PxRaycastHit& p_left, const physx::PxRaycastHit& p_right)
	{
		return p_left.distance < p_right.distance;
	});

	RaycastHit resultHit;

	for (const physx::PxRaycastHit& hit : hits)
	{
		PhysicalObject* object = FindPhysicalObject(hit.actor);

		if (!object)
			continue;

		if (!resultHit.FirstResultObject)
			resultHit.FirstResultObject = object;

		/* A single physical object can be hit multiple times (once per shape) */
		if (std::find(resultHit.ResultObjects.begin(), resultHit.ResultObjects.end(), object) == resultHit.ResultObjects.end())
			resultHit.ResultObjects.push_back(object);
	}

	if (!resultHit.FirstResultObject)
		return {};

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

void OvPhysics::Core::PhysicsEngine::SetCollisionMatrix(const Settings::CollisionMatrix& p_collisionMatrix)
{
	if (m_collisionMatrix == p_collisionMatrix)
		return;

	m_collisionMatrix = p_collisionMatrix;
	RefilterPhysicalObjects();
}

const OvPhysics::Settings::CollisionMatrix& OvPhysics::Core::PhysicsEngine::GetCollisionMatrix() const
{
	return m_collisionMatrix;
}

void OvPhysics::Core::PhysicsEngine::SetLayerCollision(std::uint32_t p_layerA, std::uint32_t p_layerB, bool p_enabled)
{
	Settings::CollisionMatrix collisionMatrix = m_collisionMatrix;
	collisionMatrix.SetCollisionEnabled(p_layerA, p_layerB, p_enabled);
	SetCollisionMatrix(collisionMatrix);
}

bool OvPhysics::Core::PhysicsEngine::IsLayerCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB) const
{
	return m_collisionMatrix.IsCollisionEnabled(p_layerA, p_layerB);
}

void OvPhysics::Core::PhysicsEngine::RefilterPhysicalObjects()
{
	/* Objects read the matrix through PhysicalObject::s_collisionMatrix */
	PhysicalObject::s_collisionMatrix = m_collisionMatrix;
	Entities::CharacterController::s_collisionMatrix = m_collisionMatrix;

	/* Character controllers are not physical objects: their shape has to be updated by hand */
	Entities::CharacterController::RefilterControllers();

	for (auto& physicalObject : m_physicalObjects)
	{
		PhysicalObject& object = physicalObject.get();

		object.ApplyCollisionFilter();

		/* PhysX only updates the pairs of the actors that are part of the scene */
		if (m_scene && object.m_actor && object.m_considered)
			m_scene->resetFiltering(*object.m_actor);
	}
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
	m_alivePhysicalObjects.insert(std::addressof(p_toConsider));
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

	m_alivePhysicalObjects.erase(std::addressof(p_toUnconsider));

	/* The object is being destroyed, its listeners cannot be safely invoked anymore */
	ClearTriggerContacts(p_toUnconsider, false);
	ClearCharacterTriggerContacts(p_toUnconsider, false);
}

bool OvPhysics::Core::PhysicsEngine::IsPhysicalObjectAlive(const PhysicalObject* p_object) const
{
	return p_object && m_alivePhysicalObjects.find(p_object) != m_alivePhysicalObjects.end();
}

std::vector<OvPhysics::Entities::PhysicalObject*> OvPhysics::Core::PhysicsEngine::GetAlivePhysicalObjects() const
{
	std::vector<PhysicalObject*> objects;
	objects.reserve(m_physicalObjects.size());

	for (const auto& object : m_physicalObjects)
		objects.push_back(std::addressof(object.get()));

	return objects;
}

bool OvPhysics::Core::PhysicsEngine::PendingEvent::IsStartOrStay() const
{
	switch (type)
	{
	case EType::COLLISION_START:
	case EType::COLLISION_STAY:
	case EType::CONTACT_START:
	case EType::CONTACT_STAY:
	case EType::TRIGGER_START:
	case EType::TRIGGER_STAY:
	case EType::CHARACTER_TRIGGER_START:
	case EType::CHARACTER_TRIGGER_STAY:
		return true;

	default:
		return false;
	}
}

void OvPhysics::Core::PhysicsEngine::QueueEvent(PendingEvent::EType p_type, PhysicalObject& p_target, PhysicalObject& p_other)
{
	PendingEvent event;
	event.type = p_type;
	event.target = std::addressof(p_target);
	event.other = std::addressof(p_other);

	m_pendingEvents.push_back(event);
}

void OvPhysics::Core::PhysicsEngine::QueueEvent(PendingEvent::EType p_type, PhysicalObject& p_target, PhysicalObject& p_other, const ContactInfo& p_contact)
{
	PendingEvent event;
	event.type = p_type;
	event.target = std::addressof(p_target);
	event.other = std::addressof(p_other);
	event.contact = p_contact;

	m_pendingEvents.push_back(event);
}

/*
* A collision is reported to both of its participants, and each of them receives its own
* contact details (The normal and the impulse are relative to the object receiving the event).
*/
void OvPhysics::Core::PhysicsEngine::QueueCollision
(
	PendingEvent::EType p_type,
	PhysicalObject& p_first,
	PhysicalObject& p_second,
	const ContactInfo& p_firstContact,
	const ContactInfo& p_secondContact
)
{
	const bool isStart = p_type == PendingEvent::EType::COLLISION_START;
	const bool isStay = p_type == PendingEvent::EType::COLLISION_STAY;

	const PendingEvent::EType contactType = isStart ? PendingEvent::EType::CONTACT_START
		: isStay ? PendingEvent::EType::CONTACT_STAY
		: PendingEvent::EType::CONTACT_STOP;

	QueueEvent(p_type, p_first, p_second);
	QueueEvent(p_type, p_second, p_first);

	QueueEvent(contactType, p_first, p_second, p_firstContact);
	QueueEvent(contactType, p_second, p_first, p_secondContact);
}

void OvPhysics::Core::PhysicsEngine::DispatchEvents()
{
	if (m_dispatchingEvents)
		return;

	m_dispatchingEvents = true;

	while (!m_pendingEvents.empty())
	{
		const PendingEvent event = m_pendingEvents.front();
		m_pendingEvents.pop_front();

		/* A listener may have destroyed one of the objects involved in a pending event */
		if (!IsPhysicalObjectAlive(event.target))
			continue;

		if (event.character && !IsCharacterAlive(event.character))
			continue;

		PhysicalObject& target = *event.target;

		/*
		* A pair that has been closed during this step must not report anything else than its
		* stop: a listener disabling an object (Collecting an item in a TriggerStart) would
		* otherwise receive the stay event that was queued before the object was disabled.
		*/
		if (event.IsStartOrStay() && !target.IsEnabled())
			continue;

		if (event.character)
		{
			if (event.IsStartOrStay() && !event.character->IsEnabled())
				continue;

			switch (event.type)
			{
			case PendingEvent::EType::CHARACTER_TRIGGER_START:
				target.CharacterTriggerStartEvent.Invoke(*event.character);
				break;

			case PendingEvent::EType::CHARACTER_TRIGGER_STAY:
				target.CharacterTriggerStayEvent.Invoke(*event.character);
				break;

			case PendingEvent::EType::CHARACTER_TRIGGER_STOP:
				target.CharacterTriggerStopEvent.Invoke(*event.character);
				break;

			default:
				break;
			}

			continue;
		}

		if (!IsPhysicalObjectAlive(event.other))
			continue;

		PhysicalObject& other = *event.other;

		if (event.IsStartOrStay() && !other.IsEnabled())
			continue;

		switch (event.type)
		{
		case PendingEvent::EType::COLLISION_START:
			target.CollisionStartEvent.Invoke(other);
			break;

		case PendingEvent::EType::COLLISION_STAY:
			target.CollisionStayEvent.Invoke(other);
			break;

		case PendingEvent::EType::COLLISION_STOP:
			target.CollisionStopEvent.Invoke(other);
			break;

		case PendingEvent::EType::CONTACT_START:
			target.ContactStartEvent.Invoke(other, event.contact);
			break;

		case PendingEvent::EType::CONTACT_STAY:
			target.ContactStayEvent.Invoke(other, event.contact);
			break;

		case PendingEvent::EType::CONTACT_STOP:
			target.ContactStopEvent.Invoke(other, event.contact);
			break;

		case PendingEvent::EType::TRIGGER_START:
			target.TriggerStartEvent.Invoke(other);
			break;

		case PendingEvent::EType::TRIGGER_STAY:
			target.TriggerStayEvent.Invoke(other);
			break;

		case PendingEvent::EType::TRIGGER_STOP:
			target.TriggerStopEvent.Invoke(other);
			break;
		}
	}

	m_dispatchingEvents = false;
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
	PhysicalObject* object = FindPhysicalObject(&p_toUnconsider);

	if (m_scene)
		m_scene->removeActor(p_toUnconsider);

	m_actorToPhysicalObject.erase(static_cast<physx::PxActor*>(&p_toUnconsider));

	/*
	* The actor just left the scene (disabled, recreated, or destroyed), so PhysX will not
	* report the trigger pairs it is part of anymore. Those pairs have to be discarded here,
	* otherwise TriggerStay would keep being invoked every frame and TriggerStop would never
	* be sent. Listeners are only notified when the object survives the removal.
	*/
	if (object)
	{
		ClearTriggerContacts(*object, !object->m_destroying);
		ClearCharacterTriggerContacts(*object, !object->m_destroying);
	}
}

void OvPhysics::Core::PhysicsEngine::ClearTriggerContacts(PhysicalObject& p_object, bool p_notify)
{
	/* The pairs are removed first, so that the event listeners always observe a clean state */
	std::vector<std::pair<PhysicalObject*, PhysicalObject*>> stoppedContacts;

	for (auto it = m_triggerEvents.begin(); it != m_triggerEvents.end();)
	{
		TriggerContact& contact = it->second;

		if (contact.first == std::addressof(p_object) || contact.second == std::addressof(p_object))
		{
			PhysicalObject* other = contact.first == std::addressof(p_object) ? contact.second : contact.first;

			if (p_notify && other)
				stoppedContacts.emplace_back(std::addressof(p_object), other);

			it = m_triggerEvents.erase(it);
		}
		else
		{
			++it;
		}
	}

	for (const auto& [first, second] : stoppedContacts)
	{
		/* ClearTriggerContacts can be called from a listener (A script disabling an object), in
		 * which case the stop events are queued and reported by the dispatching loop */
		if (first->IsTrigger())
			QueueEvent(PendingEvent::EType::TRIGGER_STOP, *first, *second);

		if (second->IsTrigger())
			QueueEvent(PendingEvent::EType::TRIGGER_STOP, *second, *first);
	}

	DispatchEvents();
}

PhysicalObject* OvPhysics::Core::PhysicsEngine::FindPhysicalObject(physx::PxActor* p_actor) const
{
	if (!p_actor)
		return nullptr;

	const auto found = m_actorToPhysicalObject.find(p_actor);
	return found != m_actorToPhysicalObject.end() ? found->second : nullptr;
}

void OvPhysics::Core::PhysicsEngine::QueueCharacterEvent(PendingEvent::EType p_type, CharacterController& p_character, PhysicalObject& p_trigger)
{
	PendingEvent event;
	event.type = p_type;
	event.target = std::addressof(p_trigger);
	event.character = std::addressof(p_character);

	m_pendingEvents.push_back(event);
}

bool OvPhysics::Core::PhysicsEngine::IsCharacterAlive(const CharacterController* p_character) const
{
	if (!p_character)
		return false;

	const std::vector<CharacterController*>& controllers = CharacterController::GetControllers();

	return std::find(controllers.begin(), controllers.end(), p_character) != controllers.end();
}

void OvPhysics::Core::PhysicsEngine::ClearCharacterTriggerContacts(PhysicalObject& p_object, bool p_notify)
{
	/* Same contract as ClearTriggerContacts: the pairs are removed first, the stop events are
	 * queued afterwards, so a listener never observes a half-cleared state */
	std::vector<std::pair<CharacterController*, PhysicalObject*>> stoppedContacts;

	for (auto it = m_characterTriggerEvents.begin(); it != m_characterTriggerEvents.end();)
	{
		if (it->second.trigger == std::addressof(p_object))
		{
			if (p_notify && it->second.character)
				stoppedContacts.emplace_back(it->second.character, std::addressof(p_object));

			it = m_characterTriggerEvents.erase(it);
		}
		else
		{
			++it;
		}
	}

	for (const auto& [character, trigger] : stoppedContacts)
		QueueCharacterEvent(PendingEvent::EType::CHARACTER_TRIGGER_STOP, *character, *trigger);
}

void OvPhysics::Core::PhysicsEngine::CharacterTriggerEvents()
{
	using Key = std::pair<std::uintptr_t, std::uintptr_t>;

	if (!m_scene)
		return;

	/* The characters that have been destroyed silently lose their pairs */
	for (auto it = m_characterTriggerEvents.begin(); it != m_characterTriggerEvents.end();)
	{
		if (!IsCharacterAlive(it->second.character) || !IsPhysicalObjectAlive(it->second.trigger))
			it = m_characterTriggerEvents.erase(it);
		else
			++it;
	}

	for (CharacterController* controller : CharacterController::GetControllers())
	{
		if (!controller || !controller->IsEnabled())
			continue;

		physx::PxRigidActor* actor = controller->GetActor();

		if (!actor || actor->getNbShapes() == 0)
			continue;

		physx::PxShape* shape = nullptr;

		if (actor->getShapes(&shape, 1) != 1 || !shape)
			continue;

		/* The capsule of the controller (Its position is the center of the capsule) */
		const physx::PxCapsuleGeometry geometry
		(
			std::max(controller->GetRadius(), 0.01f),
			std::max(controller->GetHeight(), 0.01f) * 0.5f
		);

		const OvMaths::FVector3 position = controller->GetPosition();
		const physx::PxTransform pose(Conversion::ToPxVector3(position));

		std::vector<physx::PxOverlapHit> hits;
		OverlapCollector collector(hits);
		CharacterOverlapFilter queryFilter(*actor);

		const physx::PxQueryFilterData filterData
		(
			shape->getQueryFilterData(),
			physx::PxQueryFlag::ePREFILTER | physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::eDYNAMIC
		);

		m_scene->overlap(geometry, pose, collector, filterData, &queryFilter);

		/* A compound trigger reports one hit per shape, the pair itself is reported once */
		std::unordered_set<std::uintptr_t> reported;

		for (const physx::PxOverlapHit& hit : hits)
		{
			if (!hit.shape)
				continue;

			PhysicalObject* trigger = FindPhysicalObject(hit.shape->getActor());

			if (!trigger || !trigger->IsTrigger() || !trigger->IsEnabled())
				continue;

			if (!reported.insert(reinterpret_cast<std::uintptr_t>(trigger)).second)
				continue;

			const Key key(reinterpret_cast<std::uintptr_t>(controller), reinterpret_cast<std::uintptr_t>(trigger));

			const auto found = m_characterTriggerEvents.find(key);

			if (found == m_characterTriggerEvents.end())
			{
				CharacterTriggerContact contact;
				contact.character = controller;
				contact.trigger = trigger;
				contact.lastFrame = m_currentFrame;

				m_characterTriggerEvents[key] = contact;

				QueueCharacterEvent(PendingEvent::EType::CHARACTER_TRIGGER_START, *controller, *trigger);
				QueueCharacterEvent(PendingEvent::EType::CHARACTER_TRIGGER_STAY, *controller, *trigger);
			}
			else
			{
				found->second.lastFrame = m_currentFrame;

				QueueCharacterEvent(PendingEvent::EType::CHARACTER_TRIGGER_STAY, *controller, *trigger);
			}
		}
	}

	/* The pairs that have not been found again during this step are over */
	std::vector<std::pair<CharacterController*, PhysicalObject*>> stoppedContacts;

	for (auto it = m_characterTriggerEvents.begin(); it != m_characterTriggerEvents.end();)
	{
		if (it->second.lastFrame != m_currentFrame)
		{
			stoppedContacts.emplace_back(it->second.character, it->second.trigger);
			it = m_characterTriggerEvents.erase(it);
		}
		else
		{
			++it;
		}
	}

	for (const auto& [character, trigger] : stoppedContacts)
		QueueCharacterEvent(PendingEvent::EType::CHARACTER_TRIGGER_STOP, *character, *trigger);
}

void OvPhysics::Core::PhysicsEngine::TriggerStayEvents()
{
	using Key = std::pair<std::uintptr_t, std::uintptr_t>;

	std::vector<Key> stays;
	std::vector<Key> endedContacts;

	for (auto& [key, contact] : m_triggerEvents)
	{
		/* A manual contact that has not been found again during this step is over */
		if (contact.manual && contact.seenFrame != m_currentFrame)
		{
			endedContacts.push_back(key);
			continue;
		}

		if (contact.lastFrame != m_currentFrame)
		{
			contact.lastFrame = m_currentFrame;
			stays.push_back(key);
		}
	}

	/* The events are queued, the container is never observed by a listener halfway through */
	for (const Key& key : stays)
	{
		const auto found = m_triggerEvents.find(key);

		if (found == m_triggerEvents.end())
			continue;

		const TriggerContact& contact = found->second;

		if (contact.first->IsTrigger())
			QueueEvent(PendingEvent::EType::TRIGGER_STAY, *contact.first, *contact.second);

		if (contact.second->IsTrigger())
			QueueEvent(PendingEvent::EType::TRIGGER_STAY, *contact.second, *contact.first);
	}

	for (const Key& key : endedContacts)
	{
		const auto found = m_triggerEvents.find(key);

		if (found == m_triggerEvents.end())
			continue;

		const TriggerContact& contact = found->second;

		const bool firstIsTrigger = contact.first->IsTrigger();
		const bool secondIsTrigger = contact.second->IsTrigger();

		PhysicalObject* first = contact.first;
		PhysicalObject* second = contact.second;

		m_triggerEvents.erase(found);

		if (firstIsTrigger)
			QueueEvent(PendingEvent::EType::TRIGGER_STOP, *first, *second);

		if (secondIsTrigger)
			QueueEvent(PendingEvent::EType::TRIGGER_STOP, *second, *first);
	}
}

void OvPhysics::Core::PhysicsEngine::TriggerTriggerEvents()
{
	if (!m_scene)
		return;

	/* The list is copied, so that a listener that creates or destroys a physical object cannot
	 * invalidate the iteration (The events themselves are dispatched at the end of the step) */
	for (PhysicalObject* objectPtr : GetAlivePhysicalObjects())
	{
		if (!IsPhysicalObjectAlive(objectPtr))
			continue;

		PhysicalObject& object = *objectPtr;

		if (!object.IsTrigger() || !object.IsEnabled())
			continue;

		physx::PxRigidActor* actor = object.GetActor();

		if (!actor)
			continue;

		const physx::PxU32 shapeCount = actor->getNbShapes();

		if (shapeCount == 0)
			continue;

		std::vector<physx::PxShape*> shapes(shapeCount);
		actor->getShapes(shapes.data(), shapeCount);

		const physx::PxTransform actorPose = actor->getGlobalPose();

		for (physx::PxShape* shape : shapes)
		{
			/* Every shape of the trigger is queried, so that compound triggers overlap even if
			 * only one of their shapes is actually inside the other trigger */
			if (!shape || !shape->getFlags().isSet(physx::PxShapeFlag::eTRIGGER_SHAPE))
				continue;

			std::vector<physx::PxOverlapHit> hits;
			OverlapCollector collector(hits);
			TriggerQueryFilter queryFilter(*shape, *actor);

			const physx::PxQueryFilterData filterData
			(
				shape->getQueryFilterData(),
				physx::PxQueryFlag::ePREFILTER | physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::eDYNAMIC
			);

			m_scene->overlap
			(
				shape->getGeometry(),
				actorPose * shape->getLocalPose(),
				collector,
				filterData,
				&queryFilter
			);

			for (const physx::PxOverlapHit& hit : hits)
			{
				if (!hit.shape)
					continue;

				PhysicalObject* other = FindPhysicalObject(hit.shape->getActor());

				if (!other || other == std::addressof(object))
					continue;

				ReportTriggerContact(object, *other, true);
			}
		}
	}
}

void OvPhysics::Core::PhysicsEngine::ReportTriggerContact(PhysicalObject& p_first, PhysicalObject& p_second, bool p_manual)
{
	const std::uintptr_t address0 = reinterpret_cast<std::uintptr_t>(std::addressof(p_first));
	const std::uintptr_t address1 = reinterpret_cast<std::uintptr_t>(std::addressof(p_second));
	const auto key = std::make_pair(std::min(address0, address1), std::max(address0, address1));

	TriggerContact& contact = m_triggerEvents[key];

	if (contact.first == nullptr)
	{
		contact.first = address0 < address1 ? std::addressof(p_first) : std::addressof(p_second);
		contact.second = address0 < address1 ? std::addressof(p_second) : std::addressof(p_first);
		contact.manual = p_manual;

		/* The pair is created here, so the creation events are reported for this step */
		contact.lastFrame = m_currentFrame;

		if (p_first.IsTrigger())
		{
			QueueEvent(PendingEvent::EType::TRIGGER_START, p_first, p_second);
			QueueEvent(PendingEvent::EType::TRIGGER_STAY, p_first, p_second);
		}

		if (p_second.IsTrigger())
		{
			QueueEvent(PendingEvent::EType::TRIGGER_START, p_second, p_first);
			QueueEvent(PendingEvent::EType::TRIGGER_STAY, p_second, p_first);
		}
	}

	contact.seenFrame = m_currentFrame;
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

	/* The actors of a removed pair cannot be used anymore */
	if (p_pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_0) ||
		p_pairHeader.flags.isSet(physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_1))
		return;

	PhysicalObject* object0 = FindPhysicalObject(p_pairHeader.actors[0]);
	PhysicalObject* object1 = FindPhysicalObject(p_pairHeader.actors[1]);

	if (!object0 || !object1 || object0 == object1)
		return;

	/* Trigger pairs are reported through onTrigger */
	if (object0->IsTrigger() || object1->IsTrigger())
		return;

	/* The events are queued and dispatched once the whole step has been processed, so that a
	 * listener can safely destroy the objects involved in the remaining pairs (See QueueEvent) */
	for (physx::PxU32 i = 0; i < p_nbPairs; ++i)
	{
		const physx::PxPairFlags events = p_pairs[i].events;

		/* Extracting the contacts is only possible when the shapes did not get deleted */
		const bool removedShapes =
			p_pairs[i].flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_0) ||
			p_pairs[i].flags.isSet(physx::PxContactPairFlag::eREMOVED_SHAPE_1);

		ContactInfo contact0;
		ContactInfo contact1;

		if (!removedShapes)
			ExtractContact(p_pairs[i], contact0, contact1);

		if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_FOUND))
		{
			QueueCollision(PendingEvent::EType::COLLISION_START, *object0, *object1, contact0, contact1);
			QueueCollision(PendingEvent::EType::COLLISION_STAY, *object0, *object1, contact0, contact1);
		}
		else if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS))
		{
			QueueCollision(PendingEvent::EType::COLLISION_STAY, *object0, *object1, contact0, contact1);
		}

		if (events.isSet(physx::PxPairFlag::eNOTIFY_TOUCH_LOST))
			QueueCollision(PendingEvent::EType::COLLISION_STOP, *object0, *object1, contact0, contact1);
	}
}

void OvPhysics::Core::PhysicsEngine::onTrigger(physx::PxTriggerPair* p_pairs, physx::PxU32 p_count)
{
	for (physx::PxU32 i = 0; i < p_count; ++i)
	{
		const physx::PxTriggerPair& pair = p_pairs[i];

		/* One of the shapes does not exist anymore, the pair cannot be reported */
		if (pair.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER) ||
			pair.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_OTHER))
			continue;

		PhysicalObject* triggerObject = FindPhysicalObject(pair.triggerActor);
		PhysicalObject* otherObject = FindPhysicalObject(pair.otherActor);

		if (!triggerObject || !otherObject)
			continue;

		/* Both objects can be swapped in the key, the pair itself is not directed */
		const std::uintptr_t address0 = reinterpret_cast<std::uintptr_t>(triggerObject);
		const std::uintptr_t address1 = reinterpret_cast<std::uintptr_t>(otherObject);
		const auto key = std::make_pair(std::min(address0, address1), std::max(address0, address1));

		if (pair.status == physx::PxPairFlag::eNOTIFY_TOUCH_FOUND)
		{
			ReportTriggerContact(*triggerObject, *otherObject, false);
		}
		else if (pair.status == physx::PxPairFlag::eNOTIFY_TOUCH_LOST)
		{
			/* The pair may already have been discarded (The object left the scene, a listener
			 * disabled it, ...), in which case the stop events have already been queued */
			const auto found = m_triggerEvents.find(key);

			if (found == m_triggerEvents.end())
				continue;

			m_triggerEvents.erase(found);

			if (triggerObject->IsTrigger())
				QueueEvent(PendingEvent::EType::TRIGGER_STOP, *triggerObject, *otherObject);

			if (otherObject->IsTrigger())
				QueueEvent(PendingEvent::EType::TRIGGER_STOP, *otherObject, *triggerObject);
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
	PX_UNUSED(p_constantBlock);
	PX_UNUSED(p_constantBlockSize);

	/*
	* Character controllers handle their own collisions through PxControllerFilters (A scene
	* query driven movement), and their shape exists in the scene for the queries only. Their
	* pairs must never reach the simulation: a character does not activate triggers, and the
	* dynamic bodies fall through it. The flag stored in the word2 of their filter data makes
	* that explicit instead of relying on a shape without any filter data.
	*/
	if ((p_filterData0.word2 & Entities::CharacterController::kFilterFlag) != 0 ||
		(p_filterData1.word2 & Entities::CharacterController::kFilterFlag) != 0)
	{
		p_pairFlags = physx::PxPairFlags();
		return physx::PxFilterFlag::eSUPPRESS;
	}

	/*
	* Collision layers. Every shape stores its layer as a single bit in word0 and the mask of
	* the layers it may interact with in word1 (see PhysicalObject::ApplyCollisionFilter).
	* A pair is only allowed when both shapes accept the layer of the other one.
	*/
	if ((p_filterData0.word0 & p_filterData1.word1) == 0 || (p_filterData1.word0 & p_filterData0.word1) == 0)
	{
		p_pairFlags = physx::PxPairFlags();
		return physx::PxFilterFlag::eSUPPRESS;
	}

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
		| physx::PxPairFlag::eNOTIFY_TOUCH_LOST
		| physx::PxPairFlag::eNOTIFY_CONTACT_POINTS; // Contact point, normal and impulse

	return physx::PxFilterFlags();
}
