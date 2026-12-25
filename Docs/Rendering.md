# Rendering: lighting, shadows and reflections

The `Standard` shader (`Resources/Engine/Shaders/Standard.ovfx`) is the PBR surface used by every
lit material. It delegates the lighting maths to the headers in `Resources/Engine/Shaders/Lighting`:

| File | Responsibility |
| --- | --- |
| `Light.ovfxh` | Light data unpacking, attenuation, point/spot/directional contributions |
| `Shadow.ovfxh` | Shadow map projection, bias and filtering (PCF) |
| `PBR.ovfxh` | Cook-Torrance BRDF, light loop, ambient assembly |
| `IBL.ovfxh` | Reflection probe sampling: irradiance, specular reflection, refraction |

## Lighting

* **Physically based attenuation.** Point and spot lights use `1 / (c + l·d + q·d²)`. The engine
  derives an effect range from that polynomial (1/255 luminosity cutoff, see
  `OvRendering::Entities::Light::CalculateEffectRange`). The shader now solves the same polynomial
  and applies a smooth window that reaches exactly zero at that range
  (`CalculateAttenuationRange` / `CalculateRangeWindow`), so a light never contributes beyond the
  distance the CPU considers irrelevant, and it fades out instead of being truncated.
* **Spot cones.** The inner/outer cutoffs are ordered before use (an outer cutoff smaller than the
  inner one used to produce a negative cone) and the penumbra uses `smoothstep`, which looks softer
  than the previous linear ramp. Degenerate cones fall back to a hard edge instead of dividing by
  zero.
* **Directional lights** normalize their direction, so a non-unit transform no longer changes the
  light intensity.
* **Energy sanity in the BRDF.** `CalculateBRDF` now refuses light or view directions below the
  surface (`N·L <= 0` or `N·V <= 0`), which removes the bright speckles caused by a division by
  zero on grazing geometry, and the Fresnel term uses a cheap exact `(1-cosθ)⁵` instead of `pow`.
* **AO split.** Ambient volume lights are multiplied by the AO map, while the image based lighting
  applies the occlusion itself (see below), so the environment light is not darkened twice.

## Shadows

* **Rotated Vogel PCF.** The 3×3 grid kernel was replaced by 16 Vogel-spiral taps rotated per pixel
  with interleaved gradient noise. The penumbra is smoother and the repetition of the sample
  pattern is converted into high-frequency noise instead of visible banding.
* **Receiver-plane bias.** In addition to the normal-based bias, the depth slope of the receiver is
  measured from the screen-space derivatives of the shadow coordinates
  (`CalculateReceiverPlaneBias`). The bias therefore grows with the surface slope, which removes
  most acne on grazing surfaces without the peter-panning of a large constant bias.
* **Border and distance fade.** Shadows fade out at the border of the shadow map
  (`CalculateShadowEdgeFade`) and with distance (`CalculateShadowFalloff`), avoiding the hard
  straight edge that appeared where the shadow area ended.
* **Shadow map stabilization.** When a directional light follows the camera
  (`shadowFollowCamera`), the shadow camera origin is snapped to whole shadow texels in light space
  (`OvRendering::Entities::Light`). The texel grid stays fixed in the world, which removes the
  shadow swimming/shimmering on static geometry while the camera moves.
* Degenerate inputs (fragments behind the light, or outside the shadow volume) are rejected early
  instead of sampling the border of the depth texture.

## Reflections

* **Specular occlusion.** Environment reflections are now occluded by the AO map using the
  Frostbite specular occlusion term (`CalculateSpecularOcclusion`): rough surfaces inside creases
  stop receiving environment light, while smooth grazing reflections stay visible. Previously only
  the diffuse IBL term was affected by AO.
* **Valid reflection and refraction vectors.** `reflect()` can point below the surface for grazing
  normals (which samples the back of the probe and produces dark spots) and `refract()` returns a
  null vector on total internal reflection. Both cases are detected and folded back to a sane
  direction.
* **Bounded BRDF integration.** The `EnvBRDFApprox` scale/bias pair is clamped so out-of-range
  material parameters cannot produce a negative or over-bright reflection.
* **Transmission.** The transmission factor is clamped to `[0, 1]` and the refracted environment
  sample is tinted by the albedo (absorption color of the medium), keeping the refraction/reflection
  blend energy-stable.

## Tone mapping

The built-in tone mapper of the `Standard` shader (used when post-processing is disabled) now uses
the ACES fitted curve instead of Reinhard, so bright and emissive materials keep their hue instead
of washing out to white. The post-processing tone mapper (`PostProcess/Tonemapping.ovfx`) already
exposes Neutral, Reinhard, Reinhard-Jodie, Uncharted 2 and ACES.

## Verifying shaders without a GPU

Shader compilation requires a driver, which is not always available (CI containers, headless
build machines). `Tests/Shaders/check_shaders.py` performs the checks that do not need one:

```sh
python3 Tests/Shaders/check_shaders.py
```

It expands the engine `#include ":Shaders/..."` directives, and checks that every include resolves,
that each shader stage has a `#version` and a `main()`, that braces/parenthesis/brackets are
balanced, and that no C++ syntax (`static_cast<>`, `std::`, `->`, `auto`, `constexpr`) leaked into
the GLSL.
