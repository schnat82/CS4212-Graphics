# OpenGL triangle with Lambertian, Blinn-Phong and normal visualization shaders.
include_directories(${CMAKE_SOURCE_DIR}/src)

add_executable(glfwExample
    glfwExample.cpp
    GLSL.cpp
    GLSL.h
    OpenGLCamera.h
)

target_link_libraries(glfwExample PRIVATE
    GLEW::GLEW
    glfw
    glm::glm
    nlohmann_json::nlohmann_json
)

if(APPLE)
    target_link_libraries(glfwExample PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(glfwExample PRIVATE OpenGL::GL)
endif()

target_link_libraries(glfwExample PRIVATE PNG::PNG ZLIB::ZLIB)

set(SHADER_FILES
    vertexShader_passthrough.glsl
    vertexShader_withMatrixTransformation.glsl
    fragmentShader_passthrough.glsl
    vertexShader_PrepForPerFragment.glsl
    fragmentShader_Lambertian.glsl
    fragmentShader_BlinnPhong.glsl
    fragmentShader_Normal.glsl
    vertexShader_screenQuad.glsl
    fragmentShader_gammaCorrection.glsl
)

foreach(SHADER_FILE ${SHADER_FILES})
    add_custom_command(
        TARGET glfwExample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}"
            "$<TARGET_FILE_DIR:glfwExample>/${SHADER_FILE}"
        COMMENT "Copying shader: ${SHADER_FILE}"
    )
endforeach()

# Texture assets
set(TEXTURE_FILES
    texture_map.png
    textureAtlas.png
    earth_daymap_2k.png
    earth_specular_map_2k.png
)

foreach(TEXTURE_FILE ${TEXTURE_FILES})
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${TEXTURE_FILE}")
        add_custom_command(
            TARGET glfwExample POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${TEXTURE_FILE}"
                "$<TARGET_FILE_DIR:glfwExample>/${TEXTURE_FILE}"
            COMMENT "Copying texture: ${TEXTURE_FILE}"
        )
    else()
        message(WARNING "Texture asset missing: ${TEXTURE_FILE}")
    endif()
endforeach()

if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/raytracerComparisonAssets")
    add_custom_command(
        TARGET glfwExample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/raytracerComparisonAssets"
            "$<TARGET_FILE_DIR:glfwExample>/raytracerComparisonAssets"
        COMMENT "Copying raytracer comparison assets"
    )
else()
    message(WARNING "Raytracer comparison assets directory missing")
endif()

# Copy the professor's triangle challenge data when the submodule is present.
set(TRIANGLE_CHALLENGE_DATA "${CMAKE_SOURCE_DIR}/triangleChallenge/trilist.dat")
if(EXISTS "${TRIANGLE_CHALLENGE_DATA}")
    add_custom_command(TARGET glfwExample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TRIANGLE_CHALLENGE_DATA}"
            "$<TARGET_FILE_DIR:glfwExample>/trilist.dat"
        VERBATIM
    )
endif()
