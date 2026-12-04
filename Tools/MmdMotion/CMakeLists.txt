cmake_minimum_required(VERSION 3.24)
project(MmdMotionImporter LANGUAGES CXX)
include(FetchContent)

# Populate source archives without building Saba's OpenGL viewer or Bullet's demos.
FetchContent_Declare(saba
    URL https://codeload.github.com/benikabocha/saba/zip/29b8efa8b31c8e746f9a88020fb0ad9dcdcf3332
    URL_HASH SHA256=42e605761d515b831bd11dc9b4a4cb85332a65e26b024a8f8e46b334241ca192
    SOURCE_SUBDIR no-top-level-project)
FetchContent_Declare(bullet
    URL https://deb.debian.org/debian/pool/main/b/bullet/bullet_3.24+dfsg.orig.tar.xz
    URL_HASH SHA256=43c1edae2024ba18bb5d7bfd3bb2394b066a79151a29789504a2d8efcdc333d7
    SOURCE_SUBDIR no-top-level-project)
FetchContent_MakeAvailable(saba bullet)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /MP4)
endif()
set(BULLET_PHYSICS_SOURCE_DIR ${bullet_SOURCE_DIR})
set(BULLET_VERSION 3.24)
foreach(library IN ITEMS LinearMath BulletCollision BulletDynamics)
    add_subdirectory("${bullet_SOURCE_DIR}/src/${library}" "${CMAKE_BINARY_DIR}/bullet/${library}" EXCLUDE_FROM_ALL)
endforeach()

file(GLOB base_sources CONFIGURE_DEPENDS "${saba_SOURCE_DIR}/src/Saba/Base/*.cpp")
file(GLOB mmd_sources CONFIGURE_DEPENDS "${saba_SOURCE_DIR}/src/Saba/Model/MMD/*.cpp")
set(reader_dir "${CMAKE_CURRENT_BINARY_DIR}/saba-readers")
set(reader_patch "${CMAKE_CURRENT_SOURCE_DIR}/SabaReaders.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${reader_patch}")
file(MAKE_DIRECTORY "${reader_dir}")
foreach(reader IN ITEMS PMXFile.cpp VMDFile.cpp VMDAnimation.cpp)
    set(original "${saba_SOURCE_DIR}/src/Saba/Model/MMD/${reader}")
    configure_file("${original}" "${reader_dir}/${reader}" COPYONLY)
    list(REMOVE_ITEM mmd_sources "${original}")
    list(APPEND mmd_sources "${reader_dir}/${reader}")
endforeach()
find_package(Git REQUIRED)
# Windows checkouts and dependency archives can use different line endings.
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --no-index --ignore-space-change --whitespace=nowarn "${reader_patch}"
    WORKING_DIRECTORY "${reader_dir}" COMMAND_ERROR_IS_FATAL ANY)
add_library(saba_motion STATIC ${base_sources} ${mmd_sources})
target_include_directories(saba_motion PUBLIC
    "${saba_SOURCE_DIR}/src" "${saba_SOURCE_DIR}/external/glm/include"
    PRIVATE "${saba_SOURCE_DIR}/external/spdlog/include" "${bullet_SOURCE_DIR}/src"
            "${saba_SOURCE_DIR}/src/Saba/Model/MMD" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(saba_motion PUBLIC UNICODE _UNICODE NOMINMAX)
target_link_libraries(saba_motion PRIVATE BulletDynamics BulletCollision LinearMath)

add_executable(MmdMotionImporter ImportMotion.cpp MotionBaker.cpp TargetSkeleton.cpp)
target_include_directories(MmdMotionImporter PRIVATE "../../ThirdParty" "../../Source/MikuEngine/Source")
target_link_libraries(MmdMotionImporter PRIVATE saba_motion)
set_target_properties(MmdMotionImporter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/../../Build/Tools")

set(notices "${CMAKE_CURRENT_BINARY_DIR}/MmdMotionImporter-Licenses.txt")
file(WRITE "${notices}" "MmdMotionImporter third-party notices\n")
function(append_license library license_file)
    file(READ "${license_file}" license_text)
    file(APPEND "${notices}" "\n${library}\n\n${license_text}\n")
endfunction()
append_license("Saba" "${saba_SOURCE_DIR}/LICENCE")
append_license("Bullet" "${bullet_SOURCE_DIR}/LICENSE.txt")
append_license("GLM" "${saba_SOURCE_DIR}/license/glm/licence.txt")
append_license("spdlog (bundled with Saba)" "${saba_SOURCE_DIR}/license/spdlog/LICENSE")
file(READ "${saba_SOURCE_DIR}/external/spdlog/include/spdlog/fmt/bundled/format.h" fmt_header LIMIT 3000)
string(FIND "${fmt_header}" "*/" fmt_license_end)
string(SUBSTRING "${fmt_header}" 2 ${fmt_license_end} fmt_license)
file(APPEND "${notices}" "\nfmt (bundled with spdlog)\n${fmt_license}\n")
append_license("cgltf" "${CMAKE_CURRENT_SOURCE_DIR}/../../ThirdParty/cgltf/LICENSE")
append_license("JSON for Modern C++" "${CMAKE_CURRENT_SOURCE_DIR}/../../ThirdParty/nlohmann/LICENSE.MIT")
add_custom_command(TARGET MmdMotionImporter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${notices}" "$<TARGET_FILE_DIR:MmdMotionImporter>")
