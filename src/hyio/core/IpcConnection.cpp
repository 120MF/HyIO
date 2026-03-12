#include <cstring>
#include <hyio/core/IpcConnection.hpp>

namespace hyio::core
{
    SendMessageAwaitable::SendMessageAwaitable(IoUringContext& ring, int fd, IpcMessage message) : m_ring(ring),
        m_fd(fd), m_message(std::move(message))
    {
    }

    void SendMessageAwaitable::await_suspend(std::coroutine_handle<> h) noexcept
    {
        this->m_waiting_coro = h;

        m_header_len = m_message.json_payload.size();

        m_iov[0].iov_base = &m_header_len;
        m_iov[0].iov_len = sizeof(m_header_len);
        m_iov[1].iov_base = m_message.json_payload.data();
        m_iov[1].iov_len = m_header_len;

        m_msghdr.msg_iov = m_iov;
        m_msghdr.msg_iovlen = std::size(m_iov);

        if (!m_message.fds.empty())
        {
            m_msghdr.msg_control = m_cmsg_buf;
            m_msghdr.msg_controllen = MAX_CMSG_BUF_SIZE;

            cmsghdr* cmsg = CMSG_FIRSTHDR(&m_msghdr); // m_cmsg_buf being casted
            cmsg->cmsg_level = SOL_SOCKET;
            cmsg->cmsg_type = SCM_RIGHTS;
            cmsg->cmsg_len = CMSG_LEN(m_message.fds.size() * sizeof(int));
            memcpy(CMSG_DATA(cmsg), m_message.fds.data(), m_message.fds.size() * sizeof(int));
        }

        m_ring.submit_sendmsg(m_fd, &m_msghdr, this);
    }

    size_t SendMessageAwaitable::convert_result(int res, uint32_t flag)
    {
        if (res < 0) return 0;
        return static_cast<size_t>(res);
    }

    RecvMessageAwaitable::RecvMessageAwaitable(IoUringContext& ring, int fd) : m_ring(ring), m_fd(fd)
    {
    }

    void RecvMessageAwaitable::await_suspend(std::coroutine_handle<> h)
    {
        this->m_waiting_coro = h;
        m_iov[0].iov_base = &m_header_len;
        m_iov[0].iov_len = sizeof(m_header_len);
        m_iov[1].iov_base = m_recv_buf;
        m_iov[1].iov_len = MAX_RECV_BUF_SIZE;

        m_msghdr.msg_iov = m_iov;
        m_msghdr.msg_iovlen = std::size(m_iov);
        m_msghdr.msg_control = m_cmsg_buf;
        m_msghdr.msg_controllen = sizeof(m_cmsg_buf);

        m_ring.submit_recvmsg(m_fd, &m_msghdr, this);
    }

    IpcMessage RecvMessageAwaitable::convert_result(int res, uint32_t flag)
    {
        IpcMessage result;

        if (m_header_len > 0 && m_header_len <= sizeof(m_recv_buf))
        {
            result.json_payload = std::string(m_recv_buf, m_header_len);
        }

        for (auto* cmsg = CMSG_FIRSTHDR(&m_msghdr); cmsg != nullptr; cmsg = CMSG_NXTHDR(&m_msghdr, cmsg))
        {
            if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS)
            {
                const auto* fd_ptr = reinterpret_cast<int*>(CMSG_DATA(cmsg));
                const int count = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
                result.fds.reserve(count);
                for (int i = 0; i < count; ++i)
                {
                    result.fds.push_back(fd_ptr[i]);
                }
            }
            // TODO: SCM_CREDENTIALS
        }
        return result;
    }

    IpcConnection::IpcConnection(IoUringContext& ring, int fd) : m_ring(ring), m_fd(fd)
    {
    }

    SendMessageAwaitable IpcConnection::async_send(IpcMessage msg)
    {
        return SendMessageAwaitable(m_ring, m_fd, std::move(msg));
    }

    RecvMessageAwaitable IpcConnection::async_recv()
    {
        return RecvMessageAwaitable(m_ring, m_fd);
    }
}
