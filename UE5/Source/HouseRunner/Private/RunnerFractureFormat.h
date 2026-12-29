#pragma once

#include <bit>
#include <cstdint>

// RFR1 is a little-endian, fixed-width bank. The editor writer, Chaos
// fracture reader and standalone contact reader must agree on every stride.
namespace RunnerFracture
{
constexpr uint32_t Version = 0x52465231;
constexpr int32_t PieceCount = 4838;
constexpr int32_t VertexBytes = 76;

struct FRecord
{
    int64_t Offset = 0;
    int32_t VertexCount = 0;
    int32_t IndexCount = 0;
    int32_t SectionCount = 0;
    uint32_t Asset = 0;
    uint32_t CRC = 0;
    uint32_t Reserved = 0;
};

struct FSection
{
    int32_t First, Count, Slot;
};

static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(FRecord) == 32 && sizeof(FSection) == 12 && sizeof(float) == 4);
}
