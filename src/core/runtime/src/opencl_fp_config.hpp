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
 * Answer a floating-point configuration Feature from the OpenCL bitfields,
 * reading only the property the Feature is about.
 *
 * @param[in] feature one of the fp32_* or fp16_* configuration features.
 * @param[in] fp16_supported whether the device supports cl_khr_fp16.
 * @param[in] read_fp32_config callable returning CL_DEVICE_SINGLE_FP_CONFIG;
 * called only for fp32_* features.
 * @param[in] read_fp16_config callable returning CL_DEVICE_HALF_FP_CONFIG;
 * called only for fp16_* features when fp16_supported is true.
 * @returns true if the device reports the capability; false for any other
 * feature and for every fp16_* feature when fp16 is not supported. An error
 * from a reader propagates: a failed query is not an absent capability.
 */
template <class Fp32Reader, class Fp16Reader>
bool opencl_fp_config_feature(const Feature feature, const bool fp16_supported,
                              Fp32Reader &&read_fp32_config,
                              Fp16Reader &&read_fp16_config) {
  const auto fp32_has = [&](const cl_device_fp_config bit) {
    return (static_cast<cl_device_fp_config>(read_fp32_config()) & bit) != 0;
  };
  const auto fp16_has = [&](const cl_device_fp_config bit) {
    return fp16_supported &&
           (static_cast<cl_device_fp_config>(read_fp16_config()) & bit) != 0;
  };
  switch (feature) {
  case Feature::fp32_correctly_rounded_divide_sqrt:
    return fp32_has(CL_FP_CORRECTLY_ROUNDED_DIVIDE_SQRT);
  case Feature::fp32_denormals:
    return fp32_has(CL_FP_DENORM);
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
