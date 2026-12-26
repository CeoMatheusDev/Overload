---@meta

--- Joint between the physical object of this actor and the physical object of another actor
---@class Joint : Component
Joint = {}

--- Types of joints
---@alias JointTypeEnum
---| "FIXED" # The two bodies keep their relative pose
---| "DISTANCE" # The distance between the two bodies is limited
---| "REVOLUTE" # The second body rotates around the axis of the joint
---| "PRISMATIC" # The second body slides along the axis of the joint
---| "SPHERICAL" # The second body can rotate freely around the anchor

--- Returns the type of the joint
---@return JointTypeEnum
function Joint:GetType() end

--- Sets the type of the joint
---@param jointType JointTypeEnum
function Joint:SetType(jointType) end

--- Returns the GUID of the actor linked to this one
---@return integer
function Joint:GetConnectedActorGUID() end

--- Returns the actor linked to this one (nil if it does not exist anymore)
---@return Actor
function Joint:GetConnectedActor() end

--- Returns true if both ends of the joint have a physical object
---@return boolean
function Joint:IsConnected() end

--- Returns the anchor of the joint in the local space of this actor
---@return Vector3
function Joint:GetLocalAnchor() end

--- Sets the anchor of the joint in the local space of this actor
---@param anchor Vector3
function Joint:SetLocalAnchor(anchor) end

--- Returns the anchor of the joint in the local space of the connected actor
---@return Vector3
function Joint:GetConnectedLocalAnchor() end

--- Sets the anchor of the joint in the local space of the connected actor
---@param anchor Vector3
function Joint:SetConnectedLocalAnchor(anchor) end

--- Returns the axis of the joint (Revolute and prismatic joints)
---@return Vector3
function Joint:GetAxis() end

--- Sets the axis of the joint (Revolute and prismatic joints)
---@param axis Vector3
function Joint:SetAxis(axis) end

--- Returns the lower limit of the joint
---@return number
function Joint:GetMinLimit() end

--- Sets the lower limit of the joint
---@param limit number
function Joint:SetMinLimit(limit) end

--- Returns the upper limit of the joint
---@return number
function Joint:GetMaxLimit() end

--- Sets the upper limit of the joint
---@param limit number
function Joint:SetMaxLimit(limit) end

--- Returns true if the limits of the joint are applied
---@return boolean
function Joint:IsLimitEnabled() end

--- Sets whether the limits of the joint are applied
---@param enabled boolean
function Joint:SetLimitEnabled(enabled) end

--- Returns true if the two jointed bodies can collide with each other
---@return boolean
function Joint:AreCollisionsEnabled() end

--- Sets whether the two jointed bodies can collide with each other
---@param enabled boolean
function Joint:SetCollisionsEnabled(enabled) end

--- Returns the world position of the anchor on this actor
---@return Vector3
function Joint:GetWorldAnchor() end

--- Returns the world position of the anchor on the connected actor
---@return Vector3
function Joint:GetConnectedWorldAnchor() end
