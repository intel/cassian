/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cassian/runtime/feature.hpp>
#include <cassian/runtime/runtime.hpp>
#include <catch2/catch.hpp>
#include <level_zero_build_status.hpp>
#include <level_zero_fp_config.hpp>
#include <ze_api.h>

namespace ca = cassian;

namespace {
constexpr ze_device_fp_flags_t all_fp_bits =
    ZE_DEVICE_FP_FLAG_DENORM | ZE_DEVICE_FP_FLAG_INF_NAN |
    ZE_DEVICE_FP_FLAG_ROUND_TO_NEAREST | ZE_DEVICE_FP_FLAG_ROUND_TO_ZERO |
    ZE_DEVICE_FP_FLAG_ROUND_TO_INF | ZE_DEVICE_FP_FLAG_FMA |
    ZE_DEVICE_FP_FLAG_ROUNDED_DIVIDE_SQRT | ZE_DEVICE_FP_FLAG_SOFT_FLOAT;

bool query(ca::Feature feature, ze_device_fp_flags_t fp32flags,
           bool fp16_supported, ze_device_fp_flags_t fp16flags) {
  ze_device_module_properties_t properties = {};
  properties.stype = ZE_STRUCTURE_TYPE_DEVICE_MODULE_PROPERTIES;
  properties.flags = fp16_supported ? ZE_DEVICE_MODULE_FLAG_FP16 : 0;
  properties.fp32flags = fp32flags;
  properties.fp16flags = fp16flags;
  return ca::detail::level_zero_fp_config_feature(feature, properties);
}
} // namespace

TEST_CASE("level_zero_fp_config_feature - fp32", "") {
  const auto [feature, bit] = GENERATE(table<ca::Feature, ze_device_fp_flags_t>(
      {{ca::Feature::fp32_denormals, ZE_DEVICE_FP_FLAG_DENORM},
       {ca::Feature::fp32_correctly_rounded_divide_sqrt,
        ZE_DEVICE_FP_FLAG_ROUNDED_DIVIDE_SQRT}}));
  SECTION("bit set") { REQUIRE(query(feature, bit, false, 0)); }
  SECTION("bit clear, every other bit set") {
    REQUIRE_FALSE(query(feature, all_fp_bits & ~bit, true, all_fp_bits));
  }
  SECTION("only the fp16 bit set") {
    REQUIRE_FALSE(query(feature, 0, true, bit));
  }
}

TEST_CASE("level_zero_fp_config_feature - fp16", "") {
  const auto [feature, bit] = GENERATE(table<ca::Feature, ze_device_fp_flags_t>(
      {{ca::Feature::fp16_denormals, ZE_DEVICE_FP_FLAG_DENORM},
       {ca::Feature::fp16_round_to_nearest, ZE_DEVICE_FP_FLAG_ROUND_TO_NEAREST},
       {ca::Feature::fp16_round_to_zero, ZE_DEVICE_FP_FLAG_ROUND_TO_ZERO}}));
  SECTION("bit set") { REQUIRE(query(feature, 0, true, bit)); }
  SECTION("bit clear, every other bit set") {
    REQUIRE_FALSE(query(feature, all_fp_bits, true, all_fp_bits & ~bit));
  }
  SECTION("fp16 not supported") {
    REQUIRE_FALSE(query(feature, all_fp_bits, false, all_fp_bits));
  }
}

TEST_CASE("level_zero_fp_config_feature - other features", "") {
  REQUIRE_FALSE(query(ca::Feature::fp16, all_fp_bits, true, all_fp_bits));
}

TEST_CASE("level zero build status - only a rejected build is a "
          "CompilationException",
          "") {
  SECTION("ZE_RESULT_ERROR_MODULE_BUILD_FAILURE is a rejected module") {
    REQUIRE(ca::detail::level_zero_build_rejected(
        ZE_RESULT_ERROR_MODULE_BUILD_FAILURE));
    REQUIRE_THROWS_AS(ca::detail::throw_level_zero_build_error(
                          ZE_RESULT_ERROR_MODULE_BUILD_FAILURE),
                      ca::CompilationException);
  }
  SECTION("other statuses are plain runtime errors") {
    const auto status = GENERATE(
        ZE_RESULT_ERROR_DEVICE_LOST, ZE_RESULT_ERROR_OUT_OF_HOST_MEMORY,
        ZE_RESULT_ERROR_OUT_OF_DEVICE_MEMORY, ZE_RESULT_ERROR_INVALID_ARGUMENT,
        ZE_RESULT_ERROR_MODULE_LINK_FAILURE);
    REQUIRE_FALSE(ca::detail::level_zero_build_rejected(status));
    bool caught_as_compilation = false;
    bool caught_as_runtime = false;
    try {
      ca::detail::throw_level_zero_build_error(status);
    } catch (const ca::CompilationException &) {
      caught_as_compilation = true;
    } catch (const ca::RuntimeException &) {
      caught_as_runtime = true;
    }
    REQUIRE(caught_as_runtime);
    REQUIRE_FALSE(caught_as_compilation);
  }
}
