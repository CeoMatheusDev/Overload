/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>

#include <bullet/btBulletCollisionCommon.h>
#include <bullet/btBulletDynamicsCommon.h>

#include <OvDebug/Logger.h>

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;
using namespace OvPhysics::Entities;

namespace
{
	/* This Bullet version only ships ClosestConvexResultCallback: collect
	 * every convex-sweep hit (returning 1.f prevents fraction pruning). */
	struct AllHitsConvexResultCallback : public btCollisionWorld::ConvexResultCallback
	{
		btAlignedObjectArray<const btCollisionObject*> m_collisionObjects;
		btAlignedObjectArray<btVector3> m_hitPointWorld;
		btAlignedObjectArray<btVector3> m_hitNormalWorld;
		btAlignedObjectArray<btScalar> m_hitFractions;

		virtual btScalar addSingleResult(btCollisionWorld::LocalConvexResult& convexResult, bool normalInWorldSpace) override
		{
			const btCollisionObject* collisionObject = convexResult.m_hitCollisionObject;

			btVector3 hitNormalWorld;
			if (normalInWorldSpace)
				hitNormalWorld = convexResult.m_hitNormalLocal;
			else
				hitNormalWorld = collisionObject->getWorldTransform().getBasis() * convexResult.m_hitNormalLocal;

			m_collisionObjects.push_back(collisionObject);
			m_hitPointWorld.push_back(convexResult.m_hitPointLocal); // world-space for convex casts
			m_hitNormalWorld.push_back(hitNormalWorld);
			m_hitFractions.push_back(convexResult.m_hitFraction);

			return btScalar(1.);
		}
	};
}

OvPhysics::Core::PhysicsEngine* OvPhysics::Core::PhysicsEngine::m_activeEngine = nullptr;

OvPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings & p_settings) :
	m_settings(p_settings),
	m_gravity(p_settings.gravity)
{
	m_collisionConfig = std::make_unique<btDefaultCollisionConfiguration>();
	m_dispatcher = std::make_unique<btCollisionDispatcher>(m_collisionConfig.get());
	m_broadphase = std::make_unique<btDbvtBroadphase>();
	m_solver = std::make_unique<btSequentialImpulseConstraintSolver>();
	m_world = std::make_unique<btDiscreteDynamicsWorld>(m_dispatcher.get(), m_broadphase.get(), m_solver.get(), m_collisionConfig.get());

	m_world->setGravity(Conversion::ToBtVector3(p_settings.gravity));
	m_world->getSolverInfo().m_numIterations = std::max(1, p_settings.solverIterations);

	ListenToPhysicalObjects();
	SetCollisionCallback();
}

OvPhysics::Core::PhysicsEngine::~PhysicsEngine()
{
	UnlistenToPhysicalObjects();

	if (m_activeEngine == this)
		m_activeEngine = nullptr;

	if (gContactAddedCallback == &PhysicsEngine::CollisionCallback)
		gContactAddedCallback = nullptr;
}

void OvPhysics::Core::PhysicsEngine::PreUpdate(float p_deltaTime)
{
	for (auto& physicalObject : m_physicalObjects)
		physicalObject.get().UpdateBtTransform(p_deltaTime);

	ResetCollisionEvents();
}

void OvPhysics::Core::PhysicsEngine::PostUpdate()
{
	for (auto& physicalObject : m_physicalObjects)
		physicalObject.get().UpdateFTransform();

	/* Events were queued by the contact callback during stepping: dispatch
	 * them now that the world is in a coherent state, so handlers may safely
	 * move, remove or destroy bodies (and other actors). */
	DispatchPendingEvents();
	DispatchStopEvents();
}

bool OvPhysics::Core::PhysicsEngine::Update(float p_deltaTime)
{
	if (p_deltaTime <= 0.f || m_settings.fixedTimeStep <= 0.f)
		return false;

	m_accumulator += p_deltaTime;

	const int availableSteps = static_cast<int>(m_accumulator / m_settings.fixedTimeStep);

	if (availableSteps <= 0)
		return false;

	const int stepsToRun = std::min(availableSteps, std::max(1, m_settings.maxSubSteps));

	PreUpdate(p_deltaTime);

	m_activeEngine = this;

	for (int i = 0; i < stepsToRun; ++i)
		m_world->stepSimulation(m_settings.fixedTimeStep, 1, m_settings.fixedTimeStep);

	m_activeEngine = nullptr;

	m_accumulator -= static_cast<float>(stepsToRun) * m_settings.fixedTimeStep;

	if (availableSteps > stepsToRun)
	{
		/* Frame hitch: drop the backlog instead of spiralling into
		 * ever-growing catch-up debt (simulation slows down briefly
		 * rather than freezing the game). */
		m_accumulator = 0.f;
	}
	else if (m_accumulator < 0.f)
	{
		m_accumulator = 0.f;
	}

	PostUpdate();

	return true;
}

std::optional<RaycastHit> OvPhysics::Core::PhysicsEngine::Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance, int p_filterMask)
{
	if (p_direction == OvMaths::FVector3::Zero || p_distance <= 0.f)
		return {};

	const OvMaths::FVector3 direction = OvMaths::FVector3::Normalize(p_direction);

	const btVector3 origin = Conversion::ToBtVector3(p_origin);
	const btVector3 target = Conversion::ToBtVector3(p_origin + direction * p_distance);

	/* Single all-hits test; the closest hit and the distance ordering are
	 * derived from the reported fractions (instead of a second ray test). */
	btCollisionWorld::AllHitsRayResultCallback rayCallback(origin, target);
	rayCallback.m_collisionFilterMask = p_filterMask;
	rayCallback.m_collisionFilterGroup = btBroadphaseProxy::AllFilter;
	m_world->rayTest(origin, target, rayCallback);

	if (rayCallback.m_collisionObjects.size() == 0)
		return {};

	struct HitRecord
	{
		PhysicalObject* object;
		float fraction;
		OvMaths::FVector3 point;
		OvMaths::FVector3 normal;
	};

	std::vector<HitRecord> hits;
	hits.reserve(rayCallback.m_collisionObjects.size());

	for (int i = 0; i < static_cast<int>(rayCallback.m_collisionObjects.size()); ++i)
	{
		auto* object = reinterpret_cast<PhysicalObject*>(rayCallback.m_collisionObjects[i]->getUserPointer());

		if (!object)
			continue;

		hits.push_back({
			object,
			rayCallback.m_hitFractions[i],
			Conversion::ToOvVector3(rayCallback.m_hitPointWorld[i]),
			Conversion::ToOvVector3(rayCallback.m_hitNormalWorld[i])
		});
	}

	if (hits.empty())
		return {};

	std::sort(hits.begin(), hits.end(), [](const HitRecord& p_left, const HitRecord& p_right)
	{
		return p_left.fraction < p_right.fraction;
	});

	RaycastHit resultHit;
	resultHit.ResultObjects.reserve(hits.size());

	for (const auto& hit : hits)
		resultHit.ResultObjects.push_back(hit.object);

	resultHit.FirstResultObject = hits.front().object;
	resultHit.HitPoint = hits.front().point;
	resultHit.HitNormal = hits.front().normal;
	resultHit.HitDistance = OvMaths::FVector3::Distance(p_origin, hits.front().point);

	return resultHit;
}

std::optional<RaycastHit> OvPhysics::Core::PhysicsEngine::SphereCast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_radius, float p_distance, int p_filterMask)
{
	if (p_direction == OvMaths::FVector3::Zero || p_distance <= 0.f || p_radius <= 0.f)
		return {};

	const OvMaths::FVector3 direction = OvMaths::FVector3::Normalize(p_direction);

	btSphereShape sphereShape(p_radius);

	btTransform from;
	from.setIdentity();
	from.setOrigin(Conversion::ToBtVector3(p_origin));

	btTransform to;
	to.setIdentity();
	to.setOrigin(Conversion::ToBtVector3(p_origin + direction * p_distance));

	AllHitsConvexResultCallback convexCallback;
	convexCallback.m_collisionFilterMask = p_filterMask;
	convexCallback.m_collisionFilterGroup = btBroadphaseProxy::AllFilter;
	m_world->convexSweepTest(&sphereShape, from, to, convexCallback);

	if (convexCallback.m_collisionObjects.size() == 0)
		return {};

	struct HitRecord
	{
		PhysicalObject* object;
		float fraction;
		OvMaths::FVector3 point;
		OvMaths::FVector3 normal;
	};

	std::vector<HitRecord> hits;
	hits.reserve(convexCallback.m_collisionObjects.size());

	for (int i = 0; i < static_cast<int>(convexCallback.m_collisionObjects.size()); ++i)
	{
		auto* object = reinterpret_cast<PhysicalObject*>(convexCallback.m_collisionObjects[i]->getUserPointer());

		if (!object)
			continue;

		hits.push_back({
			object,
			convexCallback.m_hitFractions[i],
			Conversion::ToOvVector3(convexCallback.m_hitPointWorld[i]),
			Conversion::ToOvVector3(convexCallback.m_hitNormalWorld[i])
		});
	}

	if (hits.empty())
		return {};

	std::sort(hits.begin(), hits.end(), [](const HitRecord& p_left, const HitRecord& p_right)
	{
		return p_left.fraction < p_right.fraction;
	});

	RaycastHit resultHit;
	resultHit.ResultObjects.reserve(hits.size());

	for (const auto& hit : hits)
		resultHit.ResultObjects.push_back(hit.object);

	resultHit.FirstResultObject = hits.front().object;
	resultHit.HitPoint = hits.front().point;
	resultHit.HitNormal = hits.front().normal;
	resultHit.HitDistance = hits.front().fraction * p_distance;

	return resultHit;
}

std::vector<PhysicalObject*> OvPhysics::Core::PhysicsEngine::OverlapSphere(OvMaths::FVector3 p_center, float p_radius, int p_filterMask)
{
	std::vector<PhysicalObject*> result;

	if (p_radius <= 0.f)
		return result;

	struct OverlapSphereCallback : public btCollisionWorld::ContactResultCallback
	{
		btAlignedObjectArray<const btCollisionObject*> m_collisionObjects;

		virtual btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* colObj0Wrap, int partId0, int index0, const btCollisionObjectWrapper* colObj1Wrap, int partId1, int index1) override
		{
			(void)cp;
			(void)partId0;
			(void)index0;
			(void)partId1;
			(void)index1;

			m_collisionObjects.push_back(colObj0Wrap->getCollisionObject());
			m_collisionObjects.push_back(colObj1Wrap->getCollisionObject());
			return btScalar(0.);
		}
	};

	btSphereShape sphereShape(p_radius);

	btCollisionObject sphereObject;
	sphereObject.setCollisionShape(&sphereShape);

	btTransform transform;
	transform.setIdentity();
	transform.setOrigin(Conversion::ToBtVector3(p_center));
	sphereObject.setWorldTransform(transform);

	OverlapSphereCallback callback;
	callback.m_collisionFilterMask = p_filterMask;
	callback.m_collisionFilterGroup = btBroadphaseProxy::AllFilter;
	m_world->contactTest(&sphereObject, callback);

	for (int i = 0; i < static_cast<int>(callback.m_collisionObjects.size()); ++i)
	{
		const btCollisionObject* collisionObject = callback.m_collisionObjects[i];

		if (collisionObject == &sphereObject)
			continue;

		auto* object = reinterpret_cast<PhysicalObject*>(collisionObject->getUserPointer());

		if (object && std::find(result.begin(), result.end(), object) == result.end())
			result.push_back(object);
	}

	return result;
}

void OvPhysics::Core::PhysicsEngine::SetGravity(const OvMaths::FVector3 & p_gravity)
{
	m_gravity = p_gravity;
	m_world->setGravity(Conversion::ToBtVector3(p_gravity));

	/* btDiscreteDynamicsWorld::setGravity only updates active bodies (and
	 * with the unscaled gravity): re-apply each body's own gravity scale,
	 * sleeping bodies included, so the change is not lost on wake-up. */
	for (auto& physicalObject : m_physicalObjects)
		physicalObject.get().SetWorldGravity(p_gravity);
}

OvMaths::FVector3 OvPhysics::Core::PhysicsEngine::GetGravity() const
{
	return m_gravity;
}

const OvPhysics::Settings::PhysicsSettings& OvPhysics::Core::PhysicsEngine::GetSettings() const
{
	return m_settings;
}

void OvPhysics::Core::PhysicsEngine::ListenToPhysicalObjects()
{
	m_createdListener = PhysicalObject::CreatedEvent.AddListener(std::bind(static_cast<void(PhysicsEngine::*)(PhysicalObject&)>(&PhysicsEngine::Consider), this, std::placeholders::_1));
	m_destroyedListener = PhysicalObject::DestroyedEvent.AddListener(std::bind(static_cast<void(PhysicsEngine::*)(PhysicalObject&)>(&PhysicsEngine::Unconsider), this, std::placeholders::_1));

	m_considerListener = PhysicalObject::ConsiderEvent.AddListener(std::bind(static_cast<void(PhysicsEngine::*)(btRigidBody&)>(&PhysicsEngine::Consider), this, std::placeholders::_1));
	m_unconsiderListener = PhysicalObject::UnconsiderEvent.AddListener(std::bind(static_cast<void(PhysicsEngine::*)(btRigidBody&)>(&PhysicsEngine::Unconsider), this, std::placeholders::_1));
}

void OvPhysics::Core::PhysicsEngine::UnlistenToPhysicalObjects()
{
	PhysicalObject::CreatedEvent.RemoveListener(m_createdListener);
	PhysicalObject::DestroyedEvent.RemoveListener(m_destroyedListener);
	PhysicalObject::ConsiderEvent.RemoveListener(m_considerListener);
	PhysicalObject::UnconsiderEvent.RemoveListener(m_unconsiderListener);
}

void OvPhysics::Core::PhysicsEngine::Consider(PhysicalObject& p_toConsider)
{
	if (m_liveObjects.count(std::addressof(p_toConsider)))
		return;

	/* Seed the object with this world's gravity and default activation
	 * state. Objects are created (Init) after this registration, so these
	 * values are picked up when the Bullet body is built. */
	p_toConsider.SetWorldGravity(m_gravity);
	p_toConsider.SetDefaultActivationState(
		m_settings.allowSleeping ? PhysicalObject::EActivationState::ACTIVE : PhysicalObject::EActivationState::ALWAYS_ACTIVE);

	m_physicalObjects.push_back(std::ref(p_toConsider));
	m_liveObjects.insert(std::addressof(p_toConsider));
}

void OvPhysics::Core::PhysicsEngine::Unconsider(PhysicalObject& p_toUnconsider)
{
	m_liveObjects.erase(std::addressof(p_toUnconsider));

	{
		auto found = std::find_if(m_physicalObjects.begin(), m_physicalObjects.end(), [&p_toUnconsider](std::reference_wrapper<PhysicalObject> element)
		{
			return std::addressof(p_toUnconsider) == std::addressof(element.get());
		});

		if (found != m_physicalObjects.end())
			m_physicalObjects.erase(found);
	}

	{
		decltype(m_collisionEvents)::iterator iter = m_collisionEvents.begin();
		decltype(m_collisionEvents)::iterator endIter = m_collisionEvents.end();

		for (; iter != endIter; )
		{
			if (iter->first.first == std::addressof(p_toUnconsider) || iter->first.second == std::addressof(p_toUnconsider))
			{
				m_collisionEvents.erase(iter++);
			}
			else {
				++iter;
			}
		}
	}
}

void OvPhysics::Core::PhysicsEngine::Consider(btRigidBody& p_toConsider)
{
	/* Register the body with its own broadphase filter (instead of the
	 * Bullet defaults) so collision groups/masks take effect. */
	auto* object = reinterpret_cast<PhysicalObject*>(p_toConsider.getUserPointer());

	if (object)
		m_world->addRigidBody(&p_toConsider, object->GetCollisionGroup(), object->GetCollisionMask());
	else
		m_world->addRigidBody(&p_toConsider);
}

void OvPhysics::Core::PhysicsEngine::Unconsider(btRigidBody& p_toUnconsider)
{
	m_world->removeRigidBody(&p_toUnconsider);
}

void OvPhysics::Core::PhysicsEngine::ResetCollisionEvents()
{
	for (auto& element : m_collisionEvents)
		element.second = false;
}

std::pair<PhysicalObject*, PhysicalObject*> OvPhysics::Core::PhysicsEngine::NormalizePair(PhysicalObject* p_first, PhysicalObject* p_second)
{
	return (p_first < p_second) ? std::make_pair(p_first, p_second) : std::make_pair(p_second, p_first);
}

bool OvPhysics::Core::PhysicsEngine::IsAlive(PhysicalObject* p_object) const
{
	return p_object && m_liveObjects.count(p_object) > 0;
}

void OvPhysics::Core::PhysicsEngine::QueueContact(PhysicalObject& p_first, PhysicalObject& p_second)
{
	/* Normalize the pair: Bullet may report (A, B) or (B, A) depending on
	 * the manifold, and both must map to the same contact state. */
	const auto key = NormalizePair(std::addressof(p_first), std::addressof(p_second));
	auto [iterator, inserted] = m_collisionEvents.try_emplace(key, true);

	if (inserted)
	{
		/* First contact this step: queue Start (+ Stay, preserving the
		 * historical "Enter and Stay on the first frame" semantics).
		 * Two triggers now notify each other (previously neither did). */
		const bool firstIsTrigger = p_first.IsTrigger();
		const bool secondIsTrigger = p_second.IsTrigger();

		if (firstIsTrigger || secondIsTrigger)
		{
			m_pendingEvents.push_back({ ECollisionEventType::TRIGGER_START, std::addressof(p_first), std::addressof(p_second) });
			m_pendingEvents.push_back({ ECollisionEventType::TRIGGER_STAY, std::addressof(p_first), std::addressof(p_second) });
		}
		else
		{
			m_pendingEvents.push_back({ ECollisionEventType::COLLISION_START, std::addressof(p_first), std::addressof(p_second) });
			m_pendingEvents.push_back({ ECollisionEventType::COLLISION_STAY, std::addressof(p_first), std::addressof(p_second) });
		}
	}
	else if (!iterator->second)
	{
		/* Continuing contact (was already known, but not seen yet this step) */
		iterator->second = true;

		if (p_first.IsTrigger() || p_second.IsTrigger())
			m_pendingEvents.push_back({ ECollisionEventType::TRIGGER_STAY, std::addressof(p_first), std::addressof(p_second) });
		else
			m_pendingEvents.push_back({ ECollisionEventType::COLLISION_STAY, std::addressof(p_first), std::addressof(p_second) });
	}
}

void OvPhysics::Core::PhysicsEngine::DispatchPendingEvents()
{
	std::vector<PendingCollisionEvent> pending = std::move(m_pendingEvents);
	m_pendingEvents.clear();

	for (const auto& event : pending)
	{
		if (IsAlive(event.first) && IsAlive(event.second))
			NotifyPairEvents(event.type, *event.first, *event.second);
	}
}

void OvPhysics::Core::PhysicsEngine::NotifyPairEvents(ECollisionEventType p_type, PhysicalObject& p_first, PhysicalObject& p_second)
{
	/* Notify the first object, then re-check liveness before notifying the
	 * second one: the first handler may have destroyed the second object. */
	auto notify = [this, p_type](PhysicalObject& p_self, PhysicalObject& p_other)
	{
		switch (p_type)
		{
		case ECollisionEventType::COLLISION_START:
			if (!p_self.IsTrigger() && !p_other.IsTrigger())
				p_self.CollisionStartEvent.Invoke(p_other);
			break;
		case ECollisionEventType::COLLISION_STAY:
			if (!p_self.IsTrigger() && !p_other.IsTrigger())
				p_self.CollisionStayEvent.Invoke(p_other);
			break;
		case ECollisionEventType::TRIGGER_START:
			if (p_self.IsTrigger())
				p_self.TriggerStartEvent.Invoke(p_other);
			break;
		case ECollisionEventType::TRIGGER_STAY:
			if (p_self.IsTrigger())
				p_self.TriggerStayEvent.Invoke(p_other);
			break;
		}
	};

	PhysicalObject* firstObject = std::addressof(p_first);
	PhysicalObject* secondObject = std::addressof(p_second);

	notify(p_first, p_second);

	if (IsAlive(firstObject) && IsAlive(secondObject))
		notify(p_second, p_first);
}

void OvPhysics::Core::PhysicsEngine::DispatchStopEvents()
{
	/* Collect first: dispatching handlers may destroy objects, which mutates
	 * m_collisionEvents through Unconsider(). */
	std::vector<std::pair<PhysicalObject*, PhysicalObject*>> stoppedPairs;

	for (auto iterator = m_collisionEvents.begin(); iterator != m_collisionEvents.end(); )
	{
		if (!iterator->second)
		{
			/* Sleeping dynamic bodies stop generating contact callbacks
			 * while they rest: such a pair is still in contact, so don't
			 * fire a spurious Stop event (it fires once the body wakes up
			 * and truly separates). Static bodies also report sleeping in
			 * Bullet (ISLAND_SLEEPING) and must not suppress the event. */
			auto hasSleepingDynamicBody = [](PhysicalObject* p_object)
			{
				return p_object->IsSleeping() && !p_object->IsImmovable();
			};

			if (hasSleepingDynamicBody(iterator->first.first) || hasSleepingDynamicBody(iterator->first.second))
			{
				iterator->second = true;
				++iterator;
				continue;
			}

			stoppedPairs.push_back(iterator->first);
			iterator = m_collisionEvents.erase(iterator);
		}
		else
		{
			++iterator;
		}
	}

	for (const auto& pair : stoppedPairs)
	{
		PhysicalObject* first = pair.first;
		PhysicalObject* second = pair.second;

		if (!IsAlive(first) || !IsAlive(second))
			continue;

		/* Cache trigger flags: a handler may destroy the other object. */
		const bool firstIsTrigger = first->IsTrigger();
		const bool secondIsTrigger = second->IsTrigger();

		auto stopFor = [this](PhysicalObject* p_self, PhysicalObject* p_other, bool p_triggerEvent)
		{
			if (!IsAlive(p_self) || !IsAlive(p_other))
				return;

			if (p_triggerEvent)
				p_self->TriggerStopEvent.Invoke(*p_other);
			else
				p_self->CollisionStopEvent.Invoke(*p_other);
		};

		/* Trigger sides get TriggerStop; solid sides only get CollisionStop
		 * when the other object is not a trigger. */
		if (firstIsTrigger)
			stopFor(first, second, true);
		else if (!secondIsTrigger)
			stopFor(first, second, false);

		if (secondIsTrigger)
			stopFor(second, first, true);
		else if (!firstIsTrigger)
			stopFor(second, first, false);
	}
}

bool OvPhysics::Core::PhysicsEngine::CollisionCallback(btManifoldPoint& cp, const btCollisionObjectWrapper* obj1, int id1, int index1, const btCollisionObjectWrapper* obj2, int id2, int index2)
{
	/* The contact points (cp and manifold ids) are intentionally unused:
	 * events are pair-based, handlers receive the other body to inspect. */
	(void)cp;
	(void)id1;
	(void)index1;
	(void)id2;
	(void)index2;

	if (!m_activeEngine)
		return false;

	auto object1 = reinterpret_cast<PhysicalObject*>(obj1->getCollisionObject()->getUserPointer());
	auto object2 = reinterpret_cast<PhysicalObject*>(obj2->getCollisionObject()->getUserPointer());

	if (object1 && object2 && object1 != object2)
		m_activeEngine->QueueContact(*object1, *object2);

	return false;
}

void OvPhysics::Core::PhysicsEngine::SetCollisionCallback()
{
	gContactAddedCallback = &PhysicsEngine::CollisionCallback;
}
