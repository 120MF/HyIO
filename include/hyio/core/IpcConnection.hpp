#ifndef HYIO_IPCCONNECTION_HPP
#define HYIO_IPCCONNECTION_HPP
#include <string>
#include <vector>

#include "IoAwaitable.hpp"
#include "IoUringContext.hpp"

namespace hyio::core
{
    struct IpcMessage
    {
        std::string json_payload;
        std::vector<int> fds;
    };

    static constexpr size_t MAX_IPC_FDS = 4;
    static constexpr size_t MAX_CMSG_BUF_SIZE = CMSG_SPACE(sizeof(int)* MAX_IPC_FDS);

    class SendMessageAwaitable : public IoAwaitable<size_t>
    {
    public:
        explicit SendMessageAwaitable(IoUringContext& ring, int fd, IpcMessage message);
        void await_suspend(std::coroutine_handle<> h) noexcept;

    protected:
        size_t convert_result(int res, uint32_t flag) override;

    private:
        IoUringContext& m_ring;
        int m_fd;
        IpcMessage m_message;
        uint32_t m_header_len{};
        msghdr m_msghdr{};
        alignas(cmsghdr) char m_cmsg_buf[MAX_CMSG_BUF_SIZE]{};
        iovec m_iov[2]{};
    };

    static constexpr size_t MAX_RECV_BUF_SIZE = 2 * 1024; // 2KB

    class RecvMessageAwaitable : public IoAwaitable<IpcMessage>
    {
    public:
        explicit RecvMessageAwaitable(IoUringContext& ring, int fd);
        void await_suspend(std::coroutine_handle<> h);

    protected:
        IpcMessage convert_result(int res, uint32_t flag) override;

    private:
        IoUringContext& m_ring;
        int m_fd;
        uint32_t m_header_len{};
        char m_recv_buf[MAX_RECV_BUF_SIZE]{};
        alignas(cmsghdr) char m_cmsg_buf[MAX_CMSG_BUF_SIZE]{};
        iovec m_iov[2]{};
        msghdr m_msghdr{};
    };

    class IpcConnection
    {
    public:
        explicit IpcConnection(IoUringContext& ring, int fd);
        SendMessageAwaitable async_send(IpcMessage msg);
        RecvMessageAwaitable async_recv();

    private:
        IoUringContext& m_ring;
        int m_fd;
    };
}

#endif //HYIO_IPCCONNECTION_HPP
