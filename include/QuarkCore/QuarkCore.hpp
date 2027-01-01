/*
    ========================================================

        Quark Core v1.0
        By Quark Engine Development Team

    --------------------------------------------------------

    Core module of Quark Engine.

    This file contains:
        * Window management
        * Input handling
        * Rendering API
        * Texture management
        * Logging and timing utilities

    Backend:
        * SDL3
        * OpenGL
        * Vulkan
        * Direct3D 11

    ========================================================
*/

#ifndef __QUARK_CORE__
#define __QUARK_CORE__

#if defined(_WIN32) && !defined(NOGDI)
#define NOGDI
#endif

#if defined(_WIN32)
#if defined(QUARKCORE_STATIC)
#define QCAPI
#elif defined(QUARKCORE_BUILD_DLL)
#define QCAPI __declspec(dllexport)
#else
#define QCAPI __declspec(dllimport)
#endif
#else
#define QCAPI
#endif

#include <SDL3/SDL.h>
#include <cstdint>
#if defined(QC_ENABLE_VULKAN)
#include <vulkan/vulkan.h>
#endif
#if defined(QC_ENABLE_D3D11)
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11ShaderResourceView;
#endif
#if defined(QC_ENABLE_D3D12)
struct ID3D12Device;
struct ID3D12CommandQueue;
struct ID3D12DescriptorHeap;
struct ID3D12GraphicsCommandList;
#endif
/**
 * @brief Renderer type enumeration.
 */
enum class RendererType
{
    Auto,
    OpenGL,
    Vulkan,
    D3D11,
    D3D12
};

/**
 * @brief Texture structure.
 */
struct Texture
{
    unsigned int id = 0; // Texture id
    int width = 0;       // Texture base width
    int height = 0;      // Texture base height
    int mipmaps = 1;     // Mipmap levels, 1 by default
    int format = 0;      // Data format (PixelFormat type)
    bool valid = false;  // Whether the texture is valid and ready to use
};

using Texture2D = Texture;
using TextureCubemap = Texture;

typedef enum
{
    CUBEMAP_LAYOUT_AUTO_DETECT = 0,     // Automatically detect layout type
    CUBEMAP_LAYOUT_LINE_VERTICAL,       // Layout is defined by a vertical line with faces
    CUBEMAP_LAYOUT_LINE_HORIZONTAL,     // Layout is defined by a horizontal line with faces
    CUBEMAP_LAYOUT_CROSS_THREE_BY_FOUR, // Layout is defined by a 3x4 cross with cubemap faces
    CUBEMAP_LAYOUT_CROSS_FOUR_BY_THREE  // Layout is defined by a 4x3 cross with cubemap faces
} CubemapLayout;

#include "Quark3D.hpp"

#define QC_VERSION_MAJOR 1
#define QC_VERSION_MINOR 0
#define QC_VERSION_PATCH 0
#define QC_VERSION_STRING "1.0.0"
#define QC_VERSION (QC_VERSION_MAJOR * 10000 + QC_VERSION_MINOR * 100 + QC_VERSION_PATCH)
/**
 * @brief Render texture structure.
 */
struct RenderTexture2D
{
    unsigned int id = 0;      // Framebuffer ID
    Texture2D texture;        // Color buffer texture
    unsigned int depthId = 0; // Depth buffer ID
};

using RenderTexture = RenderTexture2D;

#include "QuarkImage.hpp"
#include "QuarkUtils.hpp"

/**
 * @brief Font glyph info structure.
 */
struct GlyphInfo
{
    int value = 0;    // Character value (Unicode)
    int offsetX = 0;  // Character offset X when drawing
    int offsetY = 0;  // Character offset Y when drawing
    int advanceX = 0; // Character advance position X
    Image image;      // Character image data
};

/**
 * @brief Font structure.
 */
struct Font
{
    int baseSize = 0;             // Base size (default chars height)
    int glyphCount = 0;           // Number of glyph characters
    int glyphPadding = 0;         // Padding around the glyph characters
    Texture2D texture;            // Texture atlas containing the glyphs
    Rectangle* recs = nullptr;    // Rectangles in texture for the glyphs
    GlyphInfo* glyphs = nullptr;  // Glyphs info data
    bool valid = false;           // Whether the font is valid and ready to use
    uint32_t _rendererFontId = 0; // Internal renderer font handle
};

/**
 * @brief Shader uniform data type enumeration.
 */
typedef enum
{
    SHADER_UNIFORM_FLOAT = 0, // float
    SHADER_UNIFORM_VEC2,      // vec2 (2 float)
    SHADER_UNIFORM_VEC3,      // vec3 (3 float)
    SHADER_UNIFORM_VEC4,      // vec4 (4 float)
    SHADER_UNIFORM_INT,       // int
    SHADER_UNIFORM_IVEC2,     // ivec2 (2 int)
    SHADER_UNIFORM_IVEC3,     // ivec3 (3 int)
    SHADER_UNIFORM_IVEC4,     // ivec4 (4 int)
    SHADER_UNIFORM_UINT,      // unsigned int
    SHADER_UNIFORM_UIVEC2,    // uivec2 (2 unsigned int)
    SHADER_UNIFORM_UIVEC3,    // uivec3 (3 unsigned int)
    SHADER_UNIFORM_UIVEC4,    // uivec4 (4 unsigned int)
    SHADER_UNIFORM_SAMPLER2D  // sampler2D
} ShaderUniformDataType;

/**
 * @brief Shader attribute data type enumeration.
 */
typedef enum
{
    SHADER_ATTRIB_FLOAT = 0, // float
    SHADER_ATTRIB_VEC2,      // vec2 (2 float)
    SHADER_ATTRIB_VEC3,      // vec3 (3 float)
    SHADER_ATTRIB_VEC4       // vec4 (4 float)
} ShaderAttributeDataType;

/**
 * @brief Shader location index enumeration.
 */
typedef enum
{
    SHADER_LOC_VERTEX_POSITION = 0,      // Shader location: vertex attribute: position
    SHADER_LOC_VERTEX_TEXCOORD01,        // Shader location: vertex attribute: texcoord01
    SHADER_LOC_VERTEX_TEXCOORD02,        // Shader location: vertex attribute: texcoord02
    SHADER_LOC_VERTEX_NORMAL,            // Shader location: vertex attribute: normal
    SHADER_LOC_VERTEX_TANGENT,           // Shader location: vertex attribute: tangent
    SHADER_LOC_VERTEX_COLOR,             // Shader location: vertex attribute: color
    SHADER_LOC_MATRIX_MVP,               // Shader location: matrix uniform: model-view-projection
    SHADER_LOC_MATRIX_VIEW,              // Shader location: matrix uniform: view (camera transform)
    SHADER_LOC_MATRIX_PROJECTION,        // Shader location: matrix uniform: projection
    SHADER_LOC_MATRIX_MODEL,             // Shader location: matrix uniform: model (transform)
    SHADER_LOC_MATRIX_NORMAL,            // Shader location: matrix uniform: normal
    SHADER_LOC_VECTOR_VIEW,              // Shader location: vector uniform: view
    SHADER_LOC_COLOR_DIFFUSE,            // Shader location: vector uniform: diffuse color
    SHADER_LOC_COLOR_SPECULAR,           // Shader location: vector uniform: specular color
    SHADER_LOC_COLOR_AMBIENT,            // Shader location: vector uniform: ambient color
    SHADER_LOC_MAP_ALBEDO,               // Shader location: sampler2d texture: albedo (same as: SHADER_LOC_MAP_DIFFUSE)
    SHADER_LOC_MAP_METALNESS,            // Shader location: sampler2d texture: metalness (same as: SHADER_LOC_MAP_SPECULAR)
    SHADER_LOC_MAP_NORMAL,               // Shader location: sampler2d texture: normal
    SHADER_LOC_MAP_ROUGHNESS,            // Shader location: sampler2d texture: roughness
    SHADER_LOC_MAP_OCCLUSION,            // Shader location: sampler2d texture: occlusion
    SHADER_LOC_MAP_EMISSION,             // Shader location: sampler2d texture: emission
    SHADER_LOC_MAP_HEIGHT,               // Shader location: sampler2d texture: heightmap
    SHADER_LOC_MAP_CUBEMAP,              // Shader location: samplerCube texture: cubemap
    SHADER_LOC_MAP_IRRADIANCE,           // Shader location: samplerCube texture: irradiance
    SHADER_LOC_MAP_PREFILTER,            // Shader location: samplerCube texture: prefilter
    SHADER_LOC_MAP_BRDF,                 // Shader location: sampler2d texture: brdf
    SHADER_LOC_VERTEX_BONEIDS,           // Shader location: vertex attribute: bone indices
    SHADER_LOC_VERTEX_BONEWEIGHTS,       // Shader location: vertex attribute: bone weights
    SHADER_LOC_MATRIX_BONETRANSFORMS,    // Shader location: matrix attribute: bone transforms (animation)
    SHADER_LOC_VERTEX_INSTANCETRANSFORM, // Shader location: vertex attribute: instance transforms
    SHADER_LOC_COUNT                     // Total number of shader locations
} ShaderLocationIndex;

/**
 * @brief Shader structure.
 */
struct Shader
{
    unsigned int id = 0;             // Program ID
    int locs[SHADER_LOC_COUNT] = {}; // Uniform locations array
};

/**
 * @brief Camera projection type.
 */
typedef enum
{
    CAMERA_PERSPECTIVE = 0,
    CAMERA_ORTHOGRAPHIC
} CameraProjection;

/**
 * @brief 2D Camera for orthographic projection.
 *
 * Controls view transformation for 2D rendering with pan and zoom.
 */
struct Camera2D
{
    Vec2 offset{0.0f, 0.0f}; // Camera screen offset (center of viewport)
    Vec2 target{0.0f, 0.0f}; // Target position to look at
    float rotation{0.0f};    // Camera rotation in degrees
    float zoom{1.0f};        // Zoom level (1.0 = default)
};

/**
 * @brief 3D Camera for perspective projection.
 *
 * Controls view and projection transformation for 3D rendering.
 */
struct Camera3D
{
    Vec3 position{0.0f, 0.0f, 10.0f}; // Camera position in 3D space
    Vec3 target{0.0f, 0.0f, 0.0f};    // Target position to look at
    Vec3 up{0.0f, 1.0f, 0.0f};        // Camera up vector
    float fovy{45.0f};                // Camera field-of-view Y in degrees
    int projection{0};                // Camera projection: CAMERA_PERSPECTIVE or CAMERA_ORTHOGRAPHIC
};

using Camera = Camera3D;

/**
 * @brief Build the view-projection matrix for a 3D camera.
 * @param camera Camera whose matrix should be calculated.
 * @return Camera view-projection matrix.
 */
inline Mat4 GetCameraMat4(const Camera3D& camera)
{
    return Mat4::lookAt(camera.position, camera.target, camera.up);
}

/**
 * @brief Default vertex shader source code.
 * Implements basic 2D rendering with texture and color attributes.
 */
inline constexpr const char* VERTEX_SHADER_SOURCE = R"(
#version 330 core
layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec4 aColor;

out vec2 vTexCoord;
out vec4 vColor;

uniform vec2 uScreenSize;

void main() {
    vec2 normalized = vec2(
        (aPosition.x / uScreenSize.x) * 2.0 - 1.0,
        1.0 - (aPosition.y / uScreenSize.y) * 2.0
    );

    vTexCoord = aTexCoord;
    vColor = aColor;
    gl_Position = vec4(normalized, 0.0, 1.0);
}
)";

/**
 * @brief Default fragment shader source code.
 * Implements basic textured rendering with color modulation.
 */
inline constexpr const char* FRAGMENT_SHADER_SOURCE = R"(
#version 330 core
in vec2 vTexCoord;
in vec4 vColor;

out vec4 fragColor;

uniform sampler2D uTexture;

void main() {
    fragColor = texture(uTexture, vTexCoord) * vColor;
}
)";

/**
 * @brief Log level type enumeration.
 */
enum class LogLevel
{
    Trace = 0,
    Info,
    Warn,
    Error,
    None,
};

typedef enum
{
    KEY_NULL = 0,
    KEY_APOSTROPHE = 39,
    KEY_COMMA = 44,
    KEY_MINUS = 45,
    KEY_PERIOD = 46,
    KEY_SLASH = 47,
    KEY_ZERO = 48,
    KEY_ONE = 49,
    KEY_TWO = 50,
    KEY_THREE = 51,
    KEY_FOUR = 52,
    KEY_FIVE = 53,
    KEY_SIX = 54,
    KEY_SEVEN = 55,
    KEY_EIGHT = 56,
    KEY_NINE = 57,
    KEY_SEMICOLON = 59,
    KEY_EQUAL = 61,
    KEY_A = 65,
    KEY_B = 66,
    KEY_C = 67,
    KEY_D = 68,
    KEY_E = 69,
    KEY_F = 70,
    KEY_G = 71,
    KEY_H = 72,
    KEY_I = 73,
    KEY_J = 74,
    KEY_K = 75,
    KEY_L = 76,
    KEY_M = 77,
    KEY_N = 78,
    KEY_O = 79,
    KEY_P = 80,
    KEY_Q = 81,
    KEY_R = 82,
    KEY_S = 83,
    KEY_T = 84,
    KEY_U = 85,
    KEY_V = 86,
    KEY_W = 87,
    KEY_X = 88,
    KEY_Y = 89,
    KEY_Z = 90,
    KEY_LEFT_BRACKET = 91,
    KEY_BACKSLASH = 92,
    KEY_RIGHT_BRACKET = 93,
    KEY_GRAVE = 96,
    KEY_SPACE = 32,
    KEY_ESCAPE = 256,
    KEY_ENTER = 257,
    KEY_TAB = 258,
    KEY_BACKSPACE = 259,
    KEY_INSERT = 260,
    KEY_DELETE = 261,
    KEY_RIGHT = 262,
    KEY_LEFT = 263,
    KEY_DOWN = 264,
    KEY_UP = 265,
    KEY_PAGE_UP = 266,
    KEY_PAGE_DOWN = 267,
    KEY_HOME = 268,
    KEY_END = 269,
    KEY_CAPS_LOCK = 280,
    KEY_SCROLL_LOCK = 281,
    KEY_NUM_LOCK = 282,
    KEY_PRINT_SCREEN = 283,
    KEY_PAUSE = 284,
    KEY_F1 = 290,
    KEY_F2 = 291,
    KEY_F3 = 292,
    KEY_F4 = 293,
    KEY_F5 = 294,
    KEY_F6 = 295,
    KEY_F7 = 296,
    KEY_F8 = 297,
    KEY_F9 = 298,
    KEY_F10 = 299,
    KEY_F11 = 300,
    KEY_F12 = 301,
    KEY_LEFT_SHIFT = 340,
    KEY_LEFT_CONTROL = 341,
    KEY_LEFT_ALT = 342,
    KEY_LEFT_SUPER = 343,
    KEY_RIGHT_SHIFT = 344,
    KEY_RIGHT_CONTROL = 345,
    KEY_RIGHT_ALT = 346,
    KEY_RIGHT_SUPER = 347,
    KEY_KB_MENU = 348,
    KEY_KP_0 = 320,
    KEY_KP_1 = 321,
    KEY_KP_2 = 322,
    KEY_KP_3 = 323,
    KEY_KP_4 = 324,
    KEY_KP_5 = 325,
    KEY_KP_6 = 326,
    KEY_KP_7 = 327,
    KEY_KP_8 = 328,
    KEY_KP_9 = 329,
    KEY_KP_DECIMAL = 330,
    KEY_KP_DIVIDE = 331,
    KEY_KP_MULTIPLY = 332,
    KEY_KP_SUBTRACT = 333,
    KEY_KP_ADD = 334,
    KEY_KP_ENTER = 335,
    KEY_KP_EQUAL = 336,
    KEY_BACK = 4,
    KEY_MENU = 5,
    KEY_VOLUME_UP = 24,
    KEY_VOLUME_DOWN = 25
} KeyboardKey;

typedef enum
{
    MOUSE_BUTTON_LEFT = 0,
    MOUSE_BUTTON_RIGHT = 1,
    MOUSE_BUTTON_MIDDLE = 2,
    MOUSE_BUTTON_SIDE = 3,
    MOUSE_BUTTON_EXTRA = 4,
    MOUSE_BUTTON_FORWARD = 5,
    MOUSE_BUTTON_BACK = 6
} MouseButton;

/**
 * @brief Mouse cursor type enumeration.
 */
typedef enum
{
    MOUSE_CURSOR_DEFAULT = 0,       // Default pointer shape
    MOUSE_CURSOR_ARROW = 1,         // Arrow shape
    MOUSE_CURSOR_IBEAM = 2,         // Text writing cursor shape
    MOUSE_CURSOR_CROSSHAIR = 3,     // Cross shape
    MOUSE_CURSOR_POINTING_HAND = 4, // Pointing hand cursor
    MOUSE_CURSOR_RESIZE_EW = 5,     // Horizontal resize/move arrow shape
    MOUSE_CURSOR_RESIZE_NS = 6,     // Vertical resize/move arrow shape
    MOUSE_CURSOR_RESIZE_NWSE = 7,   // Top-left to bottom-right diagonal resize/move arrow shape
    MOUSE_CURSOR_RESIZE_NESW = 8,   // The top-right to bottom-left diagonal resize/move arrow shape
    MOUSE_CURSOR_RESIZE_ALL = 9,    // The omnidirectional resize/move cursor shape
    MOUSE_CURSOR_NOT_ALLOWED = 10   // The operation-not-allowed shape
} MouseCursor;

typedef enum
{
    FLAG_VSYNC_HINT = 0x00000040,
    FLAG_FULLSCREEN_MODE = 0x00000002,
    FLAG_WINDOW_RESIZABLE = 0x00000004,
    FLAG_BORDERLESS_WINDOWED_MODE = 0x00000008,
    FLAG_HIGHDPI = 0x00000020,
    FLAG_MSAA_4X_HINT = 0x00000080,
    FLAG_WINDOW_UNDECORATED = 0x00000100,
    FLAG_WINDOW_HIDDEN = 0x00000200,
    FLAG_WINDOW_MINIMIZED = 0x00000400,
    FLAG_WINDOW_MAXIMIZED = 0x00000800,
    FLAG_WINDOW_TOPMOST = 0x00001000,
    FLAG_WINDOW_ALWAYS_RUN = 0x00002000,
} ConfigFlags;

typedef enum
{
    TEXTURE_FILTER_POINT = 0,       // No filter, pixel approximation
    TEXTURE_FILTER_BILINEAR,        // Linear filtering
    TEXTURE_FILTER_TRILINEAR,       // Trilinear filtering (linear with mipmaps)
    TEXTURE_FILTER_ANISOTROPIC_4X,  // Anisotropic filtering 4x
    TEXTURE_FILTER_ANISOTROPIC_8X,  // Anisotropic filtering 8x
    TEXTURE_FILTER_ANISOTROPIC_16X, // Anisotropic filtering 16x
} TextureFilter;

typedef enum
{
    TEXTURE_WRAP_REPEAT = 0,
    TEXTURE_WRAP_CLAMP = 1,
    TEXTURE_WRAP_MIRROR_REPEAT = 2,
    TEXTURE_WRAP_MIRROR_CLAMP = 3,
} TextureWrap;

typedef enum
{
    BLEND_ALPHA = 0,
    BLEND_ADDITIVE = 1,
    BLEND_MULTIPLIED = 2,
    BLEND_ADD_COLORS = 3,
    BLEND_SUBTRACT_COLORS = 4,
    BLEND_MOD_COLOR = 5,
} BlendMode;

typedef enum
{
    GESTURE_NONE = 0,
    GESTURE_TAP = 1,
    GESTURE_DOUBLETAP = 2,
    GESTURE_HOLD = 4,
    GESTURE_DRAG = 8,
    GESTURE_SWIPE_RIGHT = 16,
    GESTURE_SWIPE_LEFT = 32,
    GESTURE_SWIPE_UP = 64,
    GESTURE_SWIPE_DOWN = 128,
    GESTURE_PINCH_IN = 256,
    GESTURE_PINCH_OUT = 512,
} Gesture;

/**
 * @brief Stage of a touch point during the current frame.
 */
enum ETouchPointPhase
{
    TOUCH_PHASE_BEGAN = 0,
    TOUCH_PHASE_MOVED,
    TOUCH_PHASE_STATIONARY,
    TOUCH_PHASE_ENDED,
    TOUCH_PHASE_CANCELED
};

/**
 * @brief State of one finger on a touch screen.
 */
struct STouchPoint
{
    int m_Id = -1;
    Vec2 m_Position{};
    Vec2 m_Delta{};
    Vec2 m_StartPosition{};
    ETouchPointPhase m_Phase = TOUCH_PHASE_BEGAN;
    float m_Pressure = 0.0f;
};

typedef enum
{
    CAMERA_CUSTOM = 0,
    CAMERA_FREE = 1,
    CAMERA_ORBITAL = 2,
    CAMERA_FIRST_PERSON = 3,
    CAMERA_THIRD_PERSON = 4,
} CameraMode;

typedef enum
{
    FONT_DEFAULT = 0,
    FONT_BITMAP = 1,
    FONT_SDF = 2,
} FontType;

/**
 * @brief Initialize the main application window.
 *
 * @param width Window width in pixels.
 * @param height Window height in pixels.
 * @param pTitle Window title text.
 * @param rendererType Backend to use. Auto tries GetAutoRendererType(false) first and
 *                     GetAutoRendererType(true) if it fails.
 */
QCAPI void InitWindow(int width, int height, const char* pTitle, RendererType rendererType = RendererType::Auto);

struct rAudioBuffer;
struct rAudioProcessor;

typedef void (*AudioCallback)(void* pBufferData, unsigned int frames);
typedef unsigned char* (*LoadFileDataCallback)(const char* pFileName, int* pDataSize);
typedef bool (*SaveFileDataCallback)(const char* pFileName, void* pData, int dataSize);
typedef char* (*LoadFileTextCallback)(const char* pFileName);
typedef bool (*SaveFileTextCallback)(const char* pFileName, char* pText);

struct Wave
{
    unsigned int frameCount = 0;
    unsigned int sampleRate = 0;
    unsigned int sampleSize = 0;
    unsigned int channels = 0;
    void* data = nullptr;
};

struct AudioStream
{
    rAudioBuffer* buffer = nullptr;
    rAudioProcessor* processor = nullptr;
    unsigned int sampleRate = 0;
    unsigned int sampleSize = 0;
    unsigned int channels = 0;
};

struct Sound
{
    AudioStream stream;
    unsigned int frameCount = 0;
};

struct Music
{
    AudioStream stream;
    unsigned int frameCount = 0;
    bool looping = false;
    int ctxType = 0;
    void* ctxData = nullptr;
};

struct VrDeviceInfo
{
    int hResolution = 0;
    int vResolution = 0;
    float hScreenSize = 0.0f;
    float vScreenSize = 0.0f;
    float eyeToScreenDistance = 0.0f;
    float lensSeparationDistance = 0.0f;
    float interpupillaryDistance = 0.0f;
    float lensDistortionValues[4] = {};
    float chromaAbCorrection[4] = {};
};

struct VrStereoConfig
{
    Matrix projection[2];
    Matrix viewOffset[2];
    float leftLensCenter[2] = {};
    float rightLensCenter[2] = {};
    float leftScreenCenter[2] = {};
    float rightScreenCenter[2] = {};
    float scale[2] = {};
    float scaleIn[2] = {};
};

struct AutomationEvent
{
    unsigned int frame = 0;
    unsigned int type = 0;
    int params[4] = {};
};

struct AutomationEventList
{
    unsigned int capacity = 0;
    unsigned int count = 0;
    AutomationEvent* events = nullptr;
};

/**
 * @brief Allocate a block of memory on the heap.
 * @param size Number of bytes to allocate.
 * @return Pointer to the allocated memory block.
 */
QCAPI void* MemAlloc(size_t size);

/**
 * @brief Resize a previously allocated block of memory.
 * @param pPtr Pointer to the memory block to resize.
 * @param size New desired size of the memory block, in bytes.
 * @return Pointer to the resized memory block.
 */
QCAPI void* MemRealloc(void* pPtr, unsigned int size);

/**
 * @brief Free a block of memory previously allocated with MemAlloc/MemRealloc.
 * @param pPtr Pointer to the memory block to free.
 */
QCAPI void MemFree(void* pPtr);

/**
 * @brief Set the requested multisample anti-aliasing sample count (2, 4 or 8; other values disable MSAA).
 *
 * For OpenGL, call this before InitWindow because the sample count is part of the window's pixel format.
 * Vulkan, D3D11 and D3D12 can also apply the setting after initialization.
 *
 * @param samples Requested sample count.
 */
QCAPI void SetMSAASamples(int samples);

/**
 * @brief Which GPU the Vulkan and Direct3D 11 backends render on.
 */
enum GpuPreference
{
    GPU_PREFERENCE_DISPLAY = 0,          ///< The GPU driving the window's monitor (no cross-adapter copy on hybrid laptops).
    GPU_PREFERENCE_HIGH_PERFORMANCE = 1, ///< The most powerful GPU (usually discrete).
    GPU_PREFERENCE_LOW_POWER = 2         ///< The most power-efficient GPU (usually integrated).
};

/**
 * @brief Set which GPU the Vulkan and Direct3D 11 backends use. Call before InitWindow.
 *
 * OpenGL ignores this: the driver chooses its GPU.
 *
 * @param preference One of GpuPreference.
 */
QCAPI void SetGpuPreference(int preference);

/**
 * @brief Get the name of the GPU the active renderer is using, or an empty string before InitWindow.
 */
QCAPI const char* GetRendererGpuName();
/**
 * @brief Set the default texture filtering mode.
 * @param mode Texture filtering mode.
 */
QCAPI void SetTextureFilterMode(TextureFilter mode);

/**
 * @brief Get the currently active rendering backend.
 */
QCAPI RendererType GetCurrentBackend();

/**
 * @brief Get the backend RendererType::Auto picks on this platform.
 *
 * Windows prefers Direct3D 11 and falls back to OpenGL, Linux prefers OpenGL and falls
 * back to Vulkan, macOS prefers Vulkan and falls back to OpenGL.
 *
 * @param fallback False for the preferred backend, true for the one tried when it fails.
 * @return The backend.
 */
QCAPI RendererType GetAutoRendererType(bool fallback);
/**
 * @brief Check if the window should close.
 *
 * @return true if close was requested.
 * @return false if the application should continue running.
 */
QCAPI bool WindowShouldClose();
/**
 * @brief Request that the application close the window on its normal shutdown path.
 */
QCAPI void RequestWindowClose();
/**
 * @brief Cancel a pending window close request.
 */
QCAPI void CancelWindowClose();
/**
 * @brief Close and destroy the application window.
 */
QCAPI void CloseWindow();

#if defined(QC_ENABLE_VULKAN)
/**
 * @brief Get the active Vulkan instance.
 * @return Vulkan instance, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkInstance GetVulkanInstance();
/**
 * @brief Get the active Vulkan physical device.
 * @return Vulkan physical device, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkPhysicalDevice GetVulkanPhysicalDevice();
/**
 * @brief Get the active Vulkan logical device.
 * @return Vulkan device, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkDevice GetVulkanDevice();
/**
 * @brief Get the Vulkan graphics queue family index.
 * @return Queue family index, or UINT32_MAX if unavailable.
 */
QCAPI uint32_t GetVulkanGraphicsQueueFamily();
/**
 * @brief Get the Vulkan graphics queue.
 * @return Vulkan queue, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkQueue GetVulkanGraphicsQueue();
/**
 * @brief Get the descriptor pool used by the Vulkan renderer.
 * @return Vulkan descriptor pool, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkDescriptorPool GetVulkanDescriptorPool();
/**
 * @brief Get the main Vulkan render pass.
 * @return Vulkan render pass, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkRenderPass GetVulkanMainRenderPass();
/**
 * @brief Get the minimum swapchain image count.
 * @return Minimum image count.
 */
QCAPI uint32_t GetVulkanMinImageCount();
/**
 * @brief Get the current Vulkan swapchain image count.
 * @return Current image count.
 */
QCAPI uint32_t GetVulkanImageCount();
/**
 * @brief Get the active Vulkan MSAA sample count.
 * @return Vulkan sample count flags.
 */
QCAPI VkSampleCountFlagBits GetVulkanMSAASamples();
/**
 * @brief Get a Vulkan texture descriptor set.
 * @param textureId QuarkCore texture ID.
 * @return Descriptor set, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkDescriptorSet GetVulkanTextureDescriptorSet(uint32_t textureId);
/**
 * @brief Get the image view of a Vulkan texture.
 * @param textureId QuarkCore texture ID.
 * @return Image view in VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL when sampled, or VK_NULL_HANDLE if unavailable.
 */
QCAPI VkImageView GetVulkanTextureImageView(uint32_t textureId);

using VulkanRenderCallback = void (*)(VkCommandBuffer commandBuffer);
/**
 * @brief Set a callback invoked while recording Vulkan rendering commands.
 * @param pfnCallback Callback function, or nullptr to clear it.
 */
QCAPI void SetVulkanRenderCallback(VulkanRenderCallback pfnCallback);
/**
 * @brief Get the currently registered Vulkan render callback.
 * @return Registered callback, or nullptr if none is set.
 */
QCAPI VulkanRenderCallback GetVulkanRenderCallback();
#endif

#if defined(QC_ENABLE_D3D11)
/**
 * @brief Get the active D3D11 device.
 * @return D3D11 device, or nullptr if unavailable.
 */
QCAPI ID3D11Device* GetD3D11Device();
/**
 * @brief Get the active D3D11 immediate context.
 * @return D3D11 immediate context, or nullptr if unavailable.
 */
QCAPI ID3D11DeviceContext* GetD3D11ImmediateContext();
/**
 * @brief Get the Direct3D 11 shader resource view for a texture.
 * @param textureId QuarkCore texture identifier.
 * @return Shader resource view, or nullptr if the texture is unavailable.
 */
QCAPI ID3D11ShaderResourceView* GetD3D11TextureShaderResourceView(uint32_t textureId);

using D3D11RenderCallback = void (*)(ID3D11DeviceContext* pDeviceContext);
/**
 * @brief Set a callback invoked before the D3D11 frame is presented.
 * @param pfnCallback Callback function, or nullptr to clear it.
 */
QCAPI void SetD3D11RenderCallback(D3D11RenderCallback pfnCallback);
/**
 * @brief Get the currently registered D3D11 render callback.
 * @return Registered callback, or nullptr if none is set.
 */
QCAPI D3D11RenderCallback GetD3D11RenderCallback();
#endif

#if defined(QC_ENABLE_D3D12)
/**
 * @brief Get the active D3D12 device.
 * @return D3D12 device, or nullptr if unavailable.
 */
QCAPI ID3D12Device* GetD3D12Device();
/**
 * @brief Get the D3D12 direct command queue used by the renderer.
 * @return Command queue, or nullptr if unavailable.
 */
QCAPI ID3D12CommandQueue* GetD3D12CommandQueue();
/**
 * @brief Get the shader-visible CBV/SRV/UAV descriptor heap bound while the renderer records.
 * @return Descriptor heap, or nullptr if unavailable.
 */
QCAPI ID3D12DescriptorHeap* GetD3D12ShaderResourceHeap();
/**
 * @brief Allocate one descriptor from the shader-visible heap for external use.
 * @param pCpuHandle Receives the CPU descriptor handle value.
 * @param pGpuHandle Receives the GPU descriptor handle value.
 * @return True if a descriptor was allocated.
 */
QCAPI bool AllocateD3D12ShaderResourceDescriptor(uint64_t* pCpuHandle, uint64_t* pGpuHandle);
/**
 * @brief Release a descriptor allocated with AllocateD3D12ShaderResourceDescriptor.
 * @param cpuHandle CPU descriptor handle value returned by the allocation.
 */
QCAPI void FreeD3D12ShaderResourceDescriptor(uint64_t cpuHandle);
/**
 * @brief Get the GPU descriptor handle of a texture's shader resource view.
 * @param textureId QuarkCore texture identifier.
 * @return GPU descriptor handle value, or 0 if the texture is unavailable.
 */
QCAPI uint64_t GetD3D12TextureGpuDescriptor(uint32_t textureId);
/**
 * @brief Get the number of frames the D3D12 renderer keeps in flight.
 * @return Frames in flight.
 */
QCAPI int GetD3D12FramesInFlight();

using D3D12RenderCallback = void (*)(ID3D12GraphicsCommandList* pCommandList);
/**
 * @brief Set a callback invoked before the D3D12 frame is presented.
 *
 * The command list targets the resolved back buffer without a depth-stencil view.
 *
 * @param pfnCallback Callback function, or nullptr to clear it.
 */
QCAPI void SetD3D12RenderCallback(D3D12RenderCallback pfnCallback);
/**
 * @brief Get the currently registered D3D12 render callback.
 * @return Registered callback, or nullptr if none is set.
 */
QCAPI D3D12RenderCallback GetD3D12RenderCallback();
#endif

using NativeEventCallback = void (*)(const SDL_Event* pEvent);
QCAPI void SetNativeEventCallback(NativeEventCallback pfnCallback);

/**
 * @brief Set window title text.
 *
 * @param pTitle New window title.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowTitle(const char* pTitle);
/**
 * @brief Get current window title.
 *
 * @return Pointer to window title string.
 */
QCAPI const char* GetWindowTitle();
/**
 * @brief Set window position.
 *
 * @param x Window X position.
 * @param y Window Y position.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowPosition(int x, int y);
/**
 * @brief Get current window position.
 *
 * @return Window position as Vec2i.
 */
QCAPI Vec2i GetWindowPosition();
/**
 * @brief Set window size.
 *
 * @param width New window width.
 * @param height New window height.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowSize(int width, int height);
/**
 * @brief Get current window size.
 *
 * @return Window size as Vec2i.
 */
QCAPI Vec2i GetWindowSize();
/**
 * @brief Get current window size in pixels.
 *
 * @return Pixel size as Vec2i.
 */
QCAPI Vec2i GetWindowSizeInPixels();
/**
 * @brief Set minimum allowed window size.
 *
 * @param width Minimum width.
 * @param height Minimum height.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowMinimumSize(int width, int height);
/**
 * @brief Get minimum window size.
 *
 * @return Minimum size as Vec2i.
 */
QCAPI Vec2i GetWindowMinimumSize();
/**
 * @brief Set maximum allowed window size.
 *
 * @param width Maximum width.
 * @param height Maximum height.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowMaximumSize(int width, int height);
/**
 * @brief Get maximum window size.
 *
 * @return Maximum size as Vec2i.
 */
QCAPI Vec2i GetWindowMaximumSize();
/**
 * @brief Set window resizable flag.
 *
 * @param resizable Resizable flag.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowResizable(bool resizable);
/**
 * @brief Set window bordered flag.
 *
 * @param bordered Bordered flag.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowBordered(bool bordered);
/**
 * @brief Set window fullscreen mode.
 *
 * @param fullscreen Fullscreen flag.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetWindowFullscreen(bool fullscreen);
/**
 * @brief Toggle window fullscreen mode.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool ToggleFullscreen();
/**
 * @brief Show the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool ShowWindow();
/**
 * @brief Hide the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool HideWindow();
/**
 * @brief Raise the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool RaiseWindow();
/**
 * @brief Maximize the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool MaximizeWindow();
/**
 * @brief Minimize the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool MinimizeWindow();
/**
 * @brief Restore the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool RestoreWindow();
/**
 * @brief Sync the window.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SyncWindow();
/**
 * @brief Check if the window is in fullscreen mode.
 *
 * @return true if the window is fullscreen.
 * @return false otherwise.
 */
QCAPI bool IsWindowFullscreen();
/**
 * @brief Check if the window is hidden.
 *
 * @return true if the window is hidden.
 * @return false otherwise.
 */
QCAPI bool IsWindowHidden();
/**
 * @brief Check if the window is minimized.
 *
 * @return true if the window is minimized.
 * @return false otherwise.
 */
QCAPI bool IsWindowMinimized();
/**
 * @brief Check if the window is maximized.
 *
 * @return true if the window is maximized.
 * @return false otherwise.
 */
QCAPI bool IsWindowMaximized();
/**
 * @brief Check if the window is focused.
 *
 * @return true if the window is focused.
 * @return false otherwise.
 */
QCAPI bool IsWindowFocused();
/**
 * @brief Check if the window is in focus.
 *
 * @return true if the window is in focus.
 * @return false otherwise.
 */
QCAPI bool IsWindowMouseFocused();
/**
 * @brief Check if the window is resizable.
 *
 * @return true if the window is resizable.
 * @return false otherwise.
 */
QCAPI bool IsWindowResizable();
/**
 * @brief Check if the window is borderless.
 *
 * @return true if the window is borderless.
 * @return false otherwise.
 */
QCAPI bool IsWindowBorderless();
/**
 * @brief Get the display scale of the window.
 *
 * @return Display scale as a float.
 */
QCAPI float GetWindowDisplayScale();
/**
 * @brief Get the pixel density of the window.
 *
 * @return Pixel density as a float.
 */
QCAPI float GetWindowPixelDensity();
/**
 * @brief Set the icon for the window.
 *
 * @param image Icon image (RGBA 32bit).
 */
QCAPI void SetWindowIcon(Image image);

using TraceLogCallback = void (*)(LogLevel level, const char* pMessage);

/**
 * @brief Check whether the window was resized since the last event pump.
 * @return true if a resize event has occurred.
 */
QCAPI bool IsWindowResized();
/**
 * @brief Check whether a window state flag is active.
 * @param flag SDL window flag bitmask value.
 * @return true if the flag is set.
 */
QCAPI bool IsWindowState(unsigned int flag);
/**
 * @brief Set the current window state using a flag bitmask.
 * @param flags Bitmask of SDL flags to enable.
 */
QCAPI void SetWindowState(unsigned int flags);
/**
 * @brief Clear the current window state using a flag bitmask.
 * @param flags Bitmask of SDL flags to disable.
 */
QCAPI void ClearWindowState(unsigned int flags);
/**
 * @brief Toggle borderless windowed mode.
 */
QCAPI void ToggleBorderlessWindowed();
/**
 * @brief Set the window icon from an array of images.
 * @param pImages Array of images.
 * @param count Number of images.
 */
QCAPI void SetWindowIcons(Image* pImages, int count);
/**
 * @brief Move the window to a specific monitor.
 * @param monitor Monitor index.
 */
QCAPI void SetWindowMonitor(int monitor);
/**
 * @brief Set the window opacity.
 * @param opacity Opacity value in the range [0.0, 1.0].
 */
QCAPI void SetWindowOpacity(float opacity);
/**
 * @brief Focus the window.
 */
QCAPI void SetWindowFocused();
/**
 * @brief Get current render width in pixels.
 * @return Render width.
 */
QCAPI int GetRenderWidth();
/**
 * @brief Get current render height in pixels.
 * @return Render height.
 */
QCAPI int GetRenderHeight();
/**
 * @brief Get the number of available monitors.
 * @return Number of monitors.
 */
QCAPI int GetMonitorCount();
/**
 * @brief Get the current monitor index.
 * @return Current monitor index.
 */
QCAPI int GetCurrentMonitor();
/**
 * @brief Get the monitor position in desktop coordinates.
 * @param monitor Monitor index.
 * @return Monitor position as Vec2.
 */
QCAPI Vec2 GetMonitorPosition(int monitor);
/**
 * @brief Get the monitor width.
 * @param monitor Monitor index.
 * @return Width in pixels.
 */
QCAPI int GetMonitorWidth(int monitor);
/**
 * @brief Get the monitor height.
 * @param monitor Monitor index.
 * @return Height in pixels.
 */
QCAPI int GetMonitorHeight(int monitor);
/**
 * @brief Get the monitor physical width.
 * @param monitor Monitor index.
 * @return Physical width in millimetres.
 */
QCAPI int GetMonitorPhysicalWidth(int monitor);
/**
 * @brief Get the monitor physical height.
 * @param monitor Monitor index.
 * @return Physical height in millimetres.
 */
QCAPI int GetMonitorPhysicalHeight(int monitor);
/**
 * @brief Get the name of the monitor.
 * @param monitor Monitor index.
 * @return Monitor name string.
 */
QCAPI const char* GetMonitorName(int monitor);
/**
 * @brief Set the clipboard text.
 * @param pText Text to copy.
 */
QCAPI void SetClipboardText(const char* pText);
/**
 * @brief Get the clipboard text.
 * @return Clipboard text, or empty string if unavailable.
 */
QCAPI const char* GetClipboardText();
/**
 * @brief Get the clipboard image.
 * @return Empty image if clipboard doesn't contain an image.
 */
QCAPI Image GetClipboardImage();
/**
 * @brief Set config flags that apply to the current window.
 * @param flags Flag bitmask.
 */
QCAPI void SetConfigFlags(unsigned int flags);
/**
 * @brief Swap the screen buffer.
 */
QCAPI void SwapScreenBuffer();
/**
 * @brief Poll and process pending input events.
 */
QCAPI void PollInputEvents();
/**
 * @brief Save a screenshot to a file.
 * @param pFileName Output image name.
 */
QCAPI void TakeScreenshot(const char* pFileName);
/**
 * @brief Open a URL in the default browser.
 * @param pUrl URL string.
 */
QCAPI bool OpenURL(const char* pUrl);
/**
 * @brief Register a custom trace log callback.
 * @param pfnCallback Callback function or nullptr to disable.
 */
QCAPI void SetTraceLogCallback(TraceLogCallback pfnCallback);
/**
 * @brief Get the refresh rate of the current monitor.
 * @return Refresh rate in hertz.
 */
QCAPI float GetCurrentMonitorRefreshRate();
/**
 * @brief Get the default font.
 * @return Default font object.
 */
QCAPI Font GetDefaultFont();
/**
 * @brief Get a shader attribute location by name.
 * @param shader Shader to query.
 * @param pAttribName Attribute name.
 * @return Attribute location, or -1 if it is not found.
 */
QCAPI int GetShaderAttributeLocation(const Shader& shader, const char* pAttribName);
/**
 * @brief Set the active logging level.
 * @param level Logging level to use.
 */
QCAPI void SetLogLevel(LogLevel level);

/**
 * @brief Get the underlying SDL window.
 *
 * @return Pointer to the SDL window.
 */
QCAPI SDL_Window* GetNativeWindow();

/**
 * @brief Get the native SDL window handle.
 * @return Pointer to the SDL window.
 */
inline SDL_Window* GetWindowHandle(void)
{
    return GetNativeWindow();
}
/**
 * @brief Set the minimum window dimensions.
 * @param width Minimum width in pixels.
 * @param height Minimum height in pixels.
 * @return true if the operation succeeds.
 */
inline bool SetWindowMinSize(int width, int height)
{
    return SetWindowMinimumSize(width, height);
}
/**
 * @brief Set the maximum window dimensions.
 * @param width Maximum width in pixels.
 * @param height Maximum height in pixels.
 * @return true if the operation succeeds.
 */
inline bool SetWindowMaxSize(int width, int height)
{
    return SetWindowMaximumSize(width, height);
}
/**
 * @brief Get the window's display scale.
 * @return Display scale factor.
 */
inline float GetWindowScaleDPI(void)
{
    return GetWindowDisplayScale();
}
/**
 * @brief Get the refresh rate of a monitor as an integer.
 * @param monitor Monitor index (the current monitor is used).
 * @return Refresh rate in hertz.
 */
inline int GetMonitorRefreshRate(int monitor)
{
    (void)monitor;
    return static_cast<int>(std::lround(static_cast<double>(GetCurrentMonitorRefreshRate())));
}
/**
 * @brief Get the default font.
 * @return Default font object.
 */
inline Font GetFontDefault(void)
{
    return GetDefaultFont();
}
/**
 * @brief Get a shader attribute location by name.
 * @param shader Shader to query.
 * @param pAttribName Attribute name.
 * @return Attribute location, or -1 if it is not found.
 */
inline int GetShaderLocationAttrib(const Shader& shader, const char* pAttribName)
{
    return GetShaderAttributeLocation(shader, pAttribName);
}
/**
 * @brief Set the log level using a raylib-compatible integer value.
 * @param logLevel Integer log level to map to a QuarkCore logging level.
 */
inline void SetTraceLogLevel(int logLevel)
{
    switch (logLevel)
    {
    case 0:
    case 1:
    case 2:
        SetLogLevel(LogLevel::Trace);
        break;
    case 3:
        SetLogLevel(LogLevel::Info);
        break;
    case 4:
        SetLogLevel(LogLevel::Warn);
        break;
    case 5:
        SetLogLevel(LogLevel::Error);
        break;
    default:
        SetLogLevel(LogLevel::None);
        break;
    }
}

/**
 * @brief Get the underlying SDL GL context.
 *
 * @return Pointer to the SDL GL context.
 */
QCAPI SDL_GLContext GetNativeContext();

/**
 * @brief Start text input.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool StartTextInput();
/**
 * @brief Stop text input.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool StopTextInput();
/**
 * @brief Check if text input is active.
 *
 * @return true if text input is active.
 * @return false otherwise.
 */
QCAPI bool IsTextInputActive();

/**
 * @brief Set the log level.
 *
 * @param level Log level.
 */
QCAPI void SetLogLevel(LogLevel level);
/**
 * @brief Trace a log message.
 *
 * @param level Log level.
 * @param logType Log type.
 * @param message Log message.
 */
QCAPI void TraceLog(LogLevel level, const char* pLogType, const char* pMessage);
/**
 * @brief Format a text string.
 *
 * @param format Format string (printf-style).
 * @param ... Format arguments.
 * @return Pointer to formatted string.
 */
QCAPI const char* TextFormat(const char* pFormat, ...);

/**
 * @brief Copy one string to another, returns bytes copied.
 * @param dst Destination string.
 * @param src Source string.
 * @return Number of bytes copied.
 */
QCAPI int TextCopy(char* pDst, const char* pSrc);

/**
 * @brief Check if two strings are equal.
 * @param text1 First string.
 * @param text2 Second string.
 * @return True if text1 and text2 are equal.
 */
QCAPI bool TextIsEqual(const char* pText1, const char* pText2);

/**
 * @brief Get text length in bytes, checks for '\0' ending.
 * @param text Text string.
 * @return Length of the text.
 */
QCAPI unsigned int TextLength(const char* pText);

/**
 * @brief Get a piece of a text string.
 * @param text Source text.
 * @param position Start position.
 * @param length Desired length.
 * @return Pointer to a static substring buffer.
 */
QCAPI const char* TextSubtext(const char* pText, int position, int length);

/**
 * @brief Remove all whitespace from a text string.
 * @param text Text string.
 * @return Pointer to a static buffer without spaces.
 */
QCAPI const char* TextRemoveSpaces(const char* pText);

/**
 * @brief Get the text between two markers (allocated, release with MemFree).
 * @param text Source text.
 * @param begin Start marker.
 * @param end End marker.
 * @return Allocated substring, or NULL if markers not found.
 */
QCAPI char* GetTextBetween(const char* pText, const char* pBegin, const char* pEnd);

/**
 * @brief Replace all occurrences of a string within text (allocated, release with MemFree).
 * @param text Source text.
 * @param search String to search.
 * @param replacement Replacement string.
 * @return Allocated result, or NULL if search not found.
 */
QCAPI char* TextReplace(const char* pText, const char* pSearch, const char* pReplacement);

/**
 * @brief Replace occurrences of a string within text, always allocating (release with MemFree).
 * @param text Source text.
 * @param search String to search (may be NULL/empty for a copy).
 * @param replacement Replacement string.
 * @return Always-allocated result.
 */
QCAPI char* TextReplaceAlloc(const char* pText, const char* pSearch, const char* pReplacement);

/**
 * @brief Replace the text between two markers, inclusive (allocated, release with MemFree).
 * @param text Source text.
 * @param begin Start marker.
 * @param end End marker.
 * @param replacement Replacement string.
 * @return Allocated result, or NULL if markers not found.
 */
QCAPI char* TextReplaceBetween(const char* pText, const char* pBegin, const char* pEnd, const char* pReplacement);

/**
 * @brief Replace the text between two markers, always allocating (release with MemFree).
 * @param text Source text.
 * @param begin Start marker.
 * @param end End marker.
 * @param replacement Replacement string.
 * @return Always-allocated result.
 */
QCAPI char* TextReplaceBetweenAlloc(const char* pText, const char* pBegin, const char* pEnd, const char* pReplacement);

/**
 * @brief Insert a string into text at a position (allocated, release with MemFree).
 * @param text Source text.
 * @param insert String to insert.
 * @param position Insertion position.
 * @return Allocated result, or NULL on invalid input.
 */
QCAPI char* TextInsert(const char* pText, const char* pInsert, int position);

/**
 * @brief Insert a string into text at a position, always allocating (release with MemFree).
 * @param text Source text.
 * @param insert String to insert.
 * @param position Insertion position.
 * @return Always-allocated result.
 */
QCAPI char* TextInsertAlloc(const char* pText, const char* pInsert, int position);

/**
 * @brief Join a list of strings with a delimiter (allocated, release with MemFree).
 * @param textList Array of strings.
 * @param count Number of strings.
 * @param delimiter Delimiter string.
 * @return Allocated joined string.
 */
QCAPI char* TextJoin(char** ppTextList, int count, const char* pDelimiter);

/**
 * @brief Split a text string into an array of tokens (release with MemFree per token and the array).
 * @param text Text to split.
 * @param delimiter Delimiter character.
 * @param count Output number of tokens.
 * @return Allocated array of allocated tokens.
 */
QCAPI char** TextSplit(const char* pText, char delimiter, int* pCount);

/**
 * @brief Append text at the current position and advance the position.
 * @param text Destination text (mutable).
 * @param append String to append.
 * @param position Position to append at (in/out).
 */
QCAPI void TextAppend(char* pText, const char* pAppend, int* pPosition);

/**
 * @brief Find the index of the first occurrence of a string within text.
 * @param text Text to search in.
 * @param search String to search for.
 * @return Index of the match, or -1 if not found.
 */
QCAPI int TextFindIndex(const char* pText, const char* pSearch);

/**
 * @brief Convert text to upper case (static buffer).
 * @param text Text to convert.
 * @return Pointer to a static buffer.
 */
QCAPI const char* TextToUpper(const char* pText);

/**
 * @brief Convert text to lower case (static buffer).
 * @param text Text to convert.
 * @return Pointer to a static buffer.
 */
QCAPI const char* TextToLower(const char* pText);

/**
 * @brief Convert text to PascalCase (static buffer).
 * @param text Text to convert.
 * @return Pointer to a static buffer.
 */
QCAPI const char* TextToPascal(const char* pText);

/**
 * @brief Convert text to snake_case (static buffer).
 * @param text Text to convert.
 * @return Pointer to a static buffer.
 */
QCAPI const char* TextToSnake(const char* pText);

/**
 * @brief Convert text to camelCase (static buffer).
 * @param text Text to convert.
 * @return Pointer to a static buffer.
 */
QCAPI const char* TextToCamel(const char* pText);

/**
 * @brief Get the integer value from a text string.
 * @param text Text to parse.
 * @return Integer value.
 */
QCAPI int TextToInteger(const char* pText);

/**
 * @brief Get the float value from a text string.
 * @param text Text to parse.
 * @return Float value.
 */
QCAPI float TextToFloat(const char* pText);

/**
 * @brief Load an array of lines from a text (release with UnloadTextLines).
 * @param text Text to split into lines.
 * @param count Output number of lines.
 * @return Allocated array of allocated line strings.
 */
QCAPI char** LoadTextLines(const char* pText, int* pCount);

/**
 * @brief Unload an array of lines loaded with LoadTextLines.
 * @param text Array of line strings.
 * @param lineCount Number of lines.
 */
QCAPI void UnloadTextLines(char** ppText, int lineCount);

/**
 * @brief Set the target FPS.
 *
 * @param fps Target FPS.
 */
QCAPI void SetTargetFPS(int fps);
/**
 * @brief Enable or disable vertical synchronization (VSync).
 *
 * @param enabled True to enable VSync, false to disable.
 * @return true on success.
 * @return false on failure.
 */
QCAPI bool SetVSync(bool enabled);
/**
 * @brief Get the frame time.
 *
 * @return Frame time as a float.
 */
QCAPI float GetFrameTime();
/**
 * @brief Get the delta time.
 *
 * @return Delta time as a float.
 */
QCAPI float GetDeltaTime();
/**
 * @brief Get the current FPS.
 *
 * @return Current FPS as an integer.
 */
QCAPI int GetFPS();
/**
 * @brief Get the current time.
 *
 * @return Current time as a double.
 */
QCAPI double GetTime();
/**
 * @brief Get the screen width.
 *
 * @return Screen width as an integer.
 */
QCAPI int GetScreenWidth();
/**
 * @brief Get the screen height.
 *
 * @return Screen height as an integer.
 */
QCAPI int GetScreenHeight();
/**
 * @brief Get the current monitor refresh rate.
 *
 * @return Refresh rate in Hz as a float.
 */
QCAPI float GetCurrentMonitorRefreshRate();

/**
 * @brief Check if a key is pressed.
 *
 * @param key Key to check.
 * @return true if the key is pressed.
 * @return false otherwise.
 */
QCAPI bool IsKeyDown(KeyboardKey key);
/**
 * @brief Check if a key was just pressed.
 *
 * @param key Key to check.
 * @return true if the key was just pressed.
 * @return false otherwise.
 */
QCAPI bool IsKeyPressed(KeyboardKey key);
/**
 * @brief Check if a mouse button is pressed.
 *
 * @param button Button to check.
 * @return true if the button is pressed.
 * @return false otherwise.
 */
QCAPI bool IsMouseButtonDown(MouseButton button);
/**
 * @brief Check if a mouse button was just pressed.
 *
 * @param button Button to check.
 * @return true if the button was just pressed.
 * @return false otherwise.
 */
QCAPI bool IsMouseButtonPressed(MouseButton button);
/**
 * @brief Check if a mouse button was just released.
 *
 * @param button Button to check.
 * @return true if the button was just released.
 * @return false otherwise.
 */
QCAPI bool IsMouseButtonReleased(MouseButton button);
/**
 * @brief Check if a mouse button is NOT pressed.
 *
 * @param button Button to check.
 * @return true if the button is NOT pressed.
 * @return false otherwise.
 */
QCAPI bool IsMouseButtonUp(MouseButton button);
/**
 * @brief Get the mouse position.
 *
 * @return Mouse position as a Vec2.
 */
QCAPI Vec2 GetMousePosition();
/**
 * @brief Get the horizontal mouse position as an integer.
 * @return Mouse X coordinate in pixels.
 */
inline int GetMouseX()
{
    return static_cast<int>(GetMousePosition().x);
}
/**
 * @brief Get the vertical mouse position as an integer.
 * @return Mouse Y coordinate in pixels.
 */
inline int GetMouseY()
{
    return static_cast<int>(GetMousePosition().y);
}

/**
 * @brief Check whether a key is currently in its repeat-pressed state.
 * @param key Key code to check.
 * @return true if the key press is repeating.
 */
QCAPI bool IsKeyPressedRepeat(int key);
/**
 * @brief Get the display name for a key.
 * @param key Key code.
 * @return Key name string, or an empty string if unavailable.
 */
QCAPI const char* GetKeyName(int key);
/**
 * @brief Get the X coordinate of the primary touch point.
 * @return Touch X coordinate.
 */
QCAPI int GetTouchX(void);
/**
 * @brief Get the Y coordinate of the primary touch point.
 * @return Touch Y coordinate.
 */
QCAPI int GetTouchY(void);
/**
 * @brief Get the position of a touch point.
 * @param index Touch point index.
 * @return Touch position in screen coordinates.
 */
QCAPI Vec2 GetTouchPosition(int index);
/**
 * @brief Get the identifier of a touch point.
 * @param index Touch point index.
 * @return Touch point identifier.
 */
QCAPI int GetTouchPointId(int index);
/**
 * @brief Get the number of active touch points.
 * @return Active touch point count.
 */
QCAPI int GetTouchPointCount(void);
/**
 * @brief Get a touch point, including fingers that were lifted this frame.
 * @param index Touch point index, from 0 to GetTouchPointCount() - 1.
 * @return Touch point state, or a point with id -1 when the index is out of range.
 */
QCAPI STouchPoint GetTouchPoint(int index);
/**
 * @brief Check whether a touch screen is connected.
 * @return true if at least one touch device is available.
 */
QCAPI bool IsTouchAvailable(void);
/**
 * @brief Enable the selected gesture types.
 * @param flags Bitmask of gesture types to enable.
 */
QCAPI void SetGesturesEnabled(unsigned int flags);
/**
 * @brief Check whether a specified gesture was detected.
 * @param gesture Gesture type to check.
 * @return true if the gesture was detected.
 */
QCAPI bool IsGestureDetected(unsigned int gesture);
/**
 * @brief Get the most recently detected gesture type.
 * @return Detected gesture identifier.
 */
QCAPI int GetGestureDetected(void);
/**
 * @brief Get the duration of the current hold gesture.
 * @return Hold duration in seconds.
 */
QCAPI float GetGestureHoldDuration(void);
/**
 * @brief Get the movement vector of the current drag gesture.
 * @return Drag movement vector.
 */
QCAPI Vec2 GetGestureDragVector(void);
/**
 * @brief Get the angle of the current drag gesture.
 * @return Drag angle in radians.
 */
QCAPI float GetGestureDragAngle(void);
/**
 * @brief Get the movement vector of the current pinch gesture.
 * @return Pinch movement vector.
 */
QCAPI Vec2 GetGesturePinchVector(void);
/**
 * @brief Get the angle of the current pinch gesture.
 * @return Pinch angle in radians.
 */
QCAPI float GetGesturePinchAngle(void);
/**
 * @brief Update a camera using a selected camera control mode.
 * @param camera Camera to update.
 * @param mode Camera control mode.
 */
QCAPI void UpdateCamera(Camera3D* pCamera, int mode);
/**
 * @brief Update a camera using explicit movement, rotation, and zoom inputs.
 * @param camera Camera to update.
 * @param movement Camera movement vector.
 * @param rotation Camera rotation angles in radians.
 * @param zoom Zoom change.
 */
QCAPI void UpdateCameraPro(Camera3D* pCamera, Vec2 movement, Vec3 rotation, float zoom);
/**
 * @brief Build the view matrix for a 3D camera.
 * @param camera Camera configuration.
 * @return Camera view matrix.
 */
QCAPI Mat4 GetCameraMatrix(Camera3D camera);
/**
 * @brief Build the view matrix for a 2D camera.
 * @param camera Camera configuration.
 * @return Camera view matrix.
 */
QCAPI Mat4 GetCameraMatrix2D(Camera2D camera);
/**
 * @brief Begin rendering with a blend mode.
 * @param mode Blend mode identifier.
 */
QCAPI void BeginBlendMode(int mode);
/**
 * @brief End the current blend mode.
 */
QCAPI void EndBlendMode(void);
/**
 * @brief Begin drawing within a rectangular scissor region.
 * @param x Scissor region X coordinate.
 * @param y Scissor region Y coordinate.
 * @param width Scissor region width.
 * @param height Scissor region height.
 */
QCAPI void BeginScissorMode(int x, int y, int width, int height);
/**
 * @brief End the current scissor region.
 */
QCAPI void EndScissorMode(void);
/**
 * @brief Begin drawing with a stencil test and stencil write.
 * A pixel passes when (reference & compareMask) == (stencil & compareMask); a passing pixel stores
 * reference & writeMask into the stencil bits selected by writeMask. Fragments with zero alpha are discarded,
 * so a textured draw writes the stencil only where its texture is visible.
 * @param reference Stencil reference value (0-255).
 * @param compareMask Stencil bits compared by the test; 0 lets every pixel pass.
 * @param writeMask Stencil bits written by passing pixels; 0 leaves the stencil unchanged.
 * @param colorWrite Whether passing pixels also write color.
 */
QCAPI void BeginStencilMode(int reference, int compareMask, int writeMask, bool colorWrite);
/**
 * @brief End the current stencil mode.
 */
QCAPI void EndStencilMode(void);
/**
 * @brief Begin fading 2D drawing toward the edges of a rectangle.
 * A pixel's alpha is multiplied by clamp(distance to the nearer left or right edge / softnessX, 0, 1)
 * and by the same factor for the top and bottom edges with softnessY. A softness of 0 on an axis makes that
 * axis a hard edge. Pixels outside the rectangle get alpha 0. Only built-in 2D shaders apply the fade.
 * @param rect Rectangle in render-target pixels, after the 2D camera, like BeginScissorMode.
 * @param softnessX Fade width in pixels at the left and right edges.
 * @param softnessY Fade width in pixels at the top and bottom edges.
 */
QCAPI void BeginSoftClipMode(Rectangle rect, float softnessX, float softnessY);
/**
 * @brief End the current soft clip mode.
 */
QCAPI void EndSoftClipMode(void);
/**
 * @brief Set the filtering mode for a texture.
 * @param texture Texture to configure.
 * @param filter Texture filter identifier.
 */
QCAPI void SetTextureFilter(Texture2D texture, TextureFilter filter);
/**
 * @brief Set the wrapping mode for a texture.
 * @param texture Texture to configure.
 * @param wrap Texture wrapping identifier.
 */
QCAPI void SetTextureWrap(Texture2D texture, int wrap);

/**
 * @brief Initialize the audio device and its playback resources.
 */
QCAPI void InitAudioDevice(void);
/**
 * @brief Shut down the audio device and release its resources.
 */
QCAPI void CloseAudioDevice(void);
/**
 * @brief Check whether the audio device is initialized and available.
 * @return true if the audio device is ready.
 */
QCAPI bool IsAudioDeviceReady(void);
/**
 * @brief Set the master audio output volume.
 * @param volume Master volume, typically in the range [0.0, 1.0].
 */
QCAPI void SetMasterVolume(float volume);
/**
 * @brief Get the master audio output volume.
 * @return Current master volume.
 */
QCAPI float GetMasterVolume(void);
/**
 * @brief Load a waveform from a file.
 * @param fileName Path to the audio file.
 * @return Loaded waveform, or an empty waveform on failure.
 */
QCAPI Wave LoadWave(const char* pFileName);
/**
 * @brief Load a waveform from encoded memory data.
 * @param fileType File extension or data format identifier.
 * @param fileData Encoded audio data.
 * @param dataSize Size of the encoded data in bytes.
 * @return Loaded waveform, or an empty waveform on failure.
 */
QCAPI Wave LoadWaveFromMemory(const char* pFileType, const unsigned char* pFileData, int dataSize);
/**
 * @brief Convert waveform samples to a floating-point array.
 * @param wave Waveform to convert.
 * @return Allocated sample array, or nullptr if conversion fails.
 */
QCAPI float* LoadWaveSamples(Wave wave);
/**
 * @brief Load a sound from a file.
 * @param fileName Path to the audio file.
 * @return Loaded sound, or an invalid sound on failure.
 */
QCAPI Sound LoadSound(const char* pFileName);
/**
 * @brief Create a sound from a waveform.
 * @param wave Source waveform.
 * @return Loaded sound, or an invalid sound on failure.
 */
QCAPI Sound LoadSoundFromWave(Wave wave);
/**
 * @brief Create an alias that shares the source sound's audio data.
 * @param source Sound to alias.
 * @return Sound alias.
 */
QCAPI Sound LoadSoundAlias(Sound source);
/**
 * @brief Replace audio data in a sound buffer.
 * @param sound Sound to update.
 * @param data New sample data.
 * @param frameCount Number of audio frames supplied.
 */
QCAPI void UpdateSound(Sound sound, const void* pData, int frameCount);
/**
 * @brief Unload waveform data and release its resources.
 * @param wave Waveform to unload.
 */
QCAPI void UnloadWave(Wave wave);
/**
 * @brief Unload a sound and release its resources.
 * @param sound Sound to unload.
 */
QCAPI void UnloadSound(Sound sound);
/**
 * @brief Unload a sound alias without unloading its source sound.
 * @param alias Sound alias to unload.
 */
QCAPI void UnloadSoundAlias(Sound alias);
/**
 * @brief Export a waveform to an audio file.
 * @param wave Waveform to export.
 * @param fileName Destination file path.
 * @return true if the waveform was exported successfully.
 */
QCAPI bool ExportWave(Wave wave, const char* pFileName);
/**
 * @brief Export waveform samples as source code.
 * @param wave Waveform to export.
 * @param fileName Destination source file path.
 * @return true if the file was written successfully.
 */
QCAPI bool ExportWaveAsCode(Wave wave, const char* pFileName);
/**
 * @brief Create a copy of a waveform and its sample data.
 * @param wave Waveform to copy.
 * @return Independent waveform copy.
 */
QCAPI Wave WaveCopy(Wave wave);
/**
 * @brief Crop a waveform to an inclusive frame range.
 * @param wave Waveform to modify.
 * @param initFrame First frame to keep.
 * @param finalFrame Last frame to keep.
 */
QCAPI void WaveCrop(Wave* pWave, int initFrame, int finalFrame);
/**
 * @brief Convert a waveform to the requested audio format.
 * @param wave Waveform to modify.
 * @param sampleRate Target sample rate in hertz.
 * @param sampleSize Target sample size in bits.
 * @param channels Target channel count.
 */
QCAPI void WaveFormat(Wave* pWave, int sampleRate, int sampleSize, int channels);
/**
 * @brief Load a streaming music track from a file.
 * @param fileName Path to the audio file.
 * @return Music stream, or an invalid stream on failure.
 */
QCAPI Music LoadMusicStream(const char* pFileName);
/**
 * @brief Load a streaming music track from encoded memory data.
 * @param fileType File extension or data format identifier.
 * @param data Encoded audio data.
 * @param dataSize Size of the encoded data in bytes.
 * @return Music stream, or an invalid stream on failure.
 */
QCAPI Music LoadMusicStreamFromMemory(const char* pFileType, const unsigned char* pData, int dataSize);
/**
 * @brief Unload a music stream and release its resources.
 * @param music Music stream to unload.
 */
QCAPI void UnloadMusicStream(Music music);
/**
 * @brief Check whether a music stream is valid.
 * @param music Stream to check.
 * @return true if the stream is valid.
 */
QCAPI bool IsMusicValid(Music music);
/**
 * @brief Start playback of a music stream.
 * @param music Stream to play.
 */
QCAPI void PlayMusicStream(Music music);
/**
 * @brief Check whether a music stream is currently playing.
 * @param music Stream to check.
 * @return true if the stream is playing.
 */
QCAPI bool IsMusicStreamPlaying(Music music);
/**
 * @brief Update a music stream by processing its next audio buffers.
 * @param music Stream to update.
 */
QCAPI void UpdateMusicStream(Music music);
/**
 * @brief Stop playback of a music stream.
 * @param music Stream to stop.
 */
QCAPI void StopMusicStream(Music music);
/**
 * @brief Pause playback of a music stream.
 * @param music Stream to pause.
 */
QCAPI void PauseMusicStream(Music music);
/**
 * @brief Resume playback of a paused music stream.
 * @param music Stream to resume.
 */
QCAPI void ResumeMusicStream(Music music);
/**
 * @brief Seek to a position in a music stream.
 * @param music Music stream to seek.
 * @param position Playback position in seconds.
 */
QCAPI void SeekMusicStream(Music music, float position);
/**
 * @brief Set the playback volume of a music stream.
 * @param music Music stream to modify.
 * @param volume Volume, typically in the range [0.0, 1.0].
 */
QCAPI void SetMusicVolume(Music music, float volume);
/**
 * @brief Set the playback pitch of a music stream.
 * @param music Music stream to modify.
 * @param pitch Pitch multiplier; 1.0 preserves the original pitch.
 */
QCAPI void SetMusicPitch(Music music, float pitch);
/**
 * @brief Set the stereo pan of a music stream.
 * @param music Music stream to modify.
 * @param pan Pan value, typically in the range [-1.0, 1.0].
 */
QCAPI void SetMusicPan(Music music, float pan);
/**
 * @brief Get the total playback duration of a music stream in seconds.
 * @param music Stream to query.
 * @return Total duration in seconds.
 */
QCAPI float GetMusicTimeLength(Music music);
/**
 * @brief Get the elapsed playback time of a music stream in seconds.
 * @param music Stream to query.
 * @return Elapsed playback time in seconds.
 */
QCAPI float GetMusicTimePlayed(Music music);
/**
 * @brief Create an audio stream.
 * @param sampleRate Samples per second.
 * @param sampleSize Bits per sample.
 * @param channels Number of audio channels.
 * @return Audio stream, or an invalid stream on failure.
 */
QCAPI AudioStream LoadAudioStream(unsigned int sampleRate, unsigned int sampleSize, unsigned int channels);
/**
 * @brief Unload an audio stream and release its resources.
 * @param stream Stream to unload.
 */
QCAPI void UnloadAudioStream(AudioStream stream);
/**
 * @brief Check whether an audio stream is valid.
 * @param stream Stream to check.
 * @return true if the stream is valid.
 */
QCAPI bool IsAudioStreamValid(AudioStream stream);
/**
 * @brief Check whether an audio stream is currently playing.
 * @param stream Stream to check.
 * @return true if the stream is playing.
 */
QCAPI bool IsAudioStreamPlaying(AudioStream stream);
/**
 * @brief Check whether an audio stream has a processed buffer available.
 * @param stream Stream to check.
 * @return true if a processed buffer is available.
 */
QCAPI bool IsAudioStreamProcessed(AudioStream stream);
/**
 * @brief Start playback of an audio stream.
 * @param stream Stream to play.
 */
QCAPI void PlayAudioStream(AudioStream stream);
/**
 * @brief Pause playback of an audio stream.
 * @param stream Stream to pause.
 */
QCAPI void PauseAudioStream(AudioStream stream);
/**
 * @brief Resume playback of a paused audio stream.
 * @param stream Stream to resume.
 */
QCAPI void ResumeAudioStream(AudioStream stream);
/**
 * @brief Stop playback of an audio stream.
 * @param stream Stream to stop.
 */
QCAPI void StopAudioStream(AudioStream stream);
/**
 * @brief Submit sample data to an audio stream.
 * @param stream Stream to update.
 * @param data Interleaved audio sample data.
 * @param frameCount Number of audio frames supplied.
 */
QCAPI void UpdateAudioStream(AudioStream stream, const void* pData, int frameCount);
/**
 * @brief Set the default audio stream buffer size.
 * @param size Buffer size in audio frames.
 */
QCAPI void SetAudioStreamBufferSizeDefault(int size);
/**
 * @brief Set the callback used to generate audio stream data.
 * @param stream Stream to configure.
 * @param callback Audio callback, or nullptr to clear it.
 */
QCAPI void SetAudioStreamCallback(AudioStream stream, AudioCallback callback);
/**
 * @brief Attach a processor callback to an audio stream.
 * @param stream Stream to process.
 * @param processor Audio processing callback.
 */
QCAPI void AttachAudioStreamProcessor(AudioStream stream, AudioCallback processor);
/**
 * @brief Detach a processor callback from an audio stream.
 * @param stream Stream to update.
 * @param processor Processor callback to detach.
 */
QCAPI void DetachAudioStreamProcessor(AudioStream stream, AudioCallback processor);
/**
 * @brief Attach a processor to the mixed output of all audio streams.
 * @param processor Mixed-audio processing callback.
 */
QCAPI void AttachAudioMixedProcessor(AudioCallback processor);
/**
 * @brief Detach a processor from the mixed audio output.
 * @param processor Processor callback to detach.
 */
QCAPI void DetachAudioMixedProcessor(AudioCallback processor);
/**
 * @brief Set the playback volume of an audio stream.
 * @param stream Stream to modify.
 * @param volume Volume, typically in the range [0.0, 1.0].
 */
QCAPI void SetAudioStreamVolume(AudioStream stream, float volume);
/**
 * @brief Set the playback pitch of an audio stream.
 * @param stream Stream to modify.
 * @param pitch Pitch multiplier; 1.0 preserves the original pitch.
 */
QCAPI void SetAudioStreamPitch(AudioStream stream, float pitch);
/**
 * @brief Set the stereo pan of an audio stream.
 * @param stream Stream to modify.
 * @param pan Pan value, typically in the range [-1.0, 1.0].
 */
QCAPI void SetAudioStreamPan(AudioStream stream, float pan);
/**
 * @brief Start playback of a sound.
 * @param sound Sound to play.
 */
QCAPI void PlaySound(Sound sound);
/**
 * @brief Stop playback of a sound.
 * @param sound Sound to stop.
 */
QCAPI void StopSound(Sound sound);
/**
 * @brief Pause playback of a sound.
 * @param sound Sound to pause.
 */
QCAPI void PauseSound(Sound sound);
/**
 * @brief Resume playback of a paused sound.
 * @param sound Sound to resume.
 */
QCAPI void ResumeSound(Sound sound);
/**
 * @brief Check whether a sound is currently playing.
 * @param sound Sound to check.
 * @return true if the sound is playing.
 */
QCAPI bool IsSoundPlaying(Sound sound);
/**
 * @brief Set the playback volume of a sound.
 * @param sound Sound to modify.
 * @param volume Volume, typically in the range [0.0, 1.0].
 */
QCAPI void SetSoundVolume(Sound sound, float volume);
/**
 * @brief Set the playback pitch of a sound.
 * @param sound Sound to modify.
 * @param pitch Pitch multiplier; 1.0 preserves the original pitch.
 */
QCAPI void SetSoundPitch(Sound sound, float pitch);
/**
 * @brief Set the stereo pan of a sound.
 * @param sound Sound to modify.
 * @param pan Pan value, typically in the range [-1.0, 1.0].
 */
QCAPI void SetSoundPan(Sound sound, float pan);
/**
 * @brief Make a sound repeat seamlessly until it is stopped.
 * @param sound Sound to modify.
 * @param looping true to loop the sound.
 */
QCAPI void SetSoundLooping(Sound sound, bool looping);
/**
 * @brief Check whether a sound is paused.
 * @param sound Sound to check.
 * @return true if the sound is paused.
 */
QCAPI bool IsSoundPaused(Sound sound);
/**
 * @brief Get the current playback position of a sound.
 * @param sound Sound to query.
 * @return Position in seconds from the start of the sound.
 */
QCAPI float GetSoundTimePlayed(Sound sound);
/**
 * @brief Move the playback position of a sound.
 * @param sound Sound to modify.
 * @param position Position in seconds from the start of the sound.
 */
QCAPI void SeekSound(Sound sound, float position);
/**
 * @brief Get the total length of a sound.
 * @param sound Sound to query.
 * @return Length in seconds.
 */
QCAPI float GetSoundTimeLength(Sound sound);

/**
 * @brief Load a file into a heap-allocated byte buffer.
 * @param fileName Path to the file.
 * @param dataSize Output size of the returned buffer in bytes.
 * @return File data, or nullptr if loading fails.
 */
QCAPI unsigned char* LoadFileData(const char* pFileName, int* pDataSize);
/**
 * @brief Release data allocated by LoadFileData.
 * @param data File data buffer to release.
 */
QCAPI void UnloadFileData(unsigned char* pData);
/**
 * @brief Save bytes to a file.
 * @param fileName Destination file path.
 * @param data Byte data to write.
 * @param dataSize Number of bytes to write.
 * @return true if the data was saved successfully.
 */
QCAPI bool SaveFileData(const char* pFileName, const void* pData, int dataSize);
/**
 * @brief Export byte data as a C source-code array.
 * @param data Byte data to export.
 * @param dataSize Number of bytes to export.
 * @param fileName Destination source file path.
 * @return true if the file was written successfully.
 */
QCAPI bool ExportDataAsCode(const unsigned char* pData, int dataSize, const char* pFileName);
/**
 * @brief Load a text file into a heap-allocated null-terminated string.
 * @param fileName Path to the text file.
 * @return Loaded text, or nullptr if loading fails.
 */
QCAPI char* LoadFileText(const char* pFileName);
/**
 * @brief Release text allocated by LoadFileText.
 * @param text Text buffer to release.
 */
QCAPI void UnloadFileText(char* pText);
/**
 * @brief Save a null-terminated string to a file.
 * @param fileName Destination file path.
 * @param text Text to write.
 * @return true if the text was saved successfully.
 */
QCAPI bool SaveFileText(const char* pFileName, const char* pText);
/**
 * @brief Set the callback used to load file bytes.
 * @param callback Callback, or nullptr to restore the default loader.
 */
QCAPI void SetLoadFileDataCallback(LoadFileDataCallback callback);
/**
 * @brief Set the callback used to save file bytes.
 * @param callback Callback, or nullptr to restore the default saver.
 */
QCAPI void SetSaveFileDataCallback(SaveFileDataCallback callback);
/**
 * @brief Set the callback used to load text files.
 * @param callback Callback, or nullptr to restore the default loader.
 */
QCAPI void SetLoadFileTextCallback(LoadFileTextCallback callback);
/**
 * @brief Set the callback used to save text files.
 * @param callback Callback, or nullptr to restore the default saver.
 */
QCAPI void SetSaveFileTextCallback(SaveFileTextCallback callback);

/**
 * @brief Load an automation event list from a file.
 * @param fileName Path to the event-list file.
 * @return Loaded event list, or an empty list if loading fails.
 */
QCAPI AutomationEventList LoadAutomationEventList(const char* pFileName);
/**
 * @brief Release the storage owned by an automation event list.
 * @param list Event list to unload.
 */
QCAPI void UnloadAutomationEventList(AutomationEventList list);
/**
 * @brief Export an automation event list to a file.
 * @param list Event list to export.
 * @param fileName Destination file path.
 * @return true if the list was written successfully.
 */
QCAPI bool ExportAutomationEventList(AutomationEventList list, const char* pFileName);
/**
 * @brief Set the event list used for automation recording and playback.
 * @param list Event list to use.
 */
QCAPI void SetAutomationEventList(AutomationEventList* pList);
/**
 * @brief Set the current base frame for automation events.
 * @param frame Base frame index.
 */
QCAPI void SetAutomationEventBaseFrame(int frame);
/** @brief Begin recording automation events. */
/**
 * @brief Begin recording automation events.
 */
QCAPI void StartAutomationEventRecording(void);
/** @brief Stop recording automation events. */
/**
 * @brief Stop recording automation events.
 */
QCAPI void StopAutomationEventRecording(void);
/**
 * @brief Dispatch an automation event for playback.
 * @param event Event to play.
 */
QCAPI void PlayAutomationEvent(AutomationEvent event);

/**
 * @brief Begin rendering using the specified VR stereo configuration.
 * @param config Stereo configuration to apply.
 */
QCAPI void BeginVrStereoMode(VrStereoConfig config);
/** @brief End the current VR stereo rendering mode. */
/**
 * @brief End the current VR stereo rendering mode.
 */
QCAPI void EndVrStereoMode(void);
/**
 * @brief Create a VR stereo configuration from device information.
 * @param device VR headset display and lens parameters.
 * @return Generated stereo configuration.
 */
QCAPI VrStereoConfig LoadVrStereoConfig(VrDeviceInfo device);
/**
 * @brief Release resources owned by a VR stereo configuration.
 * @param config Configuration to unload.
 */
QCAPI void UnloadVrStereoConfig(VrStereoConfig config);

/**
 * @brief Get mouse wheel movement for both axes.
 *
 * @return Mouse wheel movement as a Vec2.
 */
QCAPI Vec2 GetMouseWheelMoveV();
/**
 * @brief Get vertical mouse wheel movement.
 *
 * @return Vertical mouse wheel movement as a float.
 */
QCAPI float GetMouseWheelMove();

/**
 * @brief Begin drawing.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI void BeginDrawing();
/**
 * @brief Enable or disable the on-screen renderer debug interface.
 *
 * When enabled, the interface is drawn automatically before each frame is presented.
 * @param enabled Whether to show the debug interface.
 */
QCAPI void EnableDebugInterface(bool enabled = true);
/**
 * @brief Work submitted to the renderer since the last BeginDrawing() call.
 */
struct SRenderStats
{
    std::uint64_t m_DrawCalls = 0;
    std::uint64_t m_Vertices = 0;
};
/**
 * @brief Get the draw calls and vertices submitted since the last BeginDrawing() call.
 *
 * Take the difference of two results to measure one part of a frame.
 * @return The counters of the frame that is being drawn.
 */
QCAPI SRenderStats GetRenderStats();
/**
 * @brief End drawing and present the frame.
 *
 * @return true on success.
 * @return false on failure.
 */
QCAPI void EndDrawing();
/**
 * @brief Clear the background with a color.
 *
 * @param color Clear color.
 * @return true on success.
 * @return false on failure.
 */
QCAPI void ClearBackground(Color color);

/**
 * @brief Draw a rectangle.
 * @param x X coordinate of the top-left corner.
 * @param y Y coordinate of the top-left corner.
 * @param width Width of the rectangle.
 * @param height Height of the rectangle.
 * @param color Rectangle color.
 */
QCAPI void DrawRectangle(float x, float y, float width, float height, Color color);
/**
 * @brief Draw a rectangle.
 * @param rectangle Rectangle to draw.
 * @param color Rectangle color.
 */
QCAPI void DrawRectangle(const Rectangle& rectangle, Color color);
/**
 * @brief Draw a rectangle using vectors.
 * @param position Top-left corner position.
 * @param size Rectangle size.
 * @param color Rectangle color.
 */
QCAPI void DrawRectangleV(Vec2 position, Vec2 size, Color color);
/**
 * @brief Draw a circle.
 * @param centerX X coordinate of the center.
 * @param centerY Y coordinate of the center.
 * @param radius Circle radius.
 * @param color Circle color.
 */
QCAPI void DrawCircle(float centerX, float centerY, float radius, Color color);
/**
 * @brief Draw a texture.
 * @param texture Texture to draw.
 * @param x X coordinate of the top-left corner.
 * @param y Y coordinate of the top-left corner.
 * @param tint Tint color.
 */
QCAPI void DrawTexture(const Texture2D& texture, float x, float y, Color tint = WHITE);

/**
 * @brief Draw a part of a texture (transformed).
 * @param texture Texture to draw.
 * @param source Source rectangle in pixels.
 * @param dest Destination rectangle in pixels.
 * @param origin Origin point for rotation/scale.
 * @param rotation Rotation in degrees.
 * @param tint Tint color.
 */
QCAPI void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest, Vec2 origin, float rotation, Color tint = WHITE);

/**
 * @brief Draw an arbitrary textured quad.
 * @param texture Texture to draw.
 * @param pPositions Four screen positions in order, forming two triangles (0,1,2) and (0,2,3).
 * @param pTexCoords Four normalized texture coordinates matching pPositions.
 * @param tint Tint color.
 */
QCAPI void DrawTextureQuad(Texture2D texture, const Vec2* pPositions, const Vec2* pTexCoords, Color tint = WHITE);

/**
 * @brief 2D vertex with its own color, used by DrawTexturedTriangles().
 */
struct SColoredVertex2D
{
    Vec2 m_Position;
    Vec2 m_TexCoord;
    Color m_Color;
};

/**
 * @brief Draw a list of textured 2D triangles with per-vertex colors in the normal 2D draw order.
 * @param texture Texture to draw.
 * @param pVertices Vertices, three per triangle, with screen positions and normalized texture coordinates.
 * @param vertexCount Number of vertices; an incomplete last triangle is ignored.
 */
QCAPI void DrawTexturedTriangles(Texture2D texture, const SColoredVertex2D* pVertices, int vertexCount);

/**
 * @brief Get the default font.
 *
 * @return Default font object.
 */
QCAPI Font GetDefaultFont();

/**
 * @brief Draw text using the default font.
 *
 * @param text Text to draw.
 * @param x X coordinate.
 * @param y Y coordinate.
 * @param fontSize Font size in pixels.
 * @param color Text tint color.
 */
QCAPI void DrawText(const char* pText, int x, int y, int fontSize, Color color);

/**
 * @brief Draw debug text with a hard drop shadow and 1 px outline.
 *
 * @param text Text to draw.
 * @param x X coordinate.
 * @param y Y coordinate.
 * @param fontSize Font size in pixels.
 * @param color Text tint color.
 */
QCAPI void DrawDebugText(const char* pText, int x, int y, int fontSize, Color color);

/**
 * @brief Draw text with a custom font.
 *
 * @param font Font object.
 * @param text Text to draw.
 * @param position Screen position.
 * @param fontSize Font size in pixels.
 * @param spacing Additional character spacing in pixels.
 * @param tint Text tint color.
 */
QCAPI void DrawTextEx(Font font, const char* pText, Vec2 position,
                      float fontSize, float spacing, Color tint);

/**
 * @brief Measure text with a custom font.
 *
 * @param font Font object.
 * @param text Text to measure.
 * @param fontSize Font size in pixels.
 * @param spacing Additional character spacing in pixels.
 * @return Text size as Vec2.
 */
QCAPI Vec2 MeasureTextEx(Font font, const char* pText,
                         float fontSize, float spacing);

/**
 * @brief Measure text using the default font.
 *
 * @param text Text to measure.
 * @param fontSize Font size in pixels.
 * @return Text width in pixels.
 */
QCAPI int MeasureText(const char* pText, int fontSize);

/**
 * @brief Draw current FPS as text.
 *
 * @param posX X position.
 * @param posY Y position.
 */
QCAPI void DrawFPS(int posX, int posY);

/**
 * @brief Draw text using a font, with rotation and origin.
 *
 * @param font Font object.
 * @param text Text (UTF-8 encoded) to draw.
 * @param position Screen position.
 * @param origin Rotation origin relative to position.
 * @param rotation Rotation angle in degrees.
 * @param fontSize Font size in pixels.
 * @param spacing Additional character spacing in pixels.
 * @param tint Text tint color.
 */
QCAPI void DrawTextPro(Font font, const char* pText, Vec2 position, Vec2 origin,
                       float rotation, float fontSize, float spacing, Color tint);

/**
 * @brief Draw a single codepoint (character).
 *
 * @param font Font object.
 * @param codepoint Unicode codepoint to draw.
 * @param position Screen position.
 * @param fontSize Font size in pixels.
 * @param tint Text tint color.
 */
QCAPI void DrawTextCodepoint(Font font, int codepoint, Vec2 position, float fontSize, Color tint);

/**
 * @brief Draw an array of codepoints (characters).
 *
 * @param font Font object.
 * @param codepoints Unicode codepoints to draw.
 * @param codepointCount Number of codepoints.
 * @param position Screen position.
 * @param fontSize Font size in pixels.
 * @param spacing Additional character spacing in pixels.
 * @param tint Text tint color.
 */
QCAPI void DrawTextCodepoints(Font font, const int* pCodepoints, int codepointCount,
                              Vec2 position, float fontSize, float spacing, Color tint);

/**
 * @brief Set vertical line spacing between lines of text.
 *
 * @param spacing Line spacing in pixels.
 */
QCAPI void SetTextLineSpacing(int spacing);

/**
 * @brief Measure text width/height from an array of codepoints.
 *
 * @param font Font object.
 * @param codepoints Unicode codepoints.
 * @param length Number of codepoints.
 * @param fontSize Font size in pixels.
 * @param spacing Additional character spacing in pixels.
 * @return Text size as Vec2.
 */
QCAPI Vec2 MeasureTextCodepoints(Font font, const int* pCodepoints, int length,
                                 float fontSize, float spacing);

/**
 * @brief Get the atlas index of a codepoint in a font.
 *
 * @param font Font object.
 * @param codepoint Unicode codepoint.
 * @return Index in the font glyph array (fallback to '?' if not found).
 */
QCAPI int GetGlyphIndex(Font font, int codepoint);

/**
 * @brief Get glyph (character) info of a codepoint in a font.
 *
 * @param font Font object.
 * @param codepoint Unicode codepoint.
 * @return GlyphInfo for the codepoint.
 */
QCAPI GlyphInfo GetGlyphInfo(Font font, int codepoint);

/**
 * @brief Get the atlas rectangle of a codepoint in a font.
 *
 * @param font Font object.
 * @param codepoint Unicode codepoint.
 * @return Rectangle in font texture coordinates (pixels).
 */
QCAPI Rectangle GetGlyphAtlasRec(Font font, int codepoint);

/**
 * @brief Load UTF-8 text encoded from an array of codepoints.
 * @param codepoints Array of Unicode codepoints.
 * @param length Number of codepoints in the array.
 * @return Heap-allocated UTF-8 string (release with UnloadUTF8).
 */
QCAPI char* LoadUTF8(const int* pCodepoints, int length);

/**
 * @brief Unload a UTF-8 string previously allocated with LoadUTF8.
 * @param text UTF-8 string to unload.
 */
QCAPI void UnloadUTF8(char* pText);

/**
 * @brief Load all codepoints from a UTF-8 text string.
 * @param text UTF-8 encoded text.
 * @param count Output number of codepoints.
 * @return Heap-allocated array of codepoints (release with UnloadCodepoints).
 */
QCAPI int* LoadCodepoints(const char* pText, int* pCount);

/**
 * @brief Unload a codepoints array previously allocated with LoadCodepoints.
 * @param codepoints Array to unload.
 */
QCAPI void UnloadCodepoints(int* pCodepoints);

/**
 * @brief Get the total number of codepoints in a UTF-8 encoded string.
 * @param text UTF-8 encoded string.
 * @return Number of codepoints.
 */
QCAPI int GetCodepointCount(const char* pText);

/**
 * @brief Get the next codepoint in a UTF-8 encoded string, 0x3f('?') on failure.
 * @param text UTF-8 encoded string.
 * @param codepointSize Output size in bytes of the decoded codepoint.
 * @return Decoded codepoint.
 */
QCAPI int GetCodepoint(const char* pText, int* pCodepointSize);

/**
 * @brief Get the next codepoint in a UTF-8 encoded string, 0x3f('?') on failure.
 * @param text UTF-8 encoded string.
 * @param codepointSize Output size in bytes of the decoded codepoint.
 * @return Decoded codepoint.
 */
QCAPI int GetCodepointNext(const char* pText, int* pCodepointSize);

/**
 * @brief Get the previous codepoint in a UTF-8 encoded string, 0x3f('?') on failure.
 * @param text UTF-8 encoded string.
 * @param codepointSize Output size in bytes of the decoded codepoint.
 * @return Decoded codepoint.
 */
QCAPI int GetCodepointPrevious(const char* pText, int* pCodepointSize);

/**
 * @brief Encode a single codepoint into a UTF-8 byte sequence.
 * @param codepoint Unicode codepoint to encode.
 * @param utf8Size Output size in bytes of the encoded sequence.
 * @return Pointer to a static UTF-8 byte sequence.
 */
QCAPI const char* CodepointToUTF8(int codepoint, int* pUtf8Size);

/**
 * @brief Load a font from file (rasterized at the default pixel size).
 *
 * @param fileName Path to the font file (.ttf, .otf, etc.).
 * @return Loaded font object.
 * @return Invalid font (valid=false) on failure.
 */
QCAPI Font LoadFont(const char* pFileName);

/**
 * @brief Unload a font and free resources.
 *
 * @param font Font object to unload.
 */
QCAPI void UnloadFont(Font font);

/**
 * @brief Load a font from file with defined codepoints and generation size.
 *
 * @param fileName Path to the font file (.ttf, .otf, etc.).
 * @param fontSize Font size in pixels height.
 * @param codepoints Pointer to the set of codepoints to load (NULL to load the default ASCII set).
 * @param codepointCount Number of codepoints (0 when codepoints is NULL).
 * @return Loaded font object.
 * @return Invalid font (valid=false) on failure.
 */
QCAPI Font LoadFontEx(const char* pFileName, int fontSize, const int* pCodepoints, int codepointCount);

/**
 * @brief Load a font from an Image (XNA style), where the image holds all glyphs.
 *
 * @param image Image with fonts sprites/characters.
 * @param key Font character color (RGB) to be used as source of the info.
 * @param firstChar Reference character code (ASCII).
 * @return Loaded font object.
 * @return Invalid font (valid=false) on failure.
 */
QCAPI Font LoadFontFromImage(Image image, Color key, int firstChar);

/**
 * @brief Load a font from a memory buffer containing the font file data.
 *
 * @param fileType Font file type/extension, i.e. ".ttf".
 * @param fileData Font file data buffer.
 * @param dataSize Font file data buffer size in bytes.
 * @param fontSize Font size in pixels height.
 * @param codepoints Pointer to the set of codepoints to load (NULL to load the default ASCII set).
 * @param codepointCount Number of codepoints (0 when codepoints is NULL).
 * @return Loaded font object.
 * @return Invalid font (valid=false) on failure.
 */
QCAPI Font LoadFontFromMemory(const char* pFileType, const unsigned char* pFileData, int dataSize,
                              int fontSize, const int* pCodepoints, int codepointCount);

/**
 * @brief Check if a font is valid (font data loaded).
 *
 * @param font Font object to validate.
 * @return true if the font is valid.
 */
QCAPI bool IsFontValid(Font font);

/**
 * @brief Load font data (glyph info) for further use.
 *
 * @param fileData Font file data buffer.
 * @param dataSize Font file data buffer size in bytes.
 * @param fontSize Requested font size in pixels.
 * @param codepoints Required codepoints (NULL to load the default ASCII set).
 * @param codepointCount Number of codepoints (0 when codepoints is NULL).
 * @param type Type/font data loading information (FontLoadType enum).
 * @param glyphCount Returned number of loaded glyphs.
 * @return A heap-allocated array of GlyphInfo (must be released with UnloadFontData).
 * @return NULL on failure.
 */
QCAPI GlyphInfo* LoadFontData(const unsigned char* pFileData, int dataSize, int fontSize,
                              const int* pCodepoints, int codepointCount, int type, int* pGlyphCount);

/**
 * @brief Generate image font atlas using glyph info.
 *
 * @param glyphs Array of GlyphInfo to generate the atlas from.
 * @param glyphRecs Returned array of atlas rectangles (heap-allocated, must be freed).
 * @param glyphCount Number of glyphs.
 * @param fontSize Font size in pixels.
 * @param padding Padding in pixels between glyphs.
 * @param packMethod Packing method (0 = Spritefont/LoadFontData, 1 = LoadFontEx/Donut packing).
 * @return Generated atlas image.
 */
QCAPI Image GenImageFontAtlas(const GlyphInfo* pGlyphs, Rectangle** ppGlyphRecs, int glyphCount,
                              int fontSize, int padding, int packMethod);

/**
 * @brief Unload font glyph info data (RAM).
 *
 * @param glyphs Array of GlyphInfo to unload.
 * @param glyphCount Number of glyphs in the array.
 */
QCAPI void UnloadFontData(GlyphInfo* pGlyphs, int glyphCount);

/**
 * @brief Export font data as a code file (C header).
 *
 * @param font Font object to export.
 * @param fileName Path of the output code file.
 * @return true on success.
 */
QCAPI bool ExportFontAsCode(Font font, const char* pFileName);

/**
 * @brief Load a texture from a file.
 * @param filePath Path to the texture file.
 * @return Loaded texture.
 * @return Empty texture on failure.
 */
QCAPI Texture2D LoadTexture(const char* pFilePath);
/**
 * @brief Create a texture from image data.
 * @param image Source image.
 * @return Created texture, or an empty texture if creation fails.
 */
QCAPI Texture2D LoadTextureFromImage(Image image);
/**
 * @brief Create a cubemap texture from image data.
 * @param image Source image.
 * @param layout Image arrangement: auto-detect, horizontal/vertical strip, or 3x4/4x3 cross.
 * @return Created cubemap texture, or an empty texture if the image/layout is invalid.
 */
QCAPI TextureCubemap LoadTextureCubemap(Image image, CubemapLayout layout);
/**
 * @brief Replace the pixel data of a texture.
 * @param texture Texture to update.
 * @param pixels New pixel data.
 */
QCAPI void UpdateTexture(Texture2D texture, const void* pPixels);
/**
 * @brief Replace a rectangular region of texture pixel data.
 * @param texture Texture to update.
 * @param rec Region to update.
 * @param pixels New region pixel data.
 */
QCAPI void UpdateTextureRec(Texture2D texture, Rectangle rec, const void* pPixels);
/**
 * @brief Generate mipmap levels for a texture.
 * @param texture Texture to update with generated mipmaps.
 */
QCAPI void GenTextureMipmaps(Texture2D* pTexture);
/**
 * @brief Load a render texture.
 * @param width Texture width.
 * @param height Texture height.
 * @return Loaded render texture.
 */
QCAPI RenderTexture2D LoadRenderTexture(int width, int height);
/**
 * @brief Unload a render texture.
 * @param target Render texture to unload.
 */
QCAPI void UnloadRenderTexture(RenderTexture2D target);
/**
 * @brief Generate a checker texture.
 * @param width Texture width.
 * @param height Texture height.
 * @param cellSize Cell size.
 * @param colorA Color A.
 * @param colorB Color B.
 * @return Generated texture.
 * @return Empty texture on failure.
 */
QCAPI Texture2D GenCheckerTexture(int width, int height, int cellSize, Color colorA, Color colorB);
/**
 * @brief Unload a texture.
 * @param texture Texture to unload.
 */
QCAPI void UnloadTexture(Texture2D texture);
/**
 * @brief Release a vertex array object.
 * @param vaoId Renderer vertex array object ID.
 */
QCAPI void UnloadVertexArray(unsigned int vaoId);
/**
 * @brief Release a vertex buffer object.
 * @param vboId Renderer vertex buffer object ID.
 */
QCAPI void UnloadVertexBuffer(unsigned int vboId);

/**
 * @brief Load a shader from vertex and fragment shader files.
 *
 * On the OpenGL backend, specify the paths to the GLSL versions of the shaders
 * (`.vert` and `.frag`). They will be loaded and compiled into an OpenGL shader
 * program automatically.
 *
 * On the Vulkan backend, specify the paths to the SPIR-V versions of the
 * shaders (`.spv`). They will be loaded and compiled into a Vulkan shader
 * module automatically.
 *
 * On the Direct3D 11 backend, specify the paths to the HLSL versions of the shaders
 * (`.hlsl`). They will be loaded and compiled into a Direct3D 11 shader
 * program automatically.
 *
 * @param vsFileName Path to the vertex shader file (can be NULL for the default vertex shader).
 * @param fsFileName Path to the fragment shader file (can be NULL for the default fragment shader).
 * @return Loaded shader.
 * @return Empty shader on failure.
 */
QCAPI Shader LoadShader(const char* pVsFileName, const char* pFsFileName);

/**
 * @brief Load shader from vertex and fragment source strings.
 * @param vsSource Vertex shader source code string.
 * @param fsSource Fragment shader source code string.
 * @return Loaded shader.
 * @return Empty shader on failure.
 */
QCAPI Shader LoadShaderFromMemory(const char* pVsSource, const char* pFsSource);

/**
 * @brief Enable or disable one of the standard 3D light slots.
 * @param index Light slot index.
 * @param enabled Whether the light should be enabled.
 */
QCAPI void Set3DLightEnabled(int index, bool enabled);

/**
 * @brief Check if shader is valid.
 * @param shader Shader to check.
 * @return true if shader is valid.
 * @return false otherwise.
 */
QCAPI bool IsShaderValid(const Shader& shader);

/**
 * @brief Get uniform location in shader.
 * @param shader Shader to query.
 * @param uniformName Uniform name to find.
 * @return Uniform location index (-1 if not found).
 */
QCAPI int GetShaderLocation(const Shader& shader, const char* pUniformName);

/**
 * @brief Get shader location using predefined index.
 * @param shader Shader to query.
 * @param locIndex Predefined shader location index.
 * @return Uniform or attribute location index (-1 if not found).
 */
QCAPI int GetShaderLocation(const Shader& shader, ShaderLocationIndex locIndex);

/**
 * @brief Get shader attribute location.
 * @param shader Shader to query.
 * @param attribName Attribute name to find.
 * @return Attribute location index (-1 if not found).
 */
QCAPI int GetShaderAttributeLocation(const Shader& shader, const char* pAttribName);

/**
 * @brief Set shader float uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Float value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, float value);

/**
 * @brief Set shader int uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Int value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, int value);

/**
 * @brief Set shader Vec2 uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Vec2 value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, const Vec2& value);

/**
 * @brief Set shader Vec3 uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Vec3 value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, const Vec3& value);

/**
 * @brief Set shader Vec4 uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Vec4 value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, const Vec4& value);

/**
 * @brief Set shader Vec4 uniform value (color).
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Color value to set.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, const Color& value);

/**
 * @brief Set shader matrix uniform value.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param mat 4x4 matrix (16 floats).
 */
QCAPI void SetShaderValueMatrix(const Shader& shader, int locIndex, const float* pMat);
/**
 * @brief Set a shader uniform using a raw value and uniform type.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Pointer to the uniform value.
 * @param uniformType Uniform type constant.
 */
QCAPI void SetShaderValue(const Shader& shader, int locIndex, const void* pValue, int uniformType);
/**
 * @brief Set an array of shader uniform values.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param value Pointer to the first value.
 * @param uniformType Uniform type constant.
 * @param count Number of values.
 */
QCAPI void SetShaderValueV(const Shader& shader, int locIndex, const void* pValue, int uniformType, int count);
/**
 * @brief Set a shader matrix uniform from a Matrix object.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param mat Matrix value.
 */
QCAPI void SetShaderValueMatrix(const Shader& shader, int locIndex, const Matrix& mat);

/**
 * @brief Set shader sampler2D uniform to texture unit.
 * @param shader Shader to modify.
 * @param locIndex Uniform location index.
 * @param textureUnit Texture unit index.
 */
QCAPI void SetShaderValueSampler(const Shader& shader, int locIndex, int textureUnit);
/**
 * @brief Bind a texture to a shader sampler uniform.
 * @param shader Shader to modify.
 * @param locIndex Sampler location index.
 * @param texture Texture to bind.
 */
QCAPI void SetShaderValueTexture(const Shader& shader, int locIndex, const Texture2D& texture);
/**
 * @brief Bind a texture to a shader sampler and explicit texture unit.
 * @param shader Shader to modify.
 * @param locIndex Sampler location index.
 * @param texture Texture to bind.
 * @param textureUnit Texture unit index.
 */
QCAPI void SetShaderValueTextureUnit(const Shader& shader, int locIndex, const Texture2D& texture, int textureUnit);

/**
 * @brief Begin shader mode (use shader for subsequent drawing).
 * @param shader Shader to use.
 */
QCAPI void BeginShaderMode(const Shader& shader);

/**
 * @brief End shader mode (restore default shader).
 */
QCAPI void EndShaderMode();

/**
 * @brief Unload shader and free resources.
 * @param shader Shader to unload.
 */
QCAPI void UnloadShader(Shader shader);

/**
 * @brief Create a default 2D camera.
 * @return Camera2D with default settings.
 */
QCAPI Camera2D CreateCamera2D();

/**
 * @brief Begin 2D mode with custom camera.
 */
QCAPI void BeginMode2D(const Camera2D& camera);
/**
 * @brief End the active 2D camera mode.
 */
QCAPI void EndMode2D();
/**
 * @brief Begin transforming 2D drawing by a matrix.
 * Every 2D vertex position (x, y, 0) is multiplied by the matrix before the active 2D camera is applied,
 * so shapes, textures and text can be skewed or mirrored. Scissor rectangles are not transformed.
 * A new call replaces the current matrix.
 * @param transform Matrix applied to 2D vertex positions; only its X and Y rows are used.
 */
QCAPI void BeginTransform2D(const Mat4& transform);
/**
 * @brief End the current 2D transform.
 */
QCAPI void EndTransform2D(void);

/**
 * @brief Begin drawing to render texture.
 * @param target Target render texture.
 */
QCAPI void BeginTextureMode(RenderTexture2D target);
/**
 * @brief End drawing to render texture.
 */
QCAPI void EndTextureMode();

/**
 * @brief Create a default 3D camera.
 * @return Camera3D with default settings.
 */
QCAPI Camera3D CreateCamera3D();

/**
 * @brief Begin 3D mode with custom camera.
 */
QCAPI void BeginMode3D(const Camera3D& camera);
/**
 * @brief End the active 3D camera mode.
 */
QCAPI void EndMode3D();

/**
 * @brief Save the current renderer transform state.
 */
QCAPI void PushMatrix();
/**
 * @brief Restore the previously saved renderer transform state.
 */
QCAPI void PopMatrix();

/**
 * @brief Apply a 3D translation to the current transform.
 * @param translation Translation vector.
 */
QCAPI void Translate(const Vec3& translation);
/**
 * @brief Apply a 3D translation to the current transform.
 * @param x Translation on the X axis.
 * @param y Translation on the Y axis.
 * @param z Translation on the Z axis.
 */
QCAPI void Translate(float x, float y, float z);
/**
 * @brief Apply an axis-angle rotation to the current transform.
 * @param angle Rotation angle in radians.
 * @param axis Rotation axis.
 */
QCAPI void Rotate(float angle, const Vec3& axis);
/**
 * @brief Apply a rotation around the current 2D rotation axis.
 * @param angle Rotation angle in degrees.
 */
QCAPI void Rotate(float angle);
/**
 * @brief Apply a non-uniform scale to the current transform.
 * @param scale Scale vector.
 */
QCAPI void Scale(const Vec3& scale);
/**
 * @brief Apply a uniform scale to the current transform.
 * @param scale Uniform scale factor.
 */
QCAPI void Scale(float scale);
/**
 * @brief Multiply the current transform by a matrix.
 * @param matrix Matrix to multiply by.
 */
QCAPI void MultMatrix(const Mat4& matrix);

/**
 * @brief Enable back-face culling for subsequent drawing.
 */
QCAPI void EnableBackfaceCulling();
/**
 * @brief Disable back-face culling for subsequent drawing.
 */
QCAPI void DisableBackfaceCulling();

/**
 * @brief Convert screen coordinates to world coordinates (2D).
 * @param position Screen position.
 * @param camera 2D camera.
 * @return World position.
 */
QCAPI Vec2 GetScreenToWorld2D(Vec2 position, Camera2D camera);

/**
 * @brief Convert world coordinates to screen coordinates (2D).
 * @param position World position.
 * @param camera 2D camera.
 * @return Screen position.
 */
QCAPI Vec2 GetWorldToScreen2D(Vec2 position, Camera2D camera);

/**
 * @brief Convert world coordinates to screen coordinates (3D).
 * @param position World position.
 * @param camera 3D camera.
 * @return Screen position (as Vec3, z component is depth).
 */
QCAPI Vec3 GetWorldToScreen(Vec3 position, Camera3D camera);

/**
 * @brief Get a ray from screen coordinates through the camera (3D).
 * @param mousePosition Screen mouse position.
 * @param camera 3D camera.
 * @return Ray starting from camera position.
 */
QCAPI Ray GetScreenToWorldRay(Vec2 mousePosition, Camera3D camera);

/**
 * @brief Get a ray from screen coordinates through the camera (3D) in a viewport.
 * @param position Screen position.
 * @param camera 3D camera.
 * @param width Viewport width in pixels.
 * @param height Viewport height in pixels.
 * @return Ray starting from camera position.
 */
QCAPI Ray GetScreenToWorldRayEx(Vec2 position, Camera3D camera, int width, int height);

/**
 * @brief Convert world coordinates to screen coordinates (3D) in a viewport.
 * @param position World position.
 * @param camera 3D camera.
 * @param width Viewport width in pixels.
 * @param height Viewport height in pixels.
 * @return Screen position (x, y).
 */
QCAPI Vec2 GetWorldToScreenEx(Vec3 position, Camera3D camera, int width, int height);

/**
 * @brief Get the current modelview matrix.
 * @return Pointer to the 4x4 modelview matrix (16 floats).
 */
QCAPI const float* GetMatrixModelview();

/**
 * @brief Get the current projection matrix.
 * @return Pointer to the 4x4 projection matrix (16 floats).
 */
QCAPI const float* GetMatrixProjection();

/**
 * @brief Check if a key was just released.
 * @param key Key to check.
 * @return true if the key was just released.
 * @return false otherwise.
 */
QCAPI bool IsKeyReleased(KeyboardKey key);

/**
 * @brief Check if a key is NOT pressed.
 * @param key Key to check.
 * @return true if the key is NOT pressed.
 * @return false otherwise.
 */
QCAPI bool IsKeyUp(KeyboardKey key);

/**
 * @brief Get the last key pressed.
 * @return Key code of the last pressed key, or 0 if no key was pressed this frame.
 */
QCAPI int GetKeyPressed();

/**
 * @brief Get the next character typed this frame.
 *
 * Call it in a loop until it returns 0 to read every character of the frame.
 *
 * @return Unicode codepoint of the character, or 0 when there are no more characters.
 */
QCAPI int GetCharPressed();

/**
 * @brief Set the key that exits the application.
 * @param key Exit key.
 */
QCAPI void SetExitKey(KeyboardKey key);

/**
 * @brief Get mouse movement delta for this frame.
 * @return Mouse delta movement.
 */
QCAPI Vec2 GetMouseDelta();

/**
 * @brief Set an offset applied to mouse coordinates.
 * @param offsetX Horizontal offset applied to mouse input.
 * @param offsetY Vertical offset applied to mouse input.
 */
QCAPI void SetMouseOffset(int offsetX, int offsetY);

/**
 * @brief Set a scale applied to mouse coordinates.
 * @param scaleX Horizontal mouse scale.
 * @param scaleY Vertical mouse scale.
 */
QCAPI void SetMouseScale(float scaleX, float scaleY);

/**
 * @brief Set mouse position.
 * @param x Mouse X coordinate.
 * @param y Mouse Y coordinate.
 */
QCAPI void SetMousePosition(int x, int y);

/**
 * @brief Hide the mouse cursor.
 */
QCAPI void DisableCursor();

/**
 * @brief Show the mouse cursor.
 */
QCAPI void EnableCursor();

/**
 * @brief Check if the cursor is hidden.
 * @return true if cursor is hidden.
 * @return false otherwise.
 */
QCAPI bool IsCursorHidden();

/**
 * @brief Set the mouse cursor type.
 * @param cursor Cursor type.
 */
QCAPI void SetMouseCursor(MouseCursor cursor);

/**
 * @brief Show the mouse cursor (calls SDL_ShowCursor).
 */
QCAPI void ShowCursor();

/**
 * @brief Hide the mouse cursor (calls SDL_HideCursor).
 */
QCAPI void HideCursor();

/**
 * @brief Check if the cursor is on the screen (within the window bounds).
 * @return true if the cursor is inside the window.
 * @return false otherwise.
 */
QCAPI bool IsCursorOnScreen();

/**
 * @brief Check if a gamepad is available.
 * @param gamepad Gamepad index.
 * @return true if gamepad is available.
 * @return false otherwise.
 */
QCAPI bool IsGamepadAvailable(int gamepad);

/**
 * @brief Standard QuarkCore gamepad buttons.
 */
typedef enum
{
    GAMEPAD_BUTTON_UNKNOWN = 0,
    GAMEPAD_BUTTON_LEFT_FACE_UP,
    GAMEPAD_BUTTON_LEFT_FACE_RIGHT,
    GAMEPAD_BUTTON_LEFT_FACE_DOWN,
    GAMEPAD_BUTTON_LEFT_FACE_LEFT,
    GAMEPAD_BUTTON_RIGHT_FACE_UP,
    GAMEPAD_BUTTON_RIGHT_FACE_RIGHT,
    GAMEPAD_BUTTON_RIGHT_FACE_DOWN,
    GAMEPAD_BUTTON_RIGHT_FACE_LEFT,
    GAMEPAD_BUTTON_LEFT_TRIGGER_1,
    GAMEPAD_BUTTON_LEFT_TRIGGER_2,
    GAMEPAD_BUTTON_RIGHT_TRIGGER_1,
    GAMEPAD_BUTTON_RIGHT_TRIGGER_2,
    GAMEPAD_BUTTON_MIDDLE_LEFT,
    GAMEPAD_BUTTON_MIDDLE,
    GAMEPAD_BUTTON_MIDDLE_RIGHT,
    GAMEPAD_BUTTON_LEFT_THUMB,
    GAMEPAD_BUTTON_RIGHT_THUMB,
    GAMEPAD_BUTTON_COUNT
} GamepadButton;

using GamepadAxis = SDL_GamepadAxis;

/**
 * @brief Return the number of connected gamepads.
 * @return Number of connected gamepads.
 */
QCAPI int GetGamepadCount();
/**
 * @brief Check whether a mapped gamepad button is currently held.
 * @param gamepad Gamepad index.
 * @param button Quark gamepad button.
 * @return True while the button is held.
 */
QCAPI bool IsGamepadButtonDown(int gamepad, int button);
/**
 * @brief Check whether a mapped gamepad button is currently released.
 * @param gamepad Gamepad index.
 * @param button Quark gamepad button.
 * @return True while the button is not held.
 */
QCAPI bool IsGamepadButtonUp(int gamepad, int button);
/**
 * @brief Check whether a mapped gamepad button was released this frame.
 * @param gamepad Gamepad index.
 * @param button Quark gamepad button.
 * @return True if the button was released during the current input update.
 */
QCAPI bool IsGamepadButtonReleased(int gamepad, int button);
/**
 * @brief Return and consume the last gamepad button pressed this frame.
 * @return Quark gamepad button, or GAMEPAD_BUTTON_UNKNOWN if none was pressed.
 */
QCAPI int GetGamepadButtonPressed();
/**
 * @brief Return the number of standard axes supported by a gamepad.
 * @param gamepad Gamepad index.
 * @return Number of standard axes, or zero if unavailable.
 */
QCAPI int GetGamepadAxisCount(int gamepad);
/**
 * @brief Set an axis dead zone in the range [0, 1).
 * @param gamepad Gamepad index.
 * @param axis Standard gamepad axis.
 * @param deadZone Dead zone threshold.
 * @return True when the value was accepted.
 */
QCAPI bool SetGamepadAxisDeadZone(int gamepad, GamepadAxis axis, float deadZone);
/**
 * @brief Return the configured dead zone for a gamepad axis.
 * @param gamepad Gamepad index.
 * @param axis Standard gamepad axis.
 * @return Dead zone threshold.
 */
QCAPI float GetGamepadAxisDeadZone(int gamepad, GamepadAxis axis);
/**
 * @brief Start gamepad vibration.
 * @param gamepad Gamepad index.
 * @param lowFrequency Low-frequency motor strength from 0.0 to 1.0.
 * @param highFrequency High-frequency motor strength from 0.0 to 1.0.
 * @param durationSeconds Vibration duration in seconds.
 */
QCAPI void SetGamepadVibration(int gamepad, float lowFrequency, float highFrequency, float durationSeconds);
/**
 * @brief Add an SDL gamepad mapping string.
 * @param mappings SDL gamepad mapping string.
 * @return SDL mapping result code.
 */
QCAPI int SetGamepadMappings(const char* pMappings);
/**
 * @brief Add an SDL gamepad mapping string and report success.
 * @param mapping SDL gamepad mapping string.
 * @return True when the mapping was accepted.
 */
QCAPI bool AddGamepadMapping(const char* pMapping);
/**
 * @brief Return the mapping string for a gamepad.
 * @param gamepad Gamepad index.
 * @return Pointer to an internal mapping string, or an empty string.
 */
QCAPI const char* GetGamepadMapping(int gamepad);

/**
 * @brief Get gamepad name.
 * @param gamepad Gamepad index.
 * @return Gamepad name string.
 */
QCAPI const char* GetGamepadName(int gamepad);

/**
 * @brief Get gamepad axis movement value.
 * @param gamepad Gamepad index.
 * @param axis Gamepad axis.
 * @return Axis value (-1.0 to 1.0).
 */
QCAPI float GetGamepadAxisMovement(int gamepad, int axis);

/**
 * @brief Check if a gamepad button was just pressed.
 * @param gamepad Gamepad index.
 * @param button Gamepad button.
 * @return true if button was just pressed.
 * @return false otherwise.
 */
QCAPI bool IsGamepadButtonPressed(int gamepad, int button);

/**
 * @brief Check if a texture is valid.
 * @param texture Texture to check.
 * @return true if texture is valid.
 * @return false otherwise.
 */
QCAPI bool IsTextureValid(Texture2D texture);

/**
 * @brief Draw a texture at position.
 * @param texture Texture to draw.
 * @param position Position to draw at.
 * @param tint Tint color.
 */
QCAPI void DrawTextureV(Texture2D texture, Vec2 position, Color tint);

/**
 * @brief Draw a texture at position with rotation and scale.
 * @param texture Texture to draw.
 * @param position Position to draw at.
 * @param rotation Rotation in degrees.
 * @param scale Scale factor.
 * @param tint Tint color.
 */
QCAPI void DrawTextureEx(Texture2D texture, Vec2 position, float rotation, float scale, Color tint);

/**
 * @brief Draw part of a texture at position.
 * @param texture Texture to draw.
 * @param source Source rectangle in texture.
 * @param position Destination position.
 * @param tint Tint color.
 */
QCAPI void DrawTextureRec(Texture2D texture, Rectangle source, Vec2 position, Color tint);

/**
 * @brief Draw a tiled texture.
 * @param texture Texture to draw.
 * @param scale Texture scale.
 * @param offset Texture offset.
 * @param tint Tint color.
 */
QCAPI void DrawTextureTiled(Texture2D texture, float scale, Vec2 offset, Color tint);

/**
 * @brief N-Patch layout constants.
 */
#define NPATCH_NINE_PATCH 0             // Npatch layout: 3x3 tiles
#define NPATCH_THREE_PATCH_HORIZONTAL 1 // Npatch layout: 1x3 tiles
#define NPATCH_THREE_PATCH_VERTICAL 2   // Npatch layout: 3x1 tiles

/**
 * @brief N-Patch info structure.
 */
struct NPatchInfo
{
    Rectangle source; // Texture source rectangle
    int left = 0;     // Left border offset
    int top = 0;      // Top border offset
    int right = 0;    // Right border offset
    int bottom = 0;   // Bottom border offset
    int layout = 0;   // Layout of the n-patch: 3x3, 1x3 or 3x1
};

/**
 * @brief Draw a texture (or part of it) that stretches or shrinks nicely.
 * @param texture Texture to draw.
 * @param nPatchInfo N-patch layout info (source rectangle and border offsets).
 * @param dest Destination rectangle.
 * @param origin Origin point.
 * @param rotation Rotation in degrees.
 * @param tint Tint color.
 */
QCAPI void DrawTextureNPatch(Texture2D texture, NPatchInfo nPatchInfo, Rectangle dest, Vec2 origin, float rotation, Color tint);

/**
 * @brief Check if a render texture is valid.
 * @param target Render texture to check.
 * @return true if render texture is valid.
 * @return false otherwise.
 */
QCAPI bool IsRenderTextureValid(RenderTexture2D target);

/**
 * @brief Get the color texture from a render texture.
 * @param target Render texture.
 * @return Color texture.
 */
QCAPI Texture2D GetRenderTextureTexture(RenderTexture2D target);

/**
 * @brief Draw a pixel at integer screen coordinates.
 * @param posX Horizontal screen coordinate.
 * @param posY Vertical screen coordinate.
 * @param color Pixel color.
 */
QCAPI void DrawPixel(int posX, int posY, Color color);
/**
 * @brief Draw a pixel at a vector screen position.
 * @param position Pixel position.
 * @param color Pixel color.
 */
QCAPI void DrawPixelV(Vec2 position, Color color);
/**
 * @brief Draw a line.
 * @param x1 Start X coordinate.
 * @param y1 Start Y coordinate.
 * @param x2 End X coordinate.
 * @param y2 End Y coordinate.
 * @param color Line color.
 */
QCAPI void DrawLine(float x1, float y1, float x2, float y2, Color color);
/**
 * @brief Draw a line with the specified thickness.
 * @param startPos Line start position.
 * @param endPos Line end position.
 * @param thick Line thickness in pixels.
 * @param color Line color.
 */
QCAPI void DrawLineEx(Vec2 startPos, Vec2 endPos, float thick, Color color);
/**
 * @brief Draw a connected strip of line segments.
 * @param points Array of line points.
 * @param pointCount Number of points.
 * @param color Line color.
 */
QCAPI void DrawLineStrip(const Vec2* pPoints, int pointCount, Color color);
/**
 * @brief Draw a line using a quadratic Bezier curve.
 * @param startPos Curve start position.
 * @param endPos Curve end position.
 * @param thick Line thickness in pixels.
 * @param color Line color.
 */
QCAPI void DrawLineBezier(Vec2 startPos, Vec2 endPos, float thick, Color color);
/**
 * @brief Draw a dashed line.
 * @param startPos Line start position.
 * @param endPos Line end position.
 * @param dashSize Dash length in pixels.
 * @param spaceSize Gap length in pixels.
 * @param color Line color.
 */
QCAPI void DrawLineDashed(Vec2 startPos, Vec2 endPos, int dashSize, int spaceSize, Color color);

/**
 * @brief Draw a line using vectors.
 * @param start Start position.
 * @param end End position.
 * @param color Line color.
 */
QCAPI void DrawLineV(Vec2 start, Vec2 end, Color color);

/**
 * @brief Draw rectangle outline.
 * @param posX Rectangle top-left corner X.
 * @param posY Rectangle top-left corner Y.
 * @param width Rectangle width.
 * @param height Rectangle height.
 * @param color Line color.
 */
QCAPI void DrawRectangleLines(int posX, int posY, int width, int height, Color color);
/**
 * @brief Draw a filled rectangle.
 * @param rec Rectangle bounds.
 * @param color Fill color.
 */
QCAPI void DrawRectangleRec(Rectangle rec, Color color);
/**
 * @brief Draw a rectangle with origin and rotation.
 * @param rec Rectangle bounds.
 * @param origin Rotation origin.
 * @param rotation Rotation in degrees.
 * @param color Fill color.
 */
QCAPI void DrawRectanglePro(Rectangle rec, Vec2 origin, float rotation, Color color);
/**
 * @brief Draw a rectangle with a vertical color gradient.
 * @param posX Left coordinate.
 * @param posY Top coordinate.
 * @param width Rectangle width.
 * @param height Rectangle height.
 * @param top Top-edge color.
 * @param bottom Bottom-edge color.
 */
QCAPI void DrawRectangleGradientV(int posX, int posY, int width, int height, Color top, Color bottom);
/**
 * @brief Draw a rectangle with a horizontal color gradient.
 * @param posX Left coordinate.
 * @param posY Top coordinate.
 * @param width Rectangle width.
 * @param height Rectangle height.
 * @param left Left-edge color.
 * @param right Right-edge color.
 */
QCAPI void DrawRectangleGradientH(int posX, int posY, int width, int height, Color left, Color right);
/**
 * @brief Draw a rectangle with independently colored corners.
 * @param rec Rectangle bounds.
 * @param col1 Top-left color.
 * @param col2 Bottom-left color.
 * @param col3 Bottom-right color.
 * @param col4 Top-right color.
 */
QCAPI void DrawRectangleGradientEx(Rectangle rec, Color col1, Color col2, Color col3, Color col4);
/**
 * @brief Draw a rectangle outline with the specified thickness.
 * @param rec Rectangle bounds.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawRectangleLinesEx(Rectangle rec, float thick, Color color);
/**
 * @brief Draw the outline of a rounded rectangle.
 * @param rec Rectangle bounds.
 * @param roundness Corner roundness from 0.0 to 1.0.
 * @param segments Number of segments used for rounded corners.
 * @param color Outline color.
 */
QCAPI void DrawRectangleRoundedLines(Rectangle rec, float roundness, int segments, Color color);
/**
 * @brief Draw the outline of a rounded rectangle with custom thickness.
 * @param rec Rectangle bounds.
 * @param roundness Corner roundness from 0.0 to 1.0.
 * @param segments Number of segments used for rounded corners.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawRectangleRoundedLinesEx(Rectangle rec, float roundness, int segments, float thick, Color color);

/**
 * @brief Draw a triangle.
 * @param v1 First vertex.
 * @param v2 Second vertex.
 * @param v3 Third vertex.
 * @param color Triangle color.
 */
QCAPI void DrawTriangle(Vec2 v1, Vec2 v2, Vec2 v3, Color color);
/**
 * @brief Draw a triangle with a color gradient across its vertices.
 * @param v1 First vertex position.
 * @param v2 Second vertex position.
 * @param v3 Third vertex position.
 * @param c1 First vertex color.
 * @param c2 Second vertex color.
 * @param c3 Third vertex color.
 */
QCAPI void DrawTriangleGradient(Vec2 v1, Vec2 v2, Vec2 v3, Color c1, Color c2, Color c3);
/**
 * @brief Draw a triangle outline.
 * @param v1 First vertex position.
 * @param v2 Second vertex position.
 * @param v3 Third vertex position.
 * @param color Outline color.
 */
QCAPI void DrawTriangleLines(Vec2 v1, Vec2 v2, Vec2 v3, Color color);
/**
 * @brief Draw a triangle outline with custom thickness.
 * @param v1 First vertex position.
 * @param v2 Second vertex position.
 * @param v3 Third vertex position.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawTriangleLinesEx(Vec2 v1, Vec2 v2, Vec2 v3, float thick, Color color);
/**
 * @brief Draw a triangle fan from a point array.
 * @param points Array of vertices.
 * @param pointCount Number of vertices.
 * @param color Fill color.
 */
QCAPI void DrawTriangleFan(const Vec2* pPoints, int pointCount, Color color);
/**
 * @brief Draw a triangle strip from a point array.
 * @param points Array of vertices.
 * @param pointCount Number of vertices.
 * @param color Fill color.
 */
QCAPI void DrawTriangleStrip(const Vec2* pPoints, int pointCount, Color color);

/**
 * @brief Draw circle outline.
 * @param centerX Center X coordinate.
 * @param centerY Center Y coordinate.
 * @param radius Circle radius.
 * @param color Circle color.
 */
QCAPI void DrawCircleLines(float centerX, float centerY, float radius, Color color);
/**
 * @brief Draw a filled circle at a vector position.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param color Fill color.
 */
QCAPI void DrawCircleV(Vec2 center, float radius, Color color);
/**
 * @brief Draw a circle with a radial color gradient.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param inner Color at the center.
 * @param outer Color at the edge.
 */
QCAPI void DrawCircleGradient(Vec2 center, float radius, Color inner, Color outer);
/**
 * @brief Draw a filled circular sector.
 * @param center Sector center.
 * @param radius Sector radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arc.
 * @param color Fill color.
 */
QCAPI void DrawCircleSector(Vec2 center, float radius, float startAngle, float endAngle, int segments, Color color);
/**
 * @brief Draw the outline of a circular sector.
 * @param center Sector center.
 * @param radius Sector radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arc.
 * @param color Outline color.
 */
QCAPI void DrawCircleSectorLines(Vec2 center, float radius, float startAngle, float endAngle, int segments, Color color);
/**
 * @brief Draw the outline of a circular sector with custom thickness.
 * @param center Sector center.
 * @param radius Sector radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arc.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawCircleSectorLinesEx(Vec2 center, float radius, float startAngle, float endAngle, int segments, float thick, Color color);
/**
 * @brief Draw a circle outline at a vector position.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param color Outline color.
 */
QCAPI void DrawCircleLinesV(Vec2 center, float radius, Color color);
/**
 * @brief Draw a circle outline with custom thickness.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawCircleLinesEx(Vec2 center, float radius, float thick, Color color);

/**
 * @brief Draw an ellipse.
 * @param centerX Center X coordinate.
 * @param centerY Center Y coordinate.
 * @param radiusH Horizontal radius.
 * @param radiusV Vertical radius.
 * @param color Ellipse color.
 */
QCAPI void DrawEllipse(float centerX, float centerY, float radiusH, float radiusV, Color color);
/**
 * @brief Draw a filled ellipse.
 * @param center Ellipse center.
 * @param radiusH Horizontal radius.
 * @param radiusV Vertical radius.
 * @param color Fill color.
 */
QCAPI void DrawEllipseV(Vec2 center, float radiusH, float radiusV, Color color);
/**
 * @brief Draw an ellipse outline at integer coordinates.
 * @param centerX Center horizontal coordinate.
 * @param centerY Center vertical coordinate.
 * @param radiusH Horizontal radius.
 * @param radiusV Vertical radius.
 * @param color Outline color.
 */
QCAPI void DrawEllipseLines(int centerX, int centerY, float radiusH, float radiusV, Color color);
/**
 * @brief Draw an ellipse outline at a vector position.
 * @param center Ellipse center.
 * @param radiusH Horizontal radius.
 * @param radiusV Vertical radius.
 * @param color Outline color.
 */
QCAPI void DrawEllipseLinesV(Vec2 center, float radiusH, float radiusV, Color color);
/**
 * @brief Draw an ellipse outline with custom thickness.
 * @param center Ellipse center.
 * @param radiusH Horizontal radius.
 * @param radiusV Vertical radius.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawEllipseLinesEx(Vec2 center, float radiusH, float radiusV, float thick, Color color);
/**
 * @brief Draw a filled ring sector.
 * @param center Ring center.
 * @param innerRadius Inner radius.
 * @param outerRadius Outer radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arcs.
 * @param color Fill color.
 */
QCAPI void DrawRing(Vec2 center, float innerRadius, float outerRadius, float startAngle, float endAngle, int segments, Color color);
/**
 * @brief Draw the outlines of a ring sector.
 * @param center Ring center.
 * @param innerRadius Inner radius.
 * @param outerRadius Outer radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arcs.
 * @param color Outline color.
 */
QCAPI void DrawRingLines(Vec2 center, float innerRadius, float outerRadius, float startAngle, float endAngle, int segments, Color color);
/**
 * @brief Draw the outlines of a ring sector with custom thickness.
 * @param center Ring center.
 * @param innerRadius Inner radius.
 * @param outerRadius Outer radius.
 * @param startAngle Starting angle in degrees.
 * @param endAngle Ending angle in degrees.
 * @param segments Number of segments used to draw the arcs.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawRingLinesEx(Vec2 center, float innerRadius, float outerRadius, float startAngle, float endAngle, int segments, float thick, Color color);

/**
 * @brief Draw a polygon.
 * @param center Center position.
 * @param sides Number of sides.
 * @param radius Polygon radius.
 * @param rotation Rotation in degrees.
 * @param color Polygon color.
 */
QCAPI void DrawPoly(Vec2 center, int sides, float radius, float rotation, Color color);
/**
 * @brief Draw the outline of a regular polygon.
 * @param center Polygon center.
 * @param sides Number of polygon sides.
 * @param radius Distance from center to vertices.
 * @param rotation Polygon rotation in degrees.
 * @param color Outline color.
 */
QCAPI void DrawPolyLines(Vec2 center, int sides, float radius, float rotation, Color color);
/**
 * @brief Draw the outline of a regular polygon with custom thickness.
 * @param center Polygon center.
 * @param sides Number of polygon sides.
 * @param radius Distance from center to vertices.
 * @param rotation Polygon rotation in degrees.
 * @param thick Outline thickness in pixels.
 * @param color Outline color.
 */
QCAPI void DrawPolyLinesEx(Vec2 center, int sides, float radius, float rotation, float thick, Color color);
/**
 * @brief Set the texture and source rectangle used to draw shapes.
 * @param texture Shape texture.
 * @param rec Texture source rectangle.
 */
QCAPI void SetShapesTexture(Texture2D texture, Rectangle rec);
/**
 * @brief Get the texture currently used to draw shapes.
 * @return Current shapes texture.
 */
QCAPI Texture2D GetShapesTexture(void);
/**
 * @brief Get the source rectangle currently used for the shapes texture.
 * @return Current shapes texture rectangle.
 */
QCAPI Rectangle GetShapesTextureRectangle(void);

/**
 * @brief Draw a spline through points using linear interpolation.
 * @param points Spline control points.
 * @param pointCount Number of control points.
 * @param thick Line thickness in pixels.
 * @param color Spline color.
 */
QCAPI void DrawSplineLinear(const Vec2* pPoints, int pointCount, float thick, Color color);
/**
 * @brief Draw a spline through points using basis interpolation.
 * @param points Spline control points.
 * @param pointCount Number of control points.
 * @param thick Line thickness in pixels.
 * @param color Spline color.
 */
QCAPI void DrawSplineBasis(const Vec2* pPoints, int pointCount, float thick, Color color);
/**
 * @brief Draw a spline through points using Catmull-Rom interpolation.
 * @param points Spline control points.
 * @param pointCount Number of control points.
 * @param thick Line thickness in pixels.
 * @param color Spline color.
 */
QCAPI void DrawSplineCatmullRom(const Vec2* pPoints, int pointCount, float thick, Color color);
/**
 * @brief Draw a spline using quadratic Bezier interpolation.
 * @param points Spline control points.
 * @param pointCount Number of control points.
 * @param thick Line thickness in pixels.
 * @param color Spline color.
 */
QCAPI void DrawSplineBezierQuadratic(const Vec2* pPoints, int pointCount, float thick, Color color);
/**
 * @brief Draw a spline using cubic Bezier interpolation.
 * @param points Spline control points.
 * @param pointCount Number of control points.
 * @param thick Line thickness in pixels.
 * @param color Spline color.
 */
QCAPI void DrawSplineBezierCubic(const Vec2* pPoints, int pointCount, float thick, Color color);
/**
 * @brief Draw one linear spline segment.
 * @param p1 Segment start.
 * @param p2 Segment end.
 * @param thick Line thickness in pixels.
 * @param color Segment color.
 */
QCAPI void DrawSplineSegmentLinear(Vec2 p1, Vec2 p2, float thick, Color color);
/**
 * @brief Draw one basis spline segment.
 * @param p1 First control point.
 * @param p2 Second control point.
 * @param p3 Third control point.
 * @param p4 Fourth control point.
 * @param thick Line thickness in pixels.
 * @param color Segment color.
 */
QCAPI void DrawSplineSegmentBasis(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, float thick, Color color);
/**
 * @brief Draw one Catmull-Rom spline segment.
 * @param p1 First control point.
 * @param p2 Second control point.
 * @param p3 Third control point.
 * @param p4 Fourth control point.
 * @param thick Line thickness in pixels.
 * @param color Segment color.
 */
QCAPI void DrawSplineSegmentCatmullRom(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, float thick, Color color);
/**
 * @brief Draw one quadratic Bezier spline segment.
 * @param p1 Segment start.
 * @param c2 Control point.
 * @param p3 Segment end.
 * @param thick Line thickness in pixels.
 * @param color Segment color.
 */
QCAPI void DrawSplineSegmentBezierQuadratic(Vec2 p1, Vec2 c2, Vec2 p3, float thick, Color color);
/**
 * @brief Draw one cubic Bezier spline segment.
 * @param p1 Segment start.
 * @param c2 First control point.
 * @param c3 Second control point.
 * @param p4 Segment end.
 * @param thick Line thickness in pixels.
 * @param color Segment color.
 */
QCAPI void DrawSplineSegmentBezierCubic(Vec2 p1, Vec2 c2, Vec2 c3, Vec2 p4, float thick, Color color);
/**
 * @brief Evaluate a point on a linear spline.
 * @param startPos Spline start position.
 * @param endPos Spline end position.
 * @param t Normalized parameter.
 * @return Evaluated point.
 */
QCAPI Vec2 GetSplinePointLinear(Vec2 startPos, Vec2 endPos, float t);
/**
 * @brief Evaluate a point on a basis spline segment.
 * @param p1 First control point.
 * @param p2 Second control point.
 * @param p3 Third control point.
 * @param p4 Fourth control point.
 * @param t Normalized parameter.
 * @return Evaluated point.
 */
QCAPI Vec2 GetSplinePointBasis(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, float t);
/**
 * @brief Evaluate a point on a Catmull-Rom spline segment.
 * @param p1 First control point.
 * @param p2 Second control point.
 * @param p3 Third control point.
 * @param p4 Fourth control point.
 * @param t Normalized parameter.
 * @return Evaluated point.
 */
QCAPI Vec2 GetSplinePointCatmullRom(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, float t);
/**
 * @brief Evaluate a point on a quadratic Bezier spline.
 * @param p1 Spline start position.
 * @param c2 Control point.
 * @param p3 Spline end position.
 * @param t Normalized parameter.
 * @return Evaluated point.
 */
QCAPI Vec2 GetSplinePointBezierQuadratic(Vec2 p1, Vec2 c2, Vec2 p3, float t);
/**
 * @brief Evaluate a point on a cubic Bezier spline.
 * @param p1 Spline start position.
 * @param c2 First control point.
 * @param c3 Second control point.
 * @param p4 Spline end position.
 * @param t Normalized parameter.
 * @return Evaluated point.
 */
QCAPI Vec2 GetSplinePointBezierCubic(Vec2 p1, Vec2 c2, Vec2 c3, Vec2 p4, float t);

/**
 * @brief Draw a rounded rectangle.
 * @param rectangle Rectangle bounds.
 * @param roundness Roundness value (0.0 to 1.0).
 * @param segments Number of segments for corners.
 * @param color Rectangle color.
 */
QCAPI void DrawRectangleRounded(Rectangle rectangle, float roundness, int segments, Color color);

/**
 * @brief Fade a color by alpha.
 * @param color Color to fade.
 * @param alpha Alpha value (0.0 to 1.0).
 * @return Faded color.
 */
QCAPI Color Fade(Color color, float alpha);

/**
 * @brief Apply alpha to a color.
 * @param color Color to modify.
 * @param alpha Alpha value.
 * @return Color with alpha applied.
 */
QCAPI Color ColorAlpha(Color color, float alpha);

/**
 * @brief Tint a color by another color.
 * @param color Color to tint.
 * @param tint Tint color.
 * @return Tinted color.
 */
QCAPI Color ColorTint(Color color, Color tint);

/**
 * @brief Adjust color brightness.
 * @param color Color to adjust.
 * @param factor Brightness factor.
 * @return Adjusted color.
 */
QCAPI Color ColorBrightness(Color color, float factor);

/**
 * @brief Adjust color contrast.
 * @param color Color to adjust.
 * @param contrast Contrast factor.
 * @return Adjusted color.
 */
QCAPI Color ColorContrast(Color color, float contrast);

/**
 * @brief Get color from hex value.
 * @param hexValue Hex color value (0xRRGGBB).
 * @return Color.
 */
QCAPI Color GetColor(unsigned int hexValue);

/**
 * @brief Create color from normalized values (0.0-1.0 range).
 * @param r Red component (0.0-1.0).
 * @param g Green component (0.0-1.0).
 * @param b Blue component (0.0-1.0).
 * @param a Alpha component (0.0-1.0).
 * @return Color with values converted to 0-255 range.
 */
QCAPI Color ColorFromNormalized(float r, float g, float b, float a = 1.0f);

/**
 * @brief Check if two colors are equal.
 * @param col1 First color.
 * @param col2 Second color.
 * @return true if colors are equal.
 * @return false otherwise.
 */
QCAPI bool ColorIsEqual(Color col1, Color col2);

/**
 * @brief Get the integer (32-bit ARGB) representation of a color.
 * @param color Color to convert.
 * @return Integer value in the form 0xAARRGGBB.
 */
QCAPI int ColorToInt(Color color);

/**
 * @brief Get the normalized (0.0-1.0) RGBA components of a color.
 * @param color Color to convert.
 * @return Normalized vector (x=r, y=g, z=b, w=a).
 */
QCAPI Vec4 ColorNormalize(Color color);

/**
 * @brief Convert a color to HSV space.
 * @param color Color to convert.
 * @return HSV vector (x=hue 0-360, y=saturation 0-1, z=value 0-1).
 */
QCAPI Vec3 ColorToHSV(Color color);

/**
 * @brief Create a color from HSV values.
 * @param hue Hue (0-360).
 * @param saturation Saturation (0-1).
 * @param value Value (0-1).
 * @return Resulting color.
 */
QCAPI Color ColorFromHSV(float hue, float saturation, float value);

/**
 * @brief Blend two colors applying a tint factor to the source.
 * @param dst Destination color (bottom layer).
 * @param src Source color (top layer).
 * @param tint Tint color applied to the source.
 * @return Blended color.
 */
QCAPI Color ColorAlphaBlend(Color dst, Color src, Color tint);

/**
 * @brief Get the linear interpolation between two colors.
 * @param color1 First color.
 * @param color2 Second color.
 * @param factor Interpolation factor (0.0-1.0).
 * @return Interpolated color.
 */
QCAPI Color ColorLerp(Color color1, Color color2, float factor);

/**
 * @brief Check collision between two rectangles.
 * @param a First rectangle.
 * @param b Second rectangle.
 * @return true if rectangles collide.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionRecs(Rectangle a, Rectangle b);

/**
 * @brief Check collision between two circles.
 * @param center1 Center of first circle.
 * @param radius1 Radius of first circle.
 * @param center2 Center of second circle.
 * @param radius2 Radius of second circle.
 * @return true if circles collide.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionCircles(Vec2 center1, float radius1, Vec2 center2, float radius2);

/**
 * @brief Check collision between point and rectangle.
 * @param point Point position.
 * @param rect Rectangle.
 * @return true if point is in rectangle.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionPointRec(Vec2 point, Rectangle rect);

/**
 * @brief Check collision between point and circle.
 * @param point Point position.
 * @param center Circle center.
 * @param radius Circle radius.
 * @return true if point is in circle.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionPointCircle(Vec2 point, Vec2 center, float radius);

/**
 * @brief Check collision between circle and rectangle.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param rec Rectangle.
 * @return true if circle and rectangle collide.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionCircleRec(Vec2 center, float radius, Rectangle rec);

/**
 * @brief Check collision between circle and line.
 * @param center Circle center.
 * @param radius Circle radius.
 * @param p1 Line start point.
 * @param p2 Line end point.
 * @return true if circle and line collide.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionCircleLine(Vec2 center, float radius, Vec2 p1, Vec2 p2);

/**
 * @brief Check collision between point and triangle.
 * @param point Point position.
 * @param p1 Triangle vertex 1.
 * @param p2 Triangle vertex 2.
 * @param p3 Triangle vertex 3.
 * @return true if point is in triangle.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionPointTriangle(Vec2 point, Vec2 p1, Vec2 p2, Vec2 p3);

/**
 * @brief Check collision between point and line.
 * @param point Point position.
 * @param p1 Line start point.
 * @param p2 Line end point.
 * @param threshold Detection threshold.
 * @return true if point is on line.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionPointLine(Vec2 point, Vec2 p1, Vec2 p2, int threshold);

/**
 * @brief Check collision between point and polygon.
 * @param point Point position.
 * @param points Polygon vertices.
 * @param pointCount Number of polygon vertices.
 * @return true if point is inside polygon.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionPointPoly(Vec2 point, const Vec2* pPoints, int pointCount);

/**
 * @brief Check collision between two line segments.
 * @param startPos1 First line start point.
 * @param endPos1 First line end point.
 * @param startPos2 Second line start point.
 * @param endPos2 Second line end point.
 * @param collisionPoint Output collision point (may be nullptr).
 * @return true if lines collide.
 * @return false otherwise.
 */
QCAPI bool CheckCollisionLines(Vec2 startPos1, Vec2 endPos1, Vec2 startPos2, Vec2 endPos2, Vec2* pCollisionPoint);

/**
 * @brief Get the intersection rectangle of two rectangles.
 * @param rec1 First rectangle.
 * @param rec2 Second rectangle.
 * @return Overlapping rectangle.
 */
QCAPI Rectangle GetCollisionRec(Rectangle rec1, Rectangle rec2);

/**
 * @brief Wait for a specified time duration.
 * @param seconds Time to wait in seconds.
 */
QCAPI void WaitTime(double seconds);

/**
 * @brief Get a random integer value.
 * @param min Minimum value (inclusive).
 * @param max Maximum value (inclusive).
 * @return Random integer value.
 */
QCAPI int GetRandomValue(int min, int max);

/**
 * @brief Generate a random integer sequence.
 * @param count Number of values to generate.
 * @param min Minimum value (inclusive).
 * @param max Maximum value (inclusive).
 * @return Pointer to the generated integers, or nullptr on invalid input.
 */
QCAPI int* LoadRandomSequence(unsigned int count, int min, int max);

/**
 * @brief Unload a random sequence allocated by LoadRandomSequence.
 * @param sequence Sequence pointer to free.
 */
QCAPI void UnloadRandomSequence(int* pSequence);

/**
 * @brief Set the random number generator seed.
 * @param seed Random seed value.
 */
QCAPI void SetRandomSeed(unsigned int seed);

/**
 * @brief Check if the window is ready for drawing.
 * @return true if window is ready.
 * @return false otherwise.
 */
QCAPI bool IsWindowReady();

/**
 * @brief Check if a texture is ready for use.
 * @param texture Texture to check.
 * @return true if texture is ready.
 * @return false otherwise.
 */
QCAPI bool IsTextureReady(Texture2D texture);

/**
 * @brief Check if a shader is ready for use.
 * @param shader Shader to check.
 * @return true if shader is ready.
 * @return false otherwise.
 */
QCAPI bool IsShaderReady(Shader shader);

/**
 * @brief File path list structure.
 */
struct FilePathList
{
    unsigned int count = 0; // Filepaths entries count
    char** paths = nullptr; // Filepaths entries
};

/**
 * @brief Rename an existing file.
 * @param fileName Source path.
 * @param fileRename Destination path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int FileRename(const char* pFileName, const char* pFileRename);
/**
 * @brief Remove an existing file.
 * @param fileName File path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int FileRemove(const char* pFileName);
/**
 * @brief Copy a file.
 * @param srcPath Source path.
 * @param dstPath Destination path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int FileCopy(const char* pSrcPath, const char* pDstPath);
/**
 * @brief Move a file.
 * @param srcPath Source path.
 * @param dstPath Destination path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int FileMove(const char* pSrcPath, const char* pDstPath);
/**
 * @brief Replace text in an existing file.
 * @param fileName File path.
 * @param search Text to find.
 * @param replacement Replacement text.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int FileTextReplace(const char* pFileName, const char* pSearch, const char* pReplacement);
/**
 * @brief Find text in a file.
 * @param fileName File path.
 * @param search Text to find.
 * @return Matching byte index, or -1 when not found.
 */
QCAPI int FileTextFindIndex(const char* pFileName, const char* pSearch);
/**
 * @brief Check whether a file exists.
 * @param fileName File path.
 * @return True when the file exists.
 */
QCAPI bool FileExists(const char* pFileName);
/**
 * @brief Check whether a directory exists.
 * @param dirPath Directory path.
 * @return True when the directory exists.
 */
QCAPI bool DirectoryExists(const char* pDirPath);
/**
 * @brief Check a file extension.
 * @param fileName File path.
 * @param ext Extension, preferably including '.'.
 * @return True when it matches.
 */
QCAPI bool IsFileExtension(const char* pFileName, const char* pExt);
/**
 * @brief Get a file size in bytes.
 * @param fileName File path.
 * @return File length, or -1 on failure.
 */
QCAPI int GetFileLength(const char* pFileName);
/**
 * @brief Get the last modification time of a file.
 * @param fileName File path.
 * @return Platform file timestamp.
 */
QCAPI long GetFileModTime(const char* pFileName);
/**
 * @brief Get the extension portion of a path.
 * @param fileName File path.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetFileExtension(const char* pFileName);
/**
 * @brief Get the filename portion of a path.
 * @param filePath File path.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetFileName(const char* pFilePath);
/**
 * @brief Get a filename without its extension.
 * @param filePath File path.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetFileNameWithoutExt(const char* pFilePath);
/**
 * @brief Get the directory portion of a path.
 * @param filePath File path.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetDirectoryPath(const char* pFilePath);
/**
 * @brief Get the parent directory of a path.
 * @param dirPath Directory path.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetPrevDirectoryPath(const char* pDirPath);
/**
 * @brief Get the current working directory.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetWorkingDirectory(void);
/**
 * @brief Get the directory containing the application executable.
 * @return Pointer to a static result string.
 */
QCAPI const char* GetApplicationDirectory(void);
/**
 * @brief Create a directory and its missing parents.
 * @param dirPath Directory path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int MakeDirectory(const char* pDirPath);
/**
 * @brief Change the current working directory.
 * @param dirPath Directory path.
 * @return Zero on success, non-zero on failure.
 */
QCAPI int ChangeDirectory(const char* pDirPath);
/**
 * @brief Check whether a path identifies a file.
 * @param path Path to inspect.
 * @return True when it is a file.
 */
QCAPI bool IsPathFile(const char* pPath);
/**
 * @brief Check whether a path identifies a directory.
 * @param path Path to inspect.
 * @return True when it is a directory.
 */
QCAPI bool IsPathDirectory(const char* pPath);
/**
 * @brief Check whether a path is an absolute path.
 * @param path Path to inspect.
 * @return True when the path is absolute.
 */
QCAPI bool IsPathAbsolute(const char* pPath);
/**
 * @brief Validate a filename for the current platform.
 * @param fileName Filename to validate.
 * @return True when valid.
 */
QCAPI bool IsFileNameValid(const char* pFileName);
/**
 * @brief Load files and directories from a directory without recursion.
 * @param dirPath Directory path.
 * @return Allocated path list.
 */
QCAPI FilePathList LoadDirectoryFiles(const char* pDirPath);
/**
 * @brief Load directory entries with filtering and optional recursion.
 * @param basePath Base directory path.
 * @param filter Entry filter.
 * @param scanSubdirs Whether to scan subdirectories.
 * @return Allocated path list.
 */
QCAPI FilePathList LoadDirectoryFilesEx(const char* pBasePath, const char* pFilter, bool scanSubdirs);
/**
 * @brief Release a directory path list.
 * @param files Path list to release.
 */
QCAPI void UnloadDirectoryFiles(FilePathList files);
/**
 * @brief Check whether a file was dropped onto the window.
 * @return True when a drop is pending.
 */
QCAPI bool IsFileDropped(void);
/**
 * @brief Load paths from the latest file-drop operation.
 * @return Allocated path list.
 */
QCAPI FilePathList LoadDroppedFiles(void);
/**
 * @brief Release a dropped-file path list.
 * @param files Path list to release.
 */
QCAPI void UnloadDroppedFiles(FilePathList files);
/**
 * @brief Count entries in a directory without recursion.
 * @param dirPath Directory path.
 * @return Entry count.
 */
QCAPI unsigned int GetDirectoryFileCount(const char* pDirPath);
/**
 * @brief Count filtered directory entries with optional recursion.
 * @param basePath Base directory path.
 * @param filter Entry filter.
 * @param scanSubdirs Whether to scan subdirectories.
 * @return Entry count.
 */
QCAPI unsigned int GetDirectoryFileCountEx(const char* pBasePath, const char* pFilter, bool scanSubdirs);
#endif // __QUARK_CORE__
