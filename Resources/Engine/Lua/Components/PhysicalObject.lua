---@meta

--- Base class for any entity that is physical
---@class PhysicalObject : Component
PhysicalObject = {}

--- Returns the actor that owns this component
---@return Actor
function PhysicalObject:GetOwner() end

--- Returns the mass of the physical object
---@return number
function PhysicalObject:GetMass() end

--- Defines a new mass for the physical object
---@param mass number
function PhysicalObject:SetMass(mass) end

--- Returns the friction of the physical object
---@return number
function PhysicalObject:GetFriction() end

--- Defines a new friction for the physical object
---@param friction number
function PhysicalObject:SetFriction(friction) end

--- Returns the bounciness of the physical object
---@return number
function PhysicalObject:GetBounciness() end

--- Defines a new bounciness for the physical object
---@param bounciness number
function PhysicalObject:SetBounciness(bounciness) end

--- Defines a new linear velocity for the physical object
---@param velocity Vector3
function PhysicalObject:SetLinearVelocity(velocity) end

--- Defines a new angular velocity for the physical object
---@param velocity Vector3
function PhysicalObject:SetAngularVelocity(velocity) end

--- Returns the linear velocity of the physical object
---@return Vector3
function PhysicalObject:GetLinearVelocity() end

--- Returns the angular velocity of the physical object
---@return Vector3
function PhysicalObject:GetAngularVelocity() end

--- Defines a new linear factor for the physical object
---@param factor Vector3
function PhysicalObject:SetLinearFactor(factor) end

--- Defines a new angular factor for the physical object
---@param factor Vector3
function PhysicalObject:SetAngularFactor(factor) end

--- Returns the linear factor of the physical object
---@return Vector3
function PhysicalObject:GetLinearFactor() end

--- Returns the angular factor of the physical object
---@return Vector3
function PhysicalObject:GetAngularFactor() end

--- Returns true if the physical object is a trigger
---@return boolean
function PhysicalObject:IsTrigger() end

--- Defines if the physical object should be a trigger or not
---@param trigger boolean
function PhysicalObject:SetTrigger(trigger) end

--- Add a force to the physical object
---@param force Vector3
function PhysicalObject:AddForce(force) end

--- Add an impulse to the physical object
---@param impulse Vector3
function PhysicalObject:AddImpulse(impulse) end

--- Clear forces
function PhysicalObject:ClearForces() end

--- Defines a new collision detection mode for the physical object
---@param mode CollisionDetectionMode
function PhysicalObject:SetCollisionDetectionMode(mode) end

--- Returns the collision detection mode of the physical object
---@return CollisionDetectionMode
function PhysicalObject:GetCollisionMode() end

--- Defines if the physical object should be kinematic or not
---@param kinematic boolean
function PhysicalObject:SetKinematic(kinematic) end

--- Returns the collision layer of the physical object (0 to 31)
---@return integer
function PhysicalObject:GetLayer() end

--- Defines the collision layer of the physical object (0 to 31)
---@param layer integer
function PhysicalObject:SetLayer(layer) end

--- Adds a box shape to the physical object (Compound collider)
---@param size Vector3 Half extents of the box
---@param position Vector3|nil Local position of the shape
---@param rotation Quaternion|nil Local rotation of the shape
---@return integer The id of the new shape
function PhysicalObject:AddBoxShape(size, position, rotation) end

--- Adds a sphere shape to the physical object (Compound collider)
---@param radius number
---@param position Vector3|nil Local position of the shape
---@return integer The id of the new shape
function PhysicalObject:AddSphereShape(radius, position) end

--- Adds a capsule shape to the physical object (Compound collider)
---@param radius number
---@param height number Distance between the two sphere centers
---@param position Vector3|nil Local position of the shape
---@return integer The id of the new shape
function PhysicalObject:AddCapsuleShape(radius, height, position) end

--- Removes one of the additional shapes of the physical object
---@param shapeId integer
function PhysicalObject:RemoveShape(shapeId) end

--- Returns true if the physical object owns an additional shape with the given id
---@param shapeId integer
---@return boolean
function PhysicalObject:HasShape(shapeId) end

--- Returns the ids of the additional shapes of the physical object
---@return integer[]
function PhysicalObject:GetShapeIds() end

--- Defines the local position of an additional shape
---@param shapeId integer
---@param position Vector3
function PhysicalObject:SetShapePosition(shapeId, position) end

--- Defines the local rotation of an additional shape
---@param shapeId integer
---@param rotation Quaternion
function PhysicalObject:SetShapeRotation(shapeId, rotation) end

--- Defines the half extents of a box shape
---@param shapeId integer
---@param size Vector3
function PhysicalObject:SetShapeSize(shapeId, size) end

--- Defines the radius of a sphere or of a capsule shape
---@param shapeId integer
---@param radius number
function PhysicalObject:SetShapeRadius(shapeId, radius) end

--- Defines the height of a capsule shape
---@param shapeId integer
---@param height number
function PhysicalObject:SetShapeHeight(shapeId, height) end
