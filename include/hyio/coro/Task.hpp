#ifndef HYIO_TASK_HPP
#define HYIO_TASK_HPP
#include <coroutine>
#include <exception>
#include <utility>
#include <variant>

namespace hyio::coro
{
  template <typename T>
  struct TaskPromise;

  template <typename T = void>
  class Task
  {
  public:
    using promise_type = TaskPromise<T>;

    explicit Task(std::coroutine_handle<promise_type> handle) noexcept
      : m_handle(handle)
    {
    }

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    Task(Task&& other) noexcept
      : m_handle(std::exchange(other.m_handle, nullptr))
    {
    }

    Task& operator=(Task&& other) noexcept
    {
      if (this != other)
      {
        if (m_handle)
          m_handle.destroy();
        m_handle = std::exchange(other.m_handle, nullptr);
      }
      return *this;
    }

    ~Task()
    {
      if (m_handle)
        m_handle.destroy();
    }

    bool await_ready() const noexcept { return false; }

    std::coroutine_handle<>
    await_suspend(std::coroutine_handle<> waiting_coro) noexcept
    {
      m_handle.promise().continuation = waiting_coro;
      return m_handle;
    }

    T await_resume();

  private:
    std::coroutine_handle<promise_type> m_handle;
  };

  struct TaskPromiseBase
  {
    std::coroutine_handle<> continuation = nullptr;

    std::suspend_always initial_suspend() noexcept { return {}; }

    struct FinalAwaiter
    {
      bool await_ready() noexcept { return false; }

      // Accept any coroutine_handle and convert to coroutine_handle<TaskPromiseBase>
      std::coroutine_handle<>
      await_suspend(std::coroutine_handle<> h) noexcept
      {
        // Convert the generic handle to a handle to TaskPromiseBase so we can access the promise
        auto base_handle = std::coroutine_handle<TaskPromiseBase>::from_address(h.address());
        const auto& promise = base_handle.promise();
        if (promise.continuation)
        {
          return promise.continuation;
        }
        return std::noop_coroutine();
      }

      void await_resume() noexcept
      {
      }
    };

    FinalAwaiter final_suspend() noexcept { return {}; }

    void unhandled_exception() { m_exception = std::current_exception(); }

    std::exception_ptr m_exception;
  };

  template <typename T>
  struct TaskPromise : TaskPromiseBase
  {
    // store an exception_ptr instead of std::exception so current_exception() fits
    std::variant<std::monostate, T, std::exception_ptr> m_result;

    Task<T> get_return_object()
    {
      return Task<T>{std::coroutine_handle<TaskPromise<T>>::from_promise(*this)};
    }

    void return_value(T value)
    {
      if constexpr (std::is_trivially_copy_assignable<T>())
      {
        m_result.template emplace<1>(value);
      }
      else
      {
        m_result.template emplace<1>(std::move(value));
      }
    }

    void unhandled_exception()
    {
      m_result.template emplace<2>(std::current_exception());
    }

    T result()
    {
      if (m_result.index() == 2)
      {
        std::rethrow_exception(std::get<2>(m_result));
      }
      return std::move(std::get<1>(m_result));
    }
  };

  template <>
  struct TaskPromise<void> : TaskPromiseBase
  {
    Task<> get_return_object() noexcept
    {
      return Task{std::coroutine_handle<TaskPromise>::from_promise(*this)};
    }

    void return_void()
    {
    };
  };

  template <typename T>
  T Task<T>::await_resume()
  {
    return m_handle.promise().result();
  }

  template <>
  inline void Task<>::await_resume()
  {
    if (m_handle.promise().m_exception)
    {
      std::rethrow_exception(m_handle.promise().m_exception);
    }
  }
} // namespace hyio

#endif // HYIO_TASK_HPP
