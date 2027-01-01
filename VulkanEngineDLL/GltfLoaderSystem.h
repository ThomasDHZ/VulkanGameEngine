#pragma once
#include "DLL.h"
#include <Platform.h>
#define TINYGLTF3_ENABLE_FS
#include <tinygltf/tiny_gltf_v3.h>
#include <variant>

enum GltfVertexModeEnum : uint32
{
    gltfVertexTypePoints,
    gltfVertexTypeLines,
    gltfVertexTypeLineLoop,
    gltfVertexTypeLineStrip,
    gltfVertexTypeTriangles,
    gltfVertexTypeTriangleStripe,
    gltfVertexTypeTriangleFan
};

enum GltfCameraType : uint32
{
    gltfCameraOrthographic,
    gltfCameraPerspective
};

enum GltfComponentTypeEnum : uint32
{
    gltfComponentTypeByte   = 5120,
    gltfComponentTypeUByte  = 5121,
    gltfComponentTypeShort  = 5122,
    gltfComponentTypeUShort = 5123,
    gltfComponentTypeInt    = 5124,
    gltfComponentTypeUInt   = 5125,
    gltfComponentTypeFloat  = 5126,
    gltfComponentTypeDouble = 5130
};

enum GltfVertexAttributeTypeEnum : uint32
{
    gltfVertexAttributeUnknown = -1,
    gltfVertexAttributePosition,
    gltfVertexAttributeNormal,
    gltfVertexAttributeTangent,
    gltfVertexAttributeTexCoord0,
    gltfVertexAttributeTexCoord1,
    gltfVertexAttributeColor0,
    gltfVertexAttributeJoints0,
    gltfVertexAttributeWeights0,
    gltfVertexAttributeCount
};

struct GltfTransform
{
    vec3	   Position = vec3(0.0f);
    Quaternion Rotation;
    vec3	   Scale = vec3(1.0f);
    mat4	   WorldMatrix = mat4(1.0f);
};

struct GltfNode
{
    String		   NodeName;
    uint32         NodeId = UINT32_MAX;
    uint32		   ParentNodeId = UINT32_MAX;
    uint32         CameraIndex = UINT32_MAX;
    uint32		   MeshIndex = UINT32_MAX;
    uint32         SkinIndex = UINT32_MAX;
    uint32         LightIndex = UINT32_MAX;
    uint32         AudioIndex = UINT32_MAX;
    GltfTransform  NodeTransform;
    Vector<float>  DefaultWeightList;
    Vector<uint32> ChildNodeIndexList;
};

struct GltfVertexAttribute {
    enum class Type { Scalar, Vec2, Vec3, Vec4 };
    Type type;
    GltfComponentTypeEnum componentType;
    uint32_t count;
    uint32_t byteStride;
    Vector<byte> data;
};

struct GltfIndexBuffer 
{
    enum class Type { Uint8, Uint16, Uint32 };
    Type type;
    uint32_t count;
    Vector<byte> data;
};

struct GltfMaterial
{

};

struct GltfTexture
{

};

struct GltfAnimation
{
    String AnimationName;
    GltfTransform AnimationTransform;
    Vector<float> AnimationWeights;
};

struct GltfSkin
{

};

struct GltfPerspectiveCamera
{
    float AspectRatio;
    float yFov;
    float zFar;
    float zNear;
};

struct GltfCamera
{
    String          CameraName;
    GltfCameraType  CameraType;
};

struct GltfLight
{

};

struct GltfAudio
{

};

struct GltfPrimitive
{
    UnorderedMap<String, GltfVertexAttribute> VertexAttributeList;
    GltfIndexBuffer                           VertexIndices;
    GltfVertexModeEnum                        VertexMode;
    uint32                                    MaterialIndex = UINT32_MAX;
};

struct GltfMesh
{
    String		          MeshName;
    uint32                NodeIndex = UINT32_MAX;
    Vector<GltfPrimitive> PrimitiveList;
    Vector<float>         DefaultWeightList;
};

struct GltfModel
{
    Vector<GltfNode>      NodeList;
    Vector<GltfMesh>      MeshList;
    Vector<GltfMaterial>  MaterialList;
    Vector<GltfTexture>   TextureList;
    Vector<VkSampler>     SamplerList;
    Vector<GltfAnimation> AnimationList;
    Vector<GltfSkin>      SkinList;
    Vector<GltfCamera>    CameraList;
    Vector<GltfLight>     LightList;
    Vector<GltfAudio>     SoundList;
};

enum class GltfAnimPath { Translation, Rotation, Scale, Weights };
enum class GltfInterpolation { Linear, Step, CubicSpline };

struct GltfAnimationChannel
{
    GltfAnimPath    path;
    uint32          targetNode;
    uint32          samplerIndex;
};

struct GltfAnimationSampler
{
    GltfInterpolation interpolation;
    Vector<float>     input;    // timestamps (seconds), count = keyframes
    Vector<float>     output;   // values, count = keyframes * numComp (or *3 for CUBICSPLINE)
};

//struct GltfAnimation
//{
//    String              AnimationName;
//    Vector<GltfAnimationChannel> Channels;
//    Vector<GltfAnimationSampler>  Samplers;
//};

typedef uint32 GltfSceneId;
typedef uint32 GltfModelId;
typedef uint32 GltfMeshId;
typedef uint32 GltfNodeId;
class GltfLoaderSystem
{
public:
    static GltfLoaderSystem& Get();

private:
    GltfLoaderSystem() = default;
    ~GltfLoaderSystem() = default;
    GltfLoaderSystem(const GltfLoaderSystem&) = delete;
    GltfLoaderSystem operator=(const GltfLoaderSystem&) = delete;
    GltfLoaderSystem(GltfLoaderSystem&&) = delete;
    GltfLoaderSystem& operator=(GltfLoaderSystem&&) = delete;

    vec3                        CalcNodePosition(const tg3_node* node);
    Quaternion                  CalcNodeRotation(const tg3_node* node);
    vec3                        CalcNodeScale(const tg3_node* node);

    GltfMesh                    LoadMesh(const tg3_model* tg3Model, const tg3_node* node, uint32 nodeIndex);
    GltfPrimitive               LoadPrimitive(const tg3_model* tg3Model, const tg3_mesh* tg3Mesh, uint32 primitiveId);
    GltfAnimation               LoadAnimation(const tg3_model* tg3Model, uint32 index);
    GltfVertexAttribute         DecodeVertexAttribute(const tg3_model& model, const tg3_accessor& accessor, const tg3_buffer_view& bufferView, const tg3_buffer& buffer);
    GltfIndexBuffer             DecodeIndices(const tg3_model& model, int indexAccessorIdx);
    GltfVertexAttributeTypeEnum VertexAttributeMap(const char* name, uint32 length);

private:
    UnorderedMap<GltfModelId, GltfModel> m_modelMap;
    Vector<uint32>						 m_freeModelIds;
    uint32			    GetNextGltfModelId();
public:
    //tg3_scene         LoadScene(GltfModelId modelIndex);
    GltfModelId         LoadModel(const char* filePath);
    void                LoadNode(GltfModel& model, tg3_model* tg3Model, const tg3_node* node, GltfNode* parentNode, GltfNodeId nodeIndex);
    //const tg3_scene*  GetScene(GltfModelId modelIndex) const;
    //const tg3_model*  GetModel(GltfModelId modelIndex) const;
    //void              Shutdown();
};
extern GltfLoaderSystem& gltfLoaderSystem;
inline GltfLoaderSystem& GltfLoaderSystem::Get()
{
    static GltfLoaderSystem instance;
    return instance;
}
