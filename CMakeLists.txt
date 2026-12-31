cmake_minimum_required(VERSION 3.16)
project(AgentIDCore LANGUAGES CXX)
include(CTest)
add_library(agentid_core STATIC
    src/policy25.cpp src/session25.cpp src/features25.cpp
    src/contrast25.cpp src/cues25.cpp src/chain25.cpp)
target_include_directories(agentid_core PUBLIC src)
target_compile_features(agentid_core PUBLIC cxx_std_17)
target_compile_definitions(agentid_core PUBLIC PC25_STATIC)
if(MSVC)
    target_compile_options(agentid_core PRIVATE /fp:strict /utf-8)
else()
    target_compile_options(agentid_core PRIVATE -fno-fast-math -ffp-contract=off)
endif()
add_executable(agentid_core_test tests/core_test.cpp)
target_link_libraries(agentid_core_test PRIVATE agentid_core)
add_test(NAME portable_core COMMAND agentid_core_test)
# Optional object code for host implementers. No runtime or data is bundled.
add_library(agentid_adapter OBJECT aid25.cpp src/desktop25.cpp)
target_link_libraries(agentid_adapter PRIVATE agentid_core)

