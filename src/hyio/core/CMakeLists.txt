add_library(hyio_core SHARED
        IoAwaitable.cpp
        IoOperation.cpp
        IoUringContext.cpp
)
target_include_directories(hyio_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(hyio_core PUBLIC cxx_std_20)
