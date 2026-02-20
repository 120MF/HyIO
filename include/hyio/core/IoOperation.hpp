#ifndef HYIO_IOOPERATION_HPP
#define HYIO_IOOPERATION_HPP
#include <cstdint>

namespace hyio::core
{
    struct IoOperation
    {
        virtual void complete(int res, uint32_t flag) noexcept = 0;
        virtual ~IoOperation();
    };
}

#endif //HYIO_IOOPERATION_HPP
