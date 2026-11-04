/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_TESTS_RUNTIME_OCLOC_QUERY_MOCK_HPP
#define CASSIAN_TESTS_RUNTIME_OCLOC_QUERY_MOCK_HPP

#include <cstdint>

/**
 * Scenarios of the mock ocloc for CL_DEVICE_OPENCL_C_ALL_VERSIONS queries,
 * selected by the IP version passed to it with -device.
 */
enum class MockDevice : uint32_t {
  no_filter = 0,        // No -device; reports OpenCL C 1.2 and 3.0.
  with_openclc_2_0 = 1, // Reports OpenCL C 1.2, 2.0 and 3.0.
  ocloc_error = 2,      // ocloc fails with mock_ocloc_error_status.
  missing_output = 3,   // Only stdout.log, no query output.
  empty_output = 4,     // Empty query output, as real ocloc for unknown IPs.
  truncated_output = 5, // Query output shorter than one entry.
  trailing_byte = 6,    // One entry followed by an extra byte.
  invalid_name = 7,     // First entry's name is not "OpenCL C".
  no_outputs = 8,       // No outputs at all, not even stdout.log.
};

constexpr int mock_ocloc_error_status = -7;

constexpr uint32_t to_ip_version(MockDevice device) {
  return static_cast<uint32_t>(device);
}

#endif
