#pragma once

/**
 * \file Gl.h
 * \brief Umbrella header for the lmnk::gl core GL API.
 *
 * Include this single header to access the full lmnk::gl public API.
 */

#include "core/buffers/Buffer.h"
#include "core/buffers/ShaderStorageBuffer.h"
#include "core/buffers/UniformBuffer.h"
#include "core/framebuffers/Framebuffer.h"
#include "core/framebuffers/Renderbuffer.h"
#include "core/buffers/VertexArray.h"
#include "core/shaders/ShaderProgram.h"
#include "core/textures/Sampler.h"
#include "core/textures/TextureCube.h"
#include "core/textures/Texture2D.h"
#include "core/Context.h"
#include "core/GlDefinitions.h"

#include "material/BlinnPhong.h"
#include "material/Material.h"
#include "material/Pbr.h"
#include "material/ShaderFeatures.h"
#include "material/Unlit.h"

#include "mesh/Mesh.h"

#include "pipeline/passes/AxesPass.h"
#include "pipeline/passes/DirectionalShadowPass.h"
#include "pipeline/passes/GeometryPass.h"
#include "pipeline/passes/GridPass.h"
#include "pipeline/passes/PointShadowPass.h"
#include "pipeline/passes/PostProcessPass.h"
#include "pipeline/passes/PresentPass.h"
#include "pipeline/passes/RenderPass.h"
#include "pipeline/passes/SkyboxPass.h"
#include "pipeline/passes/SpotShadowPass.h"
#include "pipeline/passes/TransparentPass.h"
#include "pipeline/passes/WboitPass.h"
#include "pipeline/ForwardRenderPath.h"
#include "pipeline/FrameData.h"
#include "pipeline/ObjectBlock.h"
#include "pipeline/Renderer.h"
#include "pipeline/ShadowMatricesBlock.h"
#include "pipeline/RenderResources.h"
#include "pipeline/RenderState.h"
#include "pipeline/RenderTarget.h"

#include "resources/MaterialCache.h"
#include "resources/MeshCache.h"
#include "resources/SamplerCache.h"
#include "resources/ShaderCache.h"
#include "resources/Texture2DCache.h"
#include "resources/TextureCubeCache.h"
