/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef CASSIAN_RUNTIME_LEVEL_ZERO_FP_CONFIG_HPP
#define CASSIAN_RUNTIME_LEVEL_ZERO_FP_CONFIG_HPP

#include <ze_api.h>

#include <cassian/runtime/feature.hpp>

namespace cassian::detail {

/**
 * Answer a floating-point configuration Feature from the Level Zero module
 * properties.
 *
 * @param[in] feature one of the fp32_* or fp16_* configuration features.
 * @param[in] properties result of zeDeviceGetModuleProperties. fp16flags is
 * read only when flags contains ZE_DEVICE_MODULE_FLAG_FP16.
 * @returns true if the device reports the capability; false for any other
 * feature and for every fp16_* feature when fp16 is not supported.
 */
inline bool
level_zero_fp_config_feature(const Feature feature,
                             const ze_device_module_properties_t &properties) {
  const bool fp16_supported =
      (properties.flags & ZE_DEVICE_MODULE_FLAG_FP16) != 0;
  const auto fp16_has = [&](const ze_device_fp_flags_t bit) {
    return fp16_supported && (properties.fp16flags & bit) != 0;
  };
  switch (feature) {
  case Feature::fp32_correctly_rounded_divide_sqrt:
    return (properties.fp32flags & ZE_DEVICE_FP_FLAG_ROUNDED_DIVIDE_SQRT) != 0;
  case Feature::fp32_denormals:
    return (properties.fp32flags & ZE_DEVICE_FP_FLAG_DENORM) != 0;
  case Feature::fp16_denormals:
    return fp16_has(ZE_DEVICE_FP_FLAG_DENORM);
  case Feature::fp16_round_to_nearest:
    return fp16_has(ZE_DEVICE_FP_FLAG_ROUND_TO_NEAREST);
  case Feature::fp16_round_to_zero:
    return fp16_has(ZE_DEVICE_FP_FLAG_ROUND_TO_ZERO);
  default:
    return false;
  }
}

} // namespace cassian::detail

#endif
