cmake_minimum_required(VERSION 3.21)
project(ParadoxFiles LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /utf-8 /EHsc)
else()
    add_compile_options(-Wall -Wextra)
endif()

if(EXISTS "C:/Qt/6.12.1/msvc2022_64")
    list(APPEND CMAKE_PREFIX_PATH "C:/Qt/6.12.1/msvc2022_64")
endif()

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_SOURCE_DIR}/src/console_main.cpp")
file(GLOB_RECURSE CORE_HEADERS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/include/*.h" "${CMAKE_SOURCE_DIR}/include/*.tpp")

add_library(ParadoxCore STATIC ${CORE_SOURCES} ${CORE_HEADERS})
target_include_directories(ParadoxCore PUBLIC "${CMAKE_SOURCE_DIR}/include")

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/*.cpp")
add_executable(ParadoxConsole "${CMAKE_SOURCE_DIR}/src/console_main.cpp" ${TEST_SOURCES})
target_include_directories(ParadoxConsole PRIVATE "${CMAKE_SOURCE_DIR}/tests")
target_link_libraries(ParadoxConsole PRIVATE ParadoxCore)

add_custom_command(TARGET ParadoxConsole POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:ParadoxConsole>/data")

find_package(Qt6 QUIET COMPONENTS Widgets)

if(Qt6_FOUND)
    qt_standard_project_setup()

    file(GLOB_RECURSE GUI_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/gui/*.cpp" "${CMAKE_SOURCE_DIR}/gui/*.h")
    qt_add_executable(ParadoxFiles WIN32 ${GUI_SOURCES})
    if(WIN32)
        target_sources(ParadoxFiles PRIVATE "${CMAKE_SOURCE_DIR}/assets/icons/paradox.rc")
    endif()
    target_include_directories(ParadoxFiles PRIVATE "${CMAKE_SOURCE_DIR}/gui")
    target_link_libraries(ParadoxFiles PRIVATE ParadoxCore Qt6::Widgets)

    file(GLOB_RECURSE ASSET_FILES CONFIGURE_DEPENDS RELATIVE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/assets/*")
    list(FILTER ASSET_FILES EXCLUDE REGEX "\\.gitkeep$")
    list(FILTER ASSET_FILES EXCLUDE REGEX "\\.(rc|ico)$")
    if(ASSET_FILES)
        qt_add_resources(ParadoxFiles "assets" PREFIX "/" BASE "${CMAKE_SOURCE_DIR}" FILES ${ASSET_FILES})
    endif()

    add_custom_command(TARGET ParadoxFiles POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:ParadoxFiles>/data")
else()
    message(STATUS "Qt6 not found: only ParadoxConsole will be built.")
endif()
