cmake_minimum_required(VERSION 3.17)

project(modbus)

# Suppress deprecation warnings
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

# Set policy for FetchContent timestamp behavior
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Allow reserved target names
if(POLICY CMP0037)
    cmake_policy(SET CMP0037 OLD)
endif()

set(CMAKE_CXX_STANDARD 20)

# only export symbols explicitly defined by macro 'SO_EXPORT'
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN 1)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

include_directories(
	${CMAKE_SOURCE_DIR}/ce-ext-driver-sdk
	${CMAKE_SOURCE_DIR}/ce-ext-sdk
  ${CMAKE_SOURCE_DIR}/ce-ext-driver-sdk/asio/include
  ${CMAKE_SOURCE_DIR}/src
)

link_directories(
  ${CMAKE_SOURCE_DIR}/ce-ext-sdk/test/lib
  ${CMAKE_SOURCE_DIR}/ce-ext-driver-sdk/lib
)

file(GLOB_RECURSE SOURCES "src/*.cpp")

find_package(Python3 REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Link the ioDriver library (short name)
target_link_libraries(${PROJECT_NAME} PRIVATE ioDriver)

# set library rpath
set_target_properties(${PROJECT_NAME} PROPERTIES
    BUILD_RPATH "\$ORIGIN/../../..;\$ORIGIN/../../ioDriver/lib"
)

# Manifest generation
add_custom_command(
    OUTPUT ${CMAKE_SOURCE_DIR}/manifest.json
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/output
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/output/lib
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/ce-ext-sdk/tools/manifest.py ${CMAKE_SOURCE_DIR}/src
    DEPENDS ${CMAKE_SOURCE_DIR}/ce-ext-sdk/tools/manifest.py ${SOURCES}
    COMMENT "Generating manifest data ..."
)

add_custom_target(manifest_gen DEPENDS ${CMAKE_SOURCE_DIR}/manifest.json)
add_dependencies(${PROJECT_NAME} manifest_gen)

# build
add_custom_target(build ALL
    DEPENDS ${PROJECT_NAME}
    COMMENT "Build extension"
)

# extension
add_custom_target(extension
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/ce-ext-sdk/tools/pack.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    DEPENDS manifest_gen build
    COMMENT "Packaging extension zipball ..."
)
set_target_properties(extension PROPERTIES EXCLUDE_FROM_ALL TRUE)

# all: build + (leak test commented out) + packaging
add_custom_target(all 
    COMMAND ${CMAKE_COMMAND} -E echo "Running full build..."
    # COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target leak_check
    # COMMAND ${CMAKE_COMMAND} -E echo "Running memory leak test..."
    # COMMAND ${CMAKE_COMMAND} -E echo "Running unit tests..."
    # COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target unit_test
    # COMMAND ${CMAKE_BINARY_DIR}/unit_test
    COMMAND ${CMAKE_COMMAND} -E echo "Packaging extension..."
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/ce-ext-sdk/tools/pack.py
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Full build and packaging (unit test + leak check skipped)"
)

# Commented out: unit test target
# add_custom_target(test
#     COMMAND ${CMAKE_COMMAND} -E echo "Building and running unit tests..."
#     COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target unit_test
#     COMMAND ${CMAKE_BINARY_DIR}/unit_test
#     WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
#     COMMENT "Build and run unit tests"
# )
# set_target_properties(test PROPERTIES EXCLUDE_FROM_ALL TRUE)

# Rebuild Target - clean and build
add_custom_target(rebuild
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target clean
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target build
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Clean and rebuild (make clean && make)"
)

# Commented out: memory leak test
# add_custom_target(leak_check
#     COMMAND ${CMAKE_COMMAND} -E echo "Checking for valgrind..."
#     COMMAND which valgrind > /dev/null 2>&1 || (${CMAKE_COMMAND} -E echo "Installing valgrind..." && apt-get update && apt-get install -y valgrind)
#     COMMAND ${CMAKE_COMMAND} -E echo "Running memory leak check..."
#     COMMAND valgrind --leak-check=full --show-leak-kinds=definite,indirect,possible --track-origins=yes ${CMAKE_BINARY_DIR}/unit_test
#     DEPENDS unit_test
#     WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
#     COMMENT "Running memory leak check with Valgrind"
# )
# set_target_properties(leak_check PROPERTIES EXCLUDE_FROM_ALL TRUE)

# help
add_custom_target(help
    COMMAND ${CMAKE_COMMAND} -E echo ""
    COMMAND ${CMAKE_COMMAND} -E echo "Available targets:"
    COMMAND ${CMAKE_COMMAND} -E echo "  build        - build cpp files only"
    COMMAND ${CMAKE_COMMAND} -E echo "  extension    - build and generate extension zipball"
    COMMAND ${CMAKE_COMMAND} -E echo "  all          - build + package (unit test skipped)"
    COMMAND ${CMAKE_COMMAND} -E echo "  deployment   - build and deploy extension"
    COMMAND ${CMAKE_COMMAND} -E echo "  rebuild      - clean and rebuild the project"
    COMMAND ${CMAKE_COMMAND} -E echo ""
    COMMENT "Make targets and descriptions"
)

# Configurable deploy path
set(PACKAGE_DEPLOY_DIR "${CMAKE_SOURCE_DIR}/../../../pjnube/ce/packages" CACHE PATH "Directory to copy packaged extension files to")

# Commented out: GTest and unit test setup
# include(FetchContent)
# FetchContent_Declare(
#     googletest
#     URL https://github.com/google/googletest/archive/refs/tags/release-1.11.0.tar.gz
#     DOWNLOAD_EXTRACT_TIMESTAMP TRUE
# )
# set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# FetchContent_MakeAvailable(googletest)

# add_executable(unit_test EXCLUDE_FROM_ALL src/test/unit_test.cpp)
# target_link_libraries(unit_test ${PROJECT_NAME} ce-utils gtest gtest_main pthread)

# deployment target - for build and copy files
add_custom_target(deployment
    COMMAND ${CMAKE_COMMAND} -E echo "Starting deployment build..."
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${PROJECT_NAME}
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target manifest_gen    
    COMMAND ${CMAKE_COMMAND} -E echo "Copying to ${PROJECT_NAME} folder structure..."
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PACKAGE_DEPLOY_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PACKAGE_DEPLOY_DIR}/${PROJECT_NAME}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PACKAGE_DEPLOY_DIR}/${PROJECT_NAME}/lib
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/output ${PACKAGE_DEPLOY_DIR}/${PROJECT_NAME}
    COMMAND ${CMAKE_COMMAND} -E echo "Deployment completed: ${PACKAGE_DEPLOY_DIR}/${PROJECT_NAME}"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Clean output folder
set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_MAKE_CLEAN_FILES
    "${CMAKE_SOURCE_DIR}/output"
)

# Output folder check
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/output
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/output/lib
    COMMENT "Ensuring output directories exist"
)