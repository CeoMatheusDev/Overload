/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>

#include <tinyxml2.h>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalObject.h>

#include <OvDebug/Logger.h>

#include <OvPhysics/Entities/PhysicalObject.h>

#include <OvUI/Widgets/Buttons/Button.h>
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

void OvCore::ECS::Components::CPhysicalObject::AddImpulse(const OvMaths::FVector3 & p_impulse)
{
	m_physicalObject->AddImpulse(p_impulse);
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

std::uint32_t OvCore::ECS::Components::CPhysicalObject::GetLayer() const
{
	return m_physicalObject->GetLayer();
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

void OvCore::ECS::Components::CPhysicalObject::SetLayer(std::uint32_t p_layer)
{
	m_physicalObject->SetLayer(p_layer);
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
	Helpers::Serializer::SerializeInt(p_doc, p_node, "layer", static_cast<int>(GetLayer()));

	/* Additional shapes (Compound collider) */
	tinyxml2::XMLNode* shapesNode = p_doc.NewElement("shapes");
	p_node->InsertEndChild(shapesNode);

	for (const std::uint32_t shapeId : GetShapeIds())
	{
		const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(shapeId);

		if (!shapeSettings)
			continue;

		tinyxml2::XMLElement* shapeNode = p_doc.NewElement("shape");
		shapeNode->SetAttribute("id", shapeId);
		shapeNode->SetAttribute("type", static_cast<int>(shapeSettings->type));

		shapeNode->SetAttribute("position_x", shapeSettings->position.x);
		shapeNode->SetAttribute("position_y", shapeSettings->position.y);
		shapeNode->SetAttribute("position_z", shapeSettings->position.z);

		shapeNode->SetAttribute("rotation_x", shapeSettings->rotation.x);
		shapeNode->SetAttribute("rotation_y", shapeSettings->rotation.y);
		shapeNode->SetAttribute("rotation_z", shapeSettings->rotation.z);
		shapeNode->SetAttribute("rotation_w", shapeSettings->rotation.w);

		shapeNode->SetAttribute("size_x", shapeSettings->size.x);
		shapeNode->SetAttribute("size_y", shapeSettings->size.y);
		shapeNode->SetAttribute("size_z", shapeSettings->size.z);

		shapeNode->SetAttribute("radius", shapeSettings->radius);
		shapeNode->SetAttribute("height", shapeSettings->height);

		shapesNode->InsertEndChild(shapeNode);
	}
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
	/* Scenes created before the collision layers do not have the "layer" element */
	int layer = 0;
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "layer", layer);
	SetLayer(static_cast<std::uint32_t>(layer));

	/* Scenes created before the compound colliders do not have the "shapes" element */
	if (tinyxml2::XMLElement* shapesNode = p_node->FirstChildElement("shapes"))
	{
		for (tinyxml2::XMLElement* shapeNode = shapesNode->FirstChildElement("shape"); shapeNode; shapeNode = shapeNode->NextSiblingElement("shape"))
		{
			OvPhysics::Settings::ShapeSettings shapeSettings;
			int shapeType = 0;

			shapeNode->QueryIntAttribute("type", &shapeType);
			shapeSettings.type = static_cast<OvPhysics::Settings::EShapeType>(std::clamp(shapeType, 0, 2));

			shapeNode->QueryFloatAttribute("position_x", &shapeSettings.position.x);
			shapeNode->QueryFloatAttribute("position_y", &shapeSettings.position.y);
			shapeNode->QueryFloatAttribute("position_z", &shapeSettings.position.z);

			shapeNode->QueryFloatAttribute("rotation_x", &shapeSettings.rotation.x);
			shapeNode->QueryFloatAttribute("rotation_y", &shapeSettings.rotation.y);
			shapeNode->QueryFloatAttribute("rotation_z", &shapeSettings.rotation.z);
			shapeNode->QueryFloatAttribute("rotation_w", &shapeSettings.rotation.w);

			shapeNode->QueryFloatAttribute("size_x", &shapeSettings.size.x);
			shapeNode->QueryFloatAttribute("size_y", &shapeSettings.size.y);
			shapeNode->QueryFloatAttribute("size_z", &shapeSettings.size.z);

			shapeNode->QueryFloatAttribute("radius", &shapeSettings.radius);
			shapeNode->QueryFloatAttribute("height", &shapeSettings.height);

			m_physicalObject->AddShape(shapeSettings);
		}
	}
}

OvPhysics::Entities::PhysicalObject& OvCore::ECS::Components::CPhysicalObject::GetPhysicsObject() const
{
	return *m_physicalObject;
}

void OvCore::ECS::Components::CPhysicalObject::OnInspector(OvUI::Internal::WidgetContainer & p_root)
{
	/* PhysX does not accept every shape as a trigger (Triangle meshes for instance) */
	if (m_physicalObject->SupportsTrigger())
	{
		Helpers::GUIDrawer::DrawBoolean(p_root, "Trigger", std::bind(&CPhysicalObject::IsTrigger, this), std::bind(&CPhysicalObject::SetTrigger, this, std::placeholders::_1));
	}
	else
	{
		Helpers::GUIDrawer::DrawReadOnlyString(p_root, "Trigger", []
		{
			return std::string("Not supported by triangle meshes");
		});
	}
	Helpers::GUIDrawer::DrawBoolean(p_root, "Kinematic", std::bind(&CPhysicalObject::IsKinematic, this), std::bind(&CPhysicalObject::SetKinematic, this, std::placeholders::_1));
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Mass", std::bind(&CPhysicalObject::GetMass, this), std::bind(&CPhysicalObject::SetMass, this, std::placeholders::_1), 0.1f, 0.f, 10000.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bounciness", std::bind(&CPhysicalObject::GetBounciness, this), std::bind(&CPhysicalObject::SetBounciness, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Friction", std::bind(&CPhysicalObject::GetFriction, this), std::bind(&CPhysicalObject::SetFriction, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawVec3(p_root, "Linear Factor", std::bind(&CPhysicalObject::GetLinearFactor, this), std::bind(&CPhysicalObject::SetLinearFactor, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	Helpers::GUIDrawer::DrawVec3(p_root, "Angular Factor", std::bind(&CPhysicalObject::GetAngularFactor, this), std::bind(&CPhysicalObject::SetAngularFactor, this, std::placeholders::_1), 0.1f, 0.f, 1.f);
	
	Helpers::GUIDrawer::CreateTitle(p_root, "Collision Layer");
	auto& layerComboBox = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(GetLayer()));
	for (std::uint32_t layer = 0; layer < OvPhysics::Settings::CollisionMatrix::kMaxLayers; ++layer)
		layerComboBox.choices.emplace(static_cast<int>(layer), "Layer " + std::to_string(layer));
	layerComboBox.ValueChangedEvent += [this](int p_choice)
	{
		SetLayer(static_cast<std::uint32_t>(p_choice));
	};

	Helpers::GUIDrawer::CreateTitle(p_root, "Collision Mode");
	auto& collisionMode = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(GetCollisionDetectionMode()));
	collisionMode.choices.emplace(0, "Discrete");
	collisionMode.choices.emplace(1, "Continuous");
	collisionMode.ValueChangedEvent += [this](int p_choice)
	{
		SetCollisionDetectionMode(static_cast<OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode>(p_choice));
	};

	Helpers::GUIDrawer::CreateTitle(p_root, "Additional Shapes");

	std::vector<std::uint32_t> shapeIds = GetShapeIds();

	for (const std::uint32_t shapeId : shapeIds)
	{
		const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(shapeId);

		if (!shapeSettings)
			continue;

		const bool isBox = shapeSettings->type == OvPhysics::Settings::EShapeType::BOX;
		const bool isSphere = shapeSettings->type == OvPhysics::Settings::EShapeType::SPHERE;

		Helpers::GUIDrawer::CreateTitle(p_root, isBox ? "Box" : isSphere ? "Sphere" : "Capsule");

		Helpers::GUIDrawer::DrawVec3(p_root, "Shape Position",
			[this, shapeId] { const auto* settings = GetShape(shapeId); return settings ? settings->position : OvMaths::FVector3::Zero; },
			[this, shapeId](const OvMaths::FVector3& p_value) { SetShapePosition(shapeId, p_value); }, 0.01f);

		Helpers::GUIDrawer::DrawQuat(p_root, "Shape Rotation",
			[this, shapeId] { const auto* settings = GetShape(shapeId); return settings ? settings->rotation : OvMaths::FQuaternion::Identity; },
			[this, shapeId](const OvMaths::FQuaternion& p_value) { SetShapeRotation(shapeId, p_value); });

		if (isBox)
		{
			Helpers::GUIDrawer::DrawVec3(p_root, "Shape Size",
				[this, shapeId] { const auto* settings = GetShape(shapeId); return settings ? settings->size : OvMaths::FVector3::One; },
				[this, shapeId](const OvMaths::FVector3& p_value) { SetShapeSize(shapeId, p_value); }, 0.01f, 0.001f, 100.f);
		}
		else
		{
			Helpers::GUIDrawer::DrawScalar<float>(p_root, "Shape Radius",
				[this, shapeId] { const auto* settings = GetShape(shapeId); return settings ? settings->radius : 0.5f; },
				[this, shapeId](float p_value) { SetShapeRadius(shapeId, p_value); }, 0.01f, 0.001f, 100.f);

			if (!isSphere)
			{
				Helpers::GUIDrawer::DrawScalar<float>(p_root, "Shape Height",
					[this, shapeId] { const auto* settings = GetShape(shapeId); return settings ? settings->height : 1.0f; },
					[this, shapeId](float p_value) { SetShapeHeight(shapeId, p_value); }, 0.01f, 0.001f, 100.f);
			}
		}

		auto& removeShapeButton = p_root.CreateWidget<OvUI::Widgets::Buttons::Button>("Remove Shape");
		removeShapeButton.ClickedEvent += [this, shapeId] { RemoveShape(shapeId); };
	}

	auto& addBoxButton = p_root.CreateWidget<OvUI::Widgets::Buttons::Button>("Add Box Shape");
	addBoxButton.ClickedEvent += [this]
	{
		AddBoxShape(OvMaths::FVector3{ 0.5f, 0.5f, 0.5f });
	};

	auto& addSphereButton = p_root.CreateWidget<OvUI::Widgets::Buttons::Button>("Add Sphere Shape");
	addSphereButton.ClickedEvent += [this]
	{
		AddSphereShape(0.5f);
	};

	auto& addCapsuleButton = p_root.CreateWidget<OvUI::Widgets::Buttons::Button>("Add Capsule Shape");
	addCapsuleButton.ClickedEvent += [this]
	{
		AddCapsuleShape(0.5f, 1.0f);
	};
}

void OvCore::ECS::Components::CPhysicalObject::Init()
{
	m_physicalObject->SetEnabled(false);
}

void OvCore::ECS::Components::CPhysicalObject::BindListener()
{
	/* Collision Events (The contact details are forwarded to the owner and to the listeners) */
	m_physicalObject->ContactStartEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject, const OvPhysics::Entities::ContactInfo& p_contact)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionEnterEvent.Invoke(otherObject);
		ContactEnterEvent.Invoke(otherObject, p_contact);
		owner.OnContactEnter(otherObject, p_contact);
	};
	m_physicalObject->ContactStayEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject, const OvPhysics::Entities::ContactInfo& p_contact)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionStayEvent.Invoke(otherObject);
		ContactStayEvent.Invoke(otherObject, p_contact);
		owner.OnContactStay(otherObject, p_contact);
	};
	m_physicalObject->ContactStopEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject, const OvPhysics::Entities::ContactInfo& p_contact)
	{
		auto& otherObject = otherPhysicalObject.GetUserData<std::reference_wrapper<CPhysicalObject>>().get();

		CollisionExitEvent.Invoke(otherObject);
		ContactExitEvent.Invoke(otherObject, p_contact);
		owner.OnContactExit(otherObject, p_contact);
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

std::uint32_t OvCore::ECS::Components::CPhysicalObject::AddBoxShape(const OvMaths::FVector3& p_size, const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation)
{
	OvPhysics::Settings::ShapeSettings shapeSettings;
	shapeSettings.type = OvPhysics::Settings::EShapeType::BOX;
	shapeSettings.position = p_position;
	shapeSettings.rotation = p_rotation;
	shapeSettings.size = p_size;

	return m_physicalObject->AddShape(shapeSettings);
}

std::uint32_t OvCore::ECS::Components::CPhysicalObject::AddSphereShape(float p_radius, const OvMaths::FVector3& p_position)
{
	OvPhysics::Settings::ShapeSettings shapeSettings;
	shapeSettings.type = OvPhysics::Settings::EShapeType::SPHERE;
	shapeSettings.position = p_position;
	shapeSettings.radius = p_radius;

	return m_physicalObject->AddShape(shapeSettings);
}

std::uint32_t OvCore::ECS::Components::CPhysicalObject::AddCapsuleShape(float p_radius, float p_height, const OvMaths::FVector3& p_position)
{
	OvPhysics::Settings::ShapeSettings shapeSettings;
	shapeSettings.type = OvPhysics::Settings::EShapeType::CAPSULE;
	shapeSettings.position = p_position;
	shapeSettings.radius = p_radius;
	shapeSettings.height = p_height;

	return m_physicalObject->AddShape(shapeSettings);
}

void OvCore::ECS::Components::CPhysicalObject::RemoveShape(std::uint32_t p_shapeId)
{
	m_physicalObject->RemoveShape(p_shapeId);
}

bool OvCore::ECS::Components::CPhysicalObject::HasShape(std::uint32_t p_shapeId) const
{
	return m_physicalObject->HasShape(p_shapeId);
}

const OvPhysics::Settings::ShapeSettings* OvCore::ECS::Components::CPhysicalObject::GetShape(std::uint32_t p_shapeId) const
{
	return m_physicalObject->GetShape(p_shapeId);
}

std::vector<std::uint32_t> OvCore::ECS::Components::CPhysicalObject::GetShapeIds() const
{
	return m_physicalObject->GetShapeIds();
}

void OvCore::ECS::Components::CPhysicalObject::SetShapePosition(std::uint32_t p_shapeId, const OvMaths::FVector3& p_position)
{
	if (const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(p_shapeId))
	{
		OvPhysics::Settings::ShapeSettings newSettings = *shapeSettings;
		newSettings.position = p_position;
		m_physicalObject->SetShape(p_shapeId, newSettings);
	}
}

void OvCore::ECS::Components::CPhysicalObject::SetShapeRotation(std::uint32_t p_shapeId, const OvMaths::FQuaternion& p_rotation)
{
	if (const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(p_shapeId))
	{
		OvPhysics::Settings::ShapeSettings newSettings = *shapeSettings;
		newSettings.rotation = p_rotation;
		m_physicalObject->SetShape(p_shapeId, newSettings);
	}
}

void OvCore::ECS::Components::CPhysicalObject::SetShapeSize(std::uint32_t p_shapeId, const OvMaths::FVector3& p_size)
{
	if (const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(p_shapeId))
	{
		OvPhysics::Settings::ShapeSettings newSettings = *shapeSettings;
		newSettings.size = p_size;
		m_physicalObject->SetShape(p_shapeId, newSettings);
	}
}

void OvCore::ECS::Components::CPhysicalObject::SetShapeRadius(std::uint32_t p_shapeId, float p_radius)
{
	if (const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(p_shapeId))
	{
		OvPhysics::Settings::ShapeSettings newSettings = *shapeSettings;
		newSettings.radius = p_radius;
		m_physicalObject->SetShape(p_shapeId, newSettings);
	}
}

void OvCore::ECS::Components::CPhysicalObject::SetShapeHeight(std::uint32_t p_shapeId, float p_height)
{
	if (const OvPhysics::Settings::ShapeSettings* shapeSettings = GetShape(p_shapeId))
	{
		OvPhysics::Settings::ShapeSettings newSettings = *shapeSettings;
		newSettings.height = p_height;
		m_physicalObject->SetShape(p_shapeId, newSettings);
	}
}
