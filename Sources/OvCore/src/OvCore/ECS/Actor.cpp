/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <tinyxml2.h>

#include <OvDebug/Logger.h>
#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/ComponentRegistry.h>
#include <OvCore/ECS/PrefabOverride.h>
#include <OvCore/ECS/Components/CAmbientBoxLight.h>
#include <OvCore/ECS/Components/CAmbientSphereLight.h>
#include <OvCore/ECS/Components/CAudioListener.h>
#include <OvCore/ECS/Components/CAudioSource.h>
#include <OvCore/ECS/Components/CCamera.h>
#include <OvCore/ECS/Components/CDirectionalLight.h>
#include <OvCore/ECS/Components/CMaterialRenderer.h>
#include <OvCore/ECS/Components/CModelRenderer.h>
#include <OvCore/ECS/Components/CPhysicalBox.h>
#include <OvCore/ECS/Components/CPhysicalCapsule.h>
#include <OvCore/ECS/Components/CPhysicalSphere.h>
#include <OvCore/ECS/Components/CPointLight.h>
#include <OvCore/ECS/Components/CPostProcessStack.h>
#include <OvCore/ECS/Components/CReflectionProbe.h>
#include <OvCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <OvCore/ECS/Components/CSpotLight.h>

#include <iostream>

OvTools::Eventing::Event<OvCore::ECS::Actor&> OvCore::ECS::Actor::DestroyedEvent;
OvTools::Eventing::Event<OvCore::ECS::Actor&> OvCore::ECS::Actor::CreatedEvent;
OvTools::Eventing::Event<OvCore::ECS::Actor&, OvCore::ECS::Actor&> OvCore::ECS::Actor::AttachEvent;
OvTools::Eventing::Event<OvCore::ECS::Actor&> OvCore::ECS::Actor::DettachEvent;

OvCore::ECS::Actor::Actor(int64_t p_actorID, const std::string & p_name, const std::string & p_tag, bool& p_playing) :
	m_name(p_name),
	m_tag(p_tag),
	m_playing(p_playing),
	m_actorID(p_actorID),
	m_guid(OvTools::Utils::GenerateGUID()),
	transform(AddComponent<Components::CTransform>())
{
	CreatedEvent.Invoke(*this);
}

OvCore::ECS::Actor::~Actor()
{
	if (!m_sleeping)
	{
		if (IsActive())
			OnDisable();

		if (m_awaked && m_started)
			OnDestroy();
	}

	DestroyedEvent.Invoke(*this);

	std::vector<Actor*> toDetach = m_children;

	for (auto child : toDetach)
		child->DetachFromParent();

	toDetach.clear();

	DetachFromParent();

	std::for_each(m_components.begin(), m_components.end(), [&](std::shared_ptr<Components::AComponent> p_component) { ComponentRemovedEvent.Invoke(*p_component); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& p_behaviour) { BehaviourRemovedEvent.Invoke(std::ref(p_behaviour.second)); });
	std::for_each(m_children.begin(), m_children.end(),		[](Actor* p_element) { delete p_element; });
}

const std::string & OvCore::ECS::Actor::GetName() const
{
	return m_name;
}

const std::string & OvCore::ECS::Actor::GetTag() const
{
	return m_tag;
}

void OvCore::ECS::Actor::SetName(const std::string & p_name)
{
	m_name = p_name;
}

void OvCore::ECS::Actor::SetTag(const std::string & p_tag)
{
	m_tag = p_tag;
}

void OvCore::ECS::Actor::SetActive(bool p_active)
{
	if (p_active != m_active)
	{
		RecursiveWasActiveUpdate();
		m_active = p_active;
		RecursiveActiveUpdate();
	}
}

bool OvCore::ECS::Actor::IsSelfActive() const
{
	return m_active;
}

bool OvCore::ECS::Actor::IsActive() const
{
	return m_active && (m_parent ? m_parent->IsActive() : true);
}

void OvCore::ECS::Actor::SetID(int64_t p_id)
{
	m_actorID = p_id;
}

void OvCore::ECS::Actor::SetGUID(uint64_t p_guid)
{
	m_guid = p_guid;
}

int64_t OvCore::ECS::Actor::GetID() const
{
	return m_actorID;
}

uint64_t OvCore::ECS::Actor::GetGUID() const
{
	return m_guid;
}

void OvCore::ECS::Actor::SetPrefabSource(const std::string& p_prefabSource)
{
	if (p_prefabSource == "?")
	{
		m_prefabSource.clear();
	}
	else
	{
		m_prefabSource = p_prefabSource;
	}
}

const std::string& OvCore::ECS::Actor::GetPrefabSource() const
{
	return m_prefabSource;
}

bool OvCore::ECS::Actor::HasPrefabSource() const
{
	return !m_prefabSource.empty();
}

void OvCore::ECS::Actor::SetPrefabNodeGUID(uint64_t p_prefabNodeGUID)
{
	m_prefabNodeGUID = p_prefabNodeGUID;
}

uint64_t OvCore::ECS::Actor::GetPrefabNodeGUID() const
{
	return m_prefabNodeGUID;
}

bool OvCore::ECS::Actor::HasPrefabNodeGUID() const
{
	return m_prefabNodeGUID != 0;
}

bool OvCore::ECS::Actor::IsPrefabInstance() const
{
	return HasPrefabSource();
}

const std::vector<OvCore::ECS::PrefabOverride>& OvCore::ECS::Actor::GetPrefabOverrides() const
{
	return m_prefabOverrides;
}

void OvCore::ECS::Actor::SetPrefabOverrides(std::vector<PrefabOverride> p_overrides)
{
	m_prefabOverrides = std::move(p_overrides);
	m_prefabOverridesTracked = true;
}

void OvCore::ECS::Actor::AddPrefabOverride(PrefabOverride p_override)
{
	for (auto& existing : m_prefabOverrides)
	{
		if (TargetsSameProperty(existing, p_override))
		{
			existing.value = std::move(p_override.value);
			existing.type = p_override.type;
			return;
		}
	}

	m_prefabOverrides.push_back(std::move(p_override));
}

void OvCore::ECS::Actor::ClearPrefabOverrides()
{
	m_prefabOverrides.clear();
	m_prefabOverridesTracked = true;
}

bool OvCore::ECS::Actor::HasPrefabOverrides() const
{
	return !m_prefabOverrides.empty();
}

bool OvCore::ECS::Actor::ArePrefabOverridesTracked() const
{
	return m_prefabOverridesTracked;
}

void OvCore::ECS::Actor::UnpackPrefab(bool p_recursive)
{
	SetPrefabSource({});
	SetPrefabNodeGUID(0);
	ClearPrefabOverrides();

	if (p_recursive)
	{
		for (auto* child : m_children)
		{
			child->UnpackPrefab(true);
		}
	}
}

void OvCore::ECS::Actor::SetParent(Actor& p_parent)
{
	if (&p_parent == this || IsDescendantOf(&p_parent))
	{
		OVLOG_ERROR(
			"Actor \"" + m_name + "\" cannot be parented to \"" + p_parent.GetName() +
			"\": this would create a cycle in the actor hierarchy."
		);

		return;
	}

	DetachFromParent();

	/* Define the given parent as the new parent */
	m_parent = &p_parent;
	m_parentID = p_parent.m_actorID;
	transform.SetParent(p_parent.transform);

	/* Store the actor in the parent children list */
	p_parent.m_children.push_back(this);

	AttachEvent.Invoke(*this, p_parent);
}

void OvCore::ECS::Actor::DetachFromParent()
{
	DettachEvent.Invoke(*this);

	/* Remove the actor from the parent children list */
	if (m_parent)
	{
		m_parent->m_children.erase(std::remove_if(m_parent->m_children.begin(), m_parent->m_children.end(), [this](Actor* p_element)
		{
			return p_element == this;
		}));
	}

	m_parent = nullptr;
	m_parentID = 0;

	transform.RemoveParent();
}

bool OvCore::ECS::Actor::IsDescendantOf(const Actor* p_actor) const
{
	const Actor* currentParentActor = m_parent;

	while (currentParentActor != nullptr)
	{
		if (currentParentActor == p_actor)
		{
			return true;
		}
		currentParentActor = currentParentActor->GetParent();
	}

	return false;
}

bool OvCore::ECS::Actor::HasParent() const
{
	return m_parent;
}

OvCore::ECS::Actor * OvCore::ECS::Actor::GetParent() const
{
	return m_parent;
}

int64_t OvCore::ECS::Actor::GetParentID() const
{
	return m_parentID;
}

std::vector<OvCore::ECS::Actor*>& OvCore::ECS::Actor::GetChildren()
{
	return m_children;
}

OvCore::ECS::Actor* OvCore::ECS::Actor::FindChild(const std::string& p_name, bool p_recursive) const
{
	for (auto child : m_children)
	{
		if (child->GetName() == p_name)
		{
			return child;
		}
	}

	if (p_recursive)
	{
		for (auto child : m_children)
		{
			if (auto found = child->FindChild(p_name, true); found)
			{
				return found;
			}
		}
	}

	return nullptr;
}

void OvCore::ECS::Actor::MarkAsDestroy()
{
	m_destroyed = true;

	for (auto child : m_children)
		child->MarkAsDestroy();
}

bool OvCore::ECS::Actor::IsAlive() const
{
	return !m_destroyed;
}

void OvCore::ECS::Actor::SetSleeping(bool p_sleeping)
{
	m_sleeping = p_sleeping;
}

void OvCore::ECS::Actor::OnAwake()
{
	m_awaked = true;
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { if (element->IsEnabled()) element->OnAwake(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto & element) { element.second.OnAwake(); });
}

void OvCore::ECS::Actor::OnStart()
{
	m_started = true;
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { if (element->IsEnabled()) element->OnStart(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto & element) { element.second.OnStart(); });
}

void OvCore::ECS::Actor::OnEnable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { if (element->IsEnabled()) element->OnEnable(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto & element) { element.second.OnEnable(); });
}

void OvCore::ECS::Actor::OnDisable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { if (element->IsEnabled()) element->OnDisable(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto & element) { element.second.OnDisable(); });
}

void OvCore::ECS::Actor::OnDestroy()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { if (element->IsEnabled()) element->OnDestroy(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto & element) { element.second.OnDestroy(); });
}

void OvCore::ECS::Actor::OnUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnUpdate(p_deltaTime); });
	}
}

void OvCore::ECS::Actor::OnFixedUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnFixedUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnFixedUpdate(p_deltaTime); });
	}
}

void OvCore::ECS::Actor::OnLateUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnLateUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnLateUpdate(p_deltaTime); });
	}
}

void OvCore::ECS::Actor::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnCollisionEnter(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnCollisionEnter(p_otherObject); });
}

void OvCore::ECS::Actor::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnCollisionStay(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnCollisionStay(p_otherObject); });
}

void OvCore::ECS::Actor::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnCollisionExit(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnCollisionExit(p_otherObject); });
}

void OvCore::ECS::Actor::OnContactEnter(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnContactEnter(p_otherObject, p_contact); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnContactEnter(p_otherObject, p_contact); });
}

void OvCore::ECS::Actor::OnContactStay(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnContactStay(p_otherObject, p_contact); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnContactStay(p_otherObject, p_contact); });
}

void OvCore::ECS::Actor::OnContactExit(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnContactExit(p_otherObject, p_contact); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnContactExit(p_otherObject, p_contact); });
}

void OvCore::ECS::Actor::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnTriggerEnter(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnTriggerEnter(p_otherObject); });
}

void OvCore::ECS::Actor::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnTriggerStay(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnTriggerStay(p_otherObject); });
}

void OvCore::ECS::Actor::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { if (element->IsEnabled()) element->OnTriggerExit(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto & element) { element.second.OnTriggerExit(p_otherObject); });
}

bool OvCore::ECS::Actor::RemoveComponent(OvCore::ECS::Components::AComponent& p_component)
{
	for (auto it = m_components.begin(); it != m_components.end(); ++it)
	{
		if (it->get() == &p_component)
		{
			ComponentRemovedEvent.Invoke(p_component);
			m_components.erase(it);
			return true;
		}
	}

	return false;
}

std::vector<std::shared_ptr<OvCore::ECS::Components::AComponent>>& OvCore::ECS::Actor::GetComponents()
{
	return m_components;
}

OvCore::ECS::Components::AComponent* OvCore::ECS::Actor::GetComponentByTypeName(const std::string& p_typeName) const
{
	for (const auto& component : m_components)
	{
		if (component && component->GetTypeName() == p_typeName)
		{
			return component.get();
		}
	}

	return nullptr;
}

void OvCore::ECS::Actor::SetComponentEnabled(Components::AComponent& p_component, bool p_enabled)
{
	for (auto& component : m_components)
	{
		if (component.get() != &p_component)
		{
			continue;
		}

		if (component->m_enabled == p_enabled)
		{
			return;
		}

		component->m_enabled = p_enabled;

		if (m_playing && !m_sleeping && IsActive())
		{
			if (p_enabled)
			{
				component->OnEnable();

				if (m_started)
				{
					component->OnStart();
				}
			}
			else
			{
				component->OnDisable();
			}
		}

		return;
	}

	OVLOG_WARNING("Actor \"" + m_name + "\": cannot toggle a component that does not belong to this actor.");
}

bool OvCore::ECS::Actor::IsComponentEnabled(const Components::AComponent& p_component) const
{
	return p_component.m_enabled;
}

size_t OvCore::ECS::Actor::GetComponentCount() const
{
	return m_components.size();
}

void OvCore::ECS::Actor::ForEachComponent(const std::function<void(Components::AComponent&)>& p_callback) const
{
	for (const auto& component : m_components)
	{
		if (component && p_callback)
		{
			p_callback(*component);
		}
	}
}

void OvCore::ECS::Actor::ForEachChildRecursive(const std::function<void(Actor&)>& p_callback)
{
	for (auto* child : m_children)
	{
		if (!child)
		{
			continue;
		}

		if (p_callback)
		{
			p_callback(*child);
		}

		child->ForEachChildRecursive(p_callback);
	}
}

OvCore::ECS::Actor* OvCore::ECS::Actor::Clone(int64_t p_newActorID) const
{
	tinyxml2::XMLDocument document;

	auto* root = document.NewElement("root");
	document.InsertFirstChild(root);

	const_cast<Actor*>(this)->OnSerialize(document, root);

	const auto* actorNode = root->FirstChildElement("actor");

	if (!actorNode)
	{
		OVLOG_ERROR("Failed to clone actor \"" + m_name + "\": serialization failed.");
		return nullptr;
	}

	auto* clone = new Actor(p_newActorID, m_name, m_tag, m_playing);
	clone->OnDeserialize(document, const_cast<tinyxml2::XMLElement*>(actorNode));

	clone->DetachFromParent();
	clone->SetID(p_newActorID);
	clone->SetGUID(OvTools::Utils::GenerateGUID());
	clone->SetName(m_name);

	return clone;
}

OvCore::ECS::Components::Behaviour & OvCore::ECS::Actor::AddBehaviour(const std::string & p_name)
{
	const bool inserted = m_behaviours.try_emplace(p_name, *this, p_name).second;
	Components::Behaviour& newInstance = m_behaviours.at(p_name);

	if (inserted)
	{
		m_behavioursOrder.push_back(p_name);
		BehaviourAddedEvent.Invoke(newInstance);

		if (m_playing && !m_sleeping && IsActive())
		{
			newInstance.OnAwake();
			newInstance.OnEnable();
			newInstance.OnStart();
		}
	}

	return newInstance;
}

bool OvCore::ECS::Actor::RemoveBehaviour(Components::Behaviour& p_behaviour)
{
	bool found = false;

	for (auto& [name, behaviour] : m_behaviours)
	{
		if (&behaviour == &p_behaviour)
		{
			found = true;
			break;
		}
	}

	if (found)
		return RemoveBehaviour(p_behaviour.name);
	else
		return false;
}

bool OvCore::ECS::Actor::RemoveBehaviour(const std::string & p_name)
{
	Components::Behaviour* found = GetBehaviour(p_name);
	if (found)
	{
		const std::string nameCopy = p_name;
		BehaviourRemovedEvent.Invoke(*found);
		m_behaviours.erase(p_name);
		auto it = std::find(m_behavioursOrder.begin(), m_behavioursOrder.end(), nameCopy);
		if (it != m_behavioursOrder.end())
			m_behavioursOrder.erase(it);
		return true;
	}
	else
	{
		return false;
	}
}

bool OvCore::ECS::Actor::RenameBehaviour(const std::string& p_previousName, const std::string& p_newName)
{
	auto orderIt = std::find(m_behavioursOrder.begin(), m_behavioursOrder.end(), p_previousName);
	if (orderIt == m_behavioursOrder.end())
		return false;

	Components::Behaviour* found = GetBehaviour(p_previousName);
	if (!found)
		return false;

	BehaviourRemovedEvent.Invoke(*found);
	m_behaviours.erase(p_previousName);

	*orderIt = p_newName;

	m_behaviours.try_emplace(p_newName, *this, p_newName);
	Components::Behaviour& newInstance = m_behaviours.at(p_newName);
	BehaviourAddedEvent.Invoke(newInstance);
	if (m_playing && !m_sleeping && IsActive())
	{
		newInstance.OnAwake();
		newInstance.OnEnable();
		newInstance.OnStart();
	}
	return true;
}

OvCore::ECS::Components::Behaviour* OvCore::ECS::Actor::GetBehaviour(const std::string& p_name)
{
	if (auto result = m_behaviours.find(p_name); result != m_behaviours.end())
		return &result->second;
	else
		return nullptr;
}

std::unordered_map<std::string, OvCore::ECS::Components::Behaviour>& OvCore::ECS::Actor::GetBehaviours()
{
	return m_behaviours;
}

std::vector<std::string>& OvCore::ECS::Actor::GetBehavioursOrder()
{
	return m_behavioursOrder;
}

void OvCore::ECS::Actor::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_actorsRoot)
{
	tinyxml2::XMLNode* actorNode = p_doc.NewElement("actor");
	p_actorsRoot->InsertEndChild(actorNode);

	OvCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "name", m_name);
	OvCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "tag", m_tag);
	OvCore::Helpers::Serializer::SerializeBoolean(p_doc, actorNode, "active", m_active);
	OvCore::Helpers::Serializer::SerializeInt64(p_doc, actorNode, "id", m_actorID);
	OvCore::Helpers::Serializer::SerializeUInt64(p_doc, actorNode, "guid", m_guid);
	OvCore::Helpers::Serializer::SerializeString(p_doc, actorNode, "prefab_source", m_prefabSource);
	OvCore::Helpers::Serializer::SerializeUInt64(p_doc, actorNode, "prefab_node_guid", m_prefabNodeGUID);
	OvCore::Helpers::Serializer::SerializeInt64(p_doc, actorNode, "parent", m_parentID);

	SerializePrefabOverrides(m_prefabOverrides, p_doc, *actorNode, IsPrefabInstance());

	tinyxml2::XMLNode* componentsNode = p_doc.NewElement("components");
	actorNode->InsertEndChild(componentsNode);

	for (auto& component : m_components)
	{
		/* Current component root */
		tinyxml2::XMLNode* componentNode = p_doc.NewElement("component");
		componentsNode->InsertEndChild(componentNode);

		/* Component type */
		OvCore::Helpers::Serializer::SerializeString(p_doc, componentNode, "type", component->GetTypeName());

		/* Data node (Will be passed to the component) */
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		componentNode->InsertEndChild(data);

		/* Data serialization of the component */
		component->OnSerialize(p_doc, data);
	}

	tinyxml2::XMLNode* behavioursNode = p_doc.NewElement("behaviours");
	actorNode->InsertEndChild(behavioursNode);

	for (auto& name : m_behavioursOrder)
	{
		auto it = m_behaviours.find(name);
		if (it == m_behaviours.end()) continue;
		auto& behaviour = it->second;

		/* Current behaviour root */
		tinyxml2::XMLNode* behaviourNode = p_doc.NewElement("behaviour");
		behavioursNode->InsertEndChild(behaviourNode);

		/* Behaviour type */
		OvCore::Helpers::Serializer::SerializeString(p_doc, behaviourNode, "type", name);

		/* Data node (Will be passed to the behaviour) */
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		behaviourNode->InsertEndChild(data);

		/* Data serialization of the behaviour */
		behaviour.OnSerialize(p_doc, data);
	}
}

void OvCore::ECS::Actor::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_actorsRoot)
{
	OvCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "name", m_name);
	OvCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "tag", m_tag);
	OvCore::Helpers::Serializer::DeserializeBoolean(p_doc, p_actorsRoot, "active", m_active);
	OvCore::Helpers::Serializer::DeserializeInt64(p_doc, p_actorsRoot, "id", m_actorID);
	OvCore::Helpers::Serializer::DeserializeUInt64(p_doc, p_actorsRoot, "guid", m_guid);
	std::string prefabSource;
	OvCore::Helpers::Serializer::DeserializeString(p_doc, p_actorsRoot, "prefab_source", prefabSource);
	SetPrefabSource(prefabSource);
	uint64_t prefabNodeGUID = 0;
	OvCore::Helpers::Serializer::DeserializeUInt64(p_doc, p_actorsRoot, "prefab_node_guid", prefabNodeGUID);
	SetPrefabNodeGUID(prefabNodeGUID);
	OvCore::Helpers::Serializer::DeserializeInt64(p_doc, p_actorsRoot, "parent", m_parentID);

	{
		bool overridesWerePresent = false;
		m_prefabOverrides = DeserializePrefabOverrides(*p_actorsRoot, &overridesWerePresent);

		if (overridesWerePresent)
		{
			m_prefabOverridesTracked = true;
		}
	}

	/* Components are created through the component registry, which makes the format extensible:
	   a component type that is not registered is reported and ignored instead of corrupting the actor. */
	{
		tinyxml2::XMLNode* componentsRoot = p_actorsRoot->FirstChildElement("components");

		if (componentsRoot)
		{
			for (auto* currentComponent = componentsRoot->FirstChildElement("component");
				currentComponent;
				currentComponent = currentComponent->NextSiblingElement("component"))
			{
				const auto* typeElement = currentComponent->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					OVLOG_WARNING("Actor \"" + m_name + "\": a component without a type was ignored.");
					continue;
				}

				const std::string componentType = typeElement->GetText();
				Components::AComponent* component = GetComponentByTypeName(componentType);

				if (!component)
				{
					component = ComponentRegistry::Create(componentType, *this);
				}

				if (!component)
				{
					OVLOG_WARNING("Actor \"" + m_name + "\": unknown component type \"" + componentType + "\" was ignored.");
					continue;
				}

				if (const auto* data = currentComponent->FirstChildElement("data"))
				{
					component->OnDeserialize(p_doc, const_cast<tinyxml2::XMLElement*>(data));
				}
			}
		}
	}

	{
		tinyxml2::XMLNode* behavioursRoot = p_actorsRoot->FirstChildElement("behaviours");

		if (behavioursRoot)
		{
			for (auto* currentBehaviour = behavioursRoot->FirstChildElement("behaviour");
				currentBehaviour;
				currentBehaviour = currentBehaviour->NextSiblingElement("behaviour"))
			{
				const auto* typeElement = currentBehaviour->FirstChildElement("type");

				if (!typeElement || !typeElement->GetText())
				{
					OVLOG_WARNING("Actor \"" + m_name + "\": a behaviour without a type was ignored.");
					continue;
				}

				auto& behaviour = AddBehaviour(typeElement->GetText());

				if (const auto* data = currentBehaviour->FirstChildElement("data"))
				{
					behaviour.OnDeserialize(p_doc, const_cast<tinyxml2::XMLElement*>(data));
				}
			}
		}
	}
}

void OvCore::ECS::Actor::RecursiveActiveUpdate()
{
	bool isActive = IsActive();

	if (!m_sleeping)
	{
		if (!m_wasActive && isActive)
		{
			if (!m_awaked)
				OnAwake();

			OnEnable();

			if (!m_started)
				OnStart();
		}

		if (m_wasActive && !isActive)
			OnDisable();
	}

	for (auto child : m_children)
		child->RecursiveActiveUpdate();
}

void OvCore::ECS::Actor::RecursiveWasActiveUpdate()
{
	m_wasActive = IsActive();
	for (auto child : m_children)
		child->RecursiveWasActiveUpdate();
}
