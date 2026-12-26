/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <limits>

#include <OvPhysics/Settings/CollisionMatrix.h>

namespace
{
	constexpr std::uint32_t kEveryLayer = std::numeric_limits<std::uint32_t>::max();

	char ToHexDigit(std::uint32_t p_value)
	{
		return static_cast<char>(p_value < 10 ? '0' + p_value : 'a' + (p_value - 10));
	}

	bool TryParseHexMask(const std::string& p_value, std::uint32_t& p_outMask)
	{
		if (p_value.empty() || p_value.size() > 8)
			return false;

		std::uint32_t mask = 0;

		for (const char character : p_value)
		{
			std::uint32_t digit = 0;

			if (character >= '0' && character <= '9')
				digit = static_cast<std::uint32_t>(character - '0');
			else if (character >= 'a' && character <= 'f')
				digit = static_cast<std::uint32_t>(character - 'a') + 10;
			else if (character >= 'A' && character <= 'F')
				digit = static_cast<std::uint32_t>(character - 'A') + 10;
			else
				return false;

			mask = (mask << 4) | digit;
		}

		p_outMask = mask;
		return true;
	}
}

OvPhysics::Settings::CollisionMatrix::CollisionMatrix()
{
	for (auto& mask : m_masks)
		mask = kEveryLayer;
}

bool OvPhysics::Settings::CollisionMatrix::IsCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB) const
{
	if (!IsValidLayer(p_layerA) || !IsValidLayer(p_layerB))
		return false;

	return (m_masks[p_layerA] & (1u << p_layerB)) != 0;
}

void OvPhysics::Settings::CollisionMatrix::SetCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB, bool p_enabled)
{
	if (!IsValidLayer(p_layerA) || !IsValidLayer(p_layerB))
		return;

	const std::uint32_t bitA = 1u << p_layerA;
	const std::uint32_t bitB = 1u << p_layerB;

	if (p_enabled)
	{
		m_masks[p_layerA] |= bitB;
		m_masks[p_layerB] |= bitA;
	}
	else
	{
		m_masks[p_layerA] &= ~bitB;
		m_masks[p_layerB] &= ~bitA;
	}
}

std::uint32_t OvPhysics::Settings::CollisionMatrix::GetCollisionMask(std::uint32_t p_layer) const
{
	return IsValidLayer(p_layer) ? m_masks[p_layer] : 0;
}

bool OvPhysics::Settings::CollisionMatrix::operator==(const CollisionMatrix& p_other) const
{
	for (std::uint32_t layer = 0; layer < kMaxLayers; ++layer)
	{
		if (m_masks[layer] != p_other.m_masks[layer])
			return false;
	}

	return true;
}

bool OvPhysics::Settings::CollisionMatrix::operator!=(const CollisionMatrix& p_other) const
{
	return !(*this == p_other);
}

std::string OvPhysics::Settings::CollisionMatrix::ToString() const
{
	std::string result;

	for (std::uint32_t layer = 0; layer < kMaxLayers; ++layer)
	{
		if (layer > 0)
			result += ',';

		for (int shift = 28; shift >= 0; shift -= 4)
			result += ToHexDigit((m_masks[layer] >> shift) & 0xFu);
	}

	return result;
}

OvPhysics::Settings::CollisionMatrix OvPhysics::Settings::CollisionMatrix::FromString(const std::string& p_value)
{
	CollisionMatrix matrix;

	std::uint32_t layer = 0;
	std::size_t start = 0;

	while (start <= p_value.size() && layer < kMaxLayers)
	{
		const std::size_t end = p_value.find(',', start);
		const std::string mask = p_value.substr(start, end == std::string::npos ? std::string::npos : end - start);

		if (!TryParseHexMask(mask, matrix.m_masks[layer]))
			return CollisionMatrix();

		++layer;

		if (end == std::string::npos)
			break;

		start = end + 1;
	}

	/* An incomplete matrix is not usable, fallback to the default one */
	if (layer != kMaxLayers)
		return CollisionMatrix();

	/* The matrix has to stay symmetric, even if the stored value has been altered: a pair is
	 * only kept when both directions agree */
	for (std::uint32_t layerA = 0; layerA < kMaxLayers; ++layerA)
	{
		for (std::uint32_t layerB = layerA + 1; layerB < kMaxLayers; ++layerB)
		{
			const bool enabled = (matrix.m_masks[layerA] & (1u << layerB)) != 0;
			const bool symmetricEnabled = (matrix.m_masks[layerB] & (1u << layerA)) != 0;

			if (enabled != symmetricEnabled)
				matrix.SetCollisionEnabled(layerA, layerB, false);
		}
	}

	return matrix;
}

bool OvPhysics::Settings::CollisionMatrix::IsValidLayer(std::uint32_t p_layer)
{
	return p_layer < kMaxLayers;
}
