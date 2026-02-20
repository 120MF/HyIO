add_executable(hyio_daemon daemon_main.cpp)
target_link_libraries(hyio_daemon PUBLIC
    hyio_core
    spdlog::spdlog
)