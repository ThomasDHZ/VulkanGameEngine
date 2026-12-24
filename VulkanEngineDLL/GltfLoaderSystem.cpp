#include "GltfLoaderSystem.h"
#include <TypeDef.h>
//#include <glm/glm/gtc/type_ptr.inl>
#include <glm/gtc/quaternion.hpp>

using namespace tinygltf3;
GltfLoaderSystem& gltfLoaderSystem = GltfLoaderSystem::Get();

vec3 GltfLoaderSystem::CalcNodePosition(const tg3_node& node)
{
    return vec3(static_cast<float>(node.translation[0]),
                static_cast<float>(node.translation[1]),
                static_cast<float>(node.translation[2]));
}

Quaternion GltfLoaderSystem::CalcNodeRotation(const tg3_node& node)
{
    return Quaternion(static_cast<float>(node.rotation[0]),
                      static_cast<float>(node.rotation[1]),
                      static_cast<float>(node.rotation[2]),
                      static_cast<float>(node.rotation[3]));
}

vec3 GltfLoaderSystem::CalcNodeScale(const tg3_node& node)
{
    return vec3(static_cast<float>(node.scale[0]),
                static_cast<float>(node.scale[1]),
                static_cast<float>(node.scale[2]));
}

uint32 GltfLoaderSystem::LoadModel(const char* filePath)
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
        for (uint32_t x = 0; x < errors.count; x++)
        {
            fprintf(stderr, "[%d] %s\n", (int)errors.entries[x].severity, errors.entries[x].message ? errors.entries[x].message : "(null)");
        }
        return UINT32_MAX;
    }

    m_modelList.push_back(model);
    return (uint32_t)m_modelList.size() - 1;
}

void GltfLoaderSystem::LoadNode(tg3_model* model, tg3_node& node, GltfNode& parentNode, uint32 index)
{
    GltfNode gltfNode = GltfNode
    {
        .NodeId = index,
        .ParentNodeId = parentNode.NodeId,
        .NodeName = String(node.name.data, node.name.len),
        .Position = CalcNodePosition(node),
        .Rotation = CalcNodeRotation(node),
        .Scale = CalcNodeScale(node)
    };

    for (size_t x = 0; x < node.children_count; x++)
    {
        tg3_node childNode = model->nodes[node.children[x]];
        LoadNode(model, childNode, gltfNode, x);
    }
}

const tg3_model* GltfLoaderSystem::GetModel(uint32_t index) const
{
    if (index >= m_modelList.size()) return nullptr;
    return &m_modelList[index];
}

void GltfLoaderSystem::Shutdown()
{
    for (auto& m : m_modelList)
    {
        tg3_model_free(&m);
    }
    m_modelList.clear();
}
