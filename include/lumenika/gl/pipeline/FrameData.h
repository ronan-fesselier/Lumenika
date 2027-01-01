#pragma once

/**
 * \file FrameData.h
 * \brief Declares the frame-scoped camera, light and shadow payloads uploaded once per frame by Renderer.
 */

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/scene/cameras/Camera.h"
#include "lumenika/scene/lights/AmbientLight.h"
#include "lumenika/scene/lights/DirectionalLight.h"
#include "lumenika/scene/lights/PunctualLight.h"

#include <array>
#include <vector>

namespace lmnk::gl
{
    /**
     * \brief Camera, light and shadow payloads constant for every draw within one rendered frame.
     */
    struct FrameData
    {
        scene::Camera::GpuData camera = {};
        scene::AmbientLight::GpuData ambientLight = {};
        scene::DirectionalLight::GpuData directionalLight = {};

        /// Packed spot + point lights, in any relative order between the two kinds. Within each
        /// kind, order must match the corresponding SpotShadowPass/PointShadowPass addLight() calls.
        std::vector<scene::PunctualLight::GpuData> lights;

        /// Directional shadow map, written by a DirectionalShadowPass.
        gfx::Texture2DHandle directionalShadowMap = {};
        float directionalLightSpaceMatrix[16] = { 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f,
                                                  0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f };
        bool hasDirectionalShadow = false;

        /// Spot shadow maps, written by a SpotShadowPass. Index order matches its addLight() calls.
        std::array<gfx::Texture2DHandle, gfx::PipelineLimits::MAX_SPOT_SHADOWS> spotShadowMaps = {};
        std::array<const float*, gfx::PipelineLimits::MAX_SPOT_SHADOWS> spotLightSpaceMatrices = {};
        int spotShadowCount = 0;

        /// Point shadow cube maps, written by a PointShadowPass. Index order matches its addLight() calls.
        std::array<gfx::TextureCubeHandle, gfx::PipelineLimits::MAX_POINT_SHADOWS> pointShadowMaps = {};
        int pointShadowCount = 0;

        /// Environment cube map sampled by materials declaring HAS_ENV_MAP, typically the active skybox.
        gfx::TextureCubeHandle envMap = {};
        bool hasEnvMap = false;
    };
} // namespace lmnk::gl
