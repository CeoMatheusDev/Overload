---@meta

--- Base class for the physical objects whose shape is cooked from the meshes of the actor's model
---@class PhysicalMeshCollider : PhysicalObject
PhysicalMeshCollider = {}

--- Returns the index of the mesh used by the collider (-1 means every mesh of the model)
---@return integer
function PhysicalMeshCollider:GetMeshIndex() end

--- Defines the index of the mesh used by the collider (-1 means every mesh of the model)
---@param meshIndex integer
function PhysicalMeshCollider:SetMeshIndex(meshIndex) end

--- Returns true if the collider has a usable cooked geometry
---@return boolean
function PhysicalMeshCollider:HasCollisionMesh() end

--- Returns the number of triangles of the collision geometry
---@return integer
function PhysicalMeshCollider:GetTriangleCount() end

--- Cooks the collision geometry again if the model or the mesh index changed
---@return boolean
function PhysicalMeshCollider:UpdateCollisionMesh() end
