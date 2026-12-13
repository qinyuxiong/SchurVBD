file(GLOB_RECURSE SOURCE_LIST "*.cpp" "*.c" "*.cxx" "*.cc")
file(GLOB_RECURSE HEADER_LIST "*.h" "*.hpp" "*.hxx" "*.inl")
file(GLOB_RECURSE CUDA_SOURCE_LIST "*.cu")
file(GLOB_RECURSE CUDA_HEADER_LIST "*.cuh")

add_executable(Evergreen ${SOURCE_LIST} ${HEADER_LIST} ${CUDA_SOURCE_LIST} ${CUDA_HEADER_LIST})

target_compile_definitions(Evergreen PRIVATE SCHUR_EPSILON_D=${SCHUR_EPSILON_D})

if(MSVC)
	target_compile_options(Evergreen PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
	target_compile_options(Evergreen PRIVATE "$<$<COMPILE_LANGUAGE:C>:/utf-8>")
endif()

set_target_properties(Evergreen PROPERTIES
	CUDA_RESOLVE_DEVICE_SYMBOLS ON
	CUDA_ARCHITECTURES "80;86;89;90"
	VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Evergreen>"
)

foreach(file ${SOURCE_LIST} ${HEADER_LIST} ${CUDA_SOURCE_LIST} ${CUDA_HEADER_LIST})
    file(RELATIVE_PATH relative_path ${CMAKE_CURRENT_SOURCE_DIR} ${file})
    get_filename_component(dir_path ${relative_path} DIRECTORY)
    if(dir_path)
        string(REPLACE "/" "\\" group_path ${dir_path})
        source_group("${group_path}" FILES ${file})
    else()
        source_group("Root" FILES ${file})
    endif()
endforeach()

target_include_directories(Evergreen PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external/glad/include
    ${CMAKE_SOURCE_DIR}/external/glfw/include
    ${CMAKE_SOURCE_DIR}/external/glm
    ${CMAKE_CURRENT_SOURCE_DIR}/rendering
    ${CMAKE_CURRENT_SOURCE_DIR}/basic
)

set(GLFW_LIB_DIR ${CMAKE_SOURCE_DIR}/external/glfw/lib-vc2022)

target_link_libraries(Evergreen PRIVATE 
    opengl32.lib
    glad
    ${GLFW_LIB_DIR}/glfw3.lib
)

add_custom_command(TARGET Evergreen POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${GLFW_LIB_DIR}/glfw3.dll"
    "$<TARGET_FILE_DIR:Evergreen>"
)

file(GLOB_RECURSE SHADER_FILES "rendering/shaders/*")
foreach(shader ${SHADER_FILES})
    add_custom_command(TARGET Evergreen POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${shader}"
        "$<TARGET_FILE_DIR:Evergreen>/"
    )
endforeach()

add_custom_command(TARGET Evergreen POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/resource"
    "$<TARGET_FILE_DIR:Evergreen>/resource/"
)
