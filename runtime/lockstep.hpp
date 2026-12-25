/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#pragma once

// Frame-by-frame comparison of the original with a hybrid EFPATCH1 image.
//
// The original runs alone until the sync function (one call per frame) is
// entered for the wanted time. There the process forks: the parent goes on as
// the original, the child writes the patch into its memory. From then on
// timer ticks and scripted input arrive only when the sync function is
// entered, so both sides see them at the same place of the game however many
// instructions they need for a frame. At every entry the child hands its RAM
// to the parent, which lists the bytes that differ.

#include "efpatch.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <csignal>
#include <poll.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace ef2000 {

struct LockstepOptions {
    std::vector<PatchWrite> writes;
    uint32_t sync{};            // entry of the function called once per frame
    uint32_t skip{};            // entries that the original passes alone
    uint64_t after_tick{};
    uint32_t frames{100};
    uint32_t ticks{4};          // timer interrupts per frame
    uint32_t max_blocks{20000000}; // blocks without an entry before a spare tick;
                                   // a busy frame alone takes over two million
    bool resync{};              // copy the original's RAM to the hybrid after a frame
    std::string report;
};

#ifndef _WIN32
class Lockstep {
public:
    struct Shared {
        uint32_t sp[2];
        uint32_t spare_ticks[2];
    };

    explicit Lockstep(LockstepOptions options, uint32_t image_size, uint32_t ram_size)
        : options_(std::move(options)), ram_size_(ram_size), report_(options_.report) {
        if (!report_) throw std::runtime_error("cannot write lockstep report: " + options_.report);
        report_ << "frame\taddress\tsize\tcontext\toriginal\thybrid\n";
        const size_t total = sizeof(Shared) + 2 * size_t(ram_size);
        void* memory = mmap(nullptr, total, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        if (memory == MAP_FAILED) throw std::runtime_error("map lockstep memory");
        shared_ = static_cast<Shared*>(memory);
        ram_[0] = static_cast<uint8_t*>(memory) + sizeof(Shared);
        ram_[1] = ram_[0] + ram_size;
        // Code of the original that the patch replaces, and the patch's arena.
        for (const auto& write : options_.writes)
            ignored_.emplace_back(write.offset, write.offset + uint32_t(write.bytes.size()));
        std::sort(ignored_.begin(), ignored_.end());
        (void)image_size;
        if (pipe(up_) || pipe(down_)) throw std::runtime_error("create lockstep pipes");
    }

    const LockstepOptions& options() const { return options_; }
    bool hybrid() const { return hybrid_; }
    uint8_t* own_ram() { return ram_[hybrid_]; }
    const uint8_t* original_ram() const { return ram_[0]; }

    // Returns true in the process of the hybrid.
    bool fork_hybrid() {
        std::fflush(nullptr);
        child_ = fork();
        if (child_ < 0) throw std::runtime_error("fork lockstep process");
        hybrid_ = child_ == 0;
        ::close(hybrid_ ? up_[0] : up_[1]);
        ::close(hybrid_ ? down_[1] : down_[0]);
        return hybrid_;
    }

    // Meet at the sync function. SP is the stack pointer there; the bytes
    // below it are dead. Returns the ranges the hybrid has to copy.
    std::vector<std::pair<uint32_t, uint32_t>> meet(uint32_t frame, uint32_t sp, uint32_t spare) {
        shared_->sp[hybrid_] = sp;
        shared_->spare_ticks[hybrid_] = spare;
        std::vector<std::pair<uint32_t, uint32_t>> copy;
        if (hybrid_) {
            send(up_[1], 1);
            uint32_t count = receive(down_[0], -1);
            for (; count; --count) {
                const uint32_t begin = receive(down_[0], -1);
                copy.emplace_back(begin, receive(down_[0], -1));
            }
            return copy;
        }
        receive(up_[0], 120000);
        if (shared_->sp[1] != sp) throw std::runtime_error("lockstep: the stack pointers differ in frame " +
                                                           std::to_string(frame));
        const auto ranges = compare(sp);
        for (const auto& [begin, end] : ranges) write_range(frame, begin, end);
        if (!ranges.empty()) ++frames_different_;
        spare_ticks_ += shared_->spare_ticks[0] != shared_->spare_ticks[1];
        ++frames_;
        if (spare_ticks_ == 1 && shared_->spare_ticks[0] != shared_->spare_ticks[1])
            report_ << "# spare ticks differ from frame " << frame << '\n';
        send(down_[1], options_.resync ? uint32_t(ranges.size()) : 0);
        if (options_.resync)
            for (const auto& [begin, end] : ranges) {
                send(down_[1], begin);
                send(down_[1], end);
            }
        return ranges;
    }

    std::string summary() const {
        return "lockstep: frames=" + std::to_string(frames_) + " with_differences=" +
               std::to_string(frames_different_) + " unequal_spare_ticks=" +
               std::to_string(spare_ticks_);
    }

    void finish() {
        report_.flush();
        if (!hybrid_ && child_ > 0) {
            ::close(down_[1]);
            kill(child_, SIGTERM);
            waitpid(child_, nullptr, 0);
            child_ = -1;
        }
    }

private:
    static constexpr uint32_t GUEST_RAM = 0x4000000, DOS_RAM = 0x5000000;
    std::vector<std::pair<uint32_t, uint32_t>> compare(uint32_t sp) const {
        constexpr uint32_t dead_stack = 0x10000;
        constexpr uint32_t step = 4096;
        std::vector<std::pair<uint32_t, uint32_t>> found;
        size_t skip = 0;
        for (uint32_t page = 0; page < ram_size_; page += step) {
            const uint32_t length = std::min(step, ram_size_ - page);
            if (!std::memcmp(ram_[0] + page, ram_[1] + page, length)) continue;
            for (uint32_t at = page; at < page + length; ++at) {
                if (ram_[0][at] == ram_[1][at] || (at < sp && at >= sp - dead_stack)) continue;
                while (skip < ignored_.size() && ignored_[skip].second <= at) ++skip;
                if (skip < ignored_.size() && ignored_[skip].first <= at) continue;
                if (!found.empty() && at - found.back().second < 4) found.back().second = at + 1;
                else found.emplace_back(at, at + 1);
            }
        }
        return found;
    }
    void write_range(uint32_t frame, uint32_t begin, uint32_t end) {
        // Seven bytes more on both sides show a whole double.
        constexpr uint32_t longest = 256;
        const uint32_t from = begin < 7 ? 0 : begin - 7;
        const uint32_t to = std::min(std::min(from + longest, end + 7), ram_size_);
        const auto address = [](uint32_t at) { return at < GUEST_RAM ? at : at - GUEST_RAM + DOS_RAM; };
        report_ << std::dec << frame << "\t0x" << std::hex << std::setfill('0') << std::setw(8)
                << address(begin) << '\t' << std::dec << end - begin << "\t0x" << std::hex
                << std::setw(8) << address(from);
        for (int side = 0; side < 2; ++side) {
            report_ << '\t' << std::hex;
            for (uint32_t at = from; at < to; ++at) report_ << std::setw(2) << unsigned(ram_[side][at]);
        }
        report_ << std::dec << '\n';
    }
    static void send(int fd, uint32_t value) {
        if (::write(fd, &value, sizeof(value)) != ssize_t(sizeof(value)))
            throw std::runtime_error("lockstep: the other side is gone");
    }
    static uint32_t receive(int fd, int timeout) {
        pollfd entry{fd, POLLIN, 0};
        int ready;
        do ready = poll(&entry, 1, timeout);
        while (ready < 0 && errno == EINTR);
        uint32_t value{};
        if (ready <= 0) throw std::runtime_error("lockstep: the hybrid did not reach the next frame");
        if (::read(fd, &value, sizeof(value)) != ssize_t(sizeof(value)))
            throw std::runtime_error("lockstep: the other side has ended");
        return value;
    }

    LockstepOptions options_;
    uint32_t ram_size_;
    std::ofstream report_;
    Shared* shared_{};
    uint8_t* ram_[2]{};
    std::vector<std::pair<uint32_t, uint32_t>> ignored_;
    int up_[2]{-1, -1}, down_[2]{-1, -1};
    pid_t child_{-1};
    bool hybrid_{};
    uint32_t frames_{}, frames_different_{}, spare_ticks_{};
};
#endif

} // namespace ef2000
