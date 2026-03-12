#ifndef HYIO_IOURINGCONTEXT_HPP
#define HYIO_IOURINGCONTEXT_HPP

#include "IoOperation.hpp"
#include <liburing.h>

namespace hyio
{
    class IoUringContext
    {
    public:
        explicit IoUringContext(unsigned entries = 1024);
        ~IoUringContext();

        IoUringContext(const IoUringContext&) = delete;
        IoUringContext& operator=(const IoUringContext&) = delete;
        IoUringContext(IoUringContext&&) = delete;
        IoUringContext& operator=(IoUringContext&&) = delete;

        void run();
        void stop();
        void submit_read(int fd, void* buf, unsigned len, void* user_data);
        void submit_write(int fd, const void* buf, unsigned len, void* user_data);
        void submit_sendmsg(int fd, const msghdr* msg, void* user_data);
        void submit_recvmsg(int fd, msghdr* msg, void* user_data);

    private:
        io_uring_sqe* get_sqe();

        void add_eventfd_poll();

        io_uring m_ring{};
        int m_event_fd;
        bool m_running = false;
    };
}

#endif //HYIO_IOURINGCONTEXT_HPP
