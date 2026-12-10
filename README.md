# RHIZO Engine

RHIZO is the native Android ARM64 3D runtime for Flux Studio. The engine exposes a stable C ABI so the Android application can call it from JNI without crossing the boundary with C++ objects.

## Implemented runtime foundation

- Android `arm64-v8a` shared-library target and versioned C ABI.
- Vulkan instance/device selection, graphics queue and command pool.
- Physical-device information.
- Host-visible and device-local GPU buffers with staging uploads and transfer visibility barriers.
- Scene graph with entity IDs, parent/child hierarchy, local transforms, recursive world matrices, recursive subtree duplication and per-node visibility.\n- Procedural indexed primitives: plane, cube, UV sphere, cylinder, cone and torus, with generated normals and UV coordinates.
- Transform animation tracks: position, quaternion rotation (slerp) and scale.
- Assimp-based FBX, glTF/GLB, OBJ and DAE import.
- PBR material metadata: base color, metallic, roughness, base-color, normal, metallic and emissive texture references.
- Vulkan swapchain viewport with indexed mesh rendering, depth testing, grid and transform-gizmo line geometry.
- Runtime render controls for exposure, environment intensity, PBR on/off and backface-culling on/off.
- OpenGL frame upload to a Vulkan sampled image, with an opaque image-view/sampler handle API for host-side composition.
- Embedded material texture extraction from imported assets.
- ZIP package extraction for ordinary ZIP archives, with path traversal protection and a 512 MiB per-entry extraction limit.

## Current C ABI surface

Public header: `include/rhizo/rhizo.h`.

- Runtime and GPU: `rhizo_create`, `rhizo_get_device_info`, `rhizo_buffer_create`, `rhizo_buffer_write`.
- Hierarchy: `rhizo_scene_create_node`, `rhizo_scene_create_primitive`, `rhizo_scene_duplicate_node`, `rhizo_scene_destroy_node`, `rhizo_scene_set_parent`, `rhizo_scene_set_visibility`, `rhizo_scene_get_node`.
- Transforms: `rhizo_scene_set_transform`, `rhizo_scene_get_transform`.
- Keyframes: `rhizo_scene_set_keyframe`, `rhizo_scene_evaluate_animation`.
- Assets: `rhizo_scene_import_model`, `rhizo_scene_get_mesh_info`, `rhizo_scene_get_material_info`.

The API is intentionally C-compatible for JNI. The application can traverse the scene tree by enumerating nodes and reading each node's parent ID, child count, mesh count and name.

## Procedural geometry\n\n`rhizo_scene_create_primitive` creates a renderable mesh and scene node in one operation. Primitive types are plane, cube, UV sphere, cylinder, cone and torus. Tessellation is bounded (3–256 segments, 2–256 rings) to prevent accidental unbounded allocations. `rhizo_scene_duplicate_node` duplicates a selected node and its descendant hierarchy while sharing immutable mesh/material resources.\n\n## Model formats

- FBX, GLB/glTF, OBJ and DAE are decoded by Assimp.
- ZIP packages are extracted to the caller-provided cache directory. RHIZO selects a supported model file in the archive and resolves adjacent texture files. Embedded textures are copied to the cache.
- ZIP64 and unsupported ZIP compression methods are not currently supported. The archive is not treated as an arbitrary filesystem image.

## Build

```sh
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-26 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-android --parallel
```

Assimp is fetched at configure time and built for the Android target. The Linux CI runner cross-compiles the native library; that does not replace runtime testing on the target Android GPU.

## Current implementation status

The following renderer paths are implemented in the current source tree:

- Vulkan depth-only shadow render pass, framebuffer and sampled depth image.
- Shadow depth rendering for the first eligible shadow-casting directional or spot light, with shader-side 3x3 PCF sampling and configurable bias.
- Image decoding for imported material texture paths.
- Per-material GPU descriptor sets for base-color, normal, metallic-roughness and emissive maps, with default fallback textures.
- PBR shader sampling for those material maps, plus environment-map lighting.
- OpenGL frame upload to a Vulkan sampled image and a standalone preview plane in the viewport.

These features are present in source; they still require validation on supported Android GPUs and representative assets before they should be treated as production-verified.

## Remaining integration and renderer work

- **JNI bridge:** the repository currently exposes a C ABI, but does not yet include a Java/Kotlin JNI wrapper or `JNI_OnLoad` registration.
- **Flux Studio integration:** connect native context lifetime, Android `Surface`, frame scheduling, scene operations, import, editor selection and gizmo input to the app's actual UI.
- **Material compositing:** OpenGL frames can be uploaded and previewed on a standalone plane, but are not yet bound as a selectable scene material/texture source with a complete lifecycle and synchronization contract.
- **Device validation:** run the renderer on the target Android devices, enable Vulkan validation where available, and test swapchain recreation, surface loss, import failures, texture lifetime and repeated context creation/destruction.
- **Renderer robustness:** verify shadow-map recreation and format fallback across drivers; test texture color-space handling, tangent-space normal maps, large assets and GPU-memory pressure.
- **Animation:** entity transforms and generic parameter tracks are exposed; production timeline semantics, interpolation policies, editor controls and full camera/light/material animation workflows still need integration.

Hardware ray tracing remains deferred. The current renderer uses rasterization and shadow maps; no ray-tracing feature is claimed.

## Build and verification notes

The Android CMake target intentionally supports only `arm64-v8a`. A successful cross-compile is not proof of correct rendering on a physical device. Record the device model, Android version, GPU/driver, Vulkan API version and validation output for runtime verification.

