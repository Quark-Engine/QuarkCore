#ifndef __QUARK_MESH_HASH__
#define __QUARK_MESH_HASH__

#include <cstddef>
#include <cstdint>

namespace qci
{
    static constexpr uint64_t MESH_HASH_SEED = 14695981039346656037ull;

    inline uint64_t HashMeshBytes(uint64_t hash, const void* pData, size_t size)
    {
        const unsigned char* pBytes = static_cast<const unsigned char*>(pData);
        for (size_t index = 0; index < size; ++index)
        {
            hash ^= pBytes[index];
            hash *= 1099511628211ull;
        }
        return hash;
    }
} // qci

#endif // __QUARK_MESH_HASH__
