/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_RUNTIME_OPENCL_BUILD_STATUS_HPP
#define CASSIAN_RUNTIME_OPENCL_BUILD_STATUS_HPP

#include <CL/cl.h>

#include <string>

#include <cassian/runtime/runtime.hpp>

namespace cassian::detail {

/**
 * Whether the status returned by clBuildProgram says that the compiler
 * rejected the program. Other failures (CL_COMPILER_NOT_AVAILABLE,
 * CL_OUT_OF_HOST_MEMORY, ...) say nothing about the program.
 */
inline bool opencl_build_rejected(const cl_int status) {
  return status == CL_BUILD_PROGRAM_FAILURE;
}

/**
 * Throws the exception for a failed clBuildProgram: CompilationException for a
 * rejected program, RuntimeException for any other status. The status is part
 * of the message.
 */
[[noreturn]] inline void throw_opencl_build_error(const cl_int status) {
  const std::string message =
      "Failed to build OpenCL program (status " + std::to_string(status) + ")";
  if (opencl_build_rejected(status)) {
    throw CompilationException(message);
  }
  throw RuntimeException(message);
}

} // namespace cassian::detail

#endif
