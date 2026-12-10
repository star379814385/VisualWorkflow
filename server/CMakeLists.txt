cmake_minimum_required(VERSION 3.16)
project(VisualWorkflowServer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 默认 Release（可在 -DCMAKE_BUILD_TYPE 覆盖）
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# MSVC: 使用 UTF-8 编码编译源码
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ===== CGraph 依赖（可配置，避免硬编码路径） =====
# 用法：
#   Windows: -DCGRAPH_ROOT=D:/dependency/cgraph
#   Linux:   -DCGRAPH_ROOT=/opt/cgraph  (需先在目标机编译 CGraph)
if(NOT DEFINED CGRAPH_ROOT)
    if(WIN32)
        set(CGRAPH_ROOT "D:/dependency/cgraph")
    else()
        set(CGRAPH_ROOT "/opt/cgraph")
    endif()
endif()

set(CGRAPH_INCLUDE_DIR "${CGRAPH_ROOT}/src")

# 不同平台的 CGraph 库文件位置
if(WIN32)
    set(CGRAPH_LIB_DIR "${CGRAPH_ROOT}/build/Release")
    set(CGRAPH_LIB "CGraph.lib")
    set(CGRAPH_DLL "${CGRAPH_ROOT}/build/Release/CGraph.dll")
elseif(APPLE)
    set(CGRAPH_LIB_DIR "${CGRAPH_ROOT}/build/release")
    set(CGRAPH_LIB "libCGraph.a")
    set(CGRAPH_DLL "")
else()
    set(CGRAPH_LIB_DIR "${CGRAPH_ROOT}/build/Release")
    set(CGRAPH_LIB "libCGraph.so")
    set(CGRAPH_DLL "")
endif()

# ===== OpenCV 依赖（可配置） =====
# 用法：-DOpenCV_DIR=/path/to/opencv/build  或  -DOpenCV_DIR=/usr/local
if(NOT DEFINED OpenCV_DIR)
    if(WIN32)
        set(OpenCV_DIR "D:/dependency/opencv/build")
    else()
        set(OpenCV_DIR "/usr/local")
    endif()
endif()
find_package(OpenCV REQUIRED)

# ===== 源文件 =====
set(SOURCES
    src/main.cpp
    src/nodes/LoadImageNode.cpp
    src/nodes/CalcAverageNode.cpp
    src/nodes/SaveImageNode.cpp
    src/nodes/FeatureCollectNode.cpp
    src/nodes/DrawFeaturesNode.cpp
    src/workflow/WorkflowNodeBase.cpp
    src/workflow/NodeRegistry.cpp
    src/workflow/WorkflowBuilder.cpp
    src/camera/CameraFactory.cpp
    src/camera/OpencvCamera.cpp
    src/camera/FileCamera.cpp
    src/utils/base64.cpp
    src/utils/log_buffer.cpp
)

# ===== 可执行文件 =====
add_executable(VisualWorkflowServer ${SOURCES})

# ===== 头文件目录 =====
target_include_directories(VisualWorkflowServer PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
    ${CGRAPH_INCLUDE_DIR}
    ${OpenCV_INCLUDE_DIRS}
)

# ===== 链接库 =====
target_link_directories(VisualWorkflowServer PRIVATE ${CGRAPH_LIB_DIR})
target_link_libraries(VisualWorkflowServer PRIVATE
    ${CGRAPH_LIB}
    ${OpenCV_LIBS}
)

# ===== Windows 特有：拷贝 DLL 到输出目录 =====
if(WIN32)
    # CGraph DLL
    add_custom_command(TARGET VisualWorkflowServer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CGRAPH_DLL}"
        "$<TARGET_FILE_DIR:VisualWorkflowServer>/CGraph.dll"
    )

    # OpenCV DLL（查找 opencv_world*.dll，找不到则跳过）
    file(GLOB OPENCV_DLLS "${OpenCV_DIR}/x64/vc16/bin/opencv_world*.dll"
                          "${OpenCV_DIR}/bin/opencv_world*.dll")
    foreach(dll ${OPENCV_DLLS})
        add_custom_command(TARGET VisualWorkflowServer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${dll}"
            "$<TARGET_FILE_DIR:VisualWorkflowServer>"
        )
    endforeach()
endif()

# ===== 非 Windows：可选静态链接（OpenCV 静态 / CGraph 静态） =====
if(NOT WIN32)
    # Linux 下若 OpenCV 是动态库，运行时需要 LD_LIBRARY_PATH；
    # 若 OpenCV 是静态库，则无需额外设置。
    # 这里不做强制链接方式，由用户通过 OpenCV_DIR 决定。
endif()

# 输出目录设置
set_target_properties(VisualWorkflowServer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ===== 打印跨平台编译信息 =====
message(STATUS "========================================")
message(STATUS "VisualWorkflowServer build configuration")
message(STATUS "  Platform   : ${CMAKE_SYSTEM_NAME} (${CMAKE_SYSTEM_PROCESSOR})")
message(STATUS "  CGraph     : ${CGRAPH_LIB_DIR}/${CGRAPH_LIB}")
message(STATUS "  OpenCV     : ${OpenCV_DIR} (${OpenCV_VERSION})")
message(STATUS "  Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "========================================")
