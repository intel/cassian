/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_RUNTIME_OPENCL_FP_CONFIG_HPP
#define CASSIAN_RUNTIME_OPENCL_FP_CONFIG_HPP

#include <CL/cl.h>

#include <cassian/runtime/feature.hpp>

namespace cassian::detail {

/**
 * Answer a floating-point configuration Feature from the raw OpenCL bitfields.
 *
 * @param[in] feature one of the fp32_* or fp16_* configuration features.
 * @param[in] fp32_config value of CL_DEVICE_SINGLE_FP_CONFIG.
 * @param[in] fp16_supported whether the device supports cl_khr_fp16.
 * @param[in] fp16_config value of CL_DEVICE_HALF_FP_CONFIG; ignored when
 * fp16_supported is false.
 * @returns true if the device reports the capability; false for any other
 * feature and for every fp16_* feature when fp16 is not supported.
 */
inline bool opencl_fp_config_feature(const Feature feature,
                                     const cl_device_fp_config fp32_config,
                                     const bool fp16_supported,
                                     const cl_device_fp_config fp16_config) {
  const auto fp16_has = [&](const cl_device_fp_config bit) {
    return fp16_supported && (fp16_config & bit) != 0;
  };
  switch (feature) {
  case Feature::fp32_correctly_rounded_divide_sqrt:
    return (fp32_config & CL_FP_CORRECTLY_ROUNDED_DIVIDE_SQRT) != 0;
  case Feature::fp32_denormals:
    return (fp32_config & CL_FP_DENORM) != 0;
  case Feature::fp16_denormals:
    return fp16_has(CL_FP_DENORM);
  case Feature::fp16_round_to_nearest:
    return fp16_has(CL_FP_ROUND_TO_NEAREST);
  case Feature::fp16_round_to_zero:
    return fp16_has(CL_FP_ROUND_TO_ZERO);
  default:
    return false;
  }
}

} // namespace cassian::detail

#endif
