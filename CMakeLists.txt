cmake_minimum_required(VERSION 3.16)
project(waves-opengl)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LIBS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)
set(SRC_PATH ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDES_PATH ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SHADERS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(RESOURCES_PATH ${CMAKE_CURRENT_SOURCE_DIR}/resources)
set(IMGUI_PATH ${LIBS_PATH}/imgui)

# executable source files
set(SOURCES
    ${SRC_PATH}/main.cpp
    ${SRC_PATH}/simulation.cpp
)

# executable header files
set(HEADERS
    ${INCLUDES_PATH}/ocean_params.h
    ${INCLUDES_PATH}/simulation.h
)

# executable glsl shaders
set(SHADERS
    ${SHADERS_PATH}/initial_spectrum.comp
    ${SHADERS_PATH}/time_spectrum.comp
    ${SHADERS_PATH}/fft.comp
    ${SHADERS_PATH}/assemble.comp
    ${SHADERS_PATH}/foam.comp
    ${SHADERS_PATH}/ocean.vert
    ${SHADERS_PATH}/ocean.frag
    ${SHADERS_PATH}/skybox.vert
    ${SHADERS_PATH}/skybox.frag
)

# executable resources
set(RESOURCES
    ${RESOURCES_PATH}/skybox/left.png
    ${RESOURCES_PATH}/skybox/right.png
    ${RESOURCES_PATH}/skybox/up.png
    ${RESOURCES_PATH}/skybox/down.png
    ${RESOURCES_PATH}/skybox/front.png
    ${RESOURCES_PATH}/skybox/back.png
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
    file(RELATIVE_PATH REL_PATH "${RESOURCES_PATH}" "${RESOURCE_FILE}")
    get_filename_component(REL_DIR "${REL_PATH}" DIRECTORY)

    set(DEST_DIR "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/resources/${REL_DIR}")
    set(DEST_FILE "$<TARGET_FILE_DIR:${EXECUTABLE_NAME}>/resources/${REL_PATH}")

    message(STATUS "Copying resource ${RESOURCE_NAME} to build directory")
    add_custom_command(TARGET ${EXECUTABLE_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${DEST_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RESOURCE_FILE}" "${DEST_FILE}"
    )
endforeach()
