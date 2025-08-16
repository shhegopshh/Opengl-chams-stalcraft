#include "pch.h"
#include <iostream>
#include <windows.h>
#include <MinHook.h>
#include <thread>
#include <vector>
#include <glew.h>
#include <glfw3.h>
#include <tchar.h>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/scalar_constants.hpp>

typedef BOOL(APIENTRY* twglSwapBuffers)(_In_ HDC hDc);
typedef void(APIENTRY* tglDrawElements)(GLenum mode, GLsizei count, GLenum type, const void* indices);
typedef void(APIENTRY* tglUniform4fv)(GLint location, GLsizei count, const GLfloat* value);
typedef void(APIENTRY* tglGetQueryObjectiv)(GLuint id, GLenum pname, GLint* params);
typedef void(APIENTRY* tglGetQueryObjectuiv)(GLuint id, GLenum pname, GLuint* params);
typedef void(APIENTRY* tglUniform4ui)(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void(APIENTRY* tglUniform1i)(GLint location, GLint v0);
typedef PROC(APIENTRY* func_wglGetProcAddress_t)(LPCSTR lpszProc);
typedef void(APIENTRY* tglBlendFunc)(GLenum sfactor, GLenum dfactor);

static twglSwapBuffers owglSwapBuffers = nullptr;
static tglDrawElements oglDrawElements = nullptr;
static tglUniform4fv oglUniform4fv = nullptr;
static tglGetQueryObjectiv oglGetQueryObjectiv = nullptr;
static tglGetQueryObjectuiv oglGetQueryObjectuiv = nullptr;
static tglUniform4ui oglUniform4ui = nullptr;
static tglUniform1i oglUniform1i = nullptr;
static func_wglGetProcAddress_t owglGetProcAddress = nullptr;
static tglBlendFunc oglBlendFunc = nullptr;

static tglDrawElements oglDrawElementsHook = nullptr;
static tglUniform4fv oglUniform4fvHook = nullptr;
static tglGetQueryObjectiv oglGetQueryObjectivHook = nullptr;
static tglGetQueryObjectuiv oglGetQueryObjectuivHook = nullptr;
static tglUniform4ui oglUniform4uiHook = nullptr;
static tglUniform1i oglUniform1iHook = nullptr;
static tglBlendFunc oglBlendFuncHook = nullptr;


static bool FirstInit = false;
static GLuint greenTexture = 0;
static bool uniform4fvCalled = false;


BOOL APIENTRY hwglSwapBuffers(_In_ HDC hDc) {
    if (!FirstInit) {
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK) {
            std::cerr << "GLEW initialization failed!" << std::endl;
        }
        FirstInit = true;
    }
    return owglSwapBuffers(hDc);
}

void mglUniform1iHook(GLint location, GLint v0) {
    oglUniform1i(location, v0);
}

void mglGetQueryObjectivHook(GLuint id, GLenum pname, GLint* params) {
    oglGetQueryObjectiv(id, pname, params);
    if (pname == GL_QUERY_RESULT_AVAILABLE)
        *params = GL_TRUE;
    else if (pname == GL_QUERY_RESULT)
        *params = 1;
}

void mglGetQueryObjectuivHook(GLuint id, GLenum pname, GLuint* params) {
    oglGetQueryObjectuiv(id, pname, params);
    if (pname == GL_QUERY_RESULT_AVAILABLE)
        *params = GL_TRUE;
    else if (pname == GL_QUERY_RESULT)
        *params = 1;
}

void mglUniform4fv(GLint location, GLsizei count, const GLfloat* value) {
    if (count >=4)
    {
        if (location == 20 || location == 6 || location == 21 || location == 35 || location == 6 || location == 22 || location == 22)
        {
            uniform4fvCalled = true;
        }
    }

    oglUniform4fv(location, count, value);
}

void mglUniform4ui(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3) {
    oglUniform4ui(location, v0, v1, v2, v3);
}


void mglDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices) {

    if (count == 3918) {

        static GLuint redTexture = 0;
        if (redTexture == 0) {
            glGenTextures(1, &redTexture);
            glBindTexture(GL_TEXTURE_2D, redTexture);

            unsigned char redColor[4] = { 0, 255, 0, 255 };
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, redColor);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }

        GLint oldTexture;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);
        GLint oldActiveTexture;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
        GLboolean blendEnabled;
        glGetBooleanv(GL_BLEND, &blendEnabled);
        GLint blendSrc, blendDst;
        glGetIntegerv(GL_BLEND_SRC, &blendSrc);
        glGetIntegerv(GL_BLEND_DST, &blendDst);
        GLfloat blendColorRGBA[4];
        glGetFloatv(GL_BLEND_COLOR, blendColorRGBA);
        GLfloat depthRange[2];
        glGetFloatv(GL_DEPTH_RANGE, depthRange);


        GLint maxTextureUnits;
        glGetIntegerv(GL_MAX_TEXTURE_UNITS, &maxTextureUnits);

        for (GLint i = 0; i < maxTextureUnits; i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, redTexture);
        }

        glDepthRangef(1, 0);
        glEnable(GL_BLEND);
        glDepthRangef(1, 0.5);
        glBlendFunc(GL_ONE, GL_CONSTANT_COLOR);
        glBlendColor(1.0f, 0.0f, 0.90196f, 1.0f);
        oglDrawElements(mode, count, type, indices);
        glDepthRangef(1, 0.5);

        oglDrawElements(GL_TRIANGLES, count, type, indices);
        glDepthRangef(depthRange[0], depthRange[1]);
        glActiveTexture(oldActiveTexture);
        glBindTexture(GL_TEXTURE_2D, oldTexture);
        if (!blendEnabled) {
            glDisable(GL_BLEND);
        }
        else {
            glEnable(GL_BLEND);
        }
        glBlendFunc(blendSrc, blendDst);
        glBlendColor(blendColorRGBA[0], blendColorRGBA[1], blendColorRGBA[2], blendColorRGBA[3]);
    }




    if (uniform4fvCalled) {
        uniform4fvCalled = false;  static GLuint redTexture = 0;
        if (redTexture == 0) {
            glGenTextures(1, &redTexture);
            glBindTexture(GL_TEXTURE_2D, redTexture);

            unsigned char redColor[4] = { 255, 0, 230, 255 };
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, redColor);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }

        GLint oldTexture;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);
        GLint oldActiveTexture;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
        GLboolean blendEnabled;
        glGetBooleanv(GL_BLEND, &blendEnabled);
        GLint blendSrc, blendDst;
        glGetIntegerv(GL_BLEND_SRC, &blendSrc);
        glGetIntegerv(GL_BLEND_DST, &blendDst);
        GLfloat blendColorRGBA[4];
        glGetFloatv(GL_BLEND_COLOR, blendColorRGBA);
        GLfloat depthRange[2];
        glGetFloatv(GL_DEPTH_RANGE, depthRange);


        GLint maxTextureUnits;
        glGetIntegerv(GL_MAX_TEXTURE_UNITS, &maxTextureUnits);

        for (GLint i = 0; i < maxTextureUnits; i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, redTexture);
        }

        glDepthRangef(1, 0);
        glEnable(GL_BLEND);
        glDepthRangef(1, 0.5);
        glBlendFunc(GL_ONE, GL_CONSTANT_COLOR);
        glBlendColor(1.0f, 0.0f, 0.90196f, 1.0f);
        oglDrawElements(mode, count, type, indices);
        glDepthRangef(1, 0.5);

        oglDrawElements(GL_TRIANGLES, count, type, indices);
        glDepthRangef(depthRange[0], depthRange[1]);
        glActiveTexture(oldActiveTexture);
        glBindTexture(GL_TEXTURE_2D, oldTexture);
        if (!blendEnabled) {
            glDisable(GL_BLEND);
        }
        else {
            glEnable(GL_BLEND);
        }
        glBlendFunc(blendSrc, blendDst);
        glBlendColor(blendColorRGBA[0], blendColorRGBA[1], blendColorRGBA[2], blendColorRGBA[3]);

    }
    else {
        oglDrawElements(mode, count, type, indices);
    }
}

PROC APIENTRY hwglGetProcAddress(LPCSTR ProcName) {
    HMODULE hMod = GetModuleHandle(L"opengl32.dll");

    if (!strcmp(ProcName, "glUniform1i")) {
        if (!oglUniform1iHook) {
            MH_Initialize();
            oglUniform1iHook = (tglUniform1i)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglUniform1iHook, mglUniform1iHook, (void**)&oglUniform1i) != MH_OK) {
                std::cerr << "Failed to create hook for glUniform1i" << std::endl;
            }
            MH_EnableHook(oglUniform1iHook);
        }
    }

    if (!strcmp(ProcName, "glBlendFunc")) {
        if (!oglBlendFuncHook) {
            MH_Initialize();
            oglBlendFuncHook = (tglBlendFunc)owglGetProcAddress(ProcName);
            oglBlendFunc = (tglBlendFunc)owglGetProcAddress(ProcName);
        }
    }

    else if (!strcmp(ProcName, "glDrawElements")) {
        if (!oglDrawElementsHook) {
            MH_Initialize();
            oglDrawElementsHook = (tglDrawElements)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglDrawElementsHook, mglDrawElements, (void**)&oglDrawElements) != MH_OK) {
                std::cerr << "Failed to create hook for glDrawElements" << std::endl;
            }
            MH_EnableHook(oglDrawElementsHook);
        }
    }
    else if (!strcmp(ProcName, "glUniform4fv")) {
        if (!oglUniform4fvHook) {
            MH_Initialize();
            oglUniform4fvHook = (tglUniform4fv)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglUniform4fvHook, mglUniform4fv, (void**)&oglUniform4fv) != MH_OK) {
                std::cerr << "Failed to create hook for glUniform4fv" << std::endl;
            }
            MH_EnableHook(oglUniform4fvHook);
        }
    }
    else if (!strcmp(ProcName, "glUniform4ui")) {
        if (!oglUniform4uiHook) {
            MH_Initialize();
            oglUniform4uiHook = (tglUniform4ui)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglUniform4uiHook, mglUniform4ui, (void**)&oglUniform4ui) != MH_OK) {
                std::cerr << "Failed to create hook for glUniform4ui" << std::endl;
            }
            MH_EnableHook(oglUniform4uiHook);
        }
    }
    else if (!strcmp(ProcName, "glGetQueryObjectiv")) {
        if (!oglGetQueryObjectivHook) {
            MH_Initialize();
            oglGetQueryObjectivHook = (tglGetQueryObjectiv)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglGetQueryObjectivHook, mglGetQueryObjectivHook, (void**)&oglGetQueryObjectiv) != MH_OK) {
                std::cerr << "Failed to create hook for glGetQueryObjectiv" << std::endl;
            }
            MH_EnableHook(oglGetQueryObjectivHook);
        }
    }
    else if (!strcmp(ProcName, "glGetQueryObjectuiv")) {
        if (!oglGetQueryObjectuivHook) {
            MH_Initialize();
            oglGetQueryObjectuivHook = (tglGetQueryObjectuiv)owglGetProcAddress(ProcName);
            if (MH_CreateHook(oglGetQueryObjectuivHook, mglGetQueryObjectuivHook, (void**)&oglGetQueryObjectuiv) != MH_OK) {
                std::cerr << "Failed to create hook for glGetQueryObjectuiv" << std::endl;
            }
            MH_EnableHook(oglGetQueryObjectuivHook);
        }
    }

    return owglGetProcAddress(ProcName);
}

DWORD WINAPI OpenglInit(__in  LPVOID lpParameter) {
    while (GetModuleHandle(L"opengl32.dll") == 0) {
        Sleep(100);
    }

    HMODULE hMod = GetModuleHandle(L"opengl32.dll");
    if (hMod) {
        void* ptrSwapBuffers = GetProcAddress(hMod, "wglSwapBuffers");
        if (ptrSwapBuffers) {
            MH_Initialize();
            if (MH_CreateHook(ptrSwapBuffers, hwglSwapBuffers, reinterpret_cast<void**>(&owglSwapBuffers)) != MH_OK) {
                std::cerr << "Failed to create hook for wglSwapBuffers" << std::endl;
            }
            MH_EnableHook(ptrSwapBuffers);
        }
        else {
            std::cerr << "Failed to get wglSwapBuffers address" << std::endl;
            return 1;
        }

        auto wglGetProcAddressFunc = (func_wglGetProcAddress_t)GetProcAddress(hMod, "wglGetProcAddress");
        if (wglGetProcAddressFunc)
        {
            if (MH_CreateHook(wglGetProcAddressFunc, hwglGetProcAddress, (void**)&owglGetProcAddress) != MH_OK)
            {
                std::cerr << "Failed to create hook for wglGetProcAddress" << std::endl;
            }
            MH_EnableHook(wglGetProcAddressFunc);
        }
        else {
            std::cerr << "Failed to get wglGetProcAddress address" << std::endl;
            return 1;
        }
    }
    return 1;
}


BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        CreateThread(0, 0, LPTHREAD_START_ROUTINE(OpenglInit), hModule, 0, 0);
        break;
    case DLL_PROCESS_DETACH:
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
        break;
    }
    return TRUE;
}