#pragma once
// Linux: the Direct3D 12 names gpu/ext.h's declarations mention (no such renderer here)
#include <cstdint>

#include "dxgiformat.h"

struct ID3D12Resource;
struct ID3D12Device;
struct ID3D12GraphicsCommandList;
enum D3D12_RESOURCE_STATES : unsigned { D3D12_RESOURCE_STATE_COMMON = 0, D3D12_RESOURCE_STATE_COPY_DEST = 0x400 };
struct D3D12_CPU_DESCRIPTOR_HANDLE { uintptr_t ptr; };
