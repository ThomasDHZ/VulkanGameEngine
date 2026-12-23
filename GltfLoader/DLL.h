#pragma once
#include <stdlib.h>

#if defined(_WIN32)
#ifdef TinyGLTF_DLL_EXPORTS
#define ModelLoader_DLL_EXPORT __declspec(dllexport)
#else
#define ModelLoader_DLL_EXPORT __declspec(dllimport)
#endif
#else
#define ModelLoader_DLL_EXPORT __attribute__((visibility("default")))
#endif