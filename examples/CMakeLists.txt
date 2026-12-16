# 
# Adds the src directory to the include search
# path. ${CMAKE_SOURCE_DIR} is prefixed to allow the files in the
# utest directory to correctly include the relative reference to the
# src files.
#

include_directories(${CMAKE_SOURCE_DIR}/src)


add_executable(
    test_pngWrite
    test_pngWrite.cpp
)

target_link_libraries(
    test_pngWrite
    cs4212-util
    ${Boost_PROGRAM_OPTIONS_LIBRARIES}
    PNG::PNG
    ZLIB::ZLIB
)

add_executable(
    test_readPNGFile
    test_readPNGFile.cpp
)

target_link_libraries(
    test_readPNGFile
    cs4212-util
    ${Boost_PROGRAM_OPTIONS_LIBRARIES}
    PNG::PNG
    ZLIB::ZLIB
)

foreach(example
    rainbow_gradient
    ray_direction
    sphere_flag
    multiple_shapes
    shaded_spheres
    prism_rainbow
    shadow_scene
)
    add_executable(
        ${example}
        ${example}.cpp
    )

    target_link_libraries(
        ${example}
        PRIVATE
        cs4212-util
        PNG::PNG
        ZLIB::ZLIB
    )
endforeach()

# Existing anti-aliasing and mirror renderer.
add_executable(
    aa_mirror_scene
    aa_mirror_scene.cpp
)

target_link_libraries(
    aa_mirror_scene
    PRIVATE
    cs4212-util
    PNG::PNG
    ZLIB::ZLIB
    Boost::program_options
)

# Existing custom test scene.
add_executable(
    test_scene
    test_scene.cpp
)

target_link_libraries(
    test_scene
    PRIVATE
    cs4212-util
    PNG::PNG
    ZLIB::ZLIB
    Boost::program_options
)

# New 3D optical prism scene.
add_executable(
    spectral_prism
    spectral_prism.cpp
)

target_link_libraries(
    spectral_prism
    PRIVATE
    cs4212-util
    PNG::PNG
    ZLIB::ZLIB
    Boost::program_options
)

# Enable OpenMP for parallel row rendering.
if(OpenMP_CXX_FOUND)
    target_link_libraries(
        aa_mirror_scene
        PRIVATE OpenMP::OpenMP_CXX
    )

    target_link_libraries(
        test_scene
        PRIVATE OpenMP::OpenMP_CXX
    )

    target_link_libraries(
        spectral_prism
        PRIVATE OpenMP::OpenMP_CXX
    )
endif()

add_executable(
    json_scene_renderer
    json_scene_renderer.cpp
)

target_link_libraries(
    json_scene_renderer
    PRIVATE
    cs4212-util
    PNG::PNG
    ZLIB::ZLIB
)


# Gold project: disco ball, caustics and volumetric lighting.
add_executable(disco_scene
    disco_scene.cpp
    ${CMAKE_SOURCE_DIR}/src/DiscoScene.cpp
    ${CMAKE_SOURCE_DIR}/src/DiscoScene.h
)

target_link_libraries(
    disco_scene
    PRIVATE
    cs4212-util
    PNG::PNG
    ZLIB::ZLIB
)

# Enable OpenMP for the disco scene renderer.
target_link_libraries(
    disco_scene
    PRIVATE OpenMP::OpenMP_CXX
)