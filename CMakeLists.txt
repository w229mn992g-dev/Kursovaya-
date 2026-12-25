cmake_minimum_required(VERSION 3.14)
project(rest_c_server VERSION 1.0 LANGUAGES CXX)

# ----------------------------------------------------------------------------
# Стандарт C++17 (нужен для inline-переменных и structured bindings)
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Собираем все .cpp и .hpp файлы проекта
# ----------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES "main.cpp" "src/**/*.hpp" "src/**/*.cpp")
add_executable(rest_server ${SOURCES})

# ----------------------------------------------------------------------------
# Многопоточность (используется httplib.h)
# ----------------------------------------------------------------------------
find_package(Threads REQUIRED)
target_link_libraries(rest_server PRIVATE Threads::Threads)

# ----------------------------------------------------------------------------
# Платформенные зависимости
# ----------------------------------------------------------------------------
if(WIN32)
    # Windows: сокеты линкуются отдельно
    target_link_libraries(rest_server PRIVATE ws2_32)
else()
    # Linux / macOS: системная SQLite
    find_package(SQLite3 REQUIRED)
    target_link_libraries(rest_server PRIVATE SQLite::SQLite3)
endif()
add_executable(calc receivables.cpp)
enable_testing()
add_test(NAME receivables COMMAND calc --test)

if(WIN32)
    target_compile_definitions(rest_server PRIVATE NOMINMAX)
endif()
if(MSVC)
    target_compile_options(calc PRIVATE /utf-8)
    target_compile_options(rest_server PRIVATE /utf-8)
endif()

find_package(Python3 3.10 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME rest_api COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_api.py" "$<TARGET_FILE:rest_server>")
    set_tests_properties(rest_api PROPERTIES TIMEOUT 40)
endif()
