#pragma once

#include "LRFormat.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace LunaROSE
{
    namespace LRFS
    {
        struct FileEntry
        {
            std::string path;

            uint64_t dataOffset = 0;
            uint64_t storedSize = 0;
            uint64_t originalSize = 0;

            uint32_t crc32 = 0;

            CompressionType compression =
                CompressionType::None;

            uint8_t flags = 0;
        };

        class LRArchive
        {
        public:
            LRArchive();
            ~LRArchive();

            LRArchive(const LRArchive&) = delete;
            LRArchive& operator=(const LRArchive&) = delete;

            bool Open(
                const std::string& fileName);

            void Close();

            bool IsOpen() const;

            bool FileExists(
                const std::string& path) const;

            const FileEntry* FindFile(
                const std::string& path) const;

            bool ReadFile(
                const std::string& path,
                std::vector<uint8_t>& output);

            bool Read(
                const FileEntry& entry,
                uint64_t offset,
                void* buffer,
                size_t bytesToRead,
                size_t& bytesRead);

            const std::unordered_map<
                std::string,
                FileEntry>&
                GetFiles() const;

        private:
            static std::string NormalizePath(
                const std::string& path);

            bool ReadIndex();

        private:
            // One LRArchive owns one shared std::ifstream.
            //
            // The old engine can read from the same archive on both
            // the main thread and the texture worker thread.
            // seekg() + read() therefore must be protected as one
            // indivisible operation.
            std::ifstream m_stream;
            mutable std::mutex m_streamMutex;

            ArchiveHeader m_header{};

            std::unordered_map<
                std::string,
                FileEntry> m_files;

            std::string m_fileName;

            uint64_t m_archiveSize = 0;
        };

        enum class ProgressStage
        {
            Preparing,
            WritingFiles,
            WritingIndex,
            Finished
        };

        struct ProgressInfo
        {
            ProgressStage stage =
                ProgressStage::Preparing;

            size_t currentFileIndex = 0;
            size_t totalFiles = 0;

            std::string currentFile;

            uint64_t bytesWritten = 0;
            uint64_t totalBytes = 0;
        };

        using ProgressCallback =
            std::function<void(const ProgressInfo&)>;

        class LRArchiveWriter
        {
        public:
            bool AddFile(
                const std::string& sourceFile,
                const std::string& archivePath);

            bool AddDirectory(
                const std::string& sourceDirectory,
                const std::string& archiveRoot);

            bool Save(
                const std::string& archiveFile,
                const ProgressCallback& progressCallback =
                ProgressCallback());

            size_t GetFileCount() const
            {
                return m_files.size();
            }

            void Clear();

        private:
            struct PendingFile
            {
                std::string sourceFile;
                std::string archivePath;
            };

            static std::string NormalizeArchivePath(
                const std::string& path);

            static std::string MakePathKey(
                const std::string& path);

        private:
            std::vector<PendingFile> m_files;

            std::unordered_set<std::string>
                m_pathKeys;
        };
    }
}