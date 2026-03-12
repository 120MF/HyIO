#include <hyio/coro/Task.hpp>
#include <coroutine>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

using namespace hyio::coro;

// Lightweight synchronous runner for coroutines used only in tests.
// It exposes a resume() and result() so main() can drive the coroutine to completion.
template <typename T>
struct SyncWait
{
  struct promise_type
  {
    std::optional<T> value;
    std::exception_ptr exception;

    auto initial_suspend() noexcept { return std::suspend_always{}; }
    auto final_suspend() noexcept { return std::suspend_always{}; }

    SyncWait get_return_object() { return SyncWait{std::coroutine_handle<promise_type>::from_promise(*this)}; }

    void return_value(T v) { value = std::move(v); }
    void unhandled_exception() { exception = std::current_exception(); }
  };

  std::coroutine_handle<promise_type> handle;

  explicit SyncWait(std::coroutine_handle<promise_type> h) : handle(h)
  {
  }

  SyncWait(const SyncWait&) = delete;

  SyncWait(SyncWait&& o) noexcept : handle(std::exchange(o.handle, {}))
  {
  }

  ~SyncWait() { if (handle) handle.destroy(); }

  // resume until done
  void run()
  {
    while (!handle.done())
      handle.resume();
  }

  T result()
  {
    if (handle.promise().exception)
      std::rethrow_exception(handle.promise().exception);
    return std::move(*handle.promise().value);
  }
};

// void specialization
template <>
struct SyncWait<void>
{
  struct promise_type
  {
    std::exception_ptr exception;
    auto initial_suspend() noexcept { return std::suspend_always{}; }
    auto final_suspend() noexcept { return std::suspend_always{}; }
    SyncWait get_return_object() { return SyncWait{std::coroutine_handle<promise_type>::from_promise(*this)}; }

    void return_void()
    {
    }

    void unhandled_exception() { exception = std::current_exception(); }
  };

  std::coroutine_handle<promise_type> handle;

  explicit SyncWait(std::coroutine_handle<promise_type> h) : handle(h)
  {
  }

  SyncWait(const SyncWait&) = delete;

  SyncWait(SyncWait&& o) noexcept : handle(std::exchange(o.handle, {}))
  {
  }

  ~SyncWait() { if (handle) handle.destroy(); }

  void run()
  {
    while (!handle.done())
      handle.resume();
  }

  void result()
  {
    if (handle.promise().exception)
      std::rethrow_exception(handle.promise().exception);
  }
};

// ---------- Tasks to test ----------
Task<int> task_return_int()
{
  co_return 42;
}

Task<std::string> task_return_string()
{
  std::string s = "hello";
  co_return s; // exercise move/non-trivial return path
}

Task<void> task_void()
{
  co_return;
}

Task<int> task_throw()
{
  throw std::runtime_error("boom");
  co_return 0; // unreachable
}

// A coroutine that awaits a Task<T> and returns its value — used by SyncWait runner.
template <typename T>
SyncWait<T> await_and_forward(Task<T> t)
{
  T v = co_await t;
  co_return v;
}

SyncWait<void> await_and_forward(Task<> t)
{
  co_await t;
  co_return;
}

// The test sequence runs inside a coroutine so we can co_await tested Tasks.
SyncWait<void> run_tests()
{
  // Test: int return
  {
    auto forward = await_and_forward<int>(task_return_int());
    forward.run();
    int v = forward.result();
    if (v != 42)
      throw std::runtime_error("task_return_int returned wrong value");
  }

  // Test: string return (move path)
  {
    auto forward = await_and_forward<std::string>(task_return_string());
    forward.run();
    auto s = forward.result();
    if (s != "hello")
      throw std::runtime_error("task_return_string returned wrong value");
  }

  // Test: void return
  {
    auto forward = await_and_forward(task_void());
    forward.run();
    forward.result(); // will rethrow if exception
  }

  // Test: exception propagation
  {
    auto forward = await_and_forward<int>(task_throw());
    try
    {
      forward.run();
      (void)forward.result();
      throw std::runtime_error("task_throw did not throw as expected");
    }
    catch (const std::runtime_error& e)
    {
      if (std::string(e.what()) != "boom")
        throw std::runtime_error("task_throw threw unexpected message");
      // expected
    }
    catch (...) { throw std::runtime_error("task_throw threw unexpected type"); }
  }

  // Test: move semantics of Task
  {
    auto original = task_return_int();
    auto moved = std::move(original);
    auto forward = await_and_forward<int>(std::move(moved));
    forward.run();
    int v = forward.result();
    if (v != 42)
      throw std::runtime_error("moved task returned wrong value");
  }

  co_return;
}

int main()
{
  try
  {
    auto tests = run_tests();
    tests.run();
    tests.result();
    std::cout << "All Task tests passed\n";
    return 0;
  }
  catch (const std::exception& e)
  {
    std::cerr << "Task tests failed: " << e.what() << '\n';
    return 1;
  }
}
