#pragma once

#include <systematic/posix/ioctl.hpp>

#include <linux/dma-buf.h>

#include <cerrno>
#include <cstdint>
#include <system_error>
#include <thread>


// "linux" is #defined as 1 by GCC on Linux, so we use "linux_" as the namespace name.
namespace systematic :: linux_ :: dma_buf
{
    /// @brief Wrapper for `DMA_BUF_IOCTL_SYNC`.
    ///
    /// See https://docs.kernel.org/driver-api/dma-buf.html
    ///
    /// @throws std::system_error if the ioctl fails.
    ///
    inline void sync(int fd, std::uint64_t flags)
    {
        ::dma_buf_sync arg { .flags = flags };
        posix::ioctl(fd, DMA_BUF_IOCTL_SYNC, arg);
    }


    /// @brief How SyncGuard treats an fd that is not a DMA-BUF.
    ///
    enum class SyncPolicy
    {
        Strict,     ///< Any ioctl failure throws.
        BestEffort, ///< A non-DMA-BUF fd (`ENOTTY`) is a no-op; other failures throw.
    };


    /// @brief RAII guard bracketing CPU access to a DMA-BUF.
    ///
    /// Calls sync() with `DMA_BUF_SYNC_START | flags` on construction; on
    /// destruction issues `DMA_BUF_IOCTL_SYNC` with `DMA_BUF_SYNC_END | flags`
    /// directly via `::ioctl()`, ignoring any error.
    ///
    class SyncGuard
    {
    public:
        /// @param fd DMA-BUF file descriptor. Must remain valid for the lifetime of this object.
        ///
        /// @param flags Access mode (`DMA_BUF_SYNC_READ`, `DMA_BUF_SYNC_WRITE`, or
        ///   `DMA_BUF_SYNC_RW`). Do not pass `DMA_BUF_SYNC_START` / `DMA_BUF_SYNC_END`.
        ///
        /// @param policy Whether a non-DMA-BUF fd is an error (`Strict`) or a no-op
        ///   (`BestEffort`). Use `BestEffort` when the fd may reference plain,
        ///   already-CPU-coherent memory (e.g. a memfd) that needs no syncing.
        ///
        /// @throws std::system_error if `DMA_BUF_IOCTL_SYNC` fails, except `ENOTTY`
        ///   under `SyncPolicy::BestEffort`.
        ///
        explicit SyncGuard(int fd, std::uint64_t flags, SyncPolicy policy = SyncPolicy::Strict)
        :   fd_ {fd}
        ,   flags_ {flags}
        {
            ::dma_buf_sync arg { .flags = DMA_BUF_SYNC_START | flags_ };

            if (::ioctl(fd_, DMA_BUF_IOCTL_SYNC, &arg) != 0)
            {
                // A non-DMA-BUF fd (e.g. a plain memfd) rejects the ioctl with ENOTTY.
                // Such memory is already CPU-coherent, so BestEffort treats it as a no-op.
                if (policy == SyncPolicy::BestEffort && errno == ENOTTY)
                    active_ = false;
                else
                    throw std::system_error {errno, std::system_category(), "DMA_BUF_IOCTL_SYNC failed"};
            }
        }


        /// @brief Ends the CPU-access window.
        ///
        /// ioctl() errors are ignored (return value not checked). Does nothing when
        /// construction found the fd was not a DMA-BUF.
        ///
        ~SyncGuard()
        {
            if (active_)
            {
                ::dma_buf_sync arg { .flags = DMA_BUF_SYNC_END | flags_ };
                ::ioctl(fd_, DMA_BUF_IOCTL_SYNC, &arg);
            }
        }


        SyncGuard(SyncGuard const&) = delete;
        SyncGuard& operator=(SyncGuard const&) = delete;

    private:
        int const fd_;
        std::uint64_t const flags_;
        bool active_ = true;
    };
}
