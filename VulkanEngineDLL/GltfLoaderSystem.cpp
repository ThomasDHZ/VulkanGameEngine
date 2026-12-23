#include "GltfLoaderSystem.h"

using namespace tinygltf3;
GltfLoaderSystem& gltfLoaderSystem = GltfLoaderSystem::Get();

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
