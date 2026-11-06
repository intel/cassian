/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <cassian/runtime/openclc_utils.hpp>
#include <cassian/runtime/runtime.hpp>

namespace cassian {

std::string to_string(const AtomicMemoryScope memory_scope) {
  switch (memory_scope) {
  case AtomicMemoryScope::work_item:
    return "memory_scope_work_item";
  case AtomicMemoryScope::work_group:
    return "memory_scope_work_group";
  case AtomicMemoryScope::device:
    return "memory_scope_device";
  case AtomicMemoryScope::all_svm_devices:
    return "memory_scope_all_svm_devices";
  default:
    return "unknown";
  }
}

std::string to_string(const AtomicMemoryOrder memory_order) {
  switch (memory_order) {
  case AtomicMemoryOrder::relaxed:
    return "memory_order_relaxed";
  case AtomicMemoryOrder::acquire:
    return "memory_order_acquire";
  case AtomicMemoryOrder::release:
    return "memory_order_release";
  case AtomicMemoryOrder::acq_rel:
    return "memory_order_acq_rel";
  case AtomicMemoryOrder::seq_cst:
    return "memory_order_seq_cst";
  default:
    return "unknown";
  }
}

std::vector<std::string>
get_pre_opencl_3_0_openclc_versions(const std::string &opencl_c_version) {
  const std::string prefix = "OpenCL C ";
  std::pair<int, int> max_version;
  char dot = 0;
  bool valid = opencl_c_version.starts_with(prefix);
  if (valid) {
    std::istringstream stream(opencl_c_version.substr(prefix.size()));
    valid = static_cast<bool>(stream >> max_version.first >> dot >>
                              max_version.second) &&
            dot == '.' && max_version.first < 3;
  }
  if (!valid) {
    throw RuntimeException("Unexpected pre-OpenCL 3.0 OpenCL C version: " +
                           opencl_c_version);
  }

  std::vector<std::string> versions;
  for (const auto &version :
       {std::pair{1, 0}, std::pair{1, 1}, std::pair{1, 2}, std::pair{2, 0}}) {
    if (version <= max_version) {
      versions.push_back(std::to_string(version.first) + "." +
                         std::to_string(version.second));
    }
  }
  return versions;
}

} // namespace cassian
