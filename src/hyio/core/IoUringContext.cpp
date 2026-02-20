#include <iostream>
#include <system_error>
#include <sys/eventfd.h>
#include <hyio/core/IoUringContext.hpp>

namespace hyio
{
    IoUringContext::IoUringContext(unsigned entries)
    {
        int ret = io_uring_queue_init(entries, &m_ring, IORING_SETUP_SQPOLL);

        if (ret < 0)
        {
            throw std::system_error(-ret, std::system_category(), "io_uring_queue_init failed");
        }
        m_event_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
        if (m_event_fd < 0)
        {
            io_uring_queue_exit(&m_ring);
            throw std::system_error(errno, std::system_category(), "eventfd creation failed");
        }
    }

    IoUringContext::~IoUringContext()
    {
        if (m_running)
        {
            stop();
        }
        ::close(m_event_fd);
        io_uring_queue_exit(&m_ring);
    }

    void IoUringContext::run()
    {
        m_running = true;
        add_eventfd_poll(); // listen for stop signal

        while (m_running)
        {
            // submit SQE and stuck for at least 1 CQE
            int ret = io_uring_submit_and_wait(&m_ring, 1);
            if (ret < 0 && ret != -EINTR)
            {
                std::cerr << "io_uring_submit_and_wait error: " << -ret << "\n";
                break;
            }
            // process CQEs
            io_uring_cqe* cqe;
            unsigned head;
            unsigned count = 0;

            io_uring_for_each_cqe(&m_ring, head, cqe)
            {
                ++count;

                void* user_data = io_uring_cqe_get_data(cqe);
                if (user_data == nullptr)
                {
                    if (!m_running) break; // stop happens;
                    // no stop, register eventfd  poll again
                    uint64_t val;
                    ::read(m_event_fd, &val, sizeof(val));
                    add_eventfd_poll();
                }
                else
                {
                    auto* op = reinterpret_cast<core::IoOperation*>(user_data);
                    op->complete(cqe->res, cqe->flags);
                }
            }

            io_uring_cq_advance(&m_ring, count);
        }
    }

    void IoUringContext::stop()
    {
        m_running = false;
        constexpr uint64_t val = 1;
        ::write(m_event_fd, &val, sizeof(val));
    }

    void IoUringContext::submit_read(int fd, void* buf, unsigned len, void* user_data)
    {
        io_uring_sqe* sqe = get_sqe();
        io_uring_prep_read(sqe, fd, buf, len, 0);
        io_uring_sqe_set_data(sqe, user_data);
    }

    void IoUringContext::submit_write(int fd, const void* buf, unsigned len, void* user_data)
    {
        io_uring_sqe* sqe = get_sqe();
        io_uring_prep_write(sqe, fd, buf, len, 0);
        io_uring_sqe_set_data(sqe, user_data);
    }

    void IoUringContext::submit_sendmsg(int fd, const msghdr* msg, void* user_data)
    {
        io_uring_sqe* sqe = get_sqe();
        io_uring_prep_sendmsg(sqe, fd, msg, 0);
        io_uring_sqe_set_data(sqe, user_data);
    }

    void IoUringContext::submit_recvmsg(int fd, msghdr* msg, void* user_data)
    {
        io_uring_sqe* sqe = get_sqe();
        io_uring_prep_recvmsg(sqe, fd, msg, 0);
        io_uring_sqe_set_data(sqe, user_data);
    }

    io_uring_sqe* IoUringContext::get_sqe()
    {
        io_uring_sqe* sqe = io_uring_get_sqe(&m_ring);
        if (!sqe) // when SQ is full
        {
            // flush current SQE into kernel
            io_uring_submit(&m_ring);
            // get again
            sqe = io_uring_get_sqe(&m_ring);
            if (!sqe)
            {
                throw std::runtime_error("io_uring Submission Queue is fully exhausted!");
            }
        }
        return sqe;
    }

    void IoUringContext::add_eventfd_poll()
    {
        io_uring_sqe* sqe = get_sqe();
        // 监听 eventfd 是否可读 (POLLIN)。这是一个特殊的 user_data 标志（比如传 nullptr）
        io_uring_prep_poll_add(sqe, m_event_fd, POLL_IN);
        io_uring_sqe_set_data(sqe, nullptr); // nullptr 代表这是内部控制事件
    }
}

