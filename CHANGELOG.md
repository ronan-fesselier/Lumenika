# Changelog

## [Unreleased]

### Added

#### Gfx

- `Pad<N>`: generic byte padding helper for explicitly-aligned GPU struct layouts (std140, std430, etc.)

##### buffers

- `VertexLayout`: descriptor for vertex attribute formats and stride/offset metadata

##### mesh

- `MeshData`: CPU-side packed mesh container (`vertices`, `indices`, `layout`)
- `Primitive`: mesh generators (`cube`, `uvSphere`, `plane`, `quad`) with tangent-ready layouts for lit primitives

##### pipeline

- `RenderState`: backend-neutral fixed-function render state descriptor (depth test/write, blending, face culling, color write mask, polygon offset), with `opaque()`/`transparent()` presets
- `UboBindings`, `SsboBindings`, `TextureBindings`, `PipelineLimits`: shared UBO/SSBO/texture-unit binding conventions used by the pipeline, materials, and shaders
- `RenderMode`: backend-neutral primitive topology enum (points, lines, triangles, adjacency variants, patches) used for draw calls
- `RenderCommand`: backend-neutral draw submission (mesh/material handles, transform, topology), resolved only at submit time
- `RenderQueue`: accumulates `RenderCommand` submissions and sorts them by material then mesh to minimize backend state changes
- `RenderPass`: backend-neutral pass contract (name, enabled state, initialize/begin/execute/end) driven by an opaque backend context pointer

##### resources

- `Handle<Tag>`: strongly typed opaque resource handle with `MeshHandle`, `SamplerHandle`, `ShaderHandle`, `Texture2DHandle`, `TextureCubeHandle` aliases
- `ResourceCache<Tag, Resource>`: generic handle-keyed cache with `add`/`get`/`contains`/`remove`/`clear`/`forEach

##### shaders

- `Uniforms`: typed helper aliases for scalar/vector/matrix uniform values, plus `Uniform` variant over all supported types

#### OpenGL

- `lumenika::gl` CMake target, static by default or shared with `BUILD_SHARED_LIBS=ON`

- Platform support: Linux (GLX) and Windows (WGL)
- Khronos extension headers fetched during CMake configuration on Windows when missing
- `lmnk::gl::shaders` registry: GLSL sources (`resources/glsl/`) embedded into `lumenika-gl`

##### core

- `Functions`: custom OpenGL function loader and typed wrappers for OpenGL 1.0-4.6
- `Context`: thread-local class with GL function table initialization in `initialize()`
- `Buffer`: RAII wrapper for OpenGL buffer objects (bind/upload/subrange/indexed binding)
- `Texture2D`: RAII wrapper for 2D texture allocation/upload and sampling parameters
- `ShaderProgram`: RAII wrapper for shader compile/link/bind and uniform updates
- `VertexArray`: RAII wrapper for OpenGL vertex array objects
- `Framebuffer`: RAII wrapper for OpenGL framebuffer objects and texture/renderbuffer attachments
- `Renderbuffer`: RAII wrapper for framebuffer renderbuffer storage
- `TextureCube`: RAII cube map wrapper - allocate or upload 6 faces, configurable filter/wrap/mipmap, depth format support
- `Sampler`: RAII wrapper for OpenGL sampler objects (filter, wrap, compare, and border color state independent from textures)
- `UniformBuffer<T>`: typed UBO wrapper for single value upload and indexed binding (std140)
- `ShaderStorageBuffer<T>`: typed SSBO wrapper for single/array uploads, subrange updates, and indexed binding (std430)

##### material

- `Material`: high-level material combining shader, render state and named uniform/texture bindings, with a generic `setMaterialBlock<T>()` uploading any std140-compatible per-material type (e.g. `BlinnPhongMaterial::Block`)
- `ShaderFeature`: bitmask of optional shader capabilities (`HasDiffuseMap`/`HasNormalMap`/`HasSpecularMap`/`HasDirectionalShadow`/`HasPunctualLights`/`HasPunctualShadows`/`HasEnvMap`/`HasBaseColorMap`/`HasMetallicRoughnessMap`/`HasArmMap`) used to select a compiled shader permutation
- `BlinnPhongMaterial`: facade descriptor building a `Material` from diffuse/specular/shininess/alpha and optional texture maps, resolving and caching the matching shader permutation. `hasDirectionalShadow` enables sampling the directional shadow map, `hasPunctualLights` enables the spot/point lighting loop, `hasPunctualShadows` enables sampling the spot and point shadow maps `Renderer` binds automatically from `FrameData`, `hasEnvMap` enables Fresnel-Schlick reflection sampling the frame-global environment cube map
- `UnlitMaterial`: facade descriptor building a constant-color `Material` with a single shared shader
- `PbrMaterial`: facade descriptor building a `Material` with a metallic-roughness Cook-Torrance BRDF (GGX distribution, Smith-Schlick-GGX geometry, Fresnel-Schlick) from albedo/metallic/roughness/ao/emissive and optional base color/normal/metallic-roughness texture maps, sharing the same `hasDirectionalShadow`/`hasPunctualLights`/`hasPunctualShadows`/`hasEnvMap` lighting and shadow infrastructure as `BlinnPhongMaterial`. `armMap` accepts a packed occlusion/roughness/metallic texture, taking priority over `metallicRoughnessMap` when set

##### mesh

- `Mesh`: runtime wrapper for vertex/index GPU buffers, VAO setup, and optional instance attribute streams

##### pipeline

- `RenderTarget`: high-level framebuffer wrapper with single output texture and depth/depth-stencil support
- `applyRenderState()`: maps a backend-neutral `gfx::RenderState` onto the active OpenGL context
- `RenderResources`: non-owning bundle of mesh/material/shader/texture/sampler caches used to resolve queued `gfx::RenderCommand` handles
- `RenderPass`: GL intermediate base casting `gfx::RenderPass`'s opaque backend context to a typed `RenderResources&`
- `ObjectBlock`: per-draw std140 UBO payload (model and normal matrices) bound at `gfx::UboBindings::OBJECT_BLOCK`
- `GeometryPass`: owns its own `gfx::RenderQueue` (`submit()`/`clearQueue()`), resolves and draws each queued `gfx::RenderCommand`, uploading a fresh `ObjectBlock` per draw so materials shared across commands never clobber each other's transform.
- `FrameData`: per-frame camera/ambient/directional light payloads, punctual lights array, directional/spot/point shadow map references, and an optional environment cube map reference, uploaded once by `Renderer`
- `ShadowMatricesBlockData`: std140 layout packing the directional and spot light-space matrices plus active shadow counts, uploaded once per frame to the `ShadowMatricesBlock` UBO
- `Renderer`: orchestrates an ordered list of `RenderPass`es, lazily initializing each pass and uploading `FrameData` once per frame (camera/ambient/directional UBOs, shadow matrices UBO, punctual lights SSBO, and automatic binding of active shadow map textures) before calling `begin()`/`execute()`/`end()` on every enabled pass
- `PresentPass`: fullscreen present pass applying optional ACES filmic tonemapping and gamma correction to one input `Texture2DHandle`, using the embedded `fullscreen.vert`/`passes/present.frag` shaders
- `GridPass`: overlay pass drawing an anti-aliased ground grid into a target color/depth texture pair
- `AxesPass`: overlay pass drawing world-space XYZ axes into a target color/depth texture pair
- `TransparentPass`: back-to-front sorted alpha-blended pass, each command drawn twice (back then front faces) so convex transparent objects composite correctly against themselves
- `DirectionalShadowPass`: depth-only shadow pass for directional lights, with `buildLightSpaceMatrix()` normalizing the light direction internally and PCF-filtered depth output
- `SpotShadowPass`: depth-only shadow pass producing up to `gfx::PipelineLimits::MAX_SPOT_SHADOWS` per-light 2D shadow maps per frame, with `addLight()`/`lightSpaceMatrix()`/`depthOutput()`
- `PointShadowPass`: depth-only shadow pass producing up to `gfx::PipelineLimits::MAX_POINT_SHADOWS` per-light depth cube maps per frame, each rendered in one pass via a geometry shader amplifying triangles to all 6 faces through `gl_Layer`, with `addLight()`/`depthOutput()`/`farPlane()`
- `PostProcessPass`: generic fullscreen post-processing pass compiling a caller-supplied fragment shader against the shared `fullscreen.vert`, with `setEffectSource()`/`setUniformFloat()`/`setUniformVec3()` and its own color render target
- `SkyboxPass`: draws a cube map background behind opaque geometry, sharing `GeometryPass`'s color/depth render target like `GridPass`/`AxesPass`
- `WboitPass`: weighted blended order-independent transparency pass, accumulating lit color and coverage into two MRT render targets (depth-tested against `GeometryPass`'s depth, no depth write) without CPU sorting, then compositing the result into the target color texture with a fullscreen pass
- `ForwardRenderPath`: fluent configuration facade chaining Shadow/Geometry/Skybox/Transparent/Overlays/PostProcess/Present over a `Renderer`, with `addShadowPass<T>()`/`setSkybox()`/`enableTransparency<T>()`/`addOverlay<T>()`/`setPostProcess()` and a generic `get<T>(name)` pass accessor. Passes are constructed immediately but only registered with the `Renderer` by `initialize()`, in this canonical order, regardless of configuration call order

##### resources

- `SamplerCache`, `MeshCache`, `ShaderCache`, `Texture2DCache`, `TextureCubeCache`, `MaterialCache`: handle-keyed caches built on `gfx::ResourceCache`, each validating its upload/create contract before caching

#### Math

- `lumenika::math` interface target

- `Mat4`: helpers for 4x4 matrix transforms, projection, view, and multiplication
- `Vec3`: helpers for length, dot/cross products, normalization, and subtraction
- `Quat`: quaternion type with angle-axis construction, multiplication, normalization, and vector rotation
- `Mat3`: helpers for 3x3 identity/scale/rotation and inverse-transpose normal matrix computation

#### Scene

##### cameras

- `Camera`: descriptor with CPU-side state (`view`, `proj`, `viewProj`, `position`, `direction`) and std140-compatible `GpuData` packing helpers
- `OrbitCamera`: quaternion-based Y-up orbit camera with orbit, proportional zoom, view-plane pan, and `Camera::GpuData` export

##### lights

- `AmbientLight`: descriptor with std140 `GpuData` packing and raw/typed `toGpuData` overloads
- `DirectionalLight`: descriptor with std140 `GpuData` packing and raw/typed `toGpuData` overloads
- `PunctualLight`: punctual-light SSBO payload (`std430`) with a shared `GpuData` contract
- `PointLight`: descriptor with raw/typed `create()` and raw/typed `toGpuData()` overloads for SSBO packing
- `SpotLight`: descriptor with raw/typed `create()` and raw/typed `toGpuData()` overloads for SSBO packing

#### Tests

- `gfx/buffers/tests_VertexLayout`: validates component count/size/integer classification and attribute offset packing
- `gfx/mesh/tests_MeshData`: validates vertex/index byte-size derivation and data copying
- `gfx/mesh/tests_Primitive`: validates generated primitive vertex/index counts and in-range indices
- `gfx/resources/tests_ResourceCache`: validates handle identity/hashing and cache add/get/contains/remove/clear/forEach behavior
- `gfx/pipeline/tests_RenderQueue`: validates submission order, clear, and material-then-mesh stable sorting
- `gfx/pipeline/tests_RenderPass`: validates name/enabled state and polymorphic dispatch of the pass lifecycle

- `gl/core/tests_Functions`: verifies GL binding mappings and wrapper-to-pointer consistency
- `gl/core/tests_Texture2D`: validates format rejection and allocate guard conditions
- `gl/core/tests_ShaderProgram`: validates pipeline validation rules and file-loading error paths
- `gl/core/tests_Renderbuffer`: validates renderbuffer allocation and format rejection guards
- `gl/core/tests_TextureCube`: validates non-square face rejection and unsupported upload format guards
- `gl/core/tests_Sampler`: validates magnification filter rejection guard

- `gl/material/tests_Material`: material state, texture bindings, move semantics, and BlinnPhongMaterial::Block std140 layout/offsets and defaults
- `gl/material/tests_Pbr`: PbrMaterial::Block std140 layout/offsets and defaults

- `gl/mesh/tests_Mesh`: validates Mesh::create() rejection guards and move semantics

- `gl/pipeline/tests_RenderState`: validates default state values and enum-to-GL-constant mappings
- `gl/pipeline/tests_GeometryPass`: validates name/enabled state and that execute() on an uninitialized pass is a no-op

- `gl/resources/tests_ResourceCaches`: validates default-empty state and contract-failure rejection for `SamplerCache`, `Texture2DCache`, `TextureCubeCache`, `MeshCache`, `MaterialCache`, and `ShaderCache`

- `math/tests_Mat4`: validates matrix identity/transform/projection/view helpers and matrix multiplication behavior
- `math/tests_Vec3`: validates length, dot/cross, normalization, and vector subtraction helpers
- `math/tests_Quat`: quaternion construction/normalization/composition/vector-rotation checks
- `math/tests_Mat3`: validates identity/scale/rotation helpers and inverse-transpose normal matrix computation

- `scene/tests_OrbitCamera`: validates std140 GpuData layout and size, viewProj correctness, and orbit state geometry
- `scene/tests_Lights`: ambient/directional defaults, raw/typed packing parity, and std140 GPU payload layout checks

#### Tools

- `lumenika-resourcegen` (`tools/embedded-resource/`): CLI tool that converts binary files into C++ `uint8_t[]` arrays with name and size metadata
- `lmnk::resources::EmbeddedResource` (`tools/embedded-resource/`): lightweight runtime view (`name`, `data`, `size`) with `str()`, `bytes()`, `empty()`, and templated `find()`
- `lumenika_embed_resources()`: CMake helper that embeds resource directories and auto-generates typed `.h`/`.cpp` registries
- `lumenika_download_assets()`: CMake helper that downloads and hash-verifies sample asset files on demand

#### Samples

- `lumenika::samples::common` shared library: sample framework with X11/GLX and Win32/WGL backends

- `lmnk::samples::Clock`: steady-clock helper for per-frame delta time and total elapsed time
- `lmnk::samples::loadEmbeddedTexture()`: decodes an embedded image resource via stb_image into a `gl::Texture2D`
- `lmnk::samples::loadEmbeddedTextureCube()`: decodes six embedded face images via stb_image into a `gl::TextureCube`, caller-supplied face file names ordered +X,-X,+Y,-Y,+Z,-Z

- `basic/hello-triangle`: colored triangle demo
- `basic/textured-cube`: textured rotating cube with embedded resources, drawn through `gl::Renderer`/`GeometryPass`/`PresentPass` with `UnlitMaterial`
- `basic/offscreen-cube`: renders a textured cube to an offscreen target and presents it with a 9x9 box blur post-process pass
- `basic/skybox`: skybox scene with a textured spinning box and mouse-driven orbit camera controls
- `basic/sampler-showcase`: compares sampler state behavior side-by-side (`ClampToEdge + Nearest`, `Repeat + LinearMipmapLinear`, `ClampToBorder + Linear`)
- `basic/blinn-phong-directional-shadow`: directional-light shadow mapping sample with depth shadow map generation and PCF-filtered lookups, drawn through `gl::Renderer`/`GeometryPass`/`PresentPass` with `BlinnPhongMaterial::hasDirectionalShadow`
- `basic/spot-shadow`: 5 orbiting RGB spot lights with per-light 1024×1024 depth shadow maps and PCF filtering
- `basic/point-shadow`: omnidirectional point light shadow with depth cube map (512×512 per face) and PCF filtering
- `basic/instanced-static`: draws a ring of randomly scattered textured rock asteroids orbiting a central planet in one call from a single per-instance attribute upload
- `basic/instanced-dynamic`: draws many animated spheres in one call, re-uploading per-instance model matrix and color attributes every frame
- `basic/normal-map`: cube with toybox diffuse and normal map, orbit camera, Blinn-Phong with TBN normal mapping, drawn through `gl::Renderer`/`GeometryPass`/`PresentPass` with `BlinnPhongMaterial`
- `basic/material-pipeline`: 3 objects sharing one shader with per-object material state and textures, drawn through `gl::Renderer`/`gl::GeometryPass`/`PresentPass`
- `basic/punctual-shadow`: point + spot shadow mapping with a geometry-shader layered cube-map depth pass
- `basic/model-import`: embedded OBJ model import with diffuse, normal, and specular texture maps, drawn through `gl::Renderer`/`GeometryPass`/`PresentPass` with `BlinnPhongMaterial`
- `basic/tessellation`: dynamic triangle patch tessellation sample using vertex + tessellation + fragment shaders

- `direct-rendering/geometry-pass`: cube + sphere drawn with `BlinnPhongMaterial` through `gl::GeometryPass` into its own color output, presented via `gl::PresentPass` with ACES filmic tonemap and gamma correction
- `direct-rendering/transparent-pass`: opaque cube/sphere/plane plus two alpha-blended glass spheres with crossing trajectories, all using `BlinnPhongMaterial`, showcasing `TransparentPass` back-to-front sorting, wired through `ForwardRenderPath`
- `direct-rendering/directional-shadow-pass`: orbiting rocks over a floor with directional-light shadow mapping via `DirectionalShadowPass` and `BlinnPhongMaterial::hasDirectionalShadow`, composited with `GridPass`/`AxesPass`, wired through `ForwardRenderPath`
- `direct-rendering/spot-shadow-pass`: three orbiting RGB spot lights casting individual shadows onto a floor and a levitating rock via `SpotShadowPass` and `BlinnPhongMaterial::hasPunctualLights`/`hasPunctualShadows`, wired through `ForwardRenderPath`
- `direct-rendering/point-shadow-pass`: one orbiting point light casting an omnidirectional shadow onto a floor and a levitating rock via `PointShadowPass` and `BlinnPhongMaterial::hasPunctualLights`/`hasPunctualShadows`, PCF-filtered with a 20-sample disk kernel, wired through `ForwardRenderPath`
- `direct-rendering/material-permutations`: four spheres showcasing Blinn-Phong permutations (flat+punctual lights, diffuse map, diffuse+normal map, diffuse+normal+directional shadow), a specular-mapped shadow-receiving floor, a rotating occluder cube, combined `DirectionalShadowPass`/`PointShadowPass` shadowing via `BlinnPhongMaterial::hasDirectionalShadow`/`hasPunctualLights`/`hasPunctualShadows`, and unlit markers for the directional light origin and orbiting point light, wired through `ForwardRenderPath`
- `direct-rendering/postprocess-pass`: cube/sphere/floor drawn via `GeometryPass`, chained through `PostProcessPass` into `PresentPass`, left click cycles between three fullscreen effects (neutral gamma-only, monochrome + scanlines, chromatic aberration + film grain + vignette), wired through `ForwardRenderPath`
- `direct-rendering/skybox-pass`: brick cube/sphere and a rocky terrain ground plane with directional shadow mapping via `DirectionalShadowPass`, composited against a `SkyboxPass` cube map background with `GridPass`/`AxesPass` overlays, presented through `PresentPass` with ACES tonemap and gamma correction, wired through `ForwardRenderPath`
- `direct-rendering/wboit-pass`: one opaque cube and three overlapping alpha-blended spheres (red/green/blue) rendered without CPU sorting via `WboitPass`, with `GridPass`/`AxesPass` overlays, wired through `ForwardRenderPath`
- `direct-rendering/environment-pass`: a near-mirror sphere (`BlinnPhongMaterial::hasEnvMap`) reflecting the active `SkyboxPass` cube map via Fresnel-Schlick, wired through `ForwardRenderPath`
- `direct-rendering/forward-render-path`: directional-shadowed cube/floor, a `WboitPass` glass sphere, skybox background and grayscale post-process, all wired through `ForwardRenderPath` instead of manual `createPass<T>()` calls
- `direct-rendering/pbr-minimal`: two rusty metal spheres (`PbrMaterial` with packed ARM texture maps) against a `SkyboxPass` cube map background with Fresnel-Schlick reflections, `GridPass`/`AxesPass` overlays, wired through `ForwardRenderPath`

### Changed

- NIL

### Deprecated

- NIL

### Removed

- NIL

### Fixed

- NIL

### Security

- NIL
