/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvRendering/Data/PipelineState.h"

OvRendering::Data::PipelineState::PipelineState() :
	colorWriting{true, true, true, true},
	depthWriting(true),
	culling(true),
	dither(false),
	polygonOffsetFill(false),
	sampleAlphaToCoverage(false),
	depthTest(true),
	scissorTest(false),
	stencilTest(false),
	multisample(true),
	rasterizationMode(Types::ERasterizationMode::FILL),
	stencilFuncOp(Types::ECompareFunction::ALWAYS),
	stencilFuncRef(0x00),
	stencilFuncMask(0xFF),
	stencilWriteMask(0xFF),
	stencilOpFail(Types::EStencilOperation::KEEP),
	depthOpFail(Types::EStencilOperation::KEEP),
	bothOpFail(Types::EStencilOperation::KEEP),
	depthFunc(Types::ECompareFunction::LESS),
	cullFace(Types::ECullFace::BACK),
	lineWidthPow2(0x00),
	blending(false),
	blendingSrcFactor(Types::EBlendingFactor::SRC_ALPHA),
	blendingEquation(Types::EBlendingEquation::FUNC_ADD),
	blendingDestFactor(Types::EBlendingFactor::ONE_MINUS_SRC_ALPHA)
{
}
