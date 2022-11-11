cmake_minimum_required(VERSION 3.1)

project(DebugView2)

#
# common directories
#

set(DV2_ROOT        ${PROJECT_SOURCE_DIR})
set(DV2_EXT_ROOT    ${DV2_ROOT}/ext)

#
# common compiler settings
#

if ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU" OR "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")

    #add_compile_options(-std=c++11)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")    

    # enable all warnings and treat warnings as errors
    add_compile_options(-Wall -Werror -pedantic -Wno-unused-function)

    # always enable debugging symbols
    add_compile_options(-g)
    
elseif (MSVC)

    # generic preprocessor definitions
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)

    # config-specific preprocessor definitions
    set_property(DIRECTORY APPEND PROPERTY COMPILE_DEFINITIONS
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=2>
    )
    set_property(DIRECTORY APPEND PROPERTY COMPILE_DEFINITIONS
        $<$<CONFIG:Release>:NDEBUG>
    )
    set_property(DIRECTORY APPEND PROPERTY COMPILE_DEFINITIONS
        $<$<CONFIG:RelWithDebInfo>:NDEBUG>
        $<$<CONFIG:RelWithDebInfo>:DBGREL>
    )

    # enable all warnings and treat warnings as errors
    add_compile_options(/W4 /WX)

    # set static runtime libs in all configurations
    # enable multiprocessor build in release config
    add_compile_options(
        $<$<CONFIG:Release>:/MT> 
        $<$<CONFIG:Release>:/MP>
    )
    add_compile_options(
        $<$<CONFIG:Debug>:/MTd>
    )
    add_compile_options(
        $<$<CONFIG:RelWithDebInfo>:/MT> 
        $<$<CONFIG:RelWithDebInfo>:/MP>
        $<$<CONFIG:RelWithDebInfo>:/INCREMENTAL:NO>
        $<$<CONFIG:RelWithDebInfo>:/Zi>
        $<$<CONFIG:RelWithDebInfo>:/Zo>
    )
endif()

#
# sources
#

file (GLOB_RECURSE DV2_EXTERNAL_SOURCES
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ext/glad/*
    ext/glfw/include/*
    ext/glm/*.hpp
    ext/glm/detail/*.hpp
    ext/glm/gtc/*.hpp
    ext/glm/gtx/*.hpp
    ext/imgui/*
    ext/learnopengl/*
    ext/NvRenderDebug/include/*.h
    ext/NvRenderDebug/*.cpp
    ext/stb_image/*
    #ext/stb_truetype/*
)

set(DV2_SOURCES
    include/CustomGUI.h
    include/DebugView.h
    include/DebugViewConsole.h
    include/GroundPlane.h
    include/InParser.h
    include/KeyValueIni.h
    include/lookat.h
    include/MeshSystem.h
    include/NvLogo.h
    include/Platform.h
    include/RenderOptions.h
    include/RenderSystem.h
    include/SimpleCamera.h
    include/StringHelper.h
    include/Timer.h
    include/wavefront.h
    include/IsaacCore.h
    include/tinyfiledialogs.h

    include/NvDDS/BlockDXT.h
    include/NvDDS/ColorBlock.h
    include/NvDDS/NvFile.h
    include/NvDDS/NvImage.h

    include/NvMath/NvBounds3.h
    include/NvMath/NvMat33.h
    include/NvMath/NvMat44.h
    include/NvMath/NvMath.h
    include/NvMath/NvMathCommon.h
    include/NvMath/NvPlane.h
    include/NvMath/NvQuat.h
    include/NvMath/NvTransform.h
    include/NvMath/NvVec2.h
    include/NvMath/NvVec3.h
    include/NvMath/NvVec4.h

    src/CustomGUI.cpp
    src/DebugView.cpp
    src/DebugViewConsole.cpp
    src/GroundPlane.cpp
    src/imgui_impl_glfw_gl3.cpp
    src/imgui_impl_glfw_gl3.h
    src/InParser.cpp
    src/KeyValueIni.cpp
    src/lookat.cpp
    src/main.cpp
    src/MeshSystem.cpp
    src/NvLogo.cpp
    src/Platform.cpp
    src/RenderOptions.cpp
    src/RenderSystem.cpp
    src/SimpleCamera.cpp
    src/StringHelper.cpp
    src/wavefront.cpp
    src/IsaacCore.cpp
    src/tinyfiledialogs.c

    src/NvDDS/BlockDXT.cpp
    src/NvDDS/ColorBlock.cpp
    src/NvDDS/NvFile.cpp
    src/NvDDS/NvImage.cpp
    src/NvDDS/NvImageDDS.cpp
)

#message("External sources:\n${DV2_EXTERNAL_SOURCES}")

# deal with subdirectories in external sources
foreach(source IN LISTS DV2_EXTERNAL_SOURCES)
    get_filename_component(source_path "${source}" PATH)
    string(REPLACE "/" "\\" source_path_msvc "${source_path}")
    source_group("${source_path_msvc}" FILES "${source}")
endforeach()

# deal with subdirectories in sources
foreach(source IN LISTS DV2_SOURCES)
    get_filename_component(source_path "${source}" PATH)
    string(REPLACE "/" "\\" source_path_msvc "${source_path}")
    source_group("${source_path_msvc}" FILES "${source}")
endforeach()

#
# executable target
#

add_executable(DebugView2
    ${DV2_EXTERNAL_SOURCES}
    ${DV2_SOURCES}
)

target_include_directories(DebugView2 PUBLIC
    ${DV2_EXT_ROOT}
    ${DV2_EXT_ROOT}/glfw/include
    ${DV2_EXT_ROOT}/imgui
    ${DV2_EXT_ROOT}/learnopengl
    ${DV2_EXT_ROOT}/learnopengl/configuration
    ${DV2_EXT_ROOT}/NvRenderDebug
    ${DV2_EXT_ROOT}/stb_image
    ${DV2_ROOT}/include
    ${DV2_ROOT}/include/NvDDS
    ${DV2_ROOT}/include/NvMath
)

if (WIN32)
    target_link_libraries(DebugView2
        ${DV2_EXT_ROOT}/glfw/lib/win64/glfw3.lib
    )
else()
    target_link_libraries(DebugView2
        ${DV2_EXT_ROOT}/glfw/lib/linux64/libglfw3.a
        -ldl
        -lGL
        -lX11
        -lpthread
    )
endif()

#set(DV2_BIN_DIR ${DV2_ROOT})
set(DV2_BIN_DIR ${DV2_ROOT}/bin)
if (DV2_BUILD_PLATFORM)
    set(DV2_BIN_DIR ${DV2_BIN_DIR}/${DV2_BUILD_PLATFORM})
endif()
if (CMAKE_BUILD_TYPE)
    set(DV2_BIN_DIR ${DV2_BIN_DIR}/${CMAKE_BUILD_TYPE})
endif()

set_target_properties(DebugView2
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${DV2_BIN_DIR}
)
