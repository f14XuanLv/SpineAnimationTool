cmake_minimum_required(VERSION 3.20)

project(SpineAnimationTool LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Spine runtime integration and skeleton readers/writers are provided by the
# SpineSkeletonDataConverter submodule.
set(SPINE_CONVERTER_ROOT "${CMAKE_CURRENT_LIST_DIR}/SpineSkeletonDataConverter")

if(NOT EXISTS "${SPINE_CONVERTER_ROOT}/include/SkeletonData.h")
    message(FATAL_ERROR
        "SpineSkeletonDataConverter submodule is not initialized")
endif()

set(TOOL_SUPPORT_SOURCES
    "${SPINE_CONVERTER_ROOT}/src/common.cpp"
    "${SPINE_CONVERTER_ROOT}/src/CurveConverter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/OrderConverter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData35BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData35BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData35JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData35JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData36BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData36BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData36JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData36JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData37BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData37BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData37JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData37JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData38BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData38BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData38JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData38JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData40BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData40BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData40JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData40JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData41BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData41BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData41JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData41JsonWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData42BinaryReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData42BinaryWriter.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData42JsonReader.cpp"
    "${SPINE_CONVERTER_ROOT}/src/SkeletonData42JsonWriter.cpp"
)

macro(add_spine_runtime version language)
    set(RUNTIME_ROOT "${SPINE_CONVERTER_ROOT}/spine/spine-${language}-${version}")
    if("${language}" STREQUAL "c")
        file(GLOB RUNTIME_SOURCES CONFIGURE_DEPENDS
            "${RUNTIME_ROOT}/include/spine/*.h"
            "${RUNTIME_ROOT}/src/spine/*.c")
    else()
        file(GLOB RUNTIME_SOURCES CONFIGURE_DEPENDS
            "${RUNTIME_ROOT}/include/spine/*.h"
            "${RUNTIME_ROOT}/src/spine/*.cpp")
    endif()
    add_library(spine_${language}_${version} STATIC ${RUNTIME_SOURCES})
    target_include_directories(spine_${language}_${version} PUBLIC
        "${RUNTIME_ROOT}/include")
endmacro()

add_spine_runtime(35 c)
add_spine_runtime(36 c)
add_spine_runtime(37 cpp)
add_spine_runtime(38 cpp)
add_spine_runtime(40 cpp)
add_spine_runtime(41 cpp)
add_spine_runtime(42 cpp)

add_executable(SpineAnimationTool
    src/main.cpp
    ${TOOL_SUPPORT_SOURCES}
)

target_include_directories(SpineAnimationTool PRIVATE
    "${SPINE_CONVERTER_ROOT}/include"
)

target_link_libraries(SpineAnimationTool PRIVATE
    spine_c_35
    spine_c_36
    spine_cpp_37
    spine_cpp_38
    spine_cpp_40
    spine_cpp_41
    spine_cpp_42
)

if(MSVC)
    target_compile_options(SpineAnimationTool PRIVATE /utf-8)
endif()

set_target_properties(SpineAnimationTool PROPERTIES OUTPUT_NAME "SpineAnimationTool")
