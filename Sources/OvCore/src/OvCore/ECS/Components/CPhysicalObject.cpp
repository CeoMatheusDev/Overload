/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalObject.h>

#include <OvDebug/Logger.h>

#include <OvPhysics/Entities/PhysicalObject.h>

#include <OvUI/Widgets/Drags/DragFloat.h>
#include <OvUI/Widgets/Selection/ComboBox.h>

OvCore::ECS::Components::CPhysicalObject::CPhysicalObject(ECS::Actor & p_owner) : 
	AComponent(p_owner)
{
}

void OvCore::ECS::Components::CPhysicalObject::AddForce(const OvMaths::FVector3 & p_force)
{
	m_physicalObject->AddForce(p_force);
}

void OvCore::ECS::Components::CPhysicalObject::AddTorque(const OvMaths::FVector3 & p_torque)
{
	m_physicalObject->AddTorque(p_torque);
}

void OvCore::ECS::Components::CPhysicalObject::AddImpulse(const OvMaths::FVector3 & p_impulse)
{
	m_physicalObject->AddImpulse(p_impulse);
}

void OvCore::ECS::Components::CPhysicalObject::AddImpulseAtPosition(const OvMaths::FVector3 & p_impulse, const OvMaths::FVector3 & p_worldPosition)
{
	m_physicalObject->AddImpulseAtPosition(p_impulse, p_worldPosition);
}

void OvCore::ECS::Components::CPhysicalObject::WakeUp()
{
	m_physicalObject->WakeUp();
}

void OvCore::ECS::Components::CPhysicalObject::ClearForces()
{
	m_physicalObject->ClearForces();
}

void OvCore::ECS::Components::CPhysicalObject::SetCollisionDetectionMode(OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode p_mode)
{
	m_physicalObject->SetCollisionDetectionMode(p_mode);
}

OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode OvCore::ECS::Components::CPhysicalObject::GetCollisionDetectionMode() const
{
	return m_physicalObject->GetCollisionDetectionMode();
}

float OvCore::ECS::Components::CPhysicalObject::GetMass() const
{
	return m_physicalObject->GetMass();
}

float OvCore::ECS::Components::CPhysicalObject::GetBounciness() const
{
	return m_physicalObject->GetBounciness();
}

float OvCore::ECS::Components::CPhysicalObject::GetFriction() const
{
	return m_physicalObject->GetFriction();
}

OvMaths::FVector3 OvCore::ECS::Components::CPhysicalObject::GetLinearVelocity() const
{
	return m_physicalObject->GetLinearVelocity();
}

OvMaths::FVector3 OvCore::ECS::Components::CPhysicalObject::GetAngularVelocity() const
{
	return m_physicalObject->GetAngularVelocity();
}

float OvCore::ECS::Components::CPhysicalObject::GetLinearDamping() const
{
	return m_physicalObject->GetLinearDamping();
}

float OvCore::ECS::Components::CPhysicalObject::GetAngularDamping() const
{
	return m_physicalObject->GetAngularDamping();
}

float OvCore::ECS::Components::CPhysicalObject::GetGravityScale() const
{
	return m_physicalObject->GetGravityScale();
}

int OvCore::ECS::Components::CPhysicalObject::GetCollisionGroup() const
{
	return m_physicalObject->GetCollisionGroup();
}

int OvCore::ECS::Components::CPhysicalObject::GetCollisionMask() const
{
	return m_physicalObject->GetCollisionMask();
}

bool OvCore::ECS::Components::CPhysicalObject::IsSleeping() const
{
	return m_physicalObject->IsSleeping();
}

OvMaths::FVector3 OvCore::ECS::Components::CPhysicalObject::GetLinearFactor() const
{
	return m_physicalObject->GetLinearFactor();
}

OvMaths::FVector3 OvCore::ECS::Components::CPhysicalObject::GetAngularFactor() const
{
	return m_physicalObject->GetAngularFactor();
}

bool OvCore::ECS::Components::CPhysicalObject::IsTrigger() const
{
	return m_physicalObject->IsTrigger();
}

bool OvCore::ECS::Components::CPhysicalObject::IsKinematic() const
{
	return m_physicalObject->IsKinematic();
}

OvPhysics::Entities::PhysicalObject::EActivationState OvCore::ECS::Components::CPhysicalObject::GetActivationState() const
{
	return m_physicalObject->GetActivationState();
}

void OvCore::ECS::Components::CPhysicalObject::SetMass(float p_mass)
{
	m_physicalObject->SetMass(p_mass);
}

void OvCore::ECS::Components::CPhysicalObject::SetBounciness(float p_bounciness)
{
	m_physicalObject->SetBounciness(p_bounciness);
}

void OvCore::ECS::Components::CPhysicalObject::SetFriction(float p_friction)
{
	m_physicalObject->SetFriction(p_friction);
}

void OvCore::ECS::Components::CPhysicalObject::SetLinearDamping(float p_linearDamping)
{
	m_physicalObject->SetLinearDamping(p_linearDamping);
}

void OvCore::ECS::Components::CPhysicalObject::SetAngularDamping(float p_angularDamping)
{
	m_physicalObject->SetAngularDamping(p_angularDamping);
}

void OvCore::ECS::Components::CPhysicalObject::SetGravityScale(float p_gravityScale)
{
	m_physicalObject->SetGravityScale(p_gravityScale);
}

void OvCore::ECS::Components::CPhysicalObject::SetCollisionGroup(int p_group)
{
	m_physicalObject->SetCollisionGroup(p_group);
}

void OvCore::ECS::Components::CPhysicalObject::SetCollisionMask(int p_mask)
{
	m_physicalObject->SetCollisionMask(p_mask);
}

void OvCore::ECS::Components::CPhysicalObject::SetLinearVelocity(const OvMaths::FVector3 & p_linearVelocity)
{
	m_physicalObject->SetLinearVelocity(p_linearVelocity);
}

void OvCore::ECS::Components::CPhysicalObject::SetAngularVelocity(const OvMaths::FVector3 & p_angularVelocity)
{
	m_physicalObject->SetAngularVelocity(p_angularVelocity);
}

void OvCore::ECS::Components::CPhysicalObject::SetLinearFactor(const OvMaths::FVector3 & p_linearFactor)
{
	m_physicalObject->SetLinearFactor(p_linearFactor);
}

void OvCore::ECS::Components::CPhysicalObject::SetAngularFactor(const OvMaths::FVector3 & p_angularFactor)
{
	m_physicalObject->SetAngularFactor(p_angularFactor);
}

void OvCore::ECS::Components::CPhysicalObject::SetTrigger(bool p_trigger)
{
	m_physicalObject->SetTrigger(p_trigger);
}

void OvCore::ECS::Components::CPhysicalObject::SetKinematic(bool p_kinematic)
{
	m_physicalObject->SetKinematic(p_kinematic);
}

void OvCore::ECS::Components::CPhysicalObject::SetActivationState(OvPhysics::Entities::PhysicalObject::EActivationState p_state)
{
	m_physicalObject->SetActivationState(p_state);
}

void OvCore::ECS::Components::CPhysicalObject::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "is_trigger", IsTrigger());
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "is_kinematic", IsKinematic());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "bounciness", GetBounciness());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "mass", GetMass());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "friction", GetFriction());
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "linear_factor", GetLinearFactor());
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "angular_factor", GetAngularFactor());
	Helpers::Serializer::SerializeInt(p_doc, p_node, "collision_mode", static_cast<int>(GetCollisionDetectionMode()));
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "linear_damping", GetLinearDamping());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "angular_damping", GetAngularDamping());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "gravity_scale", GetGravityScale());
	Helpers::Serializer::SerializeInt(p_doc, p_node, "collision_group", GetCollisionGroup());
	Helpers::Serializer::SerializeInt(p_doc, p_node, "collision_mask", GetCollisionMask());
}

void OvCore::ECS::Components::CPhysicalObject::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	SetTrigger(Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "is_trigger"));
	SetKinematic(Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "is_kinematic"));
	SetBounciness(Helpers::Serializer::DeserializeFloat(p_doc, p_node, "bounciness"));
	SetMass(Helpers::Serializer::DeserializeFloat(p_doc, p_node, "mass"));
	SetFriction(Helpers::Serializer::DeserializeFloat(p_doc, p_node, "friction"));
	SetLinearFactor(Helpers::Serializer::DeserializeVec3(p_doc, p_node, "linear_factor"));
	SetAngularFactor(Helpers::Serializer::DeserializeVec3(p_doc, p_node, "angular_factor"));
	SetCollisionDetectionMode(static_cast<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>(Helpers::Serializer::DeserializeInt(p_doc, p_node, "collision_mode")));

	/* Seeded with the current values: nodes missing from older scenes leave
	 * the defaults untouched (the returning Deserialize* overloads would
	 * otherwise yield uninitialized values). */
	float linearDamping = GetLinearDamping();
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "linear_damping", linearDamping);
	SetLinearDamping(linearDamping);

	float angularDamping = GetAngularDamping();
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "angular_damping", angularDamping);
	SetAngularDamping(angularDamping);

	float gravityScale = GetGravityScale();
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "gravity_scale", gravityScale);
	SetGravityScale(gravityScale);

	int collisionGroup = GetCollisionGroup();
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "collision_group", collisionGroup);
	SetCollisionGroup(collisionGroup);

	int collisionMask = GetCollisionMask();
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "collision_mask", collisionMask);
	SetCollisionMask(collisionMask);
}

void OvCore::ECS::Components::CPhysicalObject::OnInspector(OvUI::Internal::WidgetContainer & p_root)
{
	Helpers::GUIDrawer::DrawBoolean(p_root, "Trigger", std::bind(&CPhysicalObject::IsTrigger, this), std::bind(&CPhysicalObject::SetTrigger, this, std::placeholders::_1));
	Helpers::GUIDrawer::DrawBoolean(p_root, "Kinematic", std::bind(&CPhysicalObject::IsKinematic, this), std::bind(&CPhysicalObject::SetKinematic, this, std::placeholders::_1));
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Mass", std::bind(&CPhysicalObject::GetMass, this), std::bind(&CPhysicalObject::SetMass, this, std::placeholders::_1), 0.1f, 0.f, 10000.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bounciness", std::bind(&CPhysicalObject::GetBounciness, this), std::bind(&CPhysicalObject::SetBounciness, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Friction", std::bind(&CPhysicalObject::GetFriction, this), std::bind(&CPhysicalObject::SetFriction, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawVec3(p_root, "Linear Factor", std::bind(&CPhysicalObject::GetLinearFactor, this), std::bind(&CPhysicalObject::SetLinearFactor, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawVec3(p_root, "Angular Factor", std::bind(&CPhysicalObject::GetAngularFactor, this), std::bind(&CPhysicalObject::SetAngularFactor, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Linear Damping", std::bind(&CPhysicalObject::GetLinearDamping, this), std::bind(&CPhysicalObject::SetLinearDamping, this, std::placeholders::_1), 0.01f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Angular Damping", std::bind(&CPhysicalObject::GetAngularDamping, this), std::bind(&CPhysicalObject::SetAngularDamping, this, std::placeholders::_1), 0.01f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Gravity Scale", std::bind(&CPhysicalObject::GetGravityScale, this), std::bind(&CPhysicalObject::SetGravityScale, this, std::placeholders::_1), 0.1f, 0.f, 10.f);
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Collision Group", [this]() { return GetCollisionGroup(); }, [this](int p_group) { SetCollisionGroup(p_group); }, 1, 0, 65535);
	Helpers::GUIDrawer::DrawScalar<int>(p_root, "Collision Mask", [this]() { return GetCollisionMask(); }, [this](int p_mask) { SetCollisionMask(p_mask); }, 1, -1, 65535);
	
	Helpers::GUIDrawer::CreateTitle(p_root, "Collision Mode");
	auto& collisionMode = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(GetCollisionDetectionMode()));
	collisionMode.choices.emplace(0, "Discrete");
	collisionMode.choices.emplace(1, "Continuous");
	collisionMode.ValueChangedEvent += [this](int p_choice)
	{
		SetCollisionDetectionMode(static_cast<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>(p_choice));
	};
}

void OvCore::ECS::Components::CPhysicalObject::Init()
{
	m_physicalObject->SetEnabled(false);
}

void OvCore::ECS::Components::CPhysicalObject::BindListener()
{
	/* Collision Events */
	m_physicalObject->CollisionStartEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionEnterEvent.Invoke(otherObject);
		owner.OnCollisionEnter(otherObject);
	};
	m_physicalObject->CollisionStayEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionStayEvent.Invoke(otherObject);
		owner.OnCollisionStay(otherObject);
	};
	m_physicalObject->CollisionStopEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionExitEvent.Invoke(otherObject);
		owner.OnCollisionExit(otherObject);
	};

	/* Trigger Events */
	m_physicalObject->TriggerStartEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		TriggerEnterEvent.Invoke(otherObject);
		owner.OnTriggerEnter(otherObject);
	};
	m_physicalObject->TriggerStayEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		TriggerStayEvent.Invoke(otherObject);
		owner.OnTriggerStay(otherObject);
	};
	m_physicalObject->TriggerStopEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		TriggerExitEvent.Invoke(otherObject);
		owner.OnTriggerExit(otherObject);
	};
}

void OvCore::ECS::Components::CPhysicalObject::OnEnable()
{
	m_physicalObject->SetEnabled(true);
}

void OvCore::ECS::Components::CPhysicalObject::OnDisable()
{
	m_physicalObject->SetEnabled(false);
}
