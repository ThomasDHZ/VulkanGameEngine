#ifndef BindlessHelpersInclude
#define BindlessHelpersInclude
#include "MemoryPoolBindings.glsl"

//TextureMetadata Get2DTextureMetadata(uint index)
//{
//    TextureMetadata textureMetaData;
//    if (index >= bindlessBuffer.Texture2DCount) 
//    {
//        textureMetaData.Width       = 0;
//        textureMetaData.Height      = 0;
//        textureMetaData.Depth       = 0;
//        textureMetaData.MipLevels   = 1;
//        textureMetaData.LayerCount  = 1;
//        textureMetaData.Format      = 0;
//        textureMetaData.TextureType = 0;
//        textureMetaData.ArrayIndex  = 0;
//        return textureMetaData;
//    }
//
//    uint baseByteLocation = (uint(bindlessBuffer.Texture2DOffset - bindlessBuffer.MaterialOffset) / 4) + (index * (bindlessBuffer.Texture2DSize / 4));
//    textureMetaData.Width       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Height      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Depth       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.MipLevels   = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.LayerCount  = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Format      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.TextureType = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.ArrayIndex  = bindlessBuffer.Data[baseByteLocation++];
//    return textureMetaData;
//}
//
//TextureMetadata Get3DTextureMetadata(uint index)
//{
//    TextureMetadata textureMetaData;
//    if (index >= bindlessBuffer.Texture3DCount) 
//    {
//        textureMetaData.Width       = 0;
//        textureMetaData.Height      = 0;
//        textureMetaData.Depth       = 0;
//        textureMetaData.MipLevels   = 1;
//        textureMetaData.LayerCount  = 1;
//        textureMetaData.Format      = 0;
//        textureMetaData.TextureType = 0;
//        textureMetaData.ArrayIndex  = 0;
//        return textureMetaData;
//    }
//
//    uint baseByteLocation = (uint(bindlessBuffer.Texture3DOffset - bindlessBuffer.MaterialOffset) / 4) + (index * (bindlessBuffer.Texture3DSize / 4));
//    textureMetaData.Width       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Height      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Depth       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.MipLevels   = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.LayerCount  = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Format      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.TextureType = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.ArrayIndex  = bindlessBuffer.Data[baseByteLocation++];
//    return textureMetaData;
//}
//
//TextureMetadata GetCubeMapTextureMetadata(uint index)
//{
//    TextureMetadata textureMetaData;
//    if (index >= bindlessBuffer.TextureCubeMapCount) 
//    {
//        textureMetaData.Width       = 0;
//        textureMetaData.Height      = 0;
//        textureMetaData.Depth       = 0;
//        textureMetaData.MipLevels   = 1;
//        textureMetaData.LayerCount  = 1;
//        textureMetaData.Format      = 0;
//        textureMetaData.TextureType = 0;
//        textureMetaData.ArrayIndex  = 0;
//        return textureMetaData;
//    }
//
//    uint baseByteLocation = (uint(bindlessBuffer.TextureCubeMapOffset - bindlessBuffer.MaterialOffset) / 4) + (index * (bindlessBuffer.TextureCubeMapSize / 4));
//    textureMetaData.Width       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Height      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Depth       = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.MipLevels   = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.LayerCount  = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.Format      = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.TextureType = bindlessBuffer.Data[baseByteLocation++];
//    textureMetaData.ArrayIndex  = bindlessBuffer.Data[baseByteLocation++];
//    return textureMetaData;
//}
#endif