if(NOT QC_ANDROID_PREFIX)
    message(FATAL_ERROR "Set QC_ANDROID_PREFIX to the folder with the Android builds of SDL3, assimp, freetype and OpenAL")
endif()

set(QC_ANDROID_LIB_DIR "${QC_ANDROID_PREFIX}/lib")
set(QC_ANDROID_INCLUDE_DIR "${QC_ANDROID_PREFIX}/include")

add_library(SDL3::SDL3 SHARED IMPORTED GLOBAL)
set_target_properties(SDL3::SDL3 PROPERTIES
    IMPORTED_LOCATION "${QC_ANDROID_LIB_DIR}/libSDL3.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QC_ANDROID_INCLUDE_DIR}")

add_library(OpenAL::OpenAL SHARED IMPORTED GLOBAL)
set_target_properties(OpenAL::OpenAL PROPERTIES
    IMPORTED_LOCATION "${QC_ANDROID_LIB_DIR}/libopenal.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QC_ANDROID_INCLUDE_DIR}")

add_library(ZLIB::ZLIB STATIC IMPORTED GLOBAL)
set_target_properties(ZLIB::ZLIB PROPERTIES IMPORTED_LOCATION "${QC_ANDROID_LIB_DIR}/libzlibstatic.a")

add_library(assimp::assimp STATIC IMPORTED GLOBAL)
set_target_properties(assimp::assimp PROPERTIES
    IMPORTED_LOCATION "${QC_ANDROID_LIB_DIR}/libassimp.a"
    INTERFACE_INCLUDE_DIRECTORIES "${QC_ANDROID_INCLUDE_DIR}"
    INTERFACE_LINK_LIBRARIES ZLIB::ZLIB)

add_library(freetype STATIC IMPORTED GLOBAL)
set_target_properties(freetype PROPERTIES
    IMPORTED_LOCATION "${QC_ANDROID_LIB_DIR}/libfreetype.a"
    INTERFACE_INCLUDE_DIRECTORIES "${QC_ANDROID_INCLUDE_DIR}/freetype2")

add_library(glad STATIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/src/glad.c")
target_include_directories(glad PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include")
set_target_properties(glad PROPERTIES POSITION_INDEPENDENT_CODE ON)

find_library(QC_ANDROID_GLES_LIB GLESv3 REQUIRED)
find_library(QC_ANDROID_EGL_LIB EGL REQUIRED)
find_library(QC_ANDROID_LOG_LIB log REQUIRED)
find_library(QC_ANDROID_ANDROID_LIB android REQUIRED)

add_library(QuarkCore-Combined STATIC
    src/QuarkCore.cpp
    src/QuarkInput.cpp
    src/QuarkLights.cpp
    src/QuarkNetwork.cpp
    src/QuarkWindow.cpp
    src/QuarkImage.cpp
    src/QuarkUtils.cpp
    src/Renderer/QuarkGpuSelect.cpp
    src/Renderer/QuarkFramePacer.cpp
    src/Renderer/QuarkShaderDiskCache.cpp
    src/Renderer/QuarkGL/QuarkGLRenderer.cpp
    src/Renderer/QuarkGL/QuarkGLDevice.cpp
    src/Renderer/QuarkGL/QuarkGLBatch.cpp
    src/Renderer/QuarkGL/QuarkGLShader.cpp
    src/Renderer/QuarkGL/QuarkGLTexture.cpp
    src/Renderer/QuarkGL/QuarkGLFont.cpp
    src/Renderer/QuarkGL/QuarkGL3D.cpp
)
target_include_directories(QuarkCore-Combined PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(QuarkCore-Combined
    PRIVATE QUARKCORE_BUILD_DLL
    PUBLIC QC_ENABLE_OPENGL QC_ENABLE_GLES)
set_target_properties(QuarkCore-Combined PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(QuarkCore-Combined PRIVATE -Wall -Wextra)
target_link_libraries(QuarkCore-Combined PUBLIC
    SDL3::SDL3
    glad
    assimp::assimp
    freetype
    OpenAL::OpenAL
    ${QC_ANDROID_GLES_LIB}
    ${QC_ANDROID_EGL_LIB}
    ${QC_ANDROID_LOG_LIB}
    ${QC_ANDROID_ANDROID_LIB})

add_library(QuarkCore::Combined ALIAS QuarkCore-Combined)
