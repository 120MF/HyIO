#ifndef HYIO_IOAWAITABLE_HPP
#define HYIO_IOAWAITABLE_HPP
#include <coroutine>
#include <system_error>

#include "IoOperation.hpp"

namespace hyio::core
{
    template <typename ResultType>
    class IoAwaitable : public IoOperation
    {
    public:
        // Awaitable interface
        bool await_ready() const noexcept { return false; }

        void await_suspend(std::coroutine_handle<> h)
        {
            m_waiting_coro = h;
        }

        ResultType await_resume()
        {
            if (m_raw_res < 0)
            {
                throw std::system_error(-m_raw_res, std::system_category());
            }
            return convert_result(m_raw_res, m_raw_flag);
        }

        void complete(const int res, const uint32_t flag) noexcept override
        {
            m_raw_res = res;
            m_raw_flag = flag;
            if (m_waiting_coro)
            {
                m_waiting_coro.resume();
            }
        };

    protected:
        virtual ResultType convert_result(int res, uint32_t flag) = 0;
        std::coroutine_handle<> m_waiting_coro = nullptr;
        int m_raw_res = 0; // return by io_uring
        uint32_t m_raw_flag = 0;

    private:
    };
}

#endif //HYIO_IOAWAITABLE_HPP
