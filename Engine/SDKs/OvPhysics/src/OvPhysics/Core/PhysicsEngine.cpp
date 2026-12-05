/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

#include <OvDebug/Logger.h>

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

using namespace OvPhysics::Entities;

namespace
{
	std::unique_ptr<OvPhysics::Backend::IPhysicsWorld> CreateWorld(const OvPhysics::Settings::PhysicsSettings& p_settings)
	{
		using OvPhysics::Settings::EPhysicsBackend;
		using namespace OvPhysics::Backend;

		switch (p_settings.backend)
		{
		case EPhysicsBackend::BULLET:
			return CreateBulletWorld(p_settings);
		case EPhysicsBackend::PHYSX:
#if defined(OVPHYSICS_PHYSX)
			return CreatePhysXWorld(p_settings);
#else
			throw std::runtime_error("PhysX support was not compiled in");
#endif
		case EPhysicsBackend::AUTO:
#if defined(OVPHYSICS_PHYSX)
			try
			{
				return CreatePhysXWorld(p_settings);
			}
			catch (const std::exception& exception)
			{
				OVLOG_WARNING(std::string("PhysX failed to initialize, falling back to Bullet: ") + exception.what());
			}
#endif
			return CreateBulletWorld(p_settings);
		}

		throw std::runtime_error("Unknown physics backend");
	}
}

OvPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings& p_settings)
{
	m_world = CreateWorld(p_settings);

	Backend::ActiveWorld() = m_world.get();

	m_world->SetContactHandler([this](void* userA, void* userB, Backend::IPhysicsWorld::EContactPhase phase)
	{
		auto* objectA = static_cast<PhysicalObject*>(userA);
		auto* objectB = static_cast<PhysicalObject*>(userB);

		if (!objectA || !objectB)
			return;

		switch (phase)
		{
		case Backend::IPhysicsWorld::EContactPhase::START:
			HandleContactStart(*objectA, *objectB);
			break;
		case Backend::IPhysicsWorld::EContactPhase::STAY:
			HandleContactStay(*objectA, *objectB);
			break;
		case Backend::IPhysicsWorld::EContactPhase::STOP:
			// Also emitted when one of the objects has just been disabled.
			HandleContactStop(*objectA, *objectB);
			break;
		}
	});

	ListenToPhysicalObjects();
}

OvPhysics::Core::PhysicsEngine::~PhysicsEngine()
{
	PhysicalObject::CreatedEvent -= m_createdListener;
	PhysicalObject::DestroyedEvent -= m_destroyedListener;
	PhysicalObject::ConsiderEvent -= m_considerListener;
	PhysicalObject::UnconsiderEvent -= m_unconsiderListener;

	Backend::ActiveWorld() = nullptr;
	m_world.reset();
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

void OvPhysics::Core::PhysicsEngine::ListenToPhysicalObjects()
{
	m_createdListener = PhysicalObject::CreatedEvent += [this](PhysicalObject& p_object) { Consider(p_object); };
	m_destroyedListener = PhysicalObject::DestroyedEvent += [this](PhysicalObject& p_object) { Unconsider(p_object); };
	m_considerListener = PhysicalObject::ConsiderEvent += [this](Backend::IPhysicsBody& p_body) { m_world->AddBody(p_body); };
	m_unconsiderListener = PhysicalObject::UnconsiderEvent += [this](Backend::IPhysicsBody& p_body) { m_world->RemoveBody(p_body); };
}

void OvPhysics::Core::PhysicsEngine::Consider(PhysicalObject& p_toConsider)
{
	m_physicalObjects.push_back(std::ref(p_toConsider));
}

void OvPhysics::Core::PhysicsEngine::Unconsider(PhysicalObject& p_toUnconsider)
{
	std::erase_if(m_physicalObjects, [&p_toUnconsider](std::reference_wrapper<PhysicalObject> p_element)
	{
		return std::addressof(p_toUnconsider) == std::addressof(p_element.get());
	});

	m_world->Forget(&p_toUnconsider);
}

void OvPhysics::Core::PhysicsEngine::HandleContactStart(PhysicalObject& a, PhysicalObject& b)
{
	if (a.IsTrigger() && b.IsTrigger()) return;

	const auto start = [](PhysicalObject& p_self, PhysicalObject& p_other)
	{
		if (p_self.IsTrigger())
		{
			p_self.TriggerStartEvent.Invoke(p_other);
		}
		else if (!p_other.IsTrigger())
		{
			p_self.CollisionStartEvent.Invoke(p_other);
			p_self.ActorCollisionStartEvent.Invoke(p_other);
		}
	};

	start(a, b);
	start(b, a);
}

void OvPhysics::Core::PhysicsEngine::HandleContactStay(PhysicalObject& a, PhysicalObject& b)
{
	if (a.IsTrigger() && b.IsTrigger()) return;

	const auto stay = [](PhysicalObject& p_self, PhysicalObject& p_other)
	{
		if (p_self.IsTrigger())
		{
			p_self.TriggerStayEvent.Invoke(p_other);
		}
		else if (!p_other.IsTrigger())
		{
			p_self.CollisionStayEvent.Invoke(p_other);
			p_self.ActorCollisionStayEvent.Invoke(p_other);
		}
	};

	stay(a, b);
	stay(b, a);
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
	else if (a.IsTrigger() != b.IsTrigger())
	{
		if (a.IsTrigger())
			a.TriggerStopEvent.Invoke(b);
		else
			b.TriggerStopEvent.Invoke(a);
	}
}
