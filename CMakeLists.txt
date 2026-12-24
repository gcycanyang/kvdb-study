cmake_minimum_required(VERSION 3.20)
project(kvdb LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# 源码里有中文注释，MSVC 必须显式告诉它"按 UTF-8 读"，否则会当成 GBK 解析出错
if(MSVC)
  add_compile_options(/utf-8 /W4 /permissive-)
  # 我们用 fopen 而不是 fopen_s：要跨平台（Linux 没有 fopen_s），
  # 而且句柄已经被 FileHandle 这个 RAII 类管住，安全性由构造/析构保证
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# ---- 核心库：之后 storage / net 都往里加 ----
add_library(kvdb_core
  src/kv_store.cpp
  src/crc32.cpp
)
target_include_directories(kvdb_core PUBLIC include)

# ---- 演示程序：今天的验收就靠它 ----
add_executable(kvdb_demo src/main.cpp)
target_link_libraries(kvdb_demo PRIVATE kvdb_core)

# ---- 教学实验：证明拷贝的成本 ----
add_executable(demo_size src/demo_size.cpp)
target_link_libraries(demo_size PRIVATE kvdb_core)

add_executable(w1_count_char src/w1_count_char.cpp)
target_link_libraries(w1_count_char PRIVATE kvdb_core)

add_executable(w2_pointer src/w2_pointer.cpp)
target_link_libraries(w2_pointer PRIVATE kvdb_core)


add_executable(w3_recover_step1 src/w3_recover_step1.cpp)

add_executable(w3_recover_step2 src/w3_recover_step2.cpp)


add_executable(w4_crash_write src/w4_crash_write.cpp)
target_link_libraries(w4_crash_write PRIVATE kvdb_core)

add_executable(w4_crash_verify src/w4_crash_verify.cpp)
target_link_libraries(w4_crash_verify PRIVATE kvdb_core)

add_executable(w4_recover_rewrite src/w4_recover_rewrite.cpp)

add_executable(w4_torn_make src/w4_torn_make.cpp)

add_executable(w4_torn_append src/w4_torn_append.cpp)
target_link_libraries(w4_torn_append PRIVATE kvdb_core)

if(WIN32)
add_executable(w4_newrecover_rewrite src/w4_newrecover_rewrite.cpp)
target_link_libraries(w4_newrecover_rewrite PRIVATE kvdb_core)
endif ()

add_executable(w5_scan_test src/w5_scan_test.cpp)
target_link_libraries(w5_scan_test PRIVATE kvdb_core)

add_executable(w6_bench src/w6_bench.cpp)
target_link_libraries(w6_bench PRIVATE kvdb_core)

add_executable(w7_a6b_test src/w7_a6b_test.cpp)
target_link_libraries(w7_a6b_test PRIVATE kvdb_core)


add_executable(w7_crc_test src/w7_crc_test.cpp)
target_link_libraries(w7_crc_test PRIVATE kvdb_core)

add_executable(w7_wal_test src/w7_wal_test.cpp)
target_link_libraries(w7_wal_test PRIVATE kvdb_core)

add_executable(w7_fixtures  src/w7_fixtures.cpp)
target_link_libraries(w7_fixtures PRIVATE kvdb_core)

add_executable(kvcli src/kvcli.cpp)
target_link_libraries(kvcli PRIVATE kvdb_core)
