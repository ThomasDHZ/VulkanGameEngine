#include "GltfLoaderSystem.h"
#include <TypeDef.h>
//#include <glm/glm/gtc/type_ptr.inl>
#include <glm/gtc/quaternion.hpp>

using namespace tinygltf3;
GltfLoaderSystem& gltfLoaderSystem = GltfLoaderSystem::Get();

uint32 GltfLoaderSystem::GetNextGltfModelId()
{
    if (!m_freeModelIds.empty())
    {
        uint32 id = m_freeModelIds.back();
        m_freeModelIds.pop_back();
        return id;
    }
    return m_modelMap.size();
}

vec3 GltfLoaderSystem::CalcNodePosition(const tg3_node* node)
{
    return vec3(static_cast<float>(node->translation[0]),
                static_cast<float>(node->translation[1]),
                static_cast<float>(node->translation[2]));
}

Quaternion GltfLoaderSystem::CalcNodeRotation(const tg3_node* node)
{
    return Quaternion(static_cast<float>(node->rotation[0]),
                      static_cast<float>(node->rotation[1]),
                      static_cast<float>(node->rotation[2]),
                      static_cast<float>(node->rotation[3]));
}

vec3 GltfLoaderSystem::CalcNodeScale(const tg3_node* node)
{
    return vec3(static_cast<float>(node->scale[0]),
                static_cast<float>(node->scale[1]),
                static_cast<float>(node->scale[2]));
}

GltfModelId GltfLoaderSystem::LoadModel(const char* filePath)
{
    tg3_parse_options opts;
    tg3_error_stack errors;
    tg3_model model;

    tg3_parse_options_init(&opts);
    tg3_error_stack_init(&errors);

    tg3_error_code err = tg3_parse_file(&model, &errors, filePath, 10, &opts);
    tg3_error_stack_free(&errors);

    if (err != TG3_OK)
    {
        for (uint32 x = 0; x < errors.count; x++)
        {
            fprintf(stderr, "[%d] %s\n", (int)errors.entries[x].severity, errors.entries[x].message ? errors.entries[x].message : "(null)");
        }
        return UINT32_MAX;
    }
    GltfModelId modelIndex = GetNextGltfModelId();
    
    GltfModel outModel = GltfModel();
    tg3_scene scene = model.scenes[model.default_scene];
    for (auto x = 0; x < scene.nodes_count; x++)
    {
        gltfLoaderSystem.LoadNode(outModel, &model, &model.nodes[scene.nodes[x]], nullptr, (GltfNodeId)scene.nodes[x]);
    }
   
    return modelIndex;
}

void GltfLoaderSystem::LoadNode(GltfModel& outModel, tg3_model* tg3Model, const tg3_node* node, GltfNode* parentNode, GltfNodeId nodeIndex)
{
    GltfNode gltfNode = GltfNode
    {
        .NodeName = String(node->name.data, node->name.len),
        .NodeId = nodeIndex,
        .ParentNodeId = parentNode ? parentNode->NodeId : UINT32_MAX,
        .MeshIndex = UINT32_MAX,
        .NodeTransform = GltfTransform
        {
            .Position = CalcNodePosition(node),
            .Rotation = CalcNodeRotation(node),
            .Scale = CalcNodeScale(node)
        }
    };

    if (node->mesh >= 0)
    {
        gltfNode.MeshIndex = outModel.MeshList.size();
        outModel.MeshList.emplace_back(LoadMesh(tg3Model, node, nodeIndex));
    }

    for (int x = 0; x < tg3Model->animations_count; x++)
    {
        LoadAnimation(tg3Model, x);
    }

    for (int x = 0; x < node->children_count; x++)
    {
        LoadNode(outModel, tg3Model, &tg3Model->nodes[node->children[x]], &gltfNode, (GltfNodeId)node->children[x]);
    }
    outModel.NodeList.emplace_back(gltfNode);
}

GltfMesh GltfLoaderSystem::LoadMesh(const tg3_model* tg3Model, const tg3_node* node, uint32 nodeIndex)
{
    Vector<GltfPrimitive> gltfPrimitive;
    const tg3_mesh& mesh = tg3Model->meshes[node->mesh];
    for (uint32 x = 0; x < tg3Model->meshes[node->mesh].primitives_count; x++)
    {
        gltfPrimitive.emplace_back(LoadPrimitive(tg3Model, &tg3Model->meshes[node->mesh], x));
    }

    Vector<float> weightList;
    if (mesh.weights_count > 0)
    {
        weightList.assign(mesh.weights, mesh.weights + mesh.weights_count);
    }

    return GltfMesh
    {
        .MeshName = String(mesh.name.data, mesh.name.len),
        .NodeIndex = nodeIndex,
        .PrimitiveList = gltfPrimitive,
        .DefaultWeightList = weightList
    };
}

GltfPrimitive GltfLoaderSystem::LoadPrimitive(const tg3_model* tg3Model, const tg3_mesh* tg3Mesh, uint32 primitiveId)
{
    Vector<uint32> IndexList;
    UnorderedMap<String, GltfVertexAttribute> VertexAttributes;

    const tg3_primitive& gltfPrimitive = tg3Mesh->primitives[primitiveId];
    for (int x = 0; x < gltfPrimitive.attributes_count; x++)
    {
        const tg3_str_int_pair& attrEntry = gltfPrimitive.attributes[x];
        const tg3_accessor& accessor = tg3Model->accessors[attrEntry.value];
        const tg3_buffer_view& bufferView = tg3Model->buffer_views[accessor.buffer_view];
        const tg3_buffer& buffer = tg3Model->buffers[bufferView.buffer];

        String keyName(attrEntry.key.data, attrEntry.key.len);
        VertexAttributes[keyName] = DecodeVertexAttribute(*tg3Model, accessor, bufferView, buffer);
    }

    return GltfPrimitive
    {
        .VertexAttributeList = VertexAttributes, 
        .VertexIndices = DecodeIndices(*tg3Model, gltfPrimitive.indices),
        .VertexMode = static_cast<GltfVertexModeEnum>(gltfPrimitive.mode),
        .MaterialIndex = static_cast<uint32>(gltfPrimitive.material)
    };
}

GltfAnimation GltfLoaderSystem::LoadAnimation(const tg3_model* tg3Model, uint32 index)
{
    const tg3_animation animation = tg3Model->animations[index];

    Span animationChannel = Span(animation.channels, animation.channels_count);
    return GltfAnimation();
    //{
    //    .AnimationName = String(animation.name.data, animation.name.len),
    //    .AnimationTransform = animation.
    //};
}

GltfIndexBuffer GltfLoaderSystem::DecodeIndices(const tg3_model& model, int indexAccessorIdx)
{
    GltfIndexBuffer indexBuffer;
    if (indexAccessorIdx < 0) return indexBuffer;

    const auto& accessor = model.accessors[indexAccessorIdx];
    const auto& bufferView = model.buffer_views[accessor.buffer_view];
    const auto& buffer = model.buffers[bufferView.buffer];

    const byte* src = buffer.data.data + bufferView.byte_offset + accessor.byte_offset;
    switch (accessor.component_type)
    {
        case TG3_COMPONENT_TYPE_UNSIGNED_BYTE:
        {
            indexBuffer.type = GltfIndexBuffer::Type::Uint8;
            indexBuffer.data.assign(src, src + accessor.count * 1);
            break;
        }
        case TG3_COMPONENT_TYPE_UNSIGNED_SHORT:
        {
            indexBuffer.type = GltfIndexBuffer::Type::Uint16;
            indexBuffer.data.assign(src, src + accessor.count * 2);
            break;
        }
        case TG3_COMPONENT_TYPE_UNSIGNED_INT:
        {
            indexBuffer.type = GltfIndexBuffer::Type::Uint32;
            indexBuffer.data.assign(src, src + accessor.count * 4);
            break;
        }
    }
    indexBuffer.count = accessor.count;
    return indexBuffer;
}

GltfVertexAttributeTypeEnum GltfLoaderSystem::VertexAttributeMap(const char* name, uint32 length)
{
    if (length == 8 && memcmp(name, "POSITION", 8) == 0)     return gltfVertexAttributePosition;
    if (length == 6 && memcmp(name, "NORMAL", 6) == 0)       return gltfVertexAttributeNormal;
    if (length == 7 && memcmp(name, "TANGENT", 7) == 0)      return gltfVertexAttributeTangent;
    if (length == 10 && memcmp(name, "TEXCOORD_0", 10) == 0) return gltfVertexAttributeTexCoord0;
    if (length == 10 && memcmp(name, "TEXCOORD_1", 10) == 0) return gltfVertexAttributeTexCoord1;
    if (length == 7 && memcmp(name, "COLOR_0", 7) == 0)      return gltfVertexAttributeColor0;
    if (length == 9 && memcmp(name, "JOINTS_0", 9) == 0)     return gltfVertexAttributeJoints0;
    if (length == 9 && memcmp(name, "WEIGHTS_0", 9) == 0)    return gltfVertexAttributeWeights0;
    return gltfVertexAttributeUnknown;
}

GltfVertexAttribute GltfLoaderSystem::DecodeVertexAttribute(const tg3_model& model, const tg3_accessor& accessor, const tg3_buffer_view& bufferView, const tg3_buffer& buffer)
{
    int numComp = (accessor.type == TG3_TYPE_SCALAR ? 1 :
        accessor.type == TG3_TYPE_VEC2 ? 2 :
        accessor.type == TG3_TYPE_VEC3 ? 3 : 4);

    GltfVertexAttribute vertexAttribute;
    vertexAttribute.type = (accessor.type == TG3_TYPE_SCALAR ? GltfVertexAttribute::Type::Scalar :
                            accessor.type == TG3_TYPE_VEC2 ? GltfVertexAttribute::Type::Vec2 :
                            accessor.type == TG3_TYPE_VEC3 ? GltfVertexAttribute::Type::Vec3 : GltfVertexAttribute::Type::Vec4);
    vertexAttribute.count = accessor.count;
    vertexAttribute.data.resize(accessor.count * numComp);
    vertexAttribute.componentType = static_cast<GltfComponentTypeEnum>(accessor.component_type);
    vertexAttribute.byteStride = bufferView.byte_stride;

    const byte* src = buffer.data.data + bufferView.byte_offset + accessor.byte_offset;
    if (vertexAttribute.byteStride == 0)
    {
        if (accessor.component_type == TG3_COMPONENT_TYPE_FLOAT)
        {
            std::copy_n(reinterpret_cast<const float*>(src), vertexAttribute.data.size(), vertexAttribute.data.begin());
        }
        else
        {
            for (uint32 x = 0; x < accessor.count * numComp; ++x)
            {
                float value = 0;
                switch (accessor.component_type)
                {
                    case TG3_COMPONENT_TYPE_BYTE:
                    {
                        value = reinterpret_cast<const int8*>(src)[x];
                        if (accessor.normalized) value /= INT8_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_BYTE:
                    {
                        value = reinterpret_cast<const uint8*>(src)[x];
                        if (accessor.normalized) value /= UINT8_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_SHORT:
                    {
                        value = reinterpret_cast<const int16*>(src)[x];
                        if (accessor.normalized) value /= INT16_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_SHORT:
                    {
                        value = reinterpret_cast<const uint16*>(src)[x];
                        if (accessor.normalized) value /= UINT16_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_INT:
                    {
                        value = static_cast<float>(reinterpret_cast<const int32*>(src)[x]);
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_INT:
                    {
                        value = static_cast<float>(reinterpret_cast<const uint32*>(src)[x]);
                        break;
                    }
                }
                vertexAttribute.data[x] = value;
            }
        }
    }
    else
    {
        for (uint32 x = 0; x < accessor.count; ++x)
        {
            const uint8_t* elem = src + x * vertexAttribute.byteStride;
            for (int y = 0; y < numComp; ++y)
            {
                float value = 0;
                switch (accessor.component_type)
                {
                    case TG3_COMPONENT_TYPE_FLOAT:
                    {
                        value = reinterpret_cast<const float*>(elem)[y];
                        break;
                    }
                    case TG3_COMPONENT_TYPE_BYTE:
                    {
                        value = reinterpret_cast<const int8*>(elem)[y];
                        if (accessor.normalized) value /= INT8_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_BYTE:
                    {
                        value = reinterpret_cast<const uint8*>(elem)[y];
                        if (accessor.normalized) value /= UINT8_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_SHORT:
                    {
                        value = reinterpret_cast<const int16*>(elem)[y];
                        if (accessor.normalized) value /= INT16_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_SHORT:
                    {
                        value = reinterpret_cast<const uint16*>(elem)[y];
                        if (accessor.normalized) value /= UINT16_MAX;
                        break;
                    }
                    case TG3_COMPONENT_TYPE_INT:
                    {
                        value = static_cast<float>(reinterpret_cast<const int32*>(elem)[y]);
                        break;
                    }
                    case TG3_COMPONENT_TYPE_UNSIGNED_INT:
                    {
                        value = static_cast<float>(reinterpret_cast<const uint32*>(elem)[y]);
                        break;
                    }
                }
                vertexAttribute.data[x * numComp + y] = value;
            }
        }
    }
    return vertexAttribute;
}
//const tg3_scene* GltfLoaderSystem::GetScene(GltfModelId modelIndex) const
//{
//    if (modelIndex >= m_sceneList.size()) return nullptr;
//    return &m_sceneList[modelIndex];
//}
//
//const tg3_model* GltfLoaderSystem::GetModel(GltfModelId modelIndex) const
//{
//    if (modelIndex >= m_modelList.size()) return nullptr;
//    return &m_modelList[modelIndex];
//}
//
//void GltfLoaderSystem::Shutdown()
//{
//    for (auto& m : m_modelList)
//    {
//        tg3_model_free(&m);
//    }
//    m_modelList.clear();
//}
