#include <QuarkCore/QuarkCore.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
    bool NearlyEqual(float a, float b, float eps = 1e-4f)
    {
        return std::fabs(a - b) <= eps;
    }

    int CheckAnimationTiming()
    {
        constexpr const char* GLTF_TEXT = R"({"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],
"nodes":[{"name":"Mover"}],
"animations":[{"name":"Move","channels":[{"sampler":0,"target":{"node":0,"path":"translation"}}],
"samplers":[{"input":0,"output":1,"interpolation":"LINEAR"}]}],
"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"SCALAR","min":[0],"max":[1]},
{"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"}],
"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":12},{"buffer":0,"byteOffset":12,"byteLength":36}],
"buffers":[{"byteLength":48,"uri":"data:application/octet-stream;base64,AAAAAAAAgD4AAIA/AAAAAAAAAAAAAAAAAACAPwAAAAAAAAAAAAAAQAAAAAAAAAAA"}]})";
        const std::filesystem::path path = std::filesystem::temp_directory_path() / "quark_animation_timing.gltf";
        std::ofstream(path) << GLTF_TEXT;
        int count = 0;
        ModelSkeleton skeleton;
        ModelAnimation* pAnimations = LoadModelAnimations(path.string().c_str(), &count, &skeleton);
        std::error_code error;
        std::filesystem::remove(path, error);
        const bool hasSkeleton = skeleton.boneCount > 0 && skeleton.bones && skeleton.bindPose &&
            count == 1 && skeleton.boneCount == pAnimations[0].boneCount;
        UnloadModelSkeleton(skeleton);
        if (!hasSkeleton || skeleton.bones)
        {
            std::cerr << "skeleton of the file was not read" << std::endl;
            UnloadModelAnimations(pAnimations, count);
            return 7;
        }
        if (count != 1 || !NearlyEqual(pAnimations[0].duration, 1.0f, 0.001f) || !pAnimations[0].bones)
        {
            std::cerr << "animation was not read with its real duration" << std::endl;
            UnloadModelAnimations(pAnimations, count);
            return 5;
        }
        int mover = -1;
        for (unsigned int bone = 0; bone < pAnimations[0].boneCount; ++bone)
        {
            if (std::strcmp(pAnimations[0].bones[bone].name, "Mover") == 0)
            {
                mover = static_cast<int>(bone);
            }
        }
        const int quarter = static_cast<int>(std::lround(0.25f * pAnimations[0].frameRate));
        const bool isTimed = mover >= 0 && pAnimations[0].keyframeCount > quarter &&
            NearlyEqual(pAnimations[0].keyframePoses[quarter][mover].translation.x, 1.0f, 0.001f);
        UnloadModelAnimations(pAnimations, count);
        if (!isTimed)
        {
            std::cerr << "keyframes are not placed by their time" << std::endl;
            return 6;
        }
        return 0;
    }
} // anonymous

int main()
{
    Model model{};
    model.meshCount = 1;
    model.meshes = new Mesh[1]{};
    Mesh& mesh = model.meshes[0];
    mesh.vertexCount = 1;
    mesh.triangleCount = 1;
    mesh.vertices = new float[3]{0.0f, 0.0f, 0.0f};
    mesh.normals = new float[3]{0.0f, 0.0f, 1.0f};
    mesh.texcoords = new float[2]{0.0f, 0.0f};
    mesh.indices = new unsigned short[3]{0, 0, 0};
    mesh.boneCount = 1;
    mesh.boneIndices = new unsigned char[4]{0, 0, 0, 0};
    mesh.boneWeights = new float[4]{1.0f, 0.0f, 0.0f, 0.0f};
    mesh.boneOffsets = new Matrix[1]{Mat4::translation(-10.0f, 0.0f, 0.0f)};
    mesh.boneOffsetCount = 1;

    model.skeleton.boneCount = 1;
    model.skeleton.bones = new BoneInfo[1];
    model.skeleton.bones[0].parent = -1;
    std::strncpy(model.skeleton.bones[0].name, "BoneRoot", sizeof(model.skeleton.bones[0].name) - 1);
    model.skeleton.bindPose = new Transform[1];
    model.skeleton.bindPose[0] = Transform{{10.0f, 0.0f, 0.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};
    model.boneMatrices = new Matrix[1];

    ModelAnimation animation{};
    animation.boneCount = 1;
    animation.keyframeCount = 1;
    animation.keyframePoses = new ModelAnimPose[1];
    animation.keyframePoses[0] = new Transform[1];
    animation.keyframePoses[0][0] = Transform{{12.0f, 0.0f, 0.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};

    UpdateModelAnimation(model, animation, 0.0f);

    if (model.boneMatrices == nullptr)
    {
        std::cerr << "boneMatrices were not allocated" << std::endl;
        return 1;
    }

    if (mesh.animVertices == nullptr || mesh.animNormals == nullptr)
    {
        std::cerr << "animated vertex buffers were not generated" << std::endl;
        return 2;
    }

    if (!NearlyEqual(mesh.animVertices[0], 2.0f))
    {
        std::cerr << "mesh vertex was not skinned to the animation transform: "
                  << mesh.animVertices[0] << std::endl;
        return 3;
    }

    if (!NearlyEqual(model.boneMatrices[0].m[12], 12.0f))
    {
        std::cerr << "bone matrix translation is wrong: " << model.boneMatrices[0].m[12] << std::endl;
        return 4;
    }

    const Transform pose{ { 15.0f, 0.0f, 0.0f }, Quaternion{ 0.0f, 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } };
    UpdateModelPose(model, &pose, 1);
    if (!NearlyEqual(mesh.animVertices[0], 5.0f))
    {
        std::cerr << "mesh vertex was not skinned to the given pose: " << mesh.animVertices[0] << std::endl;
        return 7;
    }

    delete[] mesh.boneOffsets;
    delete[] model.meshes;
    delete[] model.skeleton.bones;
    delete[] model.skeleton.bindPose;
    delete[] model.boneMatrices;
    for (int i = 0; i < animation.keyframeCount; ++i)
    {
        delete[] animation.keyframePoses[i];
    }
    delete[] animation.keyframePoses;

    return CheckAnimationTiming();
}
