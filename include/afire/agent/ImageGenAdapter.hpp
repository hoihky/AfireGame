#pragma once

#include "afire/core/Utf8String.hpp"

namespace Afire {

/**
 * Optional image-generation adapter behind the texture bake interface.
 * Default implementation is a no-op stub (procedural textures remain the v1 path).
 */
class IImageGenAdapter {
public:
    virtual ~IImageGenAdapter() = default;
    [[nodiscard]] virtual bool IsAvailable() const noexcept = 0;
    [[nodiscard]] virtual bool GenerateToFile(const Utf8String& prompt, const Utf8String& outPath) = 0;
};

class NullImageGenAdapter final : public IImageGenAdapter {
public:
    [[nodiscard]] bool IsAvailable() const noexcept override { return false; }
    [[nodiscard]] bool GenerateToFile(const Utf8String&, const Utf8String&) override { return false; }
};

}  // namespace Afire
