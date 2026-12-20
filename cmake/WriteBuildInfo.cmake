get_filename_component(output_dir "${BINARY}" DIRECTORY)
file(SHA256 "${BINARY}" checksum)
set(commit unknown)
set(modified null)
find_package(Git QUIET)
set(root "${CMAKE_CURRENT_LIST_DIR}/..")
if(Git_FOUND AND EXISTS "${root}/.git")
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --verify HEAD
        WORKING_DIRECTORY "${root}" OUTPUT_VARIABLE revision
        OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE status)
    if(status EQUAL 0)
        set(commit "${revision}")
        execute_process(COMMAND "${GIT_EXECUTABLE}" diff --quiet HEAD --
            WORKING_DIRECTORY "${root}" RESULT_VARIABLE changes)
        if(changes EQUAL 0)
            set(modified false)
        elseif(changes EQUAL 1)
            set(modified true)
        endif()
    endif()
endif()

file(WRITE "${output_dir}/build-info.json"
    "{\n"
    "  \"version\": \"${VERSION}\",\n"
    "  \"commit\": \"${commit}\",\n"
    "  \"trackedChanges\": ${modified},\n"
    "  \"configuration\": \"${CONFIG}\",\n"
    "  \"executableSha256\": \"${checksum}\"\n"
    "}\n")
