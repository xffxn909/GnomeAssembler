cmake_minimum_required(VERSION 3.20)

project(GnomeAssembler
    VERSION 1.0.0
    DESCRIPTION "Windows-focused de novo virus genome assembler"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Test)
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# Core library — Qt-independent pipeline logic
# ---------------------------------------------------------------------------
add_library(gnome_assembler_core
    src/cli/command_line.cpp
    src/cleaning/cleaner.cpp
    src/io/fastq_reader.cpp
    src/io/output_writer.cpp
    src/kmer/kmer_counter.cpp
    src/graph/debruijn_graph.cpp
    src/graph/graph_pipeline.cpp
    src/assembly/assembly.cpp
    src/assembly/assembly_pipeline.cpp
    src/verification/verification.cpp
    src/blast/blast_identification.cpp)

target_include_directories(gnome_assembler_core PUBLIC include)
target_compile_features(gnome_assembler_core PUBLIC cxx_std_17)

# ---------------------------------------------------------------------------
# Main executable
# ---------------------------------------------------------------------------
add_executable(gnome_assembler
    src/main.cpp
    src/gui/appearance.cpp
    src/gui/main_window.cpp
    include/gnome_assembler/main_window.h)

target_link_libraries(gnome_assembler PRIVATE gnome_assembler_core Qt6::Widgets)

# Record provenance when the executable is linked, not when it is copied.
add_custom_command(TARGET gnome_assembler POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-DBINARY=$<TARGET_FILE:gnome_assembler>"
        "-DVERSION=${PROJECT_VERSION}" "-DCONFIG=$<CONFIG>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/WriteBuildInfo.cmake"
    VERBATIM)

# Stage only the application and its matching manifest, never a build tree.
install(CODE [[
    file(GLOB existing "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/*")
    if(existing)
        message(FATAL_ERROR "Choose an empty desktop staging directory.")
    endif()
    file(READ "$<TARGET_FILE_DIR:gnome_assembler>/build-info.json" metadata)
    string(JSON expected GET "${metadata}" executableSha256)
    file(SHA256 "$<TARGET_FILE:gnome_assembler>" actual)
    if(NOT actual STREQUAL expected OR CMAKE_INSTALL_DO_STRIP)
        message(FATAL_ERROR "Desktop staging requires the original, unmodified executable.")
    endif()
]] COMPONENT Desktop EXCLUDE_FROM_ALL)
install(TARGETS gnome_assembler RUNTIME DESTINATION . COMPONENT Desktop EXCLUDE_FROM_ALL)
install(FILES "$<TARGET_FILE_DIR:gnome_assembler>/build-info.json"
    DESTINATION . COMPONENT Desktop EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# Compiler warnings
# ---------------------------------------------------------------------------
if(MSVC)
    target_compile_options(gnome_assembler_core PRIVATE /W4 /permissive-)
    target_compile_options(gnome_assembler PRIVATE /W4 /permissive-)
else()
    target_compile_options(gnome_assembler_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(gnome_assembler PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
    add_executable(appearance_tests tests/unit/test_appearance.cpp src/gui/appearance.cpp)
    target_link_libraries(appearance_tests PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME appearance COMMAND appearance_tests)

    # Milestone 1: cleaning tests
    add_executable(gnome_assembler_tests tests/unit/test_cleaning.cpp)
    target_link_libraries(gnome_assembler_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_tests PRIVATE cxx_std_17)
    add_test(NAME cleaning COMMAND gnome_assembler_tests)

    # Milestone 1: GUI window smoke test
    add_executable(gnome_assembler_gui_tests
        tests/unit/test_main_window.cpp
        src/gui/appearance.cpp
        src/gui/main_window.cpp
        include/gnome_assembler/main_window.h)
    target_link_libraries(gnome_assembler_gui_tests PRIVATE gnome_assembler_core Qt6::Widgets Qt6::Test)
    target_compile_features(gnome_assembler_gui_tests PRIVATE cxx_std_17)
    add_test(NAME gui_window COMMAND gnome_assembler_gui_tests)

    set_tests_properties(appearance gui_window PROPERTIES
        LABELS desktop TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    if(WIN32)
        # Qt Test and the compiler runtime may be absent from the caller's PATH.
        get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
            set_tests_properties(appearance gui_window PROPERTIES ENVIRONMENT_MODIFICATION
                "PATH=path_list_prepend:${compiler_bin};PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
        else()
            string(REPLACE ";" "\\;" test_path "$<TARGET_FILE_DIR:Qt6::Core>;${compiler_bin};$ENV{PATH}")
            set_property(TEST appearance gui_window APPEND PROPERTY ENVIRONMENT "PATH=${test_path}")
        endif()
    endif()

    # Milestone 2: k-mer and graph tests
    add_executable(gnome_assembler_graph_tests tests/unit/test_graph.cpp)
    target_link_libraries(gnome_assembler_graph_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_graph_tests PRIVATE cxx_std_17)
    add_test(NAME graph COMMAND gnome_assembler_graph_tests)

    add_executable(gnome_assembler_assembly_tests tests/unit/test_assembly.cpp)
    target_link_libraries(gnome_assembler_assembly_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_assembly_tests PRIVATE cxx_std_17)
    set_target_properties(gnome_assembler_assembly_tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    add_test(NAME assembly COMMAND gnome_assembler_assembly_tests)

    add_executable(gnome_assembler_verification_tests tests/unit/test_verification.cpp)
    target_link_libraries(gnome_assembler_verification_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_verification_tests PRIVATE cxx_std_17)
    set_target_properties(gnome_assembler_verification_tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    add_test(NAME verification COMMAND gnome_assembler_verification_tests)

    add_executable(gnome_assembler_blast_tests tests/unit/test_blast.cpp)
    target_link_libraries(gnome_assembler_blast_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_blast_tests PRIVATE cxx_std_17)
    set_target_properties(gnome_assembler_blast_tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    add_test(NAME blast COMMAND gnome_assembler_blast_tests)

    add_executable(gnome_assembler_integration_tests tests/integration/test_pipeline.cpp)
    target_link_libraries(gnome_assembler_integration_tests PRIVATE gnome_assembler_core)
    target_compile_features(gnome_assembler_integration_tests PRIVATE cxx_std_17)
    target_compile_definitions(gnome_assembler_integration_tests PRIVATE
        GNOME_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    set_target_properties(gnome_assembler_integration_tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    add_test(NAME integration_pipeline COMMAND gnome_assembler_integration_tests)
endif()
