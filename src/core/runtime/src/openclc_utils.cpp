/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <string>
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
  // The format is "OpenCL C <major>.<minor> <vendor-specific information>".
  std::vector<std::string> versions;
  for (const char *version : {"1.0", "1.1", "1.2", "2.0"}) {
    versions.emplace_back(version);
    const std::string reported = std::string("OpenCL C ") + version;
    if (opencl_c_version == reported ||
        opencl_c_version.starts_with(reported + " ")) {
      return versions;
    }
  }
  throw RuntimeException("Unexpected pre-OpenCL 3.0 OpenCL C version: " +
                         opencl_c_version);
}

} // namespace cassian
