#include "QuarkShaderDiskCache.hpp"

#include <fstream>
#include <functional>
#include <system_error>
#include <thread>

namespace qci
{
    namespace
    {
        constexpr std::uint32_t CACHE_MAGIC = 0x43534351u;
        constexpr std::uint32_t CACHE_VERSION = 1u;
        constexpr std::uint64_t NAME_SEED = 14695981039346656037ull;
        constexpr std::uint64_t CHECK_SEED = 1099511628211ull * 31ull;
        constexpr std::uint64_t FNV_PRIME = 1099511628211ull;
        constexpr std::uint64_t MAX_ENTRY_SIZE = 64ull * 1024ull * 1024ull;

        struct SCacheHeader
        {
            std::uint32_t m_Magic = CACHE_MAGIC;
            std::uint32_t m_Version = CACHE_VERSION;
            std::uint64_t m_KeyHash = 0;
            std::uint64_t m_DataHash = 0;
            std::uint64_t m_Size = 0;
        };
    } // anonymous

    std::optional<std::vector<std::uint8_t>> CShaderDiskCache::Load(const std::string& key)
    {
        const std::filesystem::path path = PathFor(key);
        if (path.empty())
        {
            return std::nullopt;
        }
        std::ifstream file(path, std::ios::binary);
        SCacheHeader header;
        if (!file || !file.read(reinterpret_cast<char*>(&header), sizeof(header)))
        {
            return std::nullopt;
        }
        if (header.m_Magic != CACHE_MAGIC || header.m_Version != CACHE_VERSION ||
            header.m_KeyHash != Hash(key.data(), key.size(), CHECK_SEED) || header.m_Size == 0 ||
            header.m_Size > MAX_ENTRY_SIZE)
        {
            return std::nullopt;
        }
        std::vector<std::uint8_t> vData(static_cast<std::size_t>(header.m_Size));
        if (!file.read(reinterpret_cast<char*>(vData.data()), static_cast<std::streamsize>(vData.size())) ||
            Hash(vData.data(), vData.size(), CHECK_SEED) != header.m_DataHash)
        {
            return std::nullopt;
        }
        return vData;
    }

    void CShaderDiskCache::Store(const std::string& key, const void* pData, std::size_t size)
    {
        const std::filesystem::path path = PathFor(key);
        if (path.empty() || !pData || size == 0 || size > MAX_ENTRY_SIZE)
        {
            return;
        }
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
        {
            return;
        }
        SCacheHeader header;
        header.m_KeyHash = Hash(key.data(), key.size(), CHECK_SEED);
        header.m_DataHash = Hash(pData, size, CHECK_SEED);
        header.m_Size = size;
        const std::size_t threadHash = std::hash<std::thread::id>{}(std::this_thread::get_id());
        std::filesystem::path temporaryPath = path;
        temporaryPath += "." + std::to_string(threadHash) + ".tmp";
        {
            std::ofstream file(temporaryPath, std::ios::binary | std::ios::trunc);
            if (!file || !file.write(reinterpret_cast<const char*>(&header), sizeof(header)) ||
                !file.write(static_cast<const char*>(pData), static_cast<std::streamsize>(size)))
            {
                file.close();
                std::filesystem::remove(temporaryPath, error);
                return;
            }
        }
        std::filesystem::rename(temporaryPath, path, error);
        if (error)
        {
            std::filesystem::remove(temporaryPath, error);
        }
    }

    std::filesystem::path CShaderDiskCache::PathFor(const std::string& key)
    {
        std::error_code error;
        const std::filesystem::path directory = std::filesystem::temp_directory_path(error);
        if (error || directory.empty())
        {
            return {};
        }
        return directory / "QuarkCore" / "shader-cache" /
            (std::to_string(Hash(key.data(), key.size(), NAME_SEED)) + ".bin");
    }

    std::uint64_t CShaderDiskCache::Hash(const void* pData, std::size_t size, std::uint64_t seed)
    {
        const auto* pBytes = static_cast<const std::uint8_t*>(pData);
        std::uint64_t hash = seed;
        for (std::size_t i = 0; i < size; ++i)
        {
            hash ^= pBytes[i];
            hash *= FNV_PRIME;
        }
        return hash;
    }
} // qci
