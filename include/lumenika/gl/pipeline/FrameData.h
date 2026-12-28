#pragma once

/**
 * \file FrameData.h
 * \brief Declares the frame-scoped camera and light payloads uploaded once per frame by Renderer.
 */

#include "lumenika/scene/cameras/Camera.h"
#include "lumenika/scene/lights/AmbientLight.h"
#include "lumenika/scene/lights/DirectionalLight.h"

namespace lmnk::gl
{
    /**
     * \brief Camera and light payloads constant for every draw within one rendered frame.
     *
     * Renderer uploads this once per frame (CameraBlock/AmbientLightBlock/DirectionalLightBlock),
     * before executing any registered RenderPass.
     */
    struct FrameData
    {
        scene::Camera::GpuData camera = {};
        scene::AmbientLight::GpuData ambientLight = {};
        scene::DirectionalLight::GpuData directionalLight = {};
    };
} // namespace lmnk::gl
