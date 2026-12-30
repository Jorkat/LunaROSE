#include "LRArchive.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace LunaROSE
{
    namespace LRFS
    {
        // ============================================================
        // LRArchive
        // ============================================================

        LRArchive::LRArchive()
        {
        }

        LRArchive::~LRArchive()
        {
            Close();
        }

        bool LRArchive::Open(
            const std::string& fileName)
        {
            Close();

            m_stream.open(
                fileName,
                std::ios::binary);

            if (!m_stream.is_open())
                return false;

            // --------------------------------------------------------
            // Determine total archive size first.
            // --------------------------------------------------------

            m_stream.seekg(
                0,
                std::ios::end);

            const std::streampos archiveEnd =
                m_stream.tellg();

            if (archiveEnd < 0)
            {
                Close();
                return false;
            }

            m_archiveSize =
                static_cast<uint64_t>(
                    archiveEnd);

            if (m_archiveSize <
                sizeof(ArchiveHeader))
            {
                Close();
                return false;
            }

            m_stream.seekg(
                0,
                std::ios::beg);

            if (!m_stream)
            {
                Close();
                return false;
            }

            // --------------------------------------------------------
            // Read archive header.
            // --------------------------------------------------------

            m_stream.read(
                reinterpret_cast<char*>(
                    &m_header),
                sizeof(m_header));

            if (!m_stream)
            {
                Close();
                return false;
            }

            // --------------------------------------------------------
            // Validate magic.
            // --------------------------------------------------------

            if (std::memcmp(
                m_header.magic,
                MAGIC,
                sizeof(MAGIC)) != 0)
            {
                Close();
                return false;
            }

            // --------------------------------------------------------
            // Validate version.
            // --------------------------------------------------------

            if (m_header.version != VERSION)
            {
                Close();
                return false;
            }

            // --------------------------------------------------------
            // Validate main archive offsets.
            // --------------------------------------------------------

            if (m_header.dataOffset <
                sizeof(ArchiveHeader))
            {
                Close();
                return false;
            }

            if (m_header.dataOffset >
                m_archiveSize)
            {
                Close();
                return false;
            }

            if (m_header.indexOffset <
                m_header.dataOffset)
            {
                Close();
                return false;
            }

            if (m_header.indexOffset >
                m_archiveSize)
            {
                Close();
                return false;
            }

            // Overflow-safe:
            //
            // DO NOT:
            // indexOffset + indexSize > archiveSize
            //
            // because addition could overflow.

            if (m_header.indexSize >
                m_archiveSize -
                m_header.indexOffset)
            {
                Close();
                return false;
            }

            m_fileName = fileName;

            if (!ReadIndex())
            {
                Close();
                return false;
            }

            return true;
        }

        void LRArchive::Close()
        {
            m_files.clear();

            if (m_stream.is_open())
                m_stream.close();

            m_header = {};
            m_fileName.clear();
            m_archiveSize = 0;
        }

        bool LRArchive::IsOpen() const
        {
            return m_stream.is_open();
        }

        std::string LRArchive::NormalizePath(
            const std::string& path)
        {
            std::string result;
            result.reserve(path.size());

            bool previousWasSlash = false;

            for (size_t i = 0; i < path.size(); ++i)
            {
                char c = path[i];

                // Both slash types become Windows-style backslashes.
                if (c == '/' || c == '\\')
                {
                    // Collapse duplicate separators:
                    // \\  -> \
                    // //  -> \
                    // /\  -> \
                    if (previousWasSlash)
                    continue;

                    c = '\\';
                    previousWasSlash = true;
                }
                else
                {
                    previousWasSlash = false;

                    if (c >= 'A' && c <= 'Z')
                        c = static_cast<char>(
                            c - 'A' + 'a');
                }

                result.push_back(c);
            }

            // Remove leading separators.
            while (!result.empty() &&
                result.front() == '\\')
            {
                result.erase(result.begin());
            }

            return result;
        }

        bool LRArchive::ReadIndex()
        {
            m_files.clear();

            const uint64_t indexStart =
                m_header.indexOffset;

            const uint64_t indexEnd =
                m_header.indexOffset +
                m_header.indexSize;

            m_stream.clear();

            m_stream.seekg(
                static_cast<std::streamoff>(
                    indexStart),
                std::ios::beg);

            if (!m_stream)
                return false;

            for (uint32_t i = 0;
                i < m_header.fileCount;
                ++i)
            {
                // ----------------------------------------------------
                // Make sure a complete FileEntryHeader still fits
                // inside the index.
                // ----------------------------------------------------

                const std::streampos currentPos =
                    m_stream.tellg();

                if (currentPos < 0)
                    return false;

                const uint64_t currentOffset =
                    static_cast<uint64_t>(
                        currentPos);

                if (currentOffset > indexEnd)
                    return false;

                if (sizeof(FileEntryHeader) >
                    indexEnd - currentOffset)
                {
                    return false;
                }

                FileEntryHeader diskEntry{};

                m_stream.read(
                    reinterpret_cast<char*>(
                        &diskEntry),
                    sizeof(diskEntry));

                if (!m_stream)
                    return false;

                // ----------------------------------------------------
                // Validate path.
                // ----------------------------------------------------

                if (diskEntry.pathLength == 0 ||
                    diskEntry.pathLength > 32768)
                {
                    return false;
                }

                const std::streampos pathPos =
                    m_stream.tellg();

                if (pathPos < 0)
                    return false;

                const uint64_t pathOffset =
                    static_cast<uint64_t>(
                        pathPos);

                if (pathOffset > indexEnd)
                    return false;

                if (diskEntry.pathLength >
                    indexEnd - pathOffset)
                {
                    return false;
                }

                // ----------------------------------------------------
                // LRFS V1 only supports uncompressed files.
                // ----------------------------------------------------

                if (diskEntry.compression !=
                    CompressionType::None)
                {
                    return false;
                }

                // ----------------------------------------------------
                // Validate file-data bounds.
                // ----------------------------------------------------

                if (diskEntry.dataOffset <
                    m_header.dataOffset)
                {
                    return false;
                }

                if (diskEntry.dataOffset >
                    m_header.indexOffset)
                {
                    return false;
                }

                // File data may never run into the index.
                // Overflow-safe validation.

                if (diskEntry.storedSize >
                    m_header.indexOffset -
                    diskEntry.dataOffset)
                {
                    return false;
                }

                // In V1 no compression exists, therefore stored and
                // original size MUST be identical.

                if (diskEntry.originalSize !=
                    diskEntry.storedSize)
                {
                    return false;
                }

                // ----------------------------------------------------
                // Read path.
                // ----------------------------------------------------

                std::string path;
                path.resize(
                    diskEntry.pathLength);

                m_stream.read(
                    path.data(),
                    static_cast<std::streamsize>(
                        diskEntry.pathLength));

                if (!m_stream)
                    return false;

                FileEntry entry;

                entry.path =
                    path;

                entry.dataOffset =
                    diskEntry.dataOffset;

                entry.storedSize =
                    diskEntry.storedSize;

                entry.originalSize =
                    diskEntry.originalSize;

                entry.crc32 =
                    diskEntry.crc32;

                entry.compression =
                    diskEntry.compression;

                entry.flags =
                    diskEntry.flags;

                const std::string key =
                    NormalizePath(path);

                if (key.empty())
                    return false;

                // Duplicate paths are not allowed.
                if (m_files.find(key)
                    != m_files.end())
                {
                    return false;
                }

                m_files.emplace(
                    key,
                    std::move(entry));
            }

            return true;
        }

        const FileEntry* LRArchive::FindFile(
            const std::string& path) const
        {
            const std::string key =
                NormalizePath(path);

            const auto it =
                m_files.find(key);

            if (it == m_files.end())
                return nullptr;

            return &it->second;
        }

        bool LRArchive::FileExists(
            const std::string& path) const
        {
            return FindFile(path) != nullptr;
        }

        bool LRArchive::Read(
            const FileEntry& entry,
            uint64_t offset,
            void* buffer,
            size_t bytesToRead,
            size_t& bytesRead)
        {
            bytesRead = 0;

            if (buffer == nullptr)
                return false;

            if (entry.compression !=
                CompressionType::None)
            {
                return false;
            }

            if (offset >= entry.originalSize)
                return true;

            const uint64_t remaining =
                entry.originalSize -
                offset;

            const uint64_t wanted =
                std::min<uint64_t>(
                    remaining,
                    static_cast<uint64_t>(
                        bytesToRead));

            // Additional runtime protection.
            if (offset >
                entry.storedSize)
            {
                return false;
            }

            if (wanted >
                entry.storedSize -
                offset)
            {
                return false;
            }

            const uint64_t absoluteOffset =
                entry.dataOffset +
                offset;

            // Must remain before the index.
            if (absoluteOffset >
                m_header.indexOffset)
            {
                return false;
            }

            if (wanted >
                m_header.indexOffset -
                absoluteOffset)
            {
                return false;
            }

            // --------------------------------------------------------
            // THREAD SAFETY
            // --------------------------------------------------------
            //
            // LRArchive owns ONE std::ifstream. The ROSE engine can
            // read resources from the main thread and the texture
            // worker thread at the same time.
            //
            // seekg() and read() MUST remain under the same lock.
            // Otherwise another thread could seek the shared stream
            // between these two calls and we would read bytes from
            // the wrong file.
            // --------------------------------------------------------

            std::lock_guard<std::mutex> lock(
                m_streamMutex);

            if (!m_stream.is_open())
                return false;

            m_stream.clear();

            m_stream.seekg(
                static_cast<std::streamoff>(
                    absoluteOffset),
                std::ios::beg);

            if (!m_stream)
                return false;

            m_stream.read(
                reinterpret_cast<char*>(
                    buffer),
                static_cast<std::streamsize>(
                    wanted));

            bytesRead =
                static_cast<size_t>(
                    m_stream.gcount());

            return bytesRead ==
                static_cast<size_t>(
                    wanted);
        }

        bool LRArchive::ReadFile(
            const std::string& path,
            std::vector<uint8_t>& output)
        {
            output.clear();

            const FileEntry* entry =
                FindFile(path);

            if (entry == nullptr)
                return false;

            if (entry->compression !=
                CompressionType::None)
            {
                return false;
            }

            if (entry->originalSize >
                static_cast<uint64_t>(
                    SIZE_MAX))
            {
                return false;
            }

            output.resize(
                static_cast<size_t>(
                    entry->originalSize));

            if (output.empty())
                return true;

            size_t bytesRead = 0;

            if (!Read(
                *entry,
                0,
                output.data(),
                output.size(),
                bytesRead))
            {
                output.clear();
                return false;
            }

            return bytesRead ==
                output.size();
        }

        const std::unordered_map<
            std::string,
            FileEntry>&
            LRArchive::GetFiles() const
        {
            return m_files;
        }

        // ============================================================
        // LRArchiveWriter
        // ============================================================

        std::string LRArchiveWriter::NormalizeArchivePath(
            const std::string& path)
        {
            std::string result;
            result.reserve(path.size());

            bool previousWasSlash = false;

            for (size_t i = 0; i < path.size(); ++i)
            {
                char c = path[i];

                if (c == '/' || c == '\\')
                {
                    if (previousWasSlash)
                        continue;

                    c = '\\';
                    previousWasSlash = true;
                }
                else
                {
                    previousWasSlash = false;
                }

                result.push_back(c);
            }

            while (!result.empty() &&
                result.front() == '\\')
            {
                result.erase(result.begin());
            }

            return result;
        }

        std::string LRArchiveWriter::MakePathKey(
            const std::string& path)
        {
            std::string result =
                NormalizeArchivePath(path);

            std::transform(
                result.begin(),
                result.end(),
                result.begin(),
                [](unsigned char c)
                {
                    return static_cast<char>(
                        std::tolower(c));
                });

            return result;
        }

        bool LRArchiveWriter::AddFile(
            const std::string& sourceFile,
            const std::string& archivePath)
        {
            const fs::path source(
                sourceFile);

            if (!fs::exists(source))
                return false;

            if (!fs::is_regular_file(source))
                return false;

            PendingFile pending;

            pending.sourceFile =
                source.string();

            pending.archivePath =
                NormalizeArchivePath(
                    archivePath);

            if (pending.archivePath.empty())
                return false;

            if (pending.archivePath.size() >
                32768)
            {
                return false;
            }

            const std::string pathKey =
                MakePathKey(
                    pending.archivePath);

            if (pathKey.empty())
                return false;

            // --------------------------------------------------------
            // Do not allow duplicate archive paths.
            //
            // Example:
            //
            // 3DDATA\STB\LIST_CAP.STB
            // 3ddata/stb/list_cap.stb
            //
            // These are treated as the same file.
            // --------------------------------------------------------

            if (m_pathKeys.find(pathKey)
                != m_pathKeys.end())
            {
                return false;
            }

            m_pathKeys.insert(
                pathKey);

            m_files.push_back(
                std::move(pending));

            return true;
        }

        bool LRArchiveWriter::AddDirectory(
            const std::string& sourceDirectory,
            const std::string& archiveRoot)
        {
            const fs::path root(
                sourceDirectory);

            if (!fs::exists(root))
                return false;

            if (!fs::is_directory(root))
                return false;

            try
            {
                for (const auto& entry :
                    fs::recursive_directory_iterator(
                        root))
                {
                    if (!entry.is_regular_file())
                        continue;

                    const fs::path relative =
                        fs::relative(
                            entry.path(),
                            root);

                    fs::path targetPath;

                    if (!archiveRoot.empty())
                    {
                        targetPath =
                            fs::path(
                                archiveRoot) /
                            relative;
                    }
                    else
                    {
                        targetPath =
                            relative;
                    }

                    if (!AddFile(
                        entry.path().string(),
                        targetPath.string()))
                    {
                        return false;
                    }
                }
            }
            catch (const fs::filesystem_error&)
            {
                return false;
            }

            return true;
        }

        void LRArchiveWriter::Clear()
        {
            m_files.clear();
            m_pathKeys.clear();
        }

        bool LRArchiveWriter::Save(
            const std::string& archiveFile,
            const ProgressCallback& progressCallback)
        {
            if (archiveFile.empty())
                return false;

            if (m_files.size() >
                static_cast<size_t>(
                    UINT32_MAX))
            {
                return false;
            }

            // --------------------------------------------------------
            // Calculate the total number of source bytes first.
            // This lets the console show a real byte-based percentage,
            // not just "file 20 of 5000".
            // --------------------------------------------------------

            uint64_t totalBytes = 0;

            try
            {
                for (const PendingFile& pending : m_files)
                {
                    const uint64_t fileSize =
                        static_cast<uint64_t>(
                            fs::file_size(
                                fs::path(
                                    pending.sourceFile)));

                    if (UINT64_MAX - totalBytes < fileSize)
                        return false;

                    totalBytes += fileSize;
                }
            }
            catch (const fs::filesystem_error&)
            {
                return false;
            }

            auto ReportProgress =
                [&](ProgressStage stage,
                    size_t currentFileIndex,
                    const std::string& currentFile,
                    uint64_t bytesWritten)
                {
                    if (!progressCallback)
                        return;

                    ProgressInfo info;
                    info.stage = stage;
                    info.currentFileIndex = currentFileIndex;
                    info.totalFiles = m_files.size();
                    info.currentFile = currentFile;
                    info.bytesWritten = bytesWritten;
                    info.totalBytes = totalBytes;

                    progressCallback(info);
                };

            ReportProgress(
                ProgressStage::Preparing,
                0,
                std::string(),
                0);

            std::ofstream output(
                archiveFile,
                std::ios::binary |
                std::ios::trunc);

            if (!output.is_open())
                return false;

            ArchiveHeader header{};

            std::memcpy(
                header.magic,
                MAGIC,
                sizeof(MAGIC));

            header.version =
                VERSION;

            // --------------------------------------------------------
            // First write a temporary empty header.
            // --------------------------------------------------------

            output.write(
                reinterpret_cast<const char*>(
                    &header),
                sizeof(header));

            if (!output)
                return false;

            const std::streampos dataStart =
                output.tellp();

            if (dataStart < 0)
                return false;

            header.dataOffset =
                static_cast<uint64_t>(
                    dataStart);

            struct WrittenFile
            {
                std::string archivePath;

                uint64_t dataOffset = 0;
                uint64_t storedSize = 0;
                uint64_t originalSize = 0;

                uint32_t crc32 = 0;

                CompressionType compression =
                    CompressionType::None;

                uint8_t flags = 0;
            };

            std::vector<WrittenFile>
                writtenFiles;

            writtenFiles.reserve(
                m_files.size());

            // --------------------------------------------------------
            // Write all file data.
            // --------------------------------------------------------

            constexpr size_t BUFFER_SIZE =
                1024 * 1024;

            std::vector<char> buffer(
                BUFFER_SIZE);

            uint64_t bytesWritten = 0;
            size_t fileIndex = 0;

            for (const PendingFile& pending :
                m_files)
            {
                ++fileIndex;

                ReportProgress(
                    ProgressStage::WritingFiles,
                    fileIndex,
                    pending.archivePath,
                    bytesWritten);

                std::ifstream input(
                    pending.sourceFile,
                    std::ios::binary);

                if (!input.is_open())
                    return false;

                input.seekg(
                    0,
                    std::ios::end);

                const std::streampos endPosition =
                    input.tellg();

                if (endPosition < 0)
                    return false;

                const uint64_t fileSize =
                    static_cast<uint64_t>(
                        endPosition);

                input.seekg(
                    0,
                    std::ios::beg);

                if (!input)
                    return false;

                const std::streampos outputPosition =
                    output.tellp();

                if (outputPosition < 0)
                    return false;

                WrittenFile written;

                written.archivePath =
                    NormalizeArchivePath(
                        pending.archivePath);

                if (written.archivePath.empty())
                    return false;

                if (written.archivePath.size() >
                    32768)
                {
                    return false;
                }

                if (written.archivePath.size() >
                    static_cast<size_t>(
                        UINT32_MAX))
                {
                    return false;
                }

                written.dataOffset =
                    static_cast<uint64_t>(
                        outputPosition);

                written.originalSize =
                    fileSize;

                written.storedSize =
                    fileSize;

                written.compression =
                    CompressionType::None;

                uint64_t remaining =
                    fileSize;

                while (remaining > 0)
                {
                    const size_t amount =
                        static_cast<size_t>(
                            std::min<uint64_t>(
                                remaining,
                                BUFFER_SIZE));

                    input.read(
                        buffer.data(),
                        static_cast<std::streamsize>(
                            amount));

                    if (input.gcount() !=
                        static_cast<std::streamsize>(
                            amount))
                    {
                        return false;
                    }

                    output.write(
                        buffer.data(),
                        static_cast<std::streamsize>(
                            amount));

                    if (!output)
                        return false;

                    remaining -=
                        static_cast<uint64_t>(
                            amount);

                    bytesWritten +=
                        static_cast<uint64_t>(
                            amount);

                    ReportProgress(
                        ProgressStage::WritingFiles,
                        fileIndex,
                        pending.archivePath,
                        bytesWritten);
                }

                writtenFiles.push_back(
                    std::move(written));
            }

            // --------------------------------------------------------
            // File data is finished. The index starts here.
            // --------------------------------------------------------

            ReportProgress(
                ProgressStage::WritingIndex,
                m_files.size(),
                std::string(),
                bytesWritten);

            const std::streampos indexPosition =
                output.tellp();

            if (indexPosition < 0)
                return false;

            header.indexOffset =
                static_cast<uint64_t>(
                    indexPosition);

            // --------------------------------------------------------
            // Write index entries.
            // --------------------------------------------------------

            for (const WrittenFile& file :
                writtenFiles)
            {
                if (file.archivePath.empty())
                    return false;

                if (file.archivePath.size() >
                    32768)
                {
                    return false;
                }

                if (file.archivePath.size() >
                    static_cast<size_t>(
                        UINT32_MAX))
                {
                    return false;
                }

                FileEntryHeader entry{};

                entry.dataOffset =
                    file.dataOffset;

                entry.storedSize =
                    file.storedSize;

                entry.originalSize =
                    file.originalSize;

                entry.crc32 =
                    file.crc32;

                entry.pathLength =
                    static_cast<uint32_t>(
                        file.archivePath.size());

                entry.compression =
                    file.compression;

                entry.flags =
                    file.flags;

                output.write(
                    reinterpret_cast<const char*>(
                        &entry),
                    sizeof(entry));

                if (!output)
                    return false;

                output.write(
                    file.archivePath.data(),
                    static_cast<std::streamsize>(
                        file.archivePath.size()));

                if (!output)
                    return false;
            }

            const std::streampos finalPosition =
                output.tellp();

            if (finalPosition < 0)
                return false;

            const uint64_t endOffset =
                static_cast<uint64_t>(
                    finalPosition);

            header.indexSize =
                endOffset -
                header.indexOffset;

            header.fileCount =
                static_cast<uint32_t>(
                    writtenFiles.size());

            // --------------------------------------------------------
            // Go back and replace temporary header with final header.
            // --------------------------------------------------------

            output.seekp(
                0,
                std::ios::beg);

            if (!output)
                return false;

            output.write(
                reinterpret_cast<const char*>(
                    &header),
                sizeof(header));

            if (!output)
                return false;

            output.flush();

            if (!output.good())
                return false;

            output.close();

            ReportProgress(
                ProgressStage::Finished,
                m_files.size(),
                std::string(),
                bytesWritten);

            return true;
        }

    }
}