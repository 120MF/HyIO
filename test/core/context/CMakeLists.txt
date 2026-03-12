add_executable(hyio_test_context context.cpp)
target_link_libraries(hyio_test_context PUBLIC hyio_core)
add_test(
        NAME ContextTest
        COMMAND hyio_test_context
)