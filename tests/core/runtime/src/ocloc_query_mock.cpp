/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "ocloc_query_mock.hpp"

#if defined(_WIN32)
#define OCLOC_EXPORT extern "C" __declspec(dllexport)
#else
#define OCLOC_EXPORT extern "C"
#endif

namespace {
// Mirror ocloc_name_version from ocloc_api.h and CL_MAKE_VERSION from CL/cl.h,
// which ocloc uses to encode the version.
constexpr size_t ocloc_name_version_max_name_size = 64;
struct OclocNameVersion {
  uint32_t version;
  char name[ocloc_name_version_max_name_size];
};

constexpr uint32_t cl_version_minor_bits = 10;
constexpr uint32_t cl_version_patch_bits = 12;

constexpr uint32_t cl_make_version(uint32_t major, uint32_t minor,
                                   uint32_t patch) {
  return (major << (cl_version_minor_bits + cl_version_patch_bits)) |
         (minor << cl_version_patch_bits) | patch;
}

std::vector<uint8_t> data;
char query_name[] = "CL_DEVICE_OPENCL_C_ALL_VERSIONS";
char log_name[] = "stdout.log";
char log_data[] = "mock query diagnostic\n";
uint8_t *outputs[2];
uint64_t lengths[2];
char *names[2];
} // namespace

// Function names are fixed by the ocloc C API, which cassian loads by name.
// NOLINTBEGIN(readability-identifier-naming)
OCLOC_EXPORT int
oclocInvoke(unsigned int num_args, const char *args[], uint32_t num_sources,
            const uint8_t ** /*data_sources*/, const uint64_t * /*len_sources*/,
            const char ** /*name_sources*/, uint32_t num_input_headers,
            const uint8_t ** /*data_input_headers*/,
            const uint64_t * /*len_input_headers*/,
            const char ** /*name_input_headers*/, uint32_t *num_outputs,
            uint8_t ***data_outputs, uint64_t **len_outputs,
            char ***name_outputs) {
  *num_outputs = 0;
  if ((num_args != 3 && num_args != 5) || std::strcmp(args[0], "ocloc") != 0 ||
      std::strcmp(args[1], "query") != 0 ||
      std::strcmp(args[2], query_name) != 0 || num_sources != 0 ||
      num_input_headers != 0 ||
      (num_args == 5 && std::strcmp(args[3], "-device") != 0)) {
    return -1;
  }
  const auto device = static_cast<MockDevice>(
      num_args == 5 ? std::strtoul(args[4], nullptr, 10) : 0);
  data.clear();
  for (const uint32_t major : {1u, 2u, 3u}) {
    if (major == 2 && device != MockDevice::with_openclc_2_0) {
      continue;
    }
    const uint32_t minor = major == 1 ? 2 : 0;
    OclocNameVersion entry{};
    // Fill the name past its terminator so the decoder must stop there.
    std::memset(entry.name, 0xff, sizeof(entry.name));
    constexpr char name[] = "OpenCL C";
    std::memcpy(entry.name, name, sizeof(name));
    entry.version = cl_make_version(major, minor, 7);
    const auto *bytes = reinterpret_cast<const uint8_t *>(&entry);
    data.insert(data.end(), bytes, bytes + sizeof(entry));
  }
  if (device == MockDevice::empty_output) {
    data.clear();
  } else if (device == MockDevice::truncated_output) {
    data.resize(1);
  } else if (device == MockDevice::trailing_byte) {
    data.resize(sizeof(OclocNameVersion) + 1);
  } else if (device == MockDevice::invalid_name) {
    data[offsetof(OclocNameVersion, name)] = 'X';
  }

  outputs[0] = reinterpret_cast<uint8_t *>(log_data);
  lengths[0] = sizeof(log_data);
  names[0] = log_name;
  outputs[1] = data.data();
  lengths[1] = data.size();
  names[1] = query_name;
  if (device == MockDevice::no_outputs) {
    *num_outputs = 0;
  } else if (device == MockDevice::missing_output) {
    *num_outputs = 1;
  } else {
    *num_outputs = 2;
  }
  *data_outputs = outputs;
  *len_outputs = lengths;
  *name_outputs = names;
  return device == MockDevice::ocloc_error ? mock_ocloc_error_status : 0;
}

OCLOC_EXPORT int oclocFreeOutput(uint32_t *num_outputs, uint8_t ***data_outputs,
                                 uint64_t **len_outputs, char ***name_outputs) {
  data.clear();
  *num_outputs = 0;
  *data_outputs = nullptr;
  *len_outputs = nullptr;
  *name_outputs = nullptr;
  return 0;
}
// NOLINTEND(readability-identifier-naming)
