add_library(hyio_coro SHARED
        Task.cpp
)

target_include_directories(hyio_coro PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(hyio_coro PUBLIC cxx_std_20)
