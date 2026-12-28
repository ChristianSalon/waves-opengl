cmake_minimum_required(VERSION 3.16)
project(waves-opengl)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LIBS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)
set(INCLUDES_PATH ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SHADERS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(SRC_PATH ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(IMGUI_PATH ${LIBS_PATH}/imgui)

# executable source files
set(SOURCES
    ${SRC_PATH}/main.cpp
)

# executable header files
set(HEADERS

)

# executable glsl shaders
set(SHADERS

)

# executable resources
set(RESOURCES

)

# imgui source files
set(IMGUI_SOURCES
    ${IMGUI_PATH}/imgui.cpp
    ${IMGUI_PATH}/imgui_draw.cpp
    ${IMGUI_PATH}/imgui_widgets.cpp
    ${IMGUI_PATH}/imgui_tables.cpp
    ${IMGUI_PATH}/imgui_demo.cpp
    ${IMGUI_PATH}/backends/imgui_impl_glfw.cpp
    ${IMGUI_PATH}/backends/imgui_impl_opengl3.cpp
)

# executable
set(EXECUTABLE_NAME ${PROJECT_NAME})
add_executable(${EXECUTABLE_NAME} ${SOURCES} ${HEADERS} ${SHADERS})

# glad
add_library(glad ${LIBS_PATH}/glad/src/glad.c)
target_include_directories(glad PUBLIC ${LIBS_PATH}/glad/include)
target_include_directories(${EXECUTABLE_NAME} PUBLIC ${LIBS_PATH}/glad/include)

# stb_image
target_include_directories(${EXECUTABLE_NAME} PUBLIC ${LIBS_PATH}/stb)

# glfw
add_subdirectory(${LIBS_PATH}/glfw)

# imgui
add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC
    ${IMGUI_PATH}
    ${IMGUI_PATH}/backends
    ${LIBS_PATH}/glfw/include
)
target_link_libraries(imgui PUBLIC glfw glad)

# glm
add_subdirectory(${LIBS_PATH}/glm)

# executable dependencies
target_include_directories(${EXECUTABLE_NAME} PRIVATE ${INCLUDES_PATH})
target_link_libraries(${EXECUTABLE_NAME} PRIVATE glad glfw imgui glm::glm opengl32 gdi32)

# copy shaders to executable directory
message(STATUS "Copying shaders to build directory")
foreach(SHADER_FILE ${SHADERS})
    get_filename_component(SHADER_NAME ${SHADER_FILE} NAME)

    message(STATUS "Copying shader ${SHADER_NAME} to build directory")
    add_custom_command(TARGET ${EXECUTABLE_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy "${SHADER_FILE}" "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/shaders"
    )
endforeach()

# copy resources to executable directory
message(STATUS "Copying resources to build directory")
foreach(RESOURCE_FILE ${RESOURCES})
    get_filename_component(RESOURCE_NAME ${RESOURCE_FILE} NAME)

    message(STATUS "Copying resource ${RESOURCE_NAME} to build directory")
    add_custom_command(TARGET ${EXECUTABLE_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/resources"
        COMMAND ${CMAKE_COMMAND} -E copy "${RESOURCE_FILE}" "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/resources"
    )
endforeach()
