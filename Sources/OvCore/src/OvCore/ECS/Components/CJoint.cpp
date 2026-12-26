/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>
#include <format>
#include <memory>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CJoint.h>
#include <OvCore/ECS/Components/CPhysicalObject.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/Helpers/GUIHelpers.h>
#include <OvCore/Helpers/Serializer.h>
#include <OvCore/SceneSystem/Scene.h>
#include <OvCore/SceneSystem/SceneManager.h>

#include <OvPhysics/Entities/Joint.h>
#include <OvPhysics/Entities/PhysicalObject.h>

#include <OvUI/Widgets/InputFields/ActorField.h>
#include <OvUI/Widgets/Selection/ComboBox.h>

using namespace OvCore::Helpers;

namespace
{
	OvCore::SceneSystem::Scene* GetCurrentScene()
	{
		return OVSERVICE(OvCore::SceneSystem::SceneManager).GetCurrentScene();
	}

	const char* const kJointTypeNames[] = { "Fixed", "Distance", "Revolute", "Prismatic", "Spherical" };

	std::string GetActorDisplayName(std::uint64_t p_guid)
	{
		if (p_guid == 0)
			return "None";

		auto* scene = GetCurrentScene();
		auto* actor = scene ? scene->FindActorByGUID(p_guid) : nullptr;

		return actor ? actor->GetName() : "(Missing)";
	}
}

OvCore::ECS::Components::CJoint::CJoint(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

OvCore::ECS::Components::CJoint::~CJoint() = default;

std::string OvCore::ECS::Components::CJoint::GetName()
{
	return "Joint";
}

std::string OvCore::ECS::Components::CJoint::GetTypeName()
{
	return std::string{ ComponentTraits<CJoint>::Name };
}

OvPhysics::Settings::EJointType OvCore::ECS::Components::CJoint::GetType() const
{
	return m_type;
}

void OvCore::ECS::Components::CJoint::SetType(OvPhysics::Settings::EJointType p_type)
{
	if (m_type != p_type)
	{
		m_type = p_type;
		RebuildJoint();
	}
}

std::uint64_t OvCore::ECS::Components::CJoint::GetConnectedActorGUID() const
{
	return m_connectedActorGUID;
}

void OvCore::ECS::Components::CJoint::SetConnectedActorGUID(std::uint64_t p_guid)
{
	if (m_connectedActorGUID != p_guid)
	{
		m_connectedActorGUID = p_guid;
		RebuildJoint();
	}
}

OvCore::ECS::Actor* OvCore::ECS::Components::CJoint::GetConnectedActor() const
{
	if (m_connectedActorGUID == 0)
		return nullptr;

	auto* scene = GetCurrentScene();

	return scene ? scene->FindActorByGUID(m_connectedActorGUID) : nullptr;
}

bool OvCore::ECS::Components::CJoint::IsConnected() const
{
	return GetOwnerPhysicalObject() != nullptr && GetConnectedPhysicalObject() != nullptr;
}

OvMaths::FVector3 OvCore::ECS::Components::CJoint::GetLocalAnchor() const
{
	return m_localAnchor;
}

OvMaths::FVector3 OvCore::ECS::Components::CJoint::GetConnectedLocalAnchor() const
{
	return m_connectedLocalAnchor;
}

OvMaths::FVector3 OvCore::ECS::Components::CJoint::GetAxis() const
{
	return m_axis;
}

void OvCore::ECS::Components::CJoint::SetLocalAnchor(const OvMaths::FVector3& p_anchor)
{
	m_localAnchor = p_anchor;
	RebuildJoint();
}

void OvCore::ECS::Components::CJoint::SetConnectedLocalAnchor(const OvMaths::FVector3& p_anchor)
{
	m_connectedLocalAnchor = p_anchor;
	RebuildJoint();
}

void OvCore::ECS::Components::CJoint::SetAxis(const OvMaths::FVector3& p_axis)
{
	m_axis = p_axis;
	RebuildJoint();
}

float OvCore::ECS::Components::CJoint::GetMinLimit() const
{
	return m_minLimit;
}

float OvCore::ECS::Components::CJoint::GetMaxLimit() const
{
	return m_maxLimit;
}

bool OvCore::ECS::Components::CJoint::IsLimitEnabled() const
{
	return m_limitEnabled;
}

bool OvCore::ECS::Components::CJoint::AreCollisionsEnabled() const
{
	return m_collisionsEnabled;
}

void OvCore::ECS::Components::CJoint::SetMinLimit(float p_limit)
{
	m_minLimit = p_limit;
	m_maxLimit = std::max(m_maxLimit, m_minLimit);
	RebuildJoint();
}

void OvCore::ECS::Components::CJoint::SetMaxLimit(float p_limit)
{
	m_maxLimit = std::max(p_limit, m_minLimit);
	RebuildJoint();
}

void OvCore::ECS::Components::CJoint::SetLimitEnabled(bool p_enabled)
{
	if (m_limitEnabled != p_enabled)
	{
		m_limitEnabled = p_enabled;
		RebuildJoint();
	}
}

void OvCore::ECS::Components::CJoint::SetCollisionsEnabled(bool p_enabled)
{
	if (m_collisionsEnabled != p_enabled)
	{
		m_collisionsEnabled = p_enabled;

		if (m_joint)
			m_joint->SetCollisionsEnabled(p_enabled);
	}
}

OvMaths::FVector3 OvCore::ECS::Components::CJoint::GetWorldAnchor() const
{
	return owner.transform.GetWorldPosition() + owner.transform.GetWorldRotation() * m_localAnchor;
}

OvMaths::FVector3 OvCore::ECS::Components::CJoint::GetConnectedWorldAnchor() const
{
	if (auto* connectedActor = GetConnectedActor())
		return connectedActor->transform.GetWorldPosition() + connectedActor->transform.GetWorldRotation() * m_connectedLocalAnchor;

	return GetWorldAnchor();
}

void OvCore::ECS::Components::CJoint::OnFixedUpdate(float)
{
	UpdateJoint();
}

OvPhysics::Settings::JointSettings OvCore::ECS::Components::CJoint::BuildSettings() const
{
	OvPhysics::Settings::JointSettings settings;
	settings.type = m_type;
	settings.localAnchor = m_localAnchor;
	settings.connectedLocalAnchor = m_connectedLocalAnchor;
	settings.axis = m_axis;
	settings.minLimit = m_minLimit;
	settings.maxLimit = m_maxLimit;
	settings.limitEnabled = m_limitEnabled;
	settings.collisionsEnabled = m_collisionsEnabled;

	return settings;
}

OvPhysics::Entities::PhysicalObject* OvCore::ECS::Components::CJoint::GetOwnerPhysicalObject() const
{
	if (auto* physicalObject = owner.GetComponent<CPhysicalObject>())
		return &physicalObject->GetPhysicsObject();

	return nullptr;
}

OvPhysics::Entities::PhysicalObject* OvCore::ECS::Components::CJoint::GetConnectedPhysicalObject() const
{
	if (auto* connectedActor = GetConnectedActor())
	{
		if (connectedActor == &owner)
			return nullptr;

		if (auto* physicalObject = connectedActor->GetComponent<CPhysicalObject>())
			return &physicalObject->GetPhysicsObject();
	}

	return nullptr;
}

void OvCore::ECS::Components::CJoint::UpdateJoint()
{
	auto* ownerPhysicalObject = GetOwnerPhysicalObject();
	auto* connectedPhysicalObject = GetConnectedPhysicalObject();

	if (!ownerPhysicalObject || !connectedPhysicalObject)
	{
		m_joint.reset();
		m_jointObjects[0] = nullptr;
		m_jointObjects[1] = nullptr;
		return;
	}

	/* The physical objects may have been recreated (Component removed, actor reloaded, ...) */
	if (m_jointObjects[0] != ownerPhysicalObject || m_jointObjects[1] != connectedPhysicalObject)
		m_joint.reset();

	if (!m_joint)
	{
		m_joint = std::make_unique<OvPhysics::Entities::Joint>(*ownerPhysicalObject, *connectedPhysicalObject, BuildSettings());
		m_jointObjects[0] = ownerPhysicalObject;
		m_jointObjects[1] = connectedPhysicalObject;
	}
	else
	{
		/* Recreates the PhysX joint if one of the two bodies has been recreated */
		m_joint->Update();
	}
}

void OvCore::ECS::Components::CJoint::RebuildJoint()
{
	m_joint.reset();
	m_jointObjects[0] = nullptr;
	m_jointObjects[1] = nullptr;
}

void OvCore::ECS::Components::CJoint::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Serializer::SerializeInt(p_doc, p_node, "type", static_cast<int>(m_type));
	Serializer::SerializeUInt64(p_doc, p_node, "connected_actor", m_connectedActorGUID);
	Serializer::SerializeVec3(p_doc, p_node, "local_anchor", m_localAnchor);
	Serializer::SerializeVec3(p_doc, p_node, "connected_local_anchor", m_connectedLocalAnchor);
	Serializer::SerializeVec3(p_doc, p_node, "axis", m_axis);
	Serializer::SerializeFloat(p_doc, p_node, "min_limit", m_minLimit);
	Serializer::SerializeFloat(p_doc, p_node, "max_limit", m_maxLimit);
	Serializer::SerializeBoolean(p_doc, p_node, "limit_enabled", m_limitEnabled);
	Serializer::SerializeBoolean(p_doc, p_node, "collisions_enabled", m_collisionsEnabled);
}

void OvCore::ECS::Components::CJoint::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	int type = static_cast<int>(m_type);
	std::uint64_t connectedActor = 0;
	OvMaths::FVector3 localAnchor = m_localAnchor;
	OvMaths::FVector3 connectedLocalAnchor = m_connectedLocalAnchor;
	OvMaths::FVector3 axis = m_axis;
	float minLimit = m_minLimit;
	float maxLimit = m_maxLimit;
	bool limitEnabled = m_limitEnabled;
	bool collisionsEnabled = m_collisionsEnabled;

	Serializer::DeserializeInt(p_doc, p_node, "type", type);
	Serializer::DeserializeUInt64(p_doc, p_node, "connected_actor", connectedActor);
	Serializer::DeserializeVec3(p_doc, p_node, "local_anchor", localAnchor);
	Serializer::DeserializeVec3(p_doc, p_node, "connected_local_anchor", connectedLocalAnchor);
	Serializer::DeserializeVec3(p_doc, p_node, "axis", axis);
	Serializer::DeserializeFloat(p_doc, p_node, "min_limit", minLimit);
	Serializer::DeserializeFloat(p_doc, p_node, "max_limit", maxLimit);
	Serializer::DeserializeBoolean(p_doc, p_node, "limit_enabled", limitEnabled);
	Serializer::DeserializeBoolean(p_doc, p_node, "collisions_enabled", collisionsEnabled);

	m_type = static_cast<OvPhysics::Settings::EJointType>(std::clamp(type, 0, static_cast<int>(OvPhysics::Settings::EJointType::SPHERICAL)));
	m_connectedActorGUID = connectedActor;
	m_localAnchor = localAnchor;
	m_connectedLocalAnchor = connectedLocalAnchor;
	m_axis = axis;
	m_minLimit = minLimit;
	m_maxLimit = std::max(maxLimit, minLimit);
	m_limitEnabled = limitEnabled;
	m_collisionsEnabled = collisionsEnabled;

	RebuildJoint();
}

void OvCore::ECS::Components::CJoint::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	GUIDrawer::CreateTitle(p_root, "Joint");

	auto& typeComboBox = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(static_cast<int>(m_type));

	for (int type = 0; type <= static_cast<int>(OvPhysics::Settings::EJointType::SPHERICAL); ++type)
		typeComboBox.choices.emplace(type, kJointTypeNames[type]);

	typeComboBox.ValueChangedEvent += [this](int p_choice)
	{
		SetType(static_cast<OvPhysics::Settings::EJointType>(p_choice));
	};

	DrawActorSelection(p_root);

	GUIDrawer::DrawVec3(p_root, "Local Anchor", std::bind(&CJoint::GetLocalAnchor, this), std::bind(&CJoint::SetLocalAnchor, this, std::placeholders::_1), 0.05f);
	GUIDrawer::DrawVec3(p_root, "Connected Anchor", std::bind(&CJoint::GetConnectedLocalAnchor, this), std::bind(&CJoint::SetConnectedLocalAnchor, this, std::placeholders::_1), 0.05f);
	GUIDrawer::DrawVec3(p_root, "Axis", std::bind(&CJoint::GetAxis, this), std::bind(&CJoint::SetAxis, this, std::placeholders::_1), 0.05f, -1.f, 1.f);

	GUIDrawer::CreateTitle(p_root, "Limits");

	GUIDrawer::DrawBoolean(p_root, "Limit Enabled", std::bind(&CJoint::IsLimitEnabled, this), std::bind(&CJoint::SetLimitEnabled, this, std::placeholders::_1));
	GUIDrawer::DrawScalar<float>(p_root, "Min Limit", std::bind(&CJoint::GetMinLimit, this), std::bind(&CJoint::SetMinLimit, this, std::placeholders::_1), 0.05f, -1000.f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Max Limit", std::bind(&CJoint::GetMaxLimit, this), std::bind(&CJoint::SetMaxLimit, this, std::placeholders::_1), 0.05f, -1000.f, 1000.f);
	GUIDrawer::DrawBoolean(p_root, "Collisions", std::bind(&CJoint::AreCollisionsEnabled, this), std::bind(&CJoint::SetCollisionsEnabled, this, std::placeholders::_1));

	GUIDrawer::DrawReadOnlyString(p_root, "State", [this]()
	{
		if (!IsConnected())
			return std::string{ "No physical object" };

		return std::string{ m_joint && m_joint->IsValid() ? "Created" : "Waiting for both bodies" };
	});
}

void OvCore::ECS::Components::CJoint::DrawActorSelection(OvUI::Internal::WidgetContainer& p_root)
{
	auto& actorField = p_root.CreateWidget<OvUI::Widgets::InputFields::ActorField>(m_connectedActorGUID);

	actorField.displayFormatter = [](std::uint64_t p_guid)
	{
		return GetActorDisplayName(p_guid);
	};

	actorField.tooltipFormatter = [](std::uint64_t p_guid) -> std::string
	{
		return p_guid != 0 ? std::format("GUID: {:016X}", p_guid) : "";
	};

	auto widgetPtr = std::shared_ptr<OvUI::Widgets::InputFields::ActorField>(&actorField, [](void*) {});

	actorField.DoubleClickedEvent += [widgetPtr]()
	{
		OvCore::Helpers::GUIHelpers::SelectActor(widgetPtr->content);
	};

	actorField.ClickedEvent += [this, widgetPtr]()
	{
		auto* scene = GetCurrentScene();

		if (!scene)
			return;

		const std::uint64_t ownerGUID = owner.GetGUID();

		OvCore::Helpers::GUIHelpers::PickerItemList items;
		items.Add({ "__none__", "None", "Clear the connected actor", 0u,
			[this, widgetPtr]()
			{
				if (widgetPtr)
				{
					widgetPtr->content = 0;
					SetConnectedActorGUID(0);
				}
			}
		});

		for (auto& actor : scene->GetActors())
		{
			const std::uint64_t guid = actor->GetGUID();

			if (guid == ownerGUID)
				continue;

			items.Add({
				std::to_string(guid),
				actor->GetName(),
				"GUID: " + std::format("{:016X}", guid),
				OvCore::Helpers::GUIHelpers::GetActorIconID(),
				[this, widgetPtr, guid]()
				{
					if (widgetPtr)
					{
						widgetPtr->content = guid;
						SetConnectedActorGUID(guid);
					}
				}
			});
		}

		OvCore::Helpers::GUIHelpers::OpenPicker(std::move(items), "Select Joint Target");
	};
}
