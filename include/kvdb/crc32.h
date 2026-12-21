//
// Created by gjy10 on 2026/12/21.
//
#pragma once
#include <cstddef>
#include <cstdint>

namespace kvdb{
    uint32_t Crc32(const void* data,size_t len);
}
