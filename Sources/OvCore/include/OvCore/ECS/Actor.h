/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <OvTools/Eventing/Event.h>
#include <OvTools/Utils/GUID.h>

#include "OvCore/ECS/Components/AComponent.h"
#include "OvCore/ECS/Components/CTransform.h"
#include "OvCore/ECS/Components/Behaviour.h"
#include "OvCore/ECS/PrefabOverride.h"
#include "OvCore/API/ISerializable.h"

namespace OvCore::ECS
{
	/**
	* The Actor is the main class of the ECS, it corresponds to the entity and is
	* composed of componenents and behaviours (scripts)
	*/
	class Actor : public API::ISerializable
	{
	public:
		/**
		* Constructor of the actor. It will automatically add a transform component
		* @param p_actorID
		* @param p_name
		* @param p_tag
		* @param p_playing
		*/
		Actor(int64_t p_actorID, const std::string& p_name, const std::string& p_tag, bool& p_playing);

		/**
		* Destructor of the actor instance. Force invoke ComponentRemovedEvent and BehaviourRemovedEvent
		* for every components and behaviours
		*/
		virtual ~Actor() override;

		/**
		* Return the current name of the actor
		*/
		const std::string& GetName() const;

		/**
		* Return the current tag of the actor
		*/
		const std::string& GetTag() const;

		/**
		* Defines a new name for the actor
		* @param p_name
		*/
		void SetName(const std::string& p_name);

		/**
		* Defines a new tag for the actor
		* @param p_tag
		*/
		void SetTag(const std::string& p_tag);

		/**
		* Enable or disable the actor
		* @param p_active
		*/
		void SetActive(bool p_active);

		/**
		* Returns true if the actor is active, ignoring his parent (if any) active state
		*/
		bool IsSelfActive() const;

		/**
		* Returns true if the actor is and his recursive parents (if any) are active
		*/
		bool IsActive() const;

		/**
		* Defines a new ID for the actor
		* @param p_id
		*/
		void SetID(int64_t p_id);

		/**
		* Defines a new GUID for the actor
		* @note DO NOTE USE unless you know what you're doing!
		* @param p_guid
		*/
		void SetGUID(uint64_t p_guid);

		/**
		* Returns the ID of the actor
		*/
		int64_t GetID() const;

		/**
		* Returns the globally unique identifier of this actor.
		* Assigned once at creation and preserved through serialization.
		*/
		uint64_t GetGUID() const;

		/**
		* Defines the prefab source path for this actor.
		* An empty path means this actor is not linked to a prefab source.
		* @param p_prefabSource
		*/
		void SetPrefabSource(const std::string& p_prefabSource);

		/**
		* Returns the prefab source path for this actor.
		*/
		const std::string& GetPrefabSource() const;

		/**
		* Returns true if this actor is linked to a prefab source.
		*/
		bool HasPrefabSource() const;

		/**
		* Defines the prefab node GUID for this actor.
		* This GUID identifies which prefab node this actor instance comes from.
		* @param p_prefabNodeGUID
		*/
		void SetPrefabNodeGUID(uint64_t p_prefabNodeGUID);

		/**
		* Returns the prefab node GUID for this actor.
		* A value of 0 means no prefab node GUID is assigned.
		*/
		uint64_t GetPrefabNodeGUID() const;

		/**
		* Returns true if this actor has a prefab node GUID assigned.
		*/
		bool HasPrefabNodeGUID() const;

		/**
		* Returns true if this actor is an instance of a prefab
		*/
		bool IsPrefabInstance() const;

		/**
		* Returns the overrides applied on top of the prefab this actor comes from.
		* Overrides are serialized with the actor so the scene remains self-contained.
		*/
		const std::vector<PrefabOverride>& GetPrefabOverrides() const;

		/**
		* Replaces the overrides of this actor
		* @param p_overrides
		*/
		void SetPrefabOverrides(std::vector<PrefabOverride> p_overrides);

		/**
		* Adds (or updates) an override on this actor
		* @param p_override
		*/
		void AddPrefabOverride(PrefabOverride p_override);

		/**
		* Removes every override of this actor
		*/
		void ClearPrefabOverrides();

		/**
		* Returns true if this actor has at least one override
		*/
		bool HasPrefabOverrides() const;

		/**
		* Returns true if this actor comes from a scene that tracks prefab overrides.
		* Older scenes did not store overrides: their instances are left untouched to avoid data loss.
		*/
		bool ArePrefabOverridesTracked() const;

		/**
		* Breaks the link between this actor and its prefab (The actor becomes a plain actor)
		* @param p_recursive (Also unpack the children)
		*/
		void UnpackPrefab(bool p_recursive = true);

		/**
		* Set an actor as the parent of this actor
		* @param p_parent
		*/
		void SetParent(Actor& p_parent);

		/**
		* Detach from the parent
		*/
		void DetachFromParent();

		/**
		* Returns true if this actor transform is descendant of the actor
		* @param p_actor
		*/
		bool IsDescendantOf(const Actor* p_actor) const;

		/**
		* Returns true if the actor has a parent
		*/
		bool HasParent() const;

		/**
		* Returns the parents of this actor (Or nullptr if no parent)
		*/
		Actor* GetParent() const;

		/**
		* Returns the ID of the parent of this actor
		*/
		int64_t GetParentID() const;

		/**
		* Returns the children of this actor
		*/
		std::vector<Actor*>& GetChildren();

		/**
		* Finds a child actor by name
		* @param p_name
		* @param p_recursive
		*/
		Actor* FindChild(const std::string& p_name, bool p_recursive) const;

		/**
		* Mark the Actor as "Destroyed". A "Destroyed" actor will be removed from the scene by the scene itself
		*/
		void MarkAsDestroy();

		/**
		* Returns true if the actor is not marked as destroyed
		*/
		bool IsAlive() const;

		/**
		* Defines if the actor is sleeping or not.
		* A sleeping actor will not trigger methods suchs as OnEnable, OnDisable and OnDestroyed
		* @param p_sleeping
		*/
		void SetSleeping(bool p_sleeping);

		/**
		* Called when the scene start or when the actor gets enabled for the first time during play mode
		* This method will always be called in an ordered triple:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		*/
		void OnAwake();

		/**
		* Called when the scene start or when the actor gets enabled for the first time during play mode
		* This method will always be called in an ordered triple:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		*/
		void OnStart();

		/**
		* Called when the actor gets enabled (SetActive set to true) or at scene start if the actor is hierarchically active.
		* This method can be called in an ordered triple at scene start:
		* - OnAwake()
		* - OnEnable()
		* - OnStart()
		* Or can be called solo if the actor hierarchical active state changed to true and the actor already gets awaked
		* Conditions:
		* - Play mode only
		*/
		void OnEnable();

		/**
		* Called when the actor hierarchical active state changed to false or gets destroyed while being hierarchically active
		* Conditions:
		* - Play mode only
		*/
		void OnDisable();

		/**
		* Called when the actor gets destroyed if it has been awaked
		* Conditions:
		* - Play mode only
		*/
		void OnDestroy();

		/**
		* Called every frame
		* @param p_deltaTime
		*/
		void OnUpdate(float p_deltaTime);

		/**
		* Called every physics frame
		* @param p_deltaTime
		*/
		void OnFixedUpdate(float p_deltaTime);

		/**
		* Called every frame after OnUpdate
		* @param p_deltaTime
		*/
		void OnLateUpdate(float p_deltaTime);

		/**
		* Called when the actor enter in collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionEnter(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor is in collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionStay(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor exit from collision with another physical object
		* @param p_otherObject
		*/
		void OnCollisionExit(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor enter in collision with another physical object
		* (Provides the contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactEnter(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor is in collision with another physical object
		* (Provides the contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactStay(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor exit from collision with another physical object
		* (Provides the last known contact point, normal and impulse)
		* @param p_otherObject
		* @param p_contact
		*/
		void OnContactExit(Components::CPhysicalObject& p_otherObject, const OvPhysics::Entities::ContactInfo& p_contact);

		/**
		* Called when the actor enter in trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerEnter(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor is in trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerStay(Components::CPhysicalObject& p_otherObject);

		/**
		* Called when the actor exit from trigger with another physical object
		* @param p_otherObject
		*/
		void OnTriggerExit(Components::CPhysicalObject& p_otherObject);

		/**
		* Add a component to the actor (Or return the component if already existing)
		* @param p_args (Parameter pack forwared to the component constructor)
		*/
		template<typename T, typename ... Args>
		T& AddComponent(Args&&... p_args);

		/**
		* Remove the given component
		*/
		template<typename T>
		bool RemoveComponent();

		/**
		* Remove the component by refering to the given instance
		* @param p_component
		*/
		bool RemoveComponent(OvCore::ECS::Components::AComponent& p_component);

		/**
		* Try to get a component by its serialized type name (Returns nullptr on failure)
		* @param p_typeName
		*/
		Components::AComponent* GetComponentByTypeName(const std::string& p_typeName) const;

		/**
		* Enables or disables the given component.
		* Disabled components are kept, serialized and displayed, but they do not receive lifecycle calls.
		* @param p_component
		* @param p_enabled
		*/
		void SetComponentEnabled(Components::AComponent& p_component, bool p_enabled);

		/**
		* Returns true if the given component belongs to this actor and is enabled
		* @param p_component
		*/
		bool IsComponentEnabled(const Components::AComponent& p_component) const;

		/**
		* Returns the number of components of this actor
		*/
		size_t GetComponentCount() const;

		/**
		* Calls the given callback for every component of this actor
		* @param p_callback
		*/
		void ForEachComponent(const std::function<void(Components::AComponent&)>& p_callback) const;

		/**
		* Calls the given callback for every child of this actor, recursively
		* @param p_callback
		*/
		void ForEachChildRecursive(const std::function<void(Actor&)>& p_callback);

		/**
		* Creates a deep copy of this actor (Components and behaviours included).
		* The copy has no parent nor children and receives a brand new GUID.
		* @param p_newActorID
		*/
		Actor* Clone(int64_t p_newActorID) const;

		/**
		* Try to get the given component (Returns nullptr on failure)
		*/
		template<typename T>
		T* GetComponent() const;

		/**
		* Returns a reference to the vector of components
		*/
		std::vector<std::shared_ptr<Components::AComponent>>& GetComponents();

		/**
		* Add a behaviour to the actor
		* @param p_name
		*/
		Components::Behaviour& AddBehaviour(const std::string& p_name);

		/**
		* Remove a behaviour by refering to the given instance
		* @param p_behaviour
		*/
		bool RemoveBehaviour(Components::Behaviour& p_behaviour);

		/**
		* Remove a behaviour by refering to his name
		* @param p_name
		*/
		bool RemoveBehaviour(const std::string& p_name);

		/**
		* Rename a behaviour, preserving its position in the ordering
		* @param p_previousName
		* @param p_newName
		*/
		bool RenameBehaviour(const std::string& p_previousName, const std::string& p_newName);

		/**
		* Try to get the given behaviour (Returns nullptr on failure)
		* @param p_name
		*/
		Components::Behaviour* GetBehaviour(const std::string& p_name);

		/**
		* Returns a reference to the vector of behaviours
		*/
		std::unordered_map<std::string, Components::Behaviour>& GetBehaviours();

		/**
		* Returns the ordered list of behaviour names (display/serialization order)
		*/
		std::vector<std::string>& GetBehavioursOrder();

		/**
		* Serialize all the components
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_actorsRoot) override;

		/**
		* Deserialize all the components
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_actorsRoot) override;

	private:
		/**
		 * @brief Deleted copy constructor
		 * @param p_actor
		 */
		Actor(const Actor& p_actor) = delete;

		void RecursiveActiveUpdate();
		void RecursiveWasActiveUpdate();

	public:
		/* Some events that are triggered when an action occur on the actor instance */
		OvTools::Eventing::Event<Components::AComponent&>	ComponentAddedEvent;
		OvTools::Eventing::Event<Components::AComponent&>	ComponentRemovedEvent;
		OvTools::Eventing::Event<Components::Behaviour&>	BehaviourAddedEvent;
		OvTools::Eventing::Event<Components::Behaviour&>	BehaviourRemovedEvent;

		/* Some events that are triggered when an action occur on any actor */
		static OvTools::Eventing::Event<Actor&>				DestroyedEvent;
		static OvTools::Eventing::Event<Actor&>				CreatedEvent;
		static OvTools::Eventing::Event<Actor&, Actor&>		AttachEvent;
		static OvTools::Eventing::Event<Actor&>				DettachEvent;

	private:
		/* Settings */
		std::string		m_name;
		std::string		m_tag;
		bool			m_active = true;
		bool&			m_playing;

		/* Internal settings */
		int64_t		m_actorID;
		uint64_t	m_guid;
		std::string	m_prefabSource;
		uint64_t	m_prefabNodeGUID = 0;
		std::vector<PrefabOverride> m_prefabOverrides;
		bool m_prefabOverridesTracked = false;
		bool		m_destroyed = false;
		bool	m_sleeping = true;
		bool	m_awaked = false;
		bool	m_started = false;
		bool	m_wasActive = false;

		/* Parenting system stuff */
		int64_t					m_parentID = 0;
		Actor*					m_parent = nullptr;
		std::vector<Actor*>		m_children;

		/* Actors components */
		std::vector<std::shared_ptr<Components::AComponent>> m_components;
		std::unordered_map<std::string, Components::Behaviour> m_behaviours;
		std::vector<std::string> m_behavioursOrder;

	public:
		Components::CTransform& transform;
	};
}

#include "OvCore/ECS/Actor.inl"
