---@meta

--- Contains the details of a contact between two physical objects
---@class Contact
---@field Position Vector3 World position of the contact point
---@field Normal Vector3 World contact normal, pointing from the other object toward this one
---@field Impulse Vector3 World impulse applied on this object at the contact point
---@field Separation number Penetration depth (Negative value denotes a penetration)
Contact = {}
