/*
 * Copyright (C) 2021-2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_RUNTIME_DEVICE_PROPERTIES_HPP
#define CASSIAN_RUNTIME_DEVICE_PROPERTIES_HPP

/**
 * Cassian namespace.
 */
namespace cassian {

/**
 * Device properties.
 */
enum class DeviceProperty {
  max_total_group_size,
  max_group_size_x,
  max_group_size_y,
  max_group_size_z,
  max_num_samplers,
  image,
  image2d,
  max_local_memory_size,
  device_id,
  device_revision,
  ip_version,
  simd_width,
  fp32_atomics_capabilities,
  fp64_atomics_capabilities,
  fp16_atomics_capabilities,
  // Raw OpenCL CL_DEVICE_SINGLE_FP_CONFIG, CL_DEVICE_DOUBLE_FP_CONFIG and
  // CL_DEVICE_HALF_FP_CONFIG (CL_FP_* bits; fp16_config is 0 without
  // cl_khr_fp16). OpenCL only: Level Zero throws RuntimeException, because its
  // ZE_DEVICE_FP_FLAG_* encoding differs (bits 6 and 7 are swapped). Use the
  // fp32_* / fp16_* Features for a query that works on both runtimes.
  fp32_config,
  fp64_config,
  dot_product_capabilities,
  non_uniform_work_group,
  max_compute_units,
  // See fp32_config.
  fp16_config
};

} // namespace cassian
#endif
