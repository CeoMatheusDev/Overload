/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>

namespace OvPhysics::Settings
{
	/**
	* Defines which collision layers interact with each other.
	* The matrix is symmetric: allowing (or preventing) the interaction between two layers
	* always applies to both of them.
	* By default, every layer collides with every layer, which is the behaviour of a physical
	* object that never had a layer defined.
	*/
	class CollisionMatrix
	{
	public:
		/* The amount of layers, matching the size of a PxFilterData word */
		static constexpr std::uint32_t kMaxLayers = 32;

		/**
		* Creates a collision matrix where every layer collides with every layer
		*/
		CollisionMatrix();

		/**
		* Returns true if the given layers interact with each other
		* @param p_layerA
		* @param p_layerB
		*/
		bool IsCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB) const;

		/**
		* Defines if the given layers should interact with each other
		* @param p_layerA
		* @param p_layerB
		* @param p_enabled
		*/
		void SetCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB, bool p_enabled);

		/**
		* Returns the mask of every layer the given layer collides with
		* @param p_layer
		*/
		std::uint32_t GetCollisionMask(std::uint32_t p_layer) const;

		/**
		* Returns true if both matrices are identical
		* @param p_other
		*/
		bool operator==(const CollisionMatrix& p_other) const;

		/**
		* Returns true if both matrices are different
		* @param p_other
		*/
		bool operator!=(const CollisionMatrix& p_other) const;

		/**
		* Serializes the matrix into a compact string (32 comma separated hexadecimal masks)
		*/
		std::string ToString() const;

		/**
		* Deserializes a matrix from the given string. An invalid string returns a matrix where
		* every layer collides with every layer.
		* @param p_value
		*/
		static CollisionMatrix FromString(const std::string& p_value);

	private:
		/**
		* Returns true if the given layer is a valid layer
		* @param p_layer
		*/
		static bool IsValidLayer(std::uint32_t p_layer);

	private:
		std::uint32_t m_masks[kMaxLayers];
	};
}
