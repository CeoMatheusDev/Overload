/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <OvDebug/Logger.h>

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

using namespace OvPhysics::Entities;

std::map<std::pair<PhysicalObject*, PhysicalObject*>, bool> OvPhysics::Core::PhysicsEngine::m_collisionEvents;

OvPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings& p_settings)
{
	if (p_settings.backend == Settings::EPhysicsBackend::PHYSX)
	{
		m_world = Backend::CreatePhysXWorld(p_settings);
	}
	else if (p_settings.backend == Settings::EPhysicsBackend::BULLET ||
		p_settings.backend == Settings::EPhysicsBackend::AUTO)
	{
		// AUTO: try PhysX first, then fallback to Bullet
	#if defined(OVPHYSICS_PHYSX)
		try
		{
			m_world = Backend::CreatePhysXWorld(p_settings);
		}
		catch (...)
		{
			OVLOG_WARNING("PhysX backend failed to initialize, falling back to Bullet");
			m_world = Backend::CreateBulletWorld(p_settings);
		}
	#else
		m_world = Backend::CreateBulletWorld(p_settings);
	#endif
	}
	else
	{
		throw std::runtime_error("Unknown physics backend");
	}

	Backend::ActiveWorld() = m_world.get();

	m_world->SetContactHandler([this](void* userA, void* userB, Backend::IPhysicsWorld::EContactPhase phase)
	{
		auto* objectA = static_cast<PhysicalObject*>(userA);
		auto* objectB = static_cast<PhysicalObject*>(userB);

		if (!objectA || !objectB)
			return;

		// Skip if either is not in our active objects list yet
		if (!objectA->IsEnabled() || !objectB->IsEnabled())
			return;

		auto key = std::make_pair(objectA, objectB);
		auto& state = m_collisionEvents[key];

		switch (phase)
		{
		case Backend::IPhysicsWorld::EContactPhase::START:
			HandleContactStart(*objectA, *objectB);
			state = true;
			break;
		case Backend::IPhysicsWorld::EContactPhase::STAY:
			state = true;
			break;
		case Backend::IPhysicsWorld::EContactPhase::STOP:
			HandleContactStop(*objectA, *objectB);
			m_collisionEvents.erase(key);
			break;
		}
	});

	ListenToPhysicalObjects();
	SetCollisionCallback();
}

OvPhysics::Core::PhysicsEngine::~PhysicsEngine()
{
	PhysicalObject::CreatedEvent -= m_createdListener;
	PhysicalObject::DestroyedEvent -= m_destroyedListener;
	PhysicalObject::ConsiderEvent -= m_considerListener;
	PhysicalObject::UnconsiderEvent -= m_unconsiderListener;

	Backend::ActiveWorld() = nullptr;
	m_world.reset();
	m_collisionEvents.clear();
}

void OvPhysics::Core::PhysicsEngine::PreUpdate()
{
	// Update transforms from backend for kinematic objects
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(),
		[](std::reference_wrapper<PhysicalObject> ref) { ref.get().UpdateBackendTransform(); });
}

void OvPhysics::Core::PhysicsEngine::PostUpdate()
{
	// Update transforms to backend for dynamic objects
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(),
		[](std::reference_wrapper<PhysicalObject> ref) { ref.get().UpdateFromBackendTransform(); });

	CheckCollisionStopEvents();
}

bool OvPhysics::Core::PhysicsEngine::Update(float p_deltaTime, const std::function<void(float)>& p_fixedUpdate)
{
	if (!std::isfinite(p_deltaTime) || p_deltaTime <= 0.0f) return false;
	
	m_accumulatedTime = std::min(m_accumulatedTime + p_deltaTime, 10.0f * FixedTimeStep);
	bool stepped = false;
	
	while (m_accumulatedTime >= FixedTimeStep)
	{
		m_accumulatedTime -= FixedTimeStep;
		if (p_fixedUpdate) p_fixedUpdate(FixedTimeStep);
		PreUpdate();
		m_world->Step(FixedTimeStep);
		PostUpdate();
		stepped = true;
	}
	return stepped;
}

std::optional<RaycastHit> OvPhysics::Core::PhysicsEngine::Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance)
{
	if (p_direction == OvMaths::FVector3::Zero)
		return {};

	auto result = m_world->Raycast(p_origin, p_direction, p_distance);
	if (!result.first && result.objects.empty())
		return {};

	RaycastHit hitResult;
	hitResult.FirstResultObject = static_cast<PhysicalObject*>(result.first);
	for (void* object : result.objects)
	{
		if (object != result.first)
		{
			hitResult.ResultObjects.push_back(static_cast<PhysicalObject*>(object));
		}
	}

	if (hitResult.FirstResultObject)
	{
		hitResult.ResultObjects.insert(hitResult.ResultObjects.begin(), hitResult.FirstResultObject);
	}

	return hitResult;
}

void OvPhysics::Core::PhysicsEngine::SetGravity(const OvMaths::FVector3& p_gravity)
{
	m_world->SetGravity(p_gravity);
}

OvMaths::FVector3 OvPhysics::Core::PhysicsEngine::GetGravity() const
{
	return m_world->GetGravity();
}

void OvPhysics::Core::PhysicsEngine::SetCollisionCallback()
{
	// The contact handler is already set in the constructor
	// This method exists for potential future use or re-initialization
}

void OvPhysics::Core::PhysicsEngine::ListenToPhysicalObjects()
{
	// Event dispatching now handled in the contact callback from IPhysicsWorld
	// We no longer need to track these events via PhysicalObject events
}

void OvPhysics::Core::PhysicsEngine::Consider(PhysicalObject& p_toConsider)
{
	m_physicalObjects.push_back(std::ref(p_toConsider));
}

void OvPhysics::Core::PhysicsEngine::Unconsider(PhysicalObject& p_toUnconsider)
{
	{
		auto found = std::find_if(m_physicalObjects.begin(), m_physicalObjects.end(),
			[&p_toUnconsider](std::reference_wrapper<PhysicalObject> element)
			{
				return std::addressof(p_toUnconsider) == std::addressof(element.get());
			});

		if (found != m_physicalObjects.end())
			m_physicalObjects.erase(found);
	}
}

void OvPhysics::Core::PhysicsEngine::CheckCollisionStopEvents()
{
	// Collision stop events are now handled directly in the contact callback
	// This maintains backwards compatibility but doesn't need additional processing
}

void OvPhysics::Core::PhysicsEngine::HandleContactStart(PhysicalObject& a, PhysicalObject& b)
{
	/* If the objects are not all trigger, enter */
	if (!a.IsTrigger() || !b.IsTrigger())
	{
		if (!a.IsTrigger())
		{
			a.CollisionStartEvent.Invoke(b);
			a.ActorCollisionStartEvent.Invoke(b);
		}
		if (!b.IsTrigger())
		{
			b.CollisionStartEvent.Invoke(a);
			b.ActorCollisionStartEvent.Invoke(a);
		}

		if (!a.IsTrigger())
		{
			a.CollisionStayEvent.Invoke(b);
			a.ActorCollisionStayEvent.Invoke(b);
		}
		if (!b.IsTrigger())
		{
			b.CollisionStayEvent.Invoke(a);
			b.ActorCollisionStayEvent.Invoke(a);
		}
	}
	else
	{
		a.TriggerStartEvent.Invoke(b);
		b.TriggerStartEvent.Invoke(a);
		a.TriggerStayEvent.Invoke(b);
		b.TriggerStayEvent.Invoke(a);
	}
}

void OvPhysics::Core::PhysicsEngine::HandleContactStop(PhysicalObject& a, PhysicalObject& b)
{
	if (!a.IsTrigger() && !b.IsTrigger())
	{
		a.CollisionStopEvent.Invoke(b);
		a.ActorCollisionStopEvent.Invoke(b);
		b.CollisionStopEvent.Invoke(a);
		b.ActorCollisionStopEvent.Invoke(a);
	}
	else
	{
		if (a.IsTrigger())
			a.TriggerStopEvent.Invoke(b);
		else
			b.TriggerStopEvent.Invoke(a);

		if (b.IsTrigger())
			b.TriggerStopEvent.Invoke(a);
		else
			a.TriggerStopEvent.Invoke(b);
	}
}