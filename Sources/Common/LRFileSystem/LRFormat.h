#pragma once

#include <cstdint>

namespace LunaROSE
{
    namespace LRFS
    {
        static constexpr char MAGIC[4] =
        {
            'L', 'R', 'F', 'S'
        };

        static constexpr uint32_t VERSION = 1;

        enum class CompressionType : uint8_t
        {
            None = 0,
            Zstd = 1
        };

#pragma pack(push, 1)

        struct ArchiveHeader
        {
            char magic[4];

            uint32_t version;

            uint64_t dataOffset;
            uint64_t indexOffset;
            uint64_t indexSize;

            uint32_t fileCount;
            uint32_t flags;

            uint8_t reserved[32];
        };

        struct FileEntryHeader
        {
            uint64_t dataOffset;

            uint64_t storedSize;
            uint64_t originalSize;

            uint32_t crc32;
            uint32_t pathLength;

            CompressionType compression;

            uint8_t flags;

            uint8_t reserved[6];
        };

#pragma pack(pop)
    }
}