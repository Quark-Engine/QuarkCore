#ifndef __QUARK_SHADER_DISK_CACHE__
#define __QUARK_SHADER_DISK_CACHE__

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace qci
{
    class CShaderDiskCache
    {
    public:
        static std::optional<std::vector<std::uint8_t>> Load(const std::string& key);
        static void Store(const std::string& key, const void* pData, std::size_t size);

    private:
        static std::filesystem::path PathFor(const std::string& key);
        static std::uint64_t Hash(const void* pData, std::size_t size, std::uint64_t seed);
    };
} // qci

#endif // __QUARK_SHADER_DISK_CACHE__
