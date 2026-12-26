---@meta

--- Kinematic capsule character controller (PhysX CCT)
---@class CharacterController : Component
CharacterController = {}

--- Defines the horizontal movement of the character (Normalized, then scaled by the speed)
---@param direction Vector3
function CharacterController:SetMovement(direction) end

--- Returns the horizontal movement of the character
---@return Vector3
function CharacterController:GetMovement() end

--- Moves the character immediately (Displacement in world units)
---@param displacement Vector3
---@param deltaTime number
function CharacterController:Move(displacement, deltaTime) end

--- Makes the character jump (Does nothing if the character is not grounded)
function CharacterController:Jump() end

--- Teleports the character to the given world position
---@param position Vector3
function CharacterController:Teleport(position) end

--- Returns the world position of the character (Center of the capsule)
---@return Vector3
function CharacterController:GetPosition() end

--- Returns true if the character is standing on something
---@return boolean
function CharacterController:IsGrounded() end

--- Returns the radius of the capsule
---@return number
function CharacterController:GetRadius() end

--- Sets the radius of the capsule
---@param radius number
function CharacterController:SetRadius(radius) end

--- Returns the height of the capsule (Distance between the two sphere centers)
---@return number
function CharacterController:GetHeight() end

--- Sets the height of the capsule (Distance between the two sphere centers)
---@param height number
function CharacterController:SetHeight(height) end

--- Returns the maximum slope (In degrees) the character can climb
---@return number
function CharacterController:GetSlopeLimit() end

--- Sets the maximum slope (In degrees) the character can climb
---@param slopeLimit number
function CharacterController:SetSlopeLimit(slopeLimit) end

--- Returns the maximum height of an obstacle the character can step over
---@return number
function CharacterController:GetStepOffset() end

--- Sets the maximum height of an obstacle the character can step over
---@param stepOffset number
function CharacterController:SetStepOffset(stepOffset) end

--- Returns the gravity applied to the character
---@return number
function CharacterController:GetGravity() end

--- Sets the gravity applied to the character
---@param gravity number
function CharacterController:SetGravity(gravity) end

--- Returns the height of the jump of the character
---@return number
function CharacterController:GetJumpHeight() end

--- Sets the height of the jump of the character
---@param jumpHeight number
function CharacterController:SetJumpHeight(jumpHeight) end

--- Returns the maximum horizontal speed of the character
---@return number
function CharacterController:GetSpeed() end

--- Sets the maximum horizontal speed of the character
---@param speed number
function CharacterController:SetSpeed(speed) end

--- Returns the collision layer of the character
---@return integer
function CharacterController:GetLayer() end

--- Sets the collision layer of the character
---@param layer integer
function CharacterController:SetLayer(layer) end
