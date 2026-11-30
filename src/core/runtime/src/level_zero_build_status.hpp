/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_RUNTIME_LEVEL_ZERO_BUILD_STATUS_HPP
#define CASSIAN_RUNTIME_LEVEL_ZERO_BUILD_STATUS_HPP

#include <ze_api.h>

#include <string>

#include <cassian/runtime/runtime.hpp>

namespace cassian::detail {

/**
 * Whether the status returned by zeModuleCreate says that the compiler
 * rejected the module. Other failures (device lost, out of memory, ...) say
 * nothing about the module.
 */
inline bool level_zero_build_rejected(const ze_result_t status) {
  return status == ZE_RESULT_ERROR_MODULE_BUILD_FAILURE;
}

/**
 * Throws the exception for a failed zeModuleCreate: CompilationException for a
 * rejected module, RuntimeException for any other status. The status is part
 * of the message.
 */
[[noreturn]] inline void
throw_level_zero_build_error(const ze_result_t status) {
  const std::string message = "Failed to create Level Zero module (status " +
                              std::to_string(static_cast<int>(status)) + ")";
  if (level_zero_build_rejected(status)) {
    throw CompilationException(message);
  }
  throw RuntimeException(message);
}

} // namespace cassian::detail

#endif
