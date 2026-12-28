---@meta

--- Some global physics functions
---@class Physics
Physics = {}

--- Casts a ray against all Physical Object in the Scene and returns information on what was hit
---@param origin Vector3
---@param direction Vector3
---@param distance number
---@return RaycastHit
--- Casts a ray against all Physical Object in the Scene and returns information on what was hit
---@param origin Vector3
---@param direction Vector3
---@param distance number
---@param mask integer
---@return RaycastHit
function Physics.Raycast(origin, direction, distance, mask) end

--- Casts a sphere against all Physical Object in the Scene and returns the actors overlapped by it
---@param center Vector3
---@param radius number
---@param distance number
---@param mask integer
---@return table
function Physics.SphereCast(center, radius, distance, mask) end

--- Returns the actors overlapped by a sphere at the given position
---@param center Vector3
---@param radius number
---@param mask integer
---@return table
function Physics.OverlapSphere(center, radius, mask) end
