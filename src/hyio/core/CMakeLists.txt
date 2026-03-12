add_library(hyio_core SHARED
        IoAwaitable.cpp
        IoOperation.cpp
        IoUringContext.cpp
        IpcConnection.cpp
)
target_link_libraries(hyio_core PUBLIC uring)
target_include_directories(hyio_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(hyio_core PUBLIC cxx_std_20)
