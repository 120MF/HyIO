add_executable(hyio_test_task task.cpp)
target_link_libraries(hyio_test_task PUBLIC hyio_coro)
add_test(
        NAME TaskTest
        COMMAND hyio_test_task
)