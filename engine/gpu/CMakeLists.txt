# bbport GPU library: shadPS4 video core + shader recompiler + Gnm/VideoOut
# drivers, adapted to the native_probe runtime through shims in shim/.
cmake_minimum_required(VERSION 3.24)
project(bbgpu LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
# Frame pointers keep the loader's thread dumps (watchdog, SIGUSR2 sampling) walkable.
add_compile_options(-fno-omit-frame-pointer)

# bbport: link-time optimization (BB_LTO, default on) and profile-guided optimization
# (BB_PGO: off, generate = instrumented build writing into BB_PGO_DIR, use = build with that
# profile). Covers bbgpu and the static libraries linked into it. No -march: the same build
# runs on the Steam Deck.
option(BB_LTO "Link-time optimization of bbgpu" ON)
# bbport: optional instruction set level (BB_MARCH=x86-64-v2 in build.sh; empty: the compiler's
# default, x86-64). v2 (SSE4.2, POPCNT, SSSE3, CX16) is a subset of what the game's own code
# already requires (probe.c check_cpu: AVX, BMI1, LZCNT, POPCNT, SSE4.2, MOVBE), so it shuts out
# no CPU that can run the game; v3 would (it adds AVX2/BMI2/FMA).
set(BB_MARCH "" CACHE STRING "-march for bbgpu and its static libraries (empty: default)")
if (BB_MARCH)
    add_compile_options(-march=${BB_MARCH})
endif()
set(BB_PGO "off" CACHE STRING "Profile-guided optimization: off, generate, use")
set(BB_PGO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../pgo" CACHE PATH "Profile directory")
if (BB_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT bb_ipo_ok OUTPUT bb_ipo_error)
    if (bb_ipo_ok)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    else()
        message(WARNING "LTO unavailable: ${bb_ipo_error}")
    endif()
endif()
if (BB_PGO STREQUAL "generate")
    # Atomic counters: the GPU, recording, preparation and copy threads run the same code.
    # GCC writes .gcda files into BB_PGO_DIR, clang default_<pool>.profraw files (build.sh merges
    # them into default.profdata with llvm-profdata).
    add_compile_options(-fprofile-generate=${BB_PGO_DIR} -fprofile-update=atomic)
    add_link_options(-fprofile-generate=${BB_PGO_DIR})
    add_compile_definitions(BB_PGO_GENERATE)
elseif (BB_PGO STREQUAL "use" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # bbport: clang (MSYS2 CLANG64 on Windows) reads one merged profile. It has no
    # -fprofile-partial-training; -pgso=false keeps code the profile never ran from being
    # optimized for size instead (the closest equivalent). Changed functions are compiled
    # without profile data (warnings off).
    add_compile_options(-fprofile-use=${BB_PGO_DIR}/default.profdata
                        -Wno-profile-instr-missing -Wno-profile-instr-out-of-date
                        -Wno-profile-instr-unprofiled -Wno-backend-plugin
                        "SHELL:-mllvm -pgso=false")
elseif (BB_PGO STREQUAL "use")
    # Partial training keeps unprofiled code optimized normally; counters from concurrent
    # threads can be slightly inconsistent (correction). Functions changed since the profile
    # (or built differently for it, bbgpu_init) are compiled without it.
    add_compile_options(-fprofile-use=${BB_PGO_DIR} -fprofile-partial-training
                        -fprofile-correction -Wno-missing-profile -Wno-coverage-mismatch)
endif()

find_package(Vulkan REQUIRED)
find_package(fmt REQUIRED)
find_package(Boost REQUIRED)
find_package(tsl-robin-map REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XXHASH REQUIRED IMPORTED_TARGET libxxhash)
pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
# SDL3's pkg-config adds -mwindows on Windows (the GUI subsystem). Every engine program is a console
# one: bb-shader-lab linked with it (through bbgpu) had no console, so run from a terminal it printed
# nothing and the shell did not wait for it (bb-start reads it through pipes, which worked). bb-probe's
# link drops it too (cmake/LinkClosure.cmake, build.sh).
if (WIN32)
    foreach(property INTERFACE_LINK_OPTIONS INTERFACE_LINK_LIBRARIES)
        get_target_property(items PkgConfig::SDL3 ${property})
        if (items)
            list(REMOVE_ITEM items -mwindows)
            set_target_properties(PkgConfig::SDL3 PROPERTIES ${property} "${items}")
        endif()
    endforeach()
endif()
find_package(Zydis REQUIRED)
if (WIN32)
    # bbport: Windows (MSYS2 MINGW64). bbgpu is a static library linked into bb-probe.exe
    # (a DLL cannot leave the runtime_* symbols undefined). Packages MSYS2 does not ship
    # (magic_enum, miniz, xbyak) are fetched; VMA is header-only there.
    include(FetchContent)
    find_package(magic_enum QUIET)
    if (NOT TARGET magic_enum::magic_enum)
        FetchContent_Declare(magic_enum GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
            GIT_TAG v0.9.7 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(magic_enum)
    endif()
    find_package(miniz QUIET)
    if (NOT TARGET miniz::miniz)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
        set(BUILD_NO_STDIO OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(miniz GIT_REPOSITORY https://github.com/richgel999/miniz.git
            GIT_TAG 3.1.0 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(miniz)
        if (NOT TARGET miniz::miniz)
            add_library(miniz::miniz ALIAS miniz)
        endif()
    endif()
    find_package(VulkanMemoryAllocator CONFIG QUIET)
    if (NOT TARGET GPUOpen::VulkanMemoryAllocator)
        find_path(VMA_INCLUDE_DIR vk_mem_alloc.h PATH_SUFFIXES vma REQUIRED)
        add_library(GPUOpen::VulkanMemoryAllocator INTERFACE IMPORTED)
        set_target_properties(GPUOpen::VulkanMemoryAllocator PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES ${VMA_INCLUDE_DIR})
    endif()
else()
    find_package(magic_enum REQUIRED)
    find_package(VulkanMemoryAllocator CONFIG REQUIRED)
    pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)
    find_package(miniz REQUIRED)
endif()
# xbyak (header-only; the shader recompiler's flatten pass), fetched when not installed.
find_package(xbyak QUIET)
if (NOT TARGET xbyak::xbyak)
    include(FetchContent)
    FetchContent_Declare(xbyak GIT_REPOSITORY https://github.com/herumi/xbyak.git
        GIT_TAG v7.24.2 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(xbyak)
endif()
find_program(GLSLANG_COMPILER NAMES glslang glslangValidator REQUIRED)

set(SIRIT_USE_SYSTEM_SPIRV_HEADERS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/sirit EXCLUDE_FROM_ALL)

# Host shaders -> headers (same scheme as shadPS4's host_shaders/CMakeLists.txt).
set(SHADER_SRC ${CMAKE_CURRENT_SOURCE_DIR}/shadps4/video_core/host_shaders)
set(SHADER_INCLUDE ${CMAKE_CURRENT_BINARY_DIR}/include)
set(SHADER_DIR ${SHADER_INCLUDE}/video_core/host_shaders)
set(SHADER_HEADERS "")
# The files the shaders include (0.4.4 beta 20: rcas_extra.glsl): a change rebuilds them all.
file(GLOB SHADER_INCLUDES ${SHADER_SRC}/*.glsl ${SHADER_SRC}/fsr/*.h)
function(add_host_shader FILENAME SHADER_NAME)
    set(OUT ${SHADER_DIR}/${SHADER_NAME}.h)
    string(TOUPPER ${SHADER_NAME} SYMBOL)
    set(DEFINES ${ARGN})
    list(TRANSFORM DEFINES PREPEND "-D")
    add_custom_command(OUTPUT ${OUT}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_DIR}
        COMMAND ${GLSLANG_COMPILER} --target-env vulkan1.3 -o ${OUT} --vn ${SYMBOL} ${DEFINES} ${SHADER_SRC}/${FILENAME}
        COMMAND ${CMAKE_COMMAND} "-DHEADER_FILE=${OUT}" -P ${SHADER_SRC}/AddShaderHeaderInclude.cmake
        DEPENDS ${SHADER_SRC}/${FILENAME} ${SHADER_INCLUDES} VERBATIM)
    set(SHADER_HEADERS ${SHADER_HEADERS} ${OUT} PARENT_SCOPE)
endfunction()
add_host_shader(color_to_ms_depth.frag color_to_ms_depth_frag)
add_host_shader(ms_image_blit.frag ms_image_blit_frag)
add_host_shader(ms_image_blit.frag ms_image_blit_msaa_frag SRC_MSAA=1)
add_host_shader(fault_buffer_process.comp fault_buffer_process_comp)
add_host_shader(fs_tri.vert fs_tri_vert)
add_host_shader(fsr.comp fsr_easu_comp SAMPLE_EASU=1)
add_host_shader(fsr.comp fsr_rcas_comp SAMPLE_RCAS=1)
add_host_shader(post_process.frag post_process_frag)
add_host_shader(hdr_output.frag hdr_output_frag)
add_host_shader(hdr_native.comp hdr_native_luma_comp LUMA=1)
add_host_shader(hdr_native.comp hdr_native_stats_comp STATS=1)
add_host_shader(hdr_native.comp hdr_native_snapshot_comp STATS=1 SNAPSHOT=1)
add_host_shader(hdr_native.comp hdr_native_exposure_comp EXPOSURE=1)
add_host_shader(hdr_native.comp hdr_native_gain_comp GAIN=1)
add_host_shader(camera_motion.comp camera_motion_comp)
add_host_shader(upscale_merge.comp upscale_merge_comp)
add_host_shader(upscale_debug.comp upscale_debug_comp)
add_host_shader(upscale_reactive.comp upscale_reactive_comp)
add_host_shader(edge_clamp.comp edge_clamp_comp)
add_host_shader(taa.comp taa_comp)
add_host_shader(taa_sharpen.comp taa_sharpen_comp)
add_host_shader(sharpen_copy.comp sharpen_copy_comp)
add_host_shader(fsr4_color.comp fsr4_decode_comp)
add_host_shader(fsr4_color.comp fsr4_encode_comp ENCODE=1)
add_host_shader(depth_to_color.comp depth_to_color_comp)
add_host_shader(depth_to_color.comp depth_to_color_uint_comp UINT_OUTPUT=1)
add_host_shader(depth_to_color.comp depth_to_color_r16_comp R16_OUTPUT=1)
add_host_shader(depth_to_color.comp depth_to_color_r16_uint_comp R16_UINT_OUTPUT=1)
add_host_shader(color_to_depth.frag color_to_depth_frag)
add_host_shader(color_to_depth.frag color_to_depth_bits_frag BITS32=1)
add_host_shader(color_to_depth.frag color_to_depth_u16_frag U16=1)
add_host_shader(buffer_multi_copy.comp buffer_multi_copy_comp)
add_host_shader(buffer_address_copy.comp buffer_address_copy_comp)
add_host_shader(indirect_clamp.comp indirect_clamp_comp)
add_host_shader(depth_resample.frag depth_resample_frag)
add_host_shader(depth_resample.frag depth_stencil_resample_frag HAS_STENCIL=1)
add_host_shader(depth_resample.frag depth_stencil_bits_frag STENCIL_BITS=1)
add_host_shader(camera_motion.comp camera_motion_debug_comp DEBUG_OVERLAY=1)
foreach(BPP IN ITEMS 8 16 32 64 96 128)
    add_host_shader(tiling.comp tiling_micro_${BPP}_comp BITS_PER_PIXEL=${BPP} IS_MACRO_TILED=0)
    add_host_shader(tiling.comp tiling_macro_${BPP}_comp BITS_PER_PIXEL=${BPP} IS_MACRO_TILED=1)
endforeach()
add_custom_target(host_shaders DEPENDS ${SHADER_HEADERS})

file(GLOB_RECURSE VIDEO_CORE CONFIGURE_DEPENDS shadps4/video_core/*.cpp)
file(GLOB_RECURSE RECOMPILER CONFIGURE_DEPENDS shadps4/shader_recompiler/*.cpp)
set(COMMON
    shadps4/common/decoder.cpp shadps4/common/error.cpp
    shadps4/common/io_file.cpp shadps4/common/native_clock.cpp shadps4/common/number_utils.cpp
    shadps4/common/path_util.cpp shadps4/common/rdtsc.cpp shadps4/common/spin_lock.cpp shadps4/common/recursive_lock.cpp
    shadps4/common/string_util.cpp shadps4/common/thread.cpp shadps4/common/signal_context.cpp
    shim/common/logging/log.cpp)
file(GLOB AVPLAYER CONFIGURE_DEPENDS shadps4/core/libraries/avplayer/*.cpp)
# FFmpeg, for the movie player (shadps4/core/libraries/avplayer): 0.4.6 beta 16, the engine's own build,
# static and trimmed to what the game's movies need (packaging/build-ffmpeg.sh), from BB_FFMPEG_PREFIX
# (the environment or the cache; ../deps/ffmpeg, where the script installs it, when unset). Its archives
# are linked by their paths, so a system FFmpeg (MSYS2's, a distribution's) is never picked up instead.
# Windows requires it: MSYS2's shared FFmpeg brought about 100 DLLs (120 MB) with it. Linux takes it
# when it is there (the package: /opt/deps/ffmpeg, packaging/linux/setup-ubuntu.sh), a system FFmpeg
# otherwise.
# The environment wins over a build folder's cache (packaging/linux/build.sh sets it).
set(BB_FFMPEG_PREFIX "" CACHE PATH "The engine's FFmpeg (packaging/build-ffmpeg.sh)")
if (NOT "$ENV{BB_FFMPEG_PREFIX}" STREQUAL "")
    set(BB_FFMPEG_PREFIX "$ENV{BB_FFMPEG_PREFIX}" CACHE PATH "The engine's FFmpeg (packaging/build-ffmpeg.sh)" FORCE)
endif()
set(ffmpeg_prefix "${BB_FFMPEG_PREFIX}")
if (NOT ffmpeg_prefix AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../deps/ffmpeg/lib/libavcodec.a")
    set(ffmpeg_prefix "${CMAKE_CURRENT_SOURCE_DIR}/../deps/ffmpeg")
endif()
if (ffmpeg_prefix)
    add_library(bb_ffmpeg INTERFACE IMPORTED)
    set(ffmpeg_archives)
    set(ffmpeg_system)
    # Dependants first: libavformat uses libavcodec, and every one libavutil.
    foreach(lib avformat avcodec swscale swresample avutil)
        set(archive "${ffmpeg_prefix}/lib/lib${lib}.a")
        if (NOT EXISTS "${archive}")
            message(FATAL_ERROR "${archive} is missing: run packaging/build-ffmpeg.sh (BB_FFMPEG_PREFIX=${ffmpeg_prefix})")
        endif()
        list(APPEND ffmpeg_archives "${archive}")
        # The system libraries it needs, from its pkg-config file (a static build lists them in Libs).
        file(STRINGS "${ffmpeg_prefix}/lib/pkgconfig/lib${lib}.pc" pc_libs REGEX "^Libs(\\.private)?:")
        foreach(line IN LISTS pc_libs)
            string(REGEX MATCHALL "(-l[^ ]+|-pthread)" tokens "${line}")
            foreach(token IN LISTS tokens)
                if (token STREQUAL "-pthread")
                    list(APPEND ffmpeg_system Threads::Threads)
                    continue()
                endif()
                string(SUBSTRING "${token}" 2 -1 name)
                # FFmpeg's configure tries -latomic first and keeps it wherever the library exists;
                # x86-64's atomics are native, so it would only add a run-time dependency.
                if (name MATCHES "^(avformat|avcodec|swscale|swresample|avutil)$" OR
                    (name STREQUAL "atomic" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$"))
                    continue()
                endif()
                list(APPEND ffmpeg_system "${name}")
            endforeach()
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES ffmpeg_system)
    if ("Threads::Threads" IN_LIST ffmpeg_system)
        find_package(Threads REQUIRED)
    endif()
    set_target_properties(bb_ffmpeg PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${ffmpeg_prefix}/include"
        INTERFACE_LINK_LIBRARIES "${ffmpeg_archives};${ffmpeg_system}")
    set(ffmpeg_version "")
    if (EXISTS "${ffmpeg_prefix}/share/hunters-workshop-ffmpeg.txt")
        file(STRINGS "${ffmpeg_prefix}/share/hunters-workshop-ffmpeg.txt" ffmpeg_version LIMIT_COUNT 1)
    endif()
    message(STATUS "FFmpeg: the engine's static build in ${ffmpeg_prefix} (${ffmpeg_version}; system libraries: ${ffmpeg_system})")
elseif (WIN32)
    message(FATAL_ERROR "Windows links the engine's own static FFmpeg: run packaging/build-ffmpeg.sh "
        "(README, Build), or set BB_FFMPEG_PREFIX to where it is installed")
else()
    pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil libswscale libswresample)
    add_library(bb_ffmpeg INTERFACE IMPORTED)
    set_target_properties(bb_ffmpeg PROPERTIES INTERFACE_LINK_LIBRARIES PkgConfig::FFMPEG)
    message(STATUS "FFmpeg: the system's (${FFMPEG_libavcodec_VERSION}); packaging/build-ffmpeg.sh builds the engine's own")
endif()
file(GLOB SHIM_SOURCES CONFIGURE_DEPENDS shim/*.cpp shim/*/*.cpp)
if (WIN32)
    # These optional experiments use Linux SIGTRAP hooks (the libGnm entry hooks,
    # bbport_gnm_hooks.cpp, are inline patches and build on Windows too). Keep the section-backed
    # Win32 memory and its vectored crash diagnostics. The guest memory import has a Windows file
    # of its own (bbport_guest_memory_win.cpp: the GX region's host memory import).
    list(FILTER SHIM_SOURCES EXCLUDE REGEX "/bbport_(guest_memory|free_check|heap_sites)\\.cpp$")
    set(BBGPU_LIBRARY_TYPE STATIC)
else()
    list(FILTER SHIM_SOURCES EXCLUDE REGEX "_win\\.cpp$")
    set(BBGPU_LIBRARY_TYPE SHARED)
endif()
add_library(bbgpu ${BBGPU_LIBRARY_TYPE} ${VIDEO_CORE} ${RECOMPILER} ${COMMON} ${SHIM_SOURCES}
    shadps4/core/libraries/gnmdriver/gnmdriver.cpp
    shadps4/core/libraries/videoout/driver.cpp shadps4/core/libraries/videoout/video_out.cpp
    shadps4/core/libraries/kernel/equeue.cpp ${AVPLAYER}
    shadps4/core/libraries/videodec/video_utils.cpp)
add_dependencies(bbgpu host_shaders)
add_subdirectory(bbnet)
target_link_libraries(bbgpu PUBLIC bbnet)
# In-game settings menu: Dear ImGui (third_party/imgui, MIT) with its Vulkan backend, and an
# embedded Cyrillic font (third_party/fonts).
target_sources(bbgpu PRIVATE third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_vulkan.cpp)
target_include_directories(bbgpu PRIVATE third_party/imgui third_party/imgui/backends)
target_compile_definitions(bbgpu PRIVATE IMGUI_IMPL_VULKAN_NO_PROTOTYPES
    BB_FONT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/DejaVuSans.ttf"
    BB_CJK_FONT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/LanternMenuSC.ttf"
    BB_KEYCAP_FONT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/misc/fonts/Roboto-Medium.ttf")
set_source_files_properties(shim/bbport_overlay.cpp PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/DejaVuSans.ttf;${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/LanternMenuSC.ttf")
# Keyboard prompts' keycaps (shim/engine/keycap_art.cpp): Roboto Medium (Apache License 2.0).
set_source_files_properties(shim/engine/keycap_art.cpp PROPERTIES
    OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/misc/fonts/Roboto-Medium.ttf)
target_include_directories(bbgpu PRIVATE shim shadps4 ${SHADER_INCLUDE} third_party/half/include)
target_compile_definitions(bbgpu PRIVATE BOOST_ASIO_STANDALONE NDEBUG)
target_compile_options(bbgpu PRIVATE -Wno-deprecated-declarations -Wno-missing-field-initializers)
# The Linux shared library is loaded at process startup; Windows links it statically.
if(NOT WIN32)
    target_compile_options(bbgpu PRIVATE -ftls-model=initial-exec)
    target_link_options(bbgpu PRIVATE -Wl,--allow-shlib-undefined)
    # A static FFmpeg (the Linux package's, packaging/linux/setup-ubuntu.sh): its assembly reaches
    # its tables PC-relative, which lld refuses for symbols the library exports. They stay inside.
    target_link_options(bbgpu PRIVATE
        -Wl,--exclude-libs,libavcodec.a:libavformat.a:libavutil.a:libswscale.a:libswresample.a)
endif()
# 0.4.6 beta 16: the engine's FFmpeg headers ahead of every other include folder. A system FFmpeg's
# (MSYS2's beside SDL3's in /clang64/include) would otherwise be compiled against: another version's
# structures, linked with this version's archives.
if (ffmpeg_prefix)
    target_include_directories(bbgpu BEFORE PRIVATE "${ffmpeg_prefix}/include")
endif()
# bbport 0.4.4 beta 27: AMD FSR through AMD's FSR SDK 2.4 (vk_amd_fsr.cpp): the AMD FSR API's headers
# (MIT, third_party/amd-fsr-sdk); AMD's signed DLLs are loaded at run time, not linked.
target_include_directories(bbgpu PRIVATE third_party/amd-fsr-sdk)
target_link_libraries(bbgpu PUBLIC Vulkan::Headers fmt::fmt Boost::headers magic_enum::magic_enum
    tsl::robin_map GPUOpen::VulkanMemoryAllocator PkgConfig::XXHASH PkgConfig::SDL3 bb_ffmpeg miniz::miniz Zydis::Zydis sirit
    xbyak::xbyak)
if (WIN32)
    # Windows headers: no min/max macros, no winsock 1 clash; Windows 10+ APIs (SetThreadDescription).
    target_compile_definitions(bbgpu PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
    if (BB_PGO STREQUAL "generate")
        # bbport: the instrumented static library needs the profile runtime in bb-probe.exe's
        # link (add_link_options does not reach it): written into bbgpu_link.txt below.
        target_link_options(bbgpu INTERFACE -fprofile-generate=${BB_PGO_DIR})
    endif()
    # bb-probe.exe links libbbgpu.a with these (out/gpu/bbgpu_link.txt, one argument per line,
    # in link order): the static library's transitive dependencies.
    include(cmake/LinkClosure.cmake)
    bb_write_link_closure(bbgpu ${CMAKE_CURRENT_BINARY_DIR}/bbgpu_link.txt)
else()
    # Runtime symbols (runtime_memory_*, runtime_process_*) resolve against bb-probe.
    target_link_options(bbgpu PRIVATE -Wl,--allow-shlib-undefined)
    target_link_libraries(bbgpu PUBLIC PkgConfig::X11)
endif()

# Explicit test targets; neither launches the game nor needs a Vulkan device.
add_executable(pipeline-cache-blob-test EXCLUDE_FROM_ALL ../tests/test_pipeline_cache_blob.cpp)
target_compile_options(pipeline-cache-blob-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(pipeline-cache-blob-test PRIVATE ..)
add_executable(image-overlap-test EXCLUDE_FROM_ALL ../tests/test_image_overlap.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_compile_options(image-overlap-test PRIVATE -UNDEBUG)
target_include_directories(image-overlap-test PRIVATE shim shadps4)
target_link_libraries(image-overlap-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(image-overlap-test PRIVATE winmm ws2_32 psapi onecore)
endif()
set_source_files_properties(../tests/test_image_overlap.cpp PROPERTIES
    COMPILE_OPTIONS "-fvisibility=hidden;-fvisibility-inlines-hidden")
add_executable(pipeline-archive-test EXCLUDE_FROM_ALL ../tests/test_pipeline_archive.cpp)
target_compile_options(pipeline-archive-test PRIVATE -UNDEBUG)
target_include_directories(pipeline-archive-test PRIVATE shadps4)
target_link_libraries(pipeline-archive-test PRIVATE fmt::fmt)
add_executable(motion-history-test EXCLUDE_FROM_ALL ../tests/test_motion_history.cpp)
target_compile_options(motion-history-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(motion-history-test PRIVATE ..)
add_executable(camera-cut-test EXCLUDE_FROM_ALL ../tests/test_camera_cut.cpp)
target_compile_options(camera-cut-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(camera-cut-test PRIVATE ..)
add_executable(occlusion-test EXCLUDE_FROM_ALL ../tests/test_occlusion.cpp)
target_compile_options(occlusion-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(occlusion-test PRIVATE ..)
# Pipeline compiles off the frame path (docs/pipeline_compiles.md); the draw pipe's waits run
# with real threads (bbgpu: the platform and thread helpers).
add_executable(pipeline-compile-test EXCLUDE_FROM_ALL ../tests/test_pipeline_compile.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_compile_options(pipeline-compile-test PRIVATE -UNDEBUG)
target_include_directories(pipeline-compile-test PRIVATE shim shadps4)
target_link_libraries(pipeline-compile-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(pipeline-compile-test PRIVATE winmm ws2_32 psapi onecore)
endif()
# The shader lab (tests/shader_lab.cpp): shader captures compiled offline, without the game.
add_executable(bb-shader-lab EXCLUDE_FROM_ALL ../tests/shader_lab.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_include_directories(bb-shader-lab PRIVATE shim shadps4)
target_link_libraries(bb-shader-lab PRIVATE bbgpu miniz::miniz)
if (WIN32)
    target_link_libraries(bb-shader-lab PRIVATE winmm ws2_32 psapi onecore)
endif()
add_executable(motion-shader-test EXCLUDE_FROM_ALL ../tests/test_motion_shaders.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_compile_options(motion-shader-test PRIVATE -UNDEBUG)
target_include_directories(motion-shader-test PRIVATE shim shadps4)
target_link_libraries(motion-shader-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(motion-shader-test PRIVATE winmm ws2_32 psapi onecore)
endif()
add_executable(ui-composition-test EXCLUDE_FROM_ALL ../tests/test_ui_composition.cpp)
target_compile_options(ui-composition-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(ui-composition-test PRIVATE ..)
add_executable(settings-test EXCLUDE_FROM_ALL ../tests/test_settings.cpp shim/bbport_settings.cpp
    shim/bbport_menu_i18n.cpp)
target_compile_options(settings-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(settings-test PRIVATE .. shim)

add_executable(scene-resolution-test EXCLUDE_FROM_ALL ../tests/test_scene_resolution.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_include_directories(scene-resolution-test PRIVATE shim shadps4)
# The test's Vulkan-Hpp inline methods have a different set of platform extensions
# from vk_platform.cpp. Keep them local and use an explicit dispatcher in the test.
target_compile_options(scene-resolution-test PRIVATE -UNDEBUG -fPIC)
set_source_files_properties(../tests/test_scene_resolution.cpp PROPERTIES
    COMPILE_OPTIONS "-fvisibility=hidden;-fvisibility-inlines-hidden")
target_link_libraries(scene-resolution-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(scene-resolution-test PRIVATE winmm ws2_32 psapi onecore)
endif()
add_executable(taa-shader-test EXCLUDE_FROM_ALL ../tests/test_taa_shader.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_include_directories(taa-shader-test PRIVATE shim shadps4 ${SHADER_INCLUDE})
target_compile_options(taa-shader-test PRIVATE -UNDEBUG -fPIC)
set_source_files_properties(../tests/test_taa_shader.cpp PROPERTIES
    COMPILE_OPTIONS "-fvisibility=hidden;-fvisibility-inlines-hidden")
target_link_libraries(taa-shader-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(taa-shader-test PRIVATE winmm ws2_32 psapi onecore)
endif()
add_dependencies(taa-shader-test host_shaders)

add_executable(camera-motion-test EXCLUDE_FROM_ALL ../tests/test_camera_motion.cpp ../tests/test_gpu_runtime_stubs.cpp)
target_include_directories(camera-motion-test PRIVATE shim shadps4 ${SHADER_INCLUDE})
target_compile_options(camera-motion-test PRIVATE -UNDEBUG -fPIC)
target_link_libraries(camera-motion-test PRIVATE bbgpu)
if (WIN32)
    target_link_libraries(camera-motion-test PRIVATE winmm ws2_32 psapi onecore)
endif()
add_dependencies(camera-motion-test host_shaders)

# bbport: indirect_clamp.comp as Rasterizer::ClampDispatchArgs records it, then an indirect
# dispatch from its output (run it under the validation layer); plain Vulkan, no bbgpu.
add_executable(indirect-clamp-test EXCLUDE_FROM_ALL ../tests/test_indirect_clamp.cpp)
target_include_directories(indirect-clamp-test PRIVATE ${SHADER_INCLUDE} shadps4)
target_compile_options(indirect-clamp-test PRIVATE -UNDEBUG -Wall -Werror)
target_link_libraries(indirect-clamp-test PRIVATE Vulkan::Vulkan)
add_dependencies(indirect-clamp-test host_shaders)
# bbport: native HDR output's shaders on a synthetic frame (docs/hdr.md); plain Vulkan, no bbgpu.
add_executable(hdr-native-shader-test EXCLUDE_FROM_ALL ../tests/test_hdr_native.cpp)
target_include_directories(hdr-native-shader-test PRIVATE ${SHADER_INCLUDE})
target_compile_options(hdr-native-shader-test PRIVATE -UNDEBUG -Wall -Werror)
target_link_libraries(hdr-native-shader-test PRIVATE Vulkan::Vulkan)
add_dependencies(hdr-native-shader-test host_shaders)
# The composite tone curve extension on the GPU (docs/hdr-scene-path.md): the ramp modules of
# bb-shader-lab --ramp-modules, the game's curve against the extended one.
add_executable(tone-curve-shader-test EXCLUDE_FROM_ALL ../tests/test_tone_curve.cpp)
target_include_directories(tone-curve-shader-test PRIVATE ${SHADER_INCLUDE})
target_compile_options(tone-curve-shader-test PRIVATE -UNDEBUG -Wall -Werror)
target_link_libraries(tone-curve-shader-test PRIVATE Vulkan::Vulkan)
add_dependencies(tone-curve-shader-test host_shaders)

add_executable(upscaler-support-test EXCLUDE_FROM_ALL ../tests/test_upscaler_support.cpp
    shim/bbport_settings.cpp shim/bbport_menu_i18n.cpp)
target_include_directories(upscaler-support-test PRIVATE shim)
target_compile_options(upscaler-support-test PRIVATE -UNDEBUG)

add_executable(engine-hooks-test EXCLUDE_FROM_ALL ../tests/test_engine_hooks.cpp shim/engine/engine_hooks.cpp)
target_compile_options(engine-hooks-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(engine-hooks-test PRIVATE ..)
# The frame-rate corrections on a synthetic image built from their own table (no game files).
add_executable(frame-rate-test EXCLUDE_FROM_ALL ../tests/test_frame_rate.cpp shim/engine/frame_rate.cpp
    shim/engine/camera_rate.cpp shim/engine/engine_hooks.cpp)
target_compile_options(frame-rate-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(frame-rate-test PRIVATE shim shim/engine)
# The follow camera's weights every frame: its caves run natively on a synthetic image (no game files).
add_executable(camera-rate-test EXCLUDE_FROM_ALL ../tests/test_camera_rate.cpp shim/engine/camera_rate.cpp
    shim/engine/engine_hooks.cpp)
target_compile_options(camera-rate-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(camera-rate-test PRIVATE shim shim/engine)
# The follow camera's wall turn: the game's own code from out/eboot.elf (its path as the argument), with and without
# the caves; skipped without the executable.
add_executable(camera-wall-test EXCLUDE_FROM_ALL ../tests/test_camera_wall.cpp shim/engine/camera_rate.cpp
    shim/engine/engine_hooks.cpp)
target_compile_options(camera-wall-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(camera-wall-test PRIVATE shim shim/engine)
# The work pools' lock and node cache against models of the game's lock and job list.
add_executable(job-pool-test EXCLUDE_FROM_ALL ../tests/test_job_pool.cpp shim/engine/job_pool.cpp)
target_compile_options(job-pool-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(job-pool-test PRIVATE shim shim/engine)
find_package(Threads REQUIRED)
target_link_libraries(job-pool-test PRIVATE Threads::Threads)
# The FMOD ring guard's helpers on a synthetic ring.
add_executable(fmod-ring-test EXCLUDE_FROM_ALL ../tests/test_fmod_ring.cpp)
target_compile_options(fmod-ring-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(fmod-ring-test PRIVATE ..)
# The game's GX range allocator region, from the engine's hook on a stand-in for its init.
add_executable(gx-ring-test EXCLUDE_FROM_ALL ../tests/test_gx_ring.cpp shim/bbport_gx_ring.cpp
    shim/engine/gx_region.cpp shim/engine/engine_hooks.cpp)
target_compile_options(gx-ring-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(gx-ring-test PRIVATE shim shim/engine)
# The hit collector cap and the GX occlusion query guard against stand-ins for the game's functions.
add_executable(crash-guards-test EXCLUDE_FROM_ALL ../tests/test_crash_guards.cpp shim/engine/crash_guards.cpp
    shim/engine/engine_hooks.cpp)
target_compile_options(crash-guards-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(crash-guards-test PRIVATE shim shim/engine)
# The Hunter's Dream backend (0.4.6 beta 14): the NpId compares and the character name's sanitize;
# how the P2P port sends the game's datagrams (pieces, headers, the relay's framing, the limit);
# NpSignaling's handshake against bbhost's own np_signaling.cpp (test-only, tests/third_party/bbhost).
add_executable(thd-np-util-test EXCLUDE_FROM_ALL ../tests/test_thd_np_util.cpp)
target_compile_options(thd-np-util-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-np-util-test PRIVATE ..)
add_executable(thd-p2p-split-test EXCLUDE_FROM_ALL ../tests/test_thd_p2p_split.cpp)
target_compile_options(thd-p2p-split-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-p2p-split-test PRIVATE ..)
add_executable(thd-signaling-test EXCLUDE_FROM_ALL ../tests/test_thd_signaling.cpp bbnet/thd/thd_signaling.cpp
    ../tests/third_party/bbhost/np_signaling.cpp)
target_compile_options(thd-signaling-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-signaling-test PRIVATE .. ../tests/third_party/bbhost/shim)
# Beta 14 parts 6-8: the account service's verdict on the sign-in (bbhost's sign_in_check_test cases);
# the event poller's generations and one poll out; addresses as the log prints them.
add_executable(thd-sign-in-test EXCLUDE_FROM_ALL ../tests/test_thd_sign_in.cpp)
target_compile_options(thd-sign-in-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-sign-in-test PRIVATE ..)
target_link_libraries(thd-sign-in-test PRIVATE nlohmann_json::nlohmann_json)
add_executable(thd-poll-gate-test EXCLUDE_FROM_ALL ../tests/test_thd_poll_gate.cpp)
target_compile_options(thd-poll-gate-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-poll-gate-test PRIVATE ..)
target_link_libraries(thd-poll-gate-test PRIVATE Threads::Threads)
add_executable(thd-addr-text-test EXCLUDE_FROM_ALL ../tests/test_thd_addr_text.cpp)
target_compile_options(thd-addr-text-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(thd-addr-text-test PRIVATE ..)
# 0.4.6 beta 15 part 1: compile bursts (the burst threads' count from the CPU's layout; the queue's
# backlog rule, raise-on-wait and burst accounting with real threads).
add_executable(pipeline-burst-test EXCLUDE_FROM_ALL ../tests/test_pipeline_burst.cpp
    shim/bbport_roles.cpp shim/bbport_cpu_layout.cpp) # 0.4.6 beta 20: the queue's role-aware lock
target_compile_options(pipeline-burst-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(pipeline-burst-test PRIVATE shim shadps4)
if (WIN32)
    target_sources(pipeline-burst-test PRIVATE shim/bbport_platform.cpp)
    target_link_libraries(pipeline-burst-test PRIVATE psapi)
endif()
target_link_libraries(pipeline-burst-test PRIVATE Threads::Threads)
# 0.4.6 beta 16: the engine's FFmpeg plays what the movie player accepts (tests/data/movies: the MP4
# family, H.264, HEVC 8- and 10-bit, AAC stereo and 5.1; by path and through custom I/O, the streams on
# threads of their own at once, converted as the player converts them).
add_executable(movie-decode-test EXCLUDE_FROM_ALL ../tests/test_movie_decode.cpp)
target_compile_options(movie-decode-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_compile_definitions(movie-decode-test PRIVATE
    BB_MOVIE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../tests/data/movies")
target_link_libraries(movie-decode-test PRIVATE bb_ffmpeg Threads::Threads)
# 0.4.6 beta 16 parts 1-3: which images are left to the game's calls, under each setting, and which of
# those the texture net checks.
add_executable(watch-rules-test EXCLUDE_FROM_ALL ../tests/test_watch_rules.cpp)
target_compile_options(watch-rules-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(watch-rules-test PRIVATE shim shadps4)
# 0.4.6 beta 17 part 2: the registry of translations queued ahead and a job's progress (translate_ahead.h).
# 0.4.6 beta 17: bb-splash, the start's splash (splash/main.cpp): a program of its own that bb-start and
# run.sh start first, so it shows from the start's first step. The menus' language and translations
# (bbport_settings.cpp, bbport_menu_i18n.cpp), the game's art read with miniz (splash_art.cpp), the
# menus' font embedded.
add_executable(bb-splash EXCLUDE_FROM_ALL splash/main.cpp splash/splash_art.cpp shim/bbport_settings.cpp
    shim/bbport_menu_i18n.cpp)
target_include_directories(bb-splash PRIVATE .. shim third_party/imgui)
target_compile_definitions(bb-splash PRIVATE MINIZ_NO_ZLIB_COMPATIBLE_NAMES
    BB_FONT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/DejaVuSans.ttf")
set_source_files_properties(splash/main.cpp PROPERTIES
    OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/DejaVuSans.ttf)
target_compile_options(bb-splash PRIVATE -Wall -Wextra)
target_link_libraries(bb-splash PRIVATE PkgConfig::SDL3 miniz::miniz)
if (WIN32)
    target_compile_definitions(bb-splash PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
    # A window program: no console of its own (SDL3's -mwindows, taken off above for the others).
    target_link_options(bb-splash PRIVATE -mwindows)
    target_link_libraries(bb-splash PRIVATE shell32)
endif()
# Its status file (splash/status.h).
add_executable(splash-status-test EXCLUDE_FROM_ALL ../tests/test_splash_status.cpp)
target_compile_options(splash-status-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(splash-status-test PRIVATE splash)
# What the engine reads from OptiScaler.ini (renderer_vulkan/optiscaler_ini.h).
add_executable(optiscaler-ini-test EXCLUDE_FROM_ALL ../tests/test_optiscaler_ini.cpp)
target_compile_options(optiscaler-ini-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(optiscaler-ini-test PRIVATE shadps4)
# Its picture readers (PNG on miniz, BC1 DDS).
add_executable(splash-art-test EXCLUDE_FROM_ALL ../tests/test_splash_art.cpp splash/splash_art.cpp)
target_compile_options(splash-art-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(splash-art-test PRIVATE splash)
target_link_libraries(splash-art-test PRIVATE miniz::miniz)
# Only miniz's own names (mz_*): its zlib-compatible wrappers are static functions the test never
# calls, unused-function errors under -Werror.
target_compile_definitions(splash-art-test PRIVATE MINIZ_NO_ZLIB_COMPATIBLE_NAMES)
add_executable(translate-ahead-test EXCLUDE_FROM_ALL ../tests/test_translate_ahead.cpp)
target_compile_options(translate-ahead-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(translate-ahead-test PRIVATE shadps4)
target_link_libraries(translate-ahead-test PRIVATE Threads::Threads)
# 0.4.6 beta 16: the sharpening's maths (host_shaders/rcas_extra.glsl, its GLSL compiled as C++): the
# encodings there and back, AMD's RCAS on each, the HDR scene's cap.
add_executable(rcas-test EXCLUDE_FROM_ALL ../tests/test_rcas.cpp)
target_compile_options(rcas-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(rcas-test PRIVATE shadps4)
# 0.4.6 beta 15 part 4: the create calls' copy caves, run for real (x86-64, mmap: not on Windows).
if (NOT WIN32)
    add_executable(copy-cave-test EXCLUDE_FROM_ALL ../tests/test_copy_cave.cpp)
    target_compile_options(copy-cave-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
    target_include_directories(copy-cave-test PRIVATE ..)
endif()
# 0.4.6 beta 18: the thread roles on Windows (or Wine): priorities by role, the loading phase, raises.
if (WIN32)
    add_executable(roles-test EXCLUDE_FROM_ALL ../tests/test_roles.cpp shim/bbport_roles.cpp
        shim/bbport_cpu_layout.cpp shim/bbport_platform.cpp)
    target_compile_options(roles-test PRIVATE -UNDEBUG -Wall -Wextra)
    target_include_directories(roles-test PRIVATE shim)
    target_link_libraries(roles-test PRIVATE psapi Threads::Threads)
endif()
# 0.4.6 beta 20: the lock that carries priority (bbport_role_lock.h), with real threads. The counts
# everywhere; the raise on Windows (or Wine).
add_executable(role-lock-test EXCLUDE_FROM_ALL ../tests/test_role_lock.cpp shim/bbport_roles.cpp
    shim/bbport_cpu_layout.cpp)
target_compile_options(role-lock-test PRIVATE -UNDEBUG -Wall -Wextra)
target_include_directories(role-lock-test PRIVATE shim)
target_link_libraries(role-lock-test PRIVATE Threads::Threads)
if (WIN32)
    target_sources(role-lock-test PRIVATE shim/bbport_platform.cpp)
    target_link_libraries(role-lock-test PRIVATE psapi)
endif()
# 0.4.6 beta 20: the submission queue the GPU command thread reads without a lock (submit_queue.h).
add_executable(submit-queue-test EXCLUDE_FROM_ALL ../tests/test_submit_queue.cpp)
target_compile_options(submit-queue-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(submit-queue-test PRIVATE shadps4)
target_link_libraries(submit-queue-test PRIVATE Threads::Threads)
# 0.4.6 beta 19: stage A's record of pending reads and writes (vk_pending.h).
add_executable(pending-test EXCLUDE_FROM_ALL ../tests/test_pending.cpp)
target_compile_options(pending-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(pending-test PRIVATE shadps4)
# 0.4.6 beta 19: the draw pipe's hand-over (the fence every 8 packets) with real threads.
add_executable(draw-pipe-handover-test EXCLUDE_FROM_ALL ../tests/test_draw_pipe_handover.cpp shim/bbport_park.cpp)
target_compile_options(draw-pipe-handover-test PRIVATE -UNDEBUG -Wall -Wextra)
target_include_directories(draw-pipe-handover-test PRIVATE shim shadps4 .)
target_link_libraries(draw-pipe-handover-test PRIVATE Threads::Threads fmt::fmt)
if (WIN32)
    target_sources(draw-pipe-handover-test PRIVATE shim/bbport_platform.cpp shim/bbport_roles.cpp
        shim/bbport_cpu_layout.cpp)
    target_link_libraries(draw-pipe-handover-test PRIVATE psapi)
endif()
# 0.4.7: the flip thread's wait for a queued flip up to a deadline (precise_pacing.h, Signal), with
# real threads: on time, woken by a set, and asleep through waits under a millisecond.
add_executable(pacing-signal-test EXCLUDE_FROM_ALL ../tests/test_pacing_signal.cpp shim/precise_pacing.cpp)
target_compile_options(pacing-signal-test PRIVATE -UNDEBUG -Wall -Wextra)
target_include_directories(pacing-signal-test PRIVATE shim)
target_link_libraries(pacing-signal-test PRIVATE Threads::Threads)
if (WIN32)
    target_link_libraries(pacing-signal-test PRIVATE gdi32 user32)
endif()
# 0.4.6 beta 18: the fork-join dispatcher's wait caves, run for real (x86-64, mmap: not on Windows).
if (NOT WIN32)
    add_executable(job-barrier-test EXCLUDE_FROM_ALL ../tests/test_job_barrier.cpp)
    target_compile_options(job-barrier-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
    target_include_directories(job-barrier-test PRIVATE ..)
    target_link_libraries(job-barrier-test PRIVATE Threads::Threads)
endif()
# Local game-derived native menu assets. No game data is embedded in this tool.
find_package(ZLIB REQUIRED)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/../tools/engine/pc_option_messages.tsv)
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/../tools/engine/pc_option_messages.tsv BB_ENGINE_MESSAGES)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/include/pc_option_messages.inc "R\"tsv(${BB_ENGINE_MESSAGES})tsv\"\n")
add_executable(bb-engine-assets ../tools/engine/menu_assets.cpp ../tools/engine/esd.cpp ../tools/engine/rebirth_script.cpp ../tools/engine/sha256.cpp)
target_include_directories(bb-engine-assets PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include)
target_link_libraries(bb-engine-assets PRIVATE ZLIB::ZLIB)
if (WIN32)
    target_link_libraries(bb-engine-assets PRIVATE shell32)
endif()
add_executable(engine-menu-localization-test EXCLUDE_FROM_ALL ../tests/test_menu_asset_localization.cpp
    ../tools/engine/esd.cpp ../tools/engine/rebirth_script.cpp ../tools/engine/sha256.cpp)
target_include_directories(engine-menu-localization-test PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include)
target_compile_options(engine-menu-localization-test PRIVATE -UNDEBUG)
target_link_libraries(engine-menu-localization-test PRIVATE ZLIB::ZLIB)
if (WIN32)
    target_link_libraries(engine-menu-localization-test PRIVATE shell32)
endif()
add_executable(engine-menu-memory-test EXCLUDE_FROM_ALL ../tests/test_engine_menu_memory.cpp shim/engine/menu_memory.cpp)
target_compile_options(engine-menu-memory-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(engine-menu-memory-test PRIVATE ..)
add_executable(rebirth-refund-test EXCLUDE_FROM_ALL ../tests/test_rebirth_refund.cpp)
target_compile_options(rebirth-refund-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
target_include_directories(rebirth-refund-test PRIVATE ..)
add_executable(pc-input-test EXCLUDE_FROM_ALL ../tests/test_pc_input.cpp shim/input/bindings.cpp)
target_include_directories(pc-input-test PRIVATE shim)
target_link_libraries(pc-input-test PRIVATE PkgConfig::SDL3)
target_compile_options(pc-input-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
add_executable(widescreen-test EXCLUDE_FROM_ALL ../tests/test_widescreen.cpp
    shim/engine/widescreen.cpp shim/engine/camera.cpp shim/engine/engine_hooks.cpp shim/bbport_settings.cpp
    shim/bbport_menu_i18n.cpp)
target_include_directories(widescreen-test PRIVATE shim)
target_compile_options(widescreen-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
