/*
    ========================================================

        Quark 3D Module
        By Quark Engine Development Team

    --------------------------------------------------------

    This file contains:
        * ASSIMP-based model loading
        * 3D rendering with OpenGL
        * Mesh and material management

    ========================================================
*/

#ifndef __QUARK_3D__
#define __QUARK_3D__

#include "QuarkMath.hpp"

#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <memory>
// Forward declarations
struct Shader;
struct Camera3D;
struct Mesh;
struct Model;
struct Image;

/**
 * @brief Vertex data for 3D meshes.
 */
struct Vertex3D
{
    Vec3 position;
    Vec3 normal;
    Vec2 texCoord;
};

/**
 * @brief Vertex with its own color, used by DrawTexturedTriangles3D().
 */
struct ColoredVertex3D
{
    Vec3 position;
    Vec2 texCoord;
    Color color;
};

/**
 * @brief How fog gets thicker with the distance from the camera.
 */
enum class EFogMode3D
{
    NONE = 0,               ///< No fog.
    LINEAR = 1,             ///< Grows evenly between a start and an end distance.
    EXPONENTIAL = 2,        ///< Grows quickly near the camera and slowly far away.
    EXPONENTIAL_SQUARED = 3 ///< Keeps near objects clear and grows quickly further away.
};

/**
 * @brief Distance fog.
 */
struct SFog3D
{
    /** Fog curve. */
    EFogMode3D m_Mode = EFogMode3D::NONE;
    /** Color of the full fog. Alpha is ignored. */
    Color m_Color = { 128, 128, 128, 255 };
    /** Thickness in the exponential modes. */
    float m_Density = 0.01f;
    /** Distance where linear fog starts. */
    float m_Start = 0.0f;
    /** Distance where linear fog hides everything. */
    float m_End = 300.0f;
};

/**
 * @brief Fog values in the form used by shaders.
 *
 * The distance of a point is dot(m_Plane.xyz, point) + m_Plane.w. Linear fog keeps
 * m_Params.y - distance * m_Params.x of the color, exponential fog uses distance * m_Params.x
 * as the exponent. m_Params.z holds the EFogMode3D value.
 */
struct SFogUniforms3D
{
    Vec4 m_Plane;
    Vec4 m_Params;
    Vec4 m_Color;
};

/**
 * @brief Screen-sized picture of the light that falls on 2D graphics.
 *
 * The texture covers the whole render target and is usually the texture of a render texture with
 * the same aspect ratio. The color under a pixel times m_Scale multiplies the drawn color.
 */
struct SLightMap3D
{
    /** Light picture; an invalid texture means full light. */
    Texture2D m_Texture = {};
    /** Light that the brightest value of the texture stands for. */
    float m_Scale = 1.0f;
};

/**
 * @brief Ray for raycasting operations.
 */
struct Ray
{
    Vec3 position{0.0f, 0.0f, 0.0f};  // Ray starting point
    Vec3 direction{0.0f, 0.0f, 1.0f}; // Ray direction (normalized)
};

struct RayCollision
{
    bool hit = false;
    float distance = 0.0f;
    Vec3 point{0.0f, 0.0f, 0.0f};
    Vec3 normal{0.0f, 0.0f, 0.0f};
};

/**
 * @brief Material map index.
 */
enum MaterialMapIndex
{
    MATERIAL_MAP_ALBEDO = 0, // Albedo material (same as: MATERIAL_MAP_DIFFUSE)
    MATERIAL_MAP_METALNESS,  // Metalness material (same as: MATERIAL_MAP_SPECULAR)
    MATERIAL_MAP_NORMAL,     // Normal material
    MATERIAL_MAP_ROUGHNESS,  // Roughness material
    MATERIAL_MAP_OCCLUSION,  // Ambient occlusion material
    MATERIAL_MAP_EMISSION,   // Emission material
    MATERIAL_MAP_HEIGHT,     // Heightmap material
    MATERIAL_MAP_CUBEMAP,    // Cubemap material (NOTE: Uses GL_TEXTURE_CUBE_MAP)
    MATERIAL_MAP_IRRADIANCE, // Irradiance material (NOTE: Uses GL_TEXTURE_CUBE_MAP)
    MATERIAL_MAP_PREFILTER,  // Prefilter material (NOTE: Uses GL_TEXTURE_CUBE_MAP)
    MATERIAL_MAP_BRDF        // Brdf material
};

/**
 * @brief Material map.
 */
struct MaterialMap
{
    Texture2D texture;  // Material map texture
    Color color;        // Material map color
    float value = 0.0f; // Material map value
};

/**
 * @brief Material properties.
 */
struct Material
{
    Shader* shader = nullptr;                   // Material shader
    MaterialMap* maps = nullptr;                // Material maps array (MAX_MATERIAL_MAPS)
    float params[4] = {0.0f, 0.0f, 0.0f, 0.0f}; // Material generic parameters (if required)
};

/**
 * @brief Set material map color.
 *
 * @param material Material to modify.
 * @param mapIndex Index of material map to color (e.g. MATERIAL_MAP_ALBEDO).
 * @param color Color to set.
 */
QCAPI void SetMaterialColor(Material& material, int mapIndex, Color color);

QCAPI void UploadMesh(Mesh* pMesh, bool dynamic);
QCAPI void UpdateMeshBuffer(Mesh mesh, int index, const void* pData, int dataSize, int offset);
QCAPI void UnloadMesh(Mesh mesh);
QCAPI void DrawMesh(Mesh mesh, Material material, Matrix transform);
QCAPI void DrawMeshInstanced(Mesh mesh, Material material, const Matrix* pTransforms, int instances);
QCAPI BoundingBox GetMeshBoundingBox(Mesh mesh);
QCAPI BoundingBox GetModelBoundingBox(Model model);
QCAPI void GenMeshTangents(Mesh* pMesh);
QCAPI bool ExportMesh(Mesh mesh, const char* pFileName);
QCAPI bool ExportMeshAsCode(Mesh mesh, const char* pFileName);

QCAPI Mesh GenMeshPoly(int sides, float radius);
QCAPI Mesh GenMeshPlane(float width, float length, int resX, int resZ);
QCAPI Mesh GenMeshCube(float width, float height, float length);
QCAPI Mesh GenMeshSphere(float radius, int rings, int slices);
QCAPI Mesh GenMeshHemiSphere(float radius, int rings, int slices);
QCAPI Mesh GenMeshCylinder(float radius, float height, int slices);
QCAPI Mesh GenMeshCone(float radius, float height, int slices);
QCAPI Mesh GenMeshTorus(float radius, float size, int radSeg, int sides);
QCAPI Mesh GenMeshKnot(float radius, float size, int radSeg, int sides);
QCAPI Mesh GenMeshHeightmap(Image heightmap, Vec3 size);
QCAPI Mesh GenMeshCubicmap(Image cubicmap, Vec3 cubeSize);

// Backward compatibility
#define MATERIAL_MAP_DIFFUSE MATERIAL_MAP_ALBEDO
#define MATERIAL_MAP_SPECULAR MATERIAL_MAP_METALNESS
#define MAX_MESH_VERTEX_BUFFERS 9

/**
 * @brief Transform, vertex transformation data.
 */
struct Transform
{
    Vec3 translation{0.0f, 0.0f, 0.0f};
    Quaternion rotation{0.0f, 0.0f, 0.0f, 1.0f};
    Vec3 scale{1.0f, 1.0f, 1.0f};
};

/**
 * @brief Bone information.
 */
struct BoneInfo
{
    char name[32] = {0};
    int parent = -1;
};

// Anim pose, an array of Transform[]
using ModelAnimPose = Transform*;

/**
 * @brief Skeleton with bone hierarchy and bind pose.
 */
struct ModelSkeleton
{
    unsigned int boneCount = 0;
    BoneInfo* bones = nullptr;
    ModelAnimPose bindPose = nullptr;
};

/**
 * @brief Model animation sequence data.
 */
struct ModelAnimation
{
    char name[32] = {0};
    unsigned int boneCount = 0;
    int keyframeCount = 0;
    ModelAnimPose* keyframePoses = nullptr;
    float frameRate = 60.0f;   // Keyframes per second
    float duration = 0.0f;     // Length in seconds
    BoneInfo* bones = nullptr; // Skeleton of the file, boneCount elements (may be null)
};

/**
 * @brief Mesh structure containing vertices and indices.
 */
struct Mesh
{
    int vertexCount = 0;   // Number of vertices stored in arrays
    int triangleCount = 0; // Number of triangles stored (indexed or not)

    float* vertices = nullptr;  // Vertex position (XYZ - 3 components per vertex)
    float* texcoords = nullptr; // Vertex texture coordinates (UV - 2 components per vertex)
    float* texcoords2 = nullptr;
    float* normals = nullptr;
    float* tangents = nullptr;
    unsigned char* colors = nullptr;
    unsigned short* indices = nullptr;

    int boneCount = 0; // Number of bones (MAX: 256 bones)
    unsigned char* boneIndices = nullptr;
    float* boneWeights = nullptr;
    Matrix* boneOffsets = nullptr;
    int boneOffsetCount = 0;

    float* animVertices = nullptr;
    float* animNormals = nullptr;
    float* bindVertices = nullptr;
    float* bindNormals = nullptr;

    unsigned int vaoId = 0; // OpenGL Vertex Array Object ID
    unsigned int vboId = 0; // OpenGL Vertex Buffer Object ID
    unsigned int eboId = 0; // OpenGL Element Buffer Object ID

    float* bindTangents = nullptr;
};

/**
 * @brief 3D Model loaded from file.
 */
struct Model
{
    Matrix transform = Matrix(); // Local transform matrix

    int meshCount = 0;
    int materialCount = 0;
    Mesh* meshes = nullptr;
    Material* materials = nullptr;
    int* meshMaterial = nullptr;

    ModelSkeleton skeleton;

    ModelAnimPose currentPose;
    Matrix* boneMatrices = nullptr;

    std::string directory;
    unsigned int id = 0;
};

/**
 * @brief Load a 3D model from file using ASSIMP.
 *
 * Supported formats: obj, fbx, gltf, glb, dae, blend, 3ds, ase, ply, and more.
 *
 * @param pFilePath Path to the model file.
 * @return Loaded model.
 * @return Empty model on failure.
 */
QCAPI Model LoadModel(const char* pFilePath);

/** * @brief Create a model from a single mesh.
 *
 * @param pName Name identifier for the model.
 * @param mesh Mesh to create model from.
 * @return Loaded model.
 */
QCAPI Model LoadModelFromMesh(const char* pName, Mesh mesh);
QCAPI Model LoadModelFromMesh(Mesh mesh);
QCAPI Material LoadMaterialDefault();
QCAPI bool IsModelValid(Model model);
QCAPI Material* LoadMaterials(const char* pFileName, int* pMaterialCount);
QCAPI bool IsMaterialValid(Material material);
QCAPI void UnloadMaterial(Material material);
QCAPI void SetMaterialTexture(Material* pMaterial, int mapType, Texture2D texture);
QCAPI void SetModelMeshMaterial(Model* pModel, int meshId, int materialId);

/** * @brief Unload a model and free its resources.
 *
 * @param model Model to unload.
 */
QCAPI void UnloadModel(Model& model);

/**
 * @brief Load model animations from file (release with UnloadModelAnimations).
 *
 * Every animation is sampled at ModelAnimation::frameRate, so frame = seconds * frameRate.
 *
 * @param pFileName Path to the animated model file (fbx, gltf, glb, dae, ...).
 * @param pAnimCount Output number of loaded animations.
 * @return Allocated array of ModelAnimation.
 */
QCAPI ModelAnimation* LoadModelAnimations(const char* pFileName, int* pAnimCount);

/**
 * @brief Load model animations and the skeleton of the file, which is also read without animations.
 *
 * @param pFileName Path to the animated model file (fbx, gltf, glb, dae, ...).
 * @param pAnimCount Output number of loaded animations.
 * @param pOutSkeleton Receives the bones and the rest pose (release with UnloadModelSkeleton); may be null.
 * @return Allocated array of ModelAnimation.
 */
QCAPI ModelAnimation* LoadModelAnimations(const char* pFileName, int* pAnimCount, ModelSkeleton* pOutSkeleton);

/**
 * @brief Unload a skeleton loaded with LoadModelAnimations.
 *
 * @param skeleton Skeleton to unload.
 */
QCAPI void UnloadModelSkeleton(ModelSkeleton& skeleton);

/**
 * @brief Update the model animation pose at a given frame (CPU/GPU skinning + bone matrices).
 *
 * @param model Model to update.
 * @param anim ModelAnimation data.
 * @param frame Animation frame (may be fractional, auto-wrapped).
 */
QCAPI void UpdateModelAnimation(Model model, ModelAnimation anim, float frame);

/**
 * @brief Update the model animation pose, blending two animations (CPU/GPU skinning + bone matrices).
 *
 * @param model Model to update.
 * @param animA First animation.
 * @param frameA Frame of the first animation.
 * @param animB Second animation.
 * @param frameB Frame of the second animation.
 * @param blend Blending factor between 0.0f and 1.0f.
 */
QCAPI void UpdateModelAnimationEx(Model model, ModelAnimation animA, float frameA, ModelAnimation animB, float frameB, float blend);

/**
 * @brief Pose the model with one local transform per bone and update its meshes.
 *
 * @param model Model to update.
 * @param pPose Local bone transforms in the order of model.skeleton.bones.
 * @param boneCount Number of transforms; must match model.skeleton.boneCount.
 */
QCAPI void UpdateModelPose(Model model, const Transform* pPose, int boneCount);

/**
 * @brief Check if the model animation skeleton matches the model skeleton.
 *
 * @param model Model to check.
 * @param anim ModelAnimation data.
 * @return True if the animation is valid for the model.
 */
QCAPI bool IsModelAnimationValid(Model model, ModelAnimation anim);

/**
 * @brief Unload an array of ModelAnimation loaded with LoadModelAnimations.
 *
 * @param pAnimations Allocated ModelAnimation array.
 * @param animCount Number of animations in the array.
 */
QCAPI void UnloadModelAnimations(ModelAnimation* pAnimations, int animCount);

/**
 * @brief Draw a model (with texture if set).
 *
 * @param model Model to draw.
 * @param position Position in world space.
 * @param scale Scale factor.
 * @param tint Color tint.
 */
QCAPI void DrawModel(Model model, Vec3 position, float scale, Color tint);

/**
 * @brief Draw a model with extended parameters.
 *
 * @param model Model to draw.
 * @param position Position in world space.
 * @param rotationAxis Axis to rotate around.
 * @param rotationAngle Rotation angle in radians.
 * @param scale Scale vector.
 * @param tint Color tint.
 */
QCAPI void DrawModelEx(Model model, Vec3 position, Vec3 rotationAxis,
                       float rotationAngle, Vec3 scale, Color tint);

/**
 * @brief Draw a model wires (with texture if set).
 *
 * @param model Model to draw.
 * @param position Position in world space.
 * @param scale Scale factor.
 * @param tint Color tint.
 */
QCAPI void DrawModelWires(Model model, Vec3 position, float scale, Color tint);

/**
 * @brief Draw a model wires with extended parameters.
 *
 * @param model Model to draw.
 * @param position Position in world space.
 * @param rotationAxis Axis to rotate around.
 * @param rotationAngle Rotation angle in radians.
 * @param scale Scale vector.
 * @param tint Color tint.
 */
QCAPI void DrawModelWiresEx(Model model, Vec3 position, Vec3 rotationAxis,
                            float rotationAngle, Vec3 scale, Color tint);

/**
 * @brief Draw a model with extended parameters.
 *
 * @param model Model to draw.
 * @param transform Model transformation matrix.
 */
QCAPI void DrawModelEx(Model model, const Mat4& transform);

/**
 * @brief Draw a bounding box.
 */
QCAPI void DrawBoundingBox(BoundingBox box, Color color);

/**
 * @brief Draw a billboard texture.
 */
QCAPI void DrawBillboard(const Camera3D& camera, Texture2D texture, Vec3 position,
                         float scale, Color tint);

/**
 * @brief Draw a billboard texture with source rectangle.
 */
QCAPI void DrawBillboardRec(const Camera3D& camera, Texture2D texture, Rectangle source,
                            Vec3 position, Vec2 size, Color tint);

/**
 * @brief Draw a billboard with advanced parameters.
 */
QCAPI void DrawBillboardPro(const Camera3D& camera, Texture2D texture, Rectangle source,
                            Vec3 position, Vec3 up, Vec2 size, Vec2 origin, float rotation, Color tint);

/**
 * @brief Set the view and projection matrices for 3D rendering.
 *
 * @param view View matrix.
 * @param projection Projection matrix.
 */
QCAPI void Set3DView(const Mat4& view, const Mat4& projection);

/**
 * @brief Draw a plane.
 * @param center Center position.
 * @param size Plane size.
 * @param color Plane color.
 */
QCAPI void DrawPlane(Vec3 center, Vec2 size, Color color);

/**
 * @brief Draw a cube.
 * @param position Center position.
 * @param size Cube size.
 * @param color Cube color.
 */
QCAPI void DrawCubeV(Vec3 position, Vec3 size, Color color);

/**
 * @brief Draw a cube.
 * @param position Center position.
 * @param width Width.
 * @param height Height.
 * @param length Length.
 * @param color Cube color.
 */
QCAPI void DrawCube(Vec3 position, float width, float height, float length, Color color);

/**
 * @brief Draw a sphere.
 * @param centerPos Center position.
 * @param radius Sphere radius.
 * @param color Sphere color.
 */
QCAPI void DrawSphere(Vec3 centerPos, float radius, Color color);

/**
 * @brief Draw a sphere with extended parameters.
 * @param centerPos Center position.
 * @param radius Sphere radius.
 * @param rings Number of rings.
 * @param slices Number of slices.
 * @param color Sphere color.
 */
QCAPI void DrawSphereEx(Vec3 centerPos, float radius, int rings, int slices, Color color);

/**
 * @brief Draw a sphere wireframe.
 * @param centerPos Center position.
 * @param radius Sphere radius.
 * @param rings Number of rings.
 * @param slices Number of slices.
 * @param color Sphere color.
 */
QCAPI void DrawSphereWires(Vec3 centerPos, float radius, int rings, int slices, Color color);

/**
 * @brief Draw a line in 3D space.
 * @param startPos Start position.
 * @param endPos End position.
 * @param color Line color.
 */
QCAPI void DrawLine3D(Vec3 startPos, Vec3 endPos, Color color);
QCAPI void DrawPoint3D(Vec3 position, Color color);
QCAPI void DrawCircle3D(Vec3 center, float radius, Vec3 rotationAxis, float rotationAngle, Color color);
QCAPI void DrawTriangle3D(Vec3 v1, Vec3 v2, Vec3 v3, Color color);

/**
 * @brief Draw unlit, textured, transparent triangles in one batch.
 *
 * Uses the mode set by BeginBlendMode(). Triangles are hidden by nearer geometry, but do not write
 * depth themselves, and both sides are visible. Sort them back to front when the blend mode needs it.
 *
 * @param texture Texture to apply; an invalid texture draws plain vertex colors.
 * @param pVertices Triangle list, three vertices per triangle.
 * @param vertexCount Number of vertices; an incomplete last triangle is ignored.
 */
QCAPI void DrawTexturedTriangles3D(Texture2D texture, const ColoredVertex3D* pVertices, int vertexCount);

/**
 * @brief Draw unlit, textured, transparent triangles in one batch and cover them with fog.
 *
 * Works like the version without fog. Additive triangles need black fog to fade out.
 *
 * @param texture Texture to apply; an invalid texture draws plain vertex colors.
 * @param pVertices Triangle list, three vertices per triangle.
 * @param vertexCount Number of vertices; an incomplete last triangle is ignored.
 * @param fog Fog settings.
 */
QCAPI void DrawTexturedTriangles3D(Texture2D texture, const ColoredVertex3D* pVertices, int vertexCount,
                                   const SFog3D& fog);

/**
 * @brief Draw textured, transparent triangles in one batch, lit by a light map and covered with fog.
 *
 * Works like the version with fog. The light changes the color, but not the transparency.
 *
 * @param texture Texture to apply; an invalid texture draws plain vertex colors.
 * @param pVertices Triangle list, three vertices per triangle.
 * @param vertexCount Number of vertices; an incomplete last triangle is ignored.
 * @param fog Fog settings.
 * @param lightMap Light that falls on the triangles.
 */
QCAPI void DrawTexturedTriangles3D(Texture2D texture, const ColoredVertex3D* pVertices, int vertexCount,
                                   const SFog3D& fog, const SLightMap3D& lightMap);

/**
 * @brief Convert fog settings to shader values.
 *
 * @param fog Fog settings.
 * @param view View matrix of the camera. Multiply it by a model matrix to get the plane in model space.
 * @return Values for a shader; all zero without fog.
 */
QCAPI SFogUniforms3D BuildFogUniforms3D(const SFog3D& fog, const Mat4& view);
QCAPI void DrawTriangleStrip3D(const Vec3* pPoints, int pointCount, Color color);
QCAPI void DrawCapsule(Vec3 startPos, Vec3 endPos, float radius, int rings, int slices, Color color);
QCAPI void DrawCapsuleWires(Vec3 startPos, Vec3 endPos, float radius, int rings, int slices, Color color);
QCAPI void DrawRay(Ray ray, Color color);

/**
 * @brief Draw a grid.
 * @param slices Number of slices.
 * @param spacing Spacing between slices.
 */
QCAPI void DrawGrid(int slices, float spacing, Color color = GRAY);

inline RayCollision GetRayCollisionTriangle(Ray ray, Vec3 a, Vec3 b, Vec3 c)
{
    RayCollision result{};

    const Vec3 edge1 = b - a;
    const Vec3 edge2 = c - a;
    const Vec3 p = ray.direction.cross(edge2);
    const float det = edge1.dot(p);

    if (std::fabs(det) <= EPSILON)
    {
        return result;
    }

    const float invDet = 1.0f / det;
    const Vec3 t = ray.position - a;
    const float u = t.dot(p) * invDet;
    if (u < 0.0f || u > 1.0f)
    {
        return result;
    }

    const Vec3 q = t.cross(edge1);
    const float v = ray.direction.dot(q) * invDet;
    if (v < 0.0f || (u + v) > 1.0f)
    {
        return result;
    }

    const float distance = edge2.dot(q) * invDet;
    if (distance < 0.0f)
    {
        return result;
    }

    result.hit = true;
    result.distance = distance;
    result.point = ray.position + ray.direction * distance;
    result.normal = edge1.cross(edge2).normalized();
    return result;
}

inline RayCollision GetRayCollisionBox(Ray ray, BoundingBox box)
{
    RayCollision result{};

    const auto safeInv = [](float value)
    {
        return (std::fabs(value) <= EPSILON) ? INFINITY : (1.0f / value);
    };

    const float invX = safeInv(ray.direction.x);
    const float invY = safeInv(ray.direction.y);
    const float invZ = safeInv(ray.direction.z);

    float tmin = (box.min.x - ray.position.x) * invX;
    float tmax = (box.max.x - ray.position.x) * invX;
    if (tmin > tmax)
    {
        std::swap(tmin, tmax);
    }

    float tymin = (box.min.y - ray.position.y) * invY;
    float tymax = (box.max.y - ray.position.y) * invY;
    if (tymin > tymax)
    {
        std::swap(tymin, tymax);
    }

    if ((tmin > tymax) || (tymin > tmax))
    {
        return result;
    }

    if (tymin > tmin)
    {
        tmin = tymin;
    }
    if (tymax < tmax)
    {
        tmax = tymax;
    }

    float tzmin = (box.min.z - ray.position.z) * invZ;
    float tzmax = (box.max.z - ray.position.z) * invZ;
    if (tzmin > tzmax)
    {
        std::swap(tzmin, tzmax);
    }

    if ((tmin > tzmax) || (tzmin > tmax))
    {
        return result;
    }

    if (tzmin > tmin)
    {
        tmin = tzmin;
    }
    if (tzmax < tmax)
    {
        tmax = tzmax;
    }

    const float distance = (tmin >= 0.0f) ? tmin : tmax;
    if (distance < 0.0f || !std::isfinite(distance))
    {
        return result;
    }

    result.hit = true;
    result.distance = distance;
    result.point = ray.position + ray.direction * distance;
    return result;
}

/**
 * @brief Check collision between two spheres.
 * @param center1 Center of the first sphere.
 * @param radius1 Radius of the first sphere.
 * @param center2 Center of the second sphere.
 * @param radius2 Radius of the second sphere.
 * @return True if the spheres collide.
 */
QCAPI bool CheckCollisionSpheres(Vec3 center1, float radius1, Vec3 center2, float radius2);

/**
 * @brief Check collision between two bounding boxes.
 * @param box1 First bounding box.
 * @param box2 Second bounding box.
 * @return True if the boxes intersect.
 */
QCAPI bool CheckCollisionBoxes(BoundingBox box1, BoundingBox box2);

/**
 * @brief Check collision between a bounding box and a sphere.
 * @param box Bounding box.
 * @param center Sphere center.
 * @param radius Sphere radius.
 * @return True if the box and sphere collide.
 */
QCAPI bool CheckCollisionBoxSphere(BoundingBox box, Vec3 center, float radius);

/**
 * @brief Get collision info between a ray and a sphere.
 * @param ray Ray to test.
 * @param center Sphere center.
 * @param radius Sphere radius.
 * @return RayCollision result.
 */
QCAPI RayCollision GetRayCollisionSphere(Ray ray, Vec3 center, float radius);

/**
 * @brief Get collision info between a ray and a mesh (all triangles, transformed).
 * @param ray Ray to test.
 * @param mesh Mesh to test against.
 * @param transform Mesh transformation matrix.
 * @return RayCollision result (nearest hit).
 */
QCAPI RayCollision GetRayCollisionMesh(Ray ray, Mesh mesh, Matrix transform);

/**
 * @brief Get collision info between a ray and a quadrilateral.
 * @param ray Ray to test.
 * @param p1,p2,p3,p4 Quadrilateral vertex positions.
 * @return RayCollision result.
 */
QCAPI RayCollision GetRayCollisionQuad(Ray ray, Vec3 p1, Vec3 p2, Vec3 p3, Vec3 p4);

/**
 * @brief Draw a cube outline (wireframe).
 * @param position Center position.
 * @param width Width.
 * @param height Height.
 * @param length Length.
 * @param color Wire color.
 */
QCAPI void DrawCubeWires(Vec3 position, float width, float height, float length, Color color);

/**
 * @brief Draw a cube wireframe.
 * @param position Center position.
 * @param size Cube size.
 * @param color Cube color.
 */
QCAPI void DrawCubeWiresV(Vec3 position, Vec3 size, Color color);

/**
 * @brief Draw a cylinder.
 * @param position Center position.
 * @param radiusTop Top radius.
 * @param radiusBottom Bottom radius.
 * @param height Cylinder height.
 * @param slices Number of slices.
 * @param color Cylinder color.
 */
QCAPI void DrawCylinder(Vec3 position, float radiusTop, float radiusBottom, float height, int slices, Color color);

/**
 * @brief Draw a cylinder with start and end positions.
 * @param startPos Start position.
 * @param endPos End position.
 * @param startRadius Start radius.
 * @param endRadius End radius.
 * @param sides Number of sides.
 * @param color Cylinder color.
 */
QCAPI void DrawCylinderEx(Vec3 startPos, Vec3 endPos, float startRadius, float endRadius, int sides, Color color);

/**
 * @brief Draw a cylinder wireframe.
 * @param position Center position.
 * @param radiusTop Top radius.
 * @param radiusBottom Bottom radius.
 * @param height Cylinder height.
 * @param slices Number of slices.
 * @param color Cylinder color.
 */
QCAPI void DrawCylinderWires(Vec3 position, float radiusTop, float radiusBottom, float height, int slices, Color color);

/**
 * @brief Draw a cylinder wireframe with start and end positions.
 * @param startPos Start position.
 * @param endPos End position.
 * @param startRadius Start radius.
 * @param endRadius End radius.
 * @param slices Number of slices.
 * @param color Cylinder color.
 */
QCAPI void DrawCylinderWiresEx(Vec3 startPos, Vec3 endPos, float startRadius, float endRadius, int slices, Color color);
#endif // __QUARK_3D__
