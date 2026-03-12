#include <hyio/core/IoUringContext.hpp>
#include <hyio/core/IoOperation.hpp>

#include <thread>
#include <future>
#include <unistd.h>
#include <cstring>
#include <chrono>
#include <iostream>

using namespace hyio;

struct TestOp : core::IoOperation
{
    std::promise<int> p;

    void complete(int res, uint32_t /*flag*/) noexcept override
    {
        // deliver result to the waiting test
        try { p.set_value(res); }
        catch (...)
        {
        }
    }
};

int main()
{
    // Basic constructor / destructor smoke test
    IoUringContext ctx(16);

    // Start run() in a separate thread
    std::thread run_thread([&ctx]()
    {
        ctx.run();
    });

    // Give run() a brief moment to start
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Test submit_read using a pipe
    int fds[2];
    if (pipe(fds) != 0)
    {
        std::perror("pipe");
        ctx.stop();
        run_thread.join();
        return 1;
    }

    const char* msg = "hello_io_uring";
    const size_t msg_len = std::strlen(msg);

    // buffer must remain alive until completion
    char buf[64] = {0};

    // Create an operation object that will be completed by the IoUringContext
    auto op = std::make_unique<TestOp>();
    auto fut = op->p.get_future();

    // Submit read on the read end
    ctx.submit_read(fds[0], buf, sizeof(buf), op.get());

    // Write data into the pipe to satisfy the read
    ssize_t written = write(fds[1], msg, msg_len);
    if (written < 0)
    {
        std::perror("write");
        close(fds[0]);
        close(fds[1]);
        ctx.stop();
        run_thread.join();
        return 2;
    }

    // Wait for completion (with timeout)
    auto status = fut.wait_for(std::chrono::seconds(2));
    if (status != std::future_status::ready)
    {
        std::cerr << "Timed out waiting for io completion\n";
        close(fds[0]);
        close(fds[1]);
        ctx.stop();
        run_thread.join();
        return 3;
    }

    int res = fut.get();
    if (res < 0)
    {
        std::cerr << "io completion returned error: " << res << "\n";
        close(fds[0]);
        close(fds[1]);
        ctx.stop();
        run_thread.join();
        return 4;
    }

    // Verify number of bytes read and content
    if (static_cast<size_t>(res) != msg_len)
    {
        std::cerr << "unexpected read length: " << res << " expected " << msg_len << "\n";
        close(fds[0]);
        close(fds[1]);
        ctx.stop();
        run_thread.join();
        return 5;
    }

    if (std::memcmp(buf, msg, msg_len) != 0)
    {
        std::cerr << "buffer contents mismatch\n";
        close(fds[0]);
        close(fds[1]);
        ctx.stop();
        run_thread.join();
        return 6;
    }

    // Clean up fds
    close(fds[0]);
    close(fds[1]);

    // Stop the context and join the thread
    ctx.stop();
    run_thread.join();

    std::cout << "IoUringContext basic read test: OK\n";
    return 0;
}
