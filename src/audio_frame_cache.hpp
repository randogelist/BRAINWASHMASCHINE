#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

// UI-thread-owned pre-rendered frames. No worker, GUI, or D3D objects live
// here: the caller owns scheduling and accepts only fully completed revisions.
// Shared ownership keeps the displayed frame valid if this cache is cleared.
// After insertion, pixels, dimensions and state are immutable. UI-thread
// generation, revision and presentation timing fields may be refreshed.
template<class FrameType>
class AudioFrameCache {
    std::vector<std::shared_ptr<FrameType>> frames_;
    std::size_t populated_ = 0;
    int width_ = 0, height_ = 0;
    std::uint64_t budget_ = 0, actualBytes_ = 0;
    bool metadataOnly_ = false;
public:
    static constexpr std::size_t kDefaultFrames = 128;
    static constexpr std::uint64_t kDefaultBudget = 256ull * 1024ull * 1024ull;

    bool plan(int width, int height, std::size_t desired = kDefaultFrames,
              std::uint64_t maxBytes = kDefaultBudget) {
        clear();
        if (width <= 0 || height <= 0 || desired < 2) return false;
        const auto w = static_cast<std::uint64_t>(width);
        const auto h = static_cast<std::uint64_t>(height);
        if (h > std::numeric_limits<std::uint64_t>::max() / w / sizeof(std::uint32_t)) return false;
        const auto bytes = w * h * sizeof(std::uint32_t);
        const auto fit = maxBytes / bytes;
        if (fit < 2) return false;
        const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(
            fit, std::min<std::uint64_t>(desired, kDefaultFrames)));
        frames_.resize(count);
        width_ = width; height_ = height; budget_ = maxBytes;
        return true;
    }
    // GPU cache slots hold only state/timing metadata after an acknowledged
    // texture upload. Pixel ownership and budget remain with the presenter.
    bool planMetadata(int width, int height, std::size_t count) {
        clear();
        if (width <= 0 || height <= 0 || count < 2) return false;
        frames_.resize(count); width_ = width; height_ = height;
        metadataOnly_ = true;
        return true;
    }
    void clear() { frames_.clear(); populated_ = 0; width_ = height_ = 0; budget_ = actualBytes_ = 0; metadataOnly_ = false; }
    std::size_t size() const { return frames_.size(); }
    std::size_t populated() const { return populated_; }
    bool complete() const { return size() >= 2 && populated_ == size(); }
    std::uint64_t pixelBytes() const { return actualBytes_; }
    bool putMetadata(std::size_t index, std::shared_ptr<FrameType> frame,
                     std::uint64_t generation, std::uint64_t revision) {
        if (!metadataOnly_ || index >= size() || !frame || frame->generation != generation ||
            frame->stateRevision != revision || frame->w != width_ || frame->h != height_ ||
            frame->targetW != width_ || frame->targetH != height_ || frame->stride != 1 ||
            frame->pixels.size() != std::size_t(width_) * std::size_t(height_)) return false;
        if (!frames_[index]) ++populated_;
        frames_[index] = std::move(frame);
        return true;
    }
    bool put(std::size_t index, std::shared_ptr<FrameType> frame,
             std::uint64_t generation, std::uint64_t revision) {
        if (index >= size() || !frame || frame->generation != generation || frame->stateRevision != revision ||
            frame->w != width_ || frame->h != height_ || frame->targetW != width_ || frame->targetH != height_ ||
            frame->stride != 1 || frame->pixels.size() != std::size_t(width_) * std::size_t(height_)) return false;
        const auto capacity = static_cast<std::uint64_t>(frame->pixels.capacity());
        if (capacity > std::numeric_limits<std::uint64_t>::max() / sizeof(std::uint32_t)) return false;
        const auto bytes = capacity * sizeof(std::uint32_t);
        const auto old = frames_[index] ? static_cast<std::uint64_t>(frames_[index]->pixels.capacity()) * sizeof(std::uint32_t) : 0;
        if (bytes > budget_ || actualBytes_ - old > budget_ - bytes) return false;
        if (!frames_[index]) ++populated_;
        actualBytes_ = actualBytes_ - old + bytes;
        frames_[index] = std::move(frame);
        return true;
    }
    bool put(std::size_t index, std::unique_ptr<FrameType> frame,
             std::uint64_t generation, std::uint64_t revision) {
        return put(index, std::shared_ptr<FrameType>(std::move(frame)), generation, revision);
    }
    const FrameType* get(std::size_t index) const {
        return index < size() ? frames_[index].get() : nullptr;
    }
    std::shared_ptr<FrameType> getShared(std::size_t index) const {
        return index < size() ? frames_[index] : nullptr;
    }
    std::size_t index(double output) const {
        if (frames_.empty()) return 0;
        if (!std::isfinite(output)) output = 0;
        output = std::max(0.0, std::min(1.0, output));
        return static_cast<std::size_t>(std::floor(output * (size() - 1) + .5));
    }
};
