project(speed_tester LANGUAGES CXX)

set(THREADS_PREFER_PTHREAD_FLAG ON)

find_package(Threads REQUIRED)

set(HEADER_FILES
  sort_jobs.hpp
  SpeedTester.hpp
)

set(SOURCE_FILES
  main.cpp
  sort_jobs.cpp
  SpeedTester.cpp
)

add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(${PROJECT_NAME}
  PRIVATE
    # asm_sort
    c_sort
    vt100
    rnum_generator
    Threads::Threads
)
