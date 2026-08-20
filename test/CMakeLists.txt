set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(decoderfn decoderfn.cpp)
target_link_libraries(decoderfn lunasvg)
add_test(NAME decoderfn COMMAND decoderfn)
