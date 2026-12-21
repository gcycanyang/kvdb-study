//
// Created by gjy10 on 2026/12/21.
//
#include "kvdb/crc32.h"

namespace kvdb{
    namespace {

        struct  Crc32Table{
            uint32_t t[256];
            constexpr Crc32Table():t{}{
                for(uint32_t i=0;i<256;++i){
                    uint32_t c=i;
                    for(int k=0;k<8;++k){
                        c=(c&1)?(0xEDB88320u^(c>>1)):(c>>1);
                    }
                    t[i]=c;
                }
            }
        };
        constexpr Crc32Table kTable;
    }
    uint32_t Crc32(const void* data,size_t len){
        const unsigned char* p = static_cast<const unsigned char*>(data);
        uint32_t crc = 0xFFFFFFFFu;              // 初值全 1
        for (size_t i = 0; i < len; ++i) {
            crc = kTable.t[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
        }
        return crc ^ 0xFFFFFFFFu;

    }
}