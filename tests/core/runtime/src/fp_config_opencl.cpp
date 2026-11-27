/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <CL/cl.h>
#include <cassian/runtime/feature.hpp>
#include <catch2/catch.hpp>
#include <opencl_fp_config.hpp>

namespace ca = cassian;

namespace {
constexpr cl_device_fp_config all_fp_bits =
    CL_FP_DENORM | CL_FP_INF_NAN | CL_FP_ROUND_TO_NEAREST |
    CL_FP_ROUND_TO_ZERO | CL_FP_ROUND_TO_INF | CL_FP_FMA | CL_FP_SOFT_FLOAT |
    CL_FP_CORRECTLY_ROUNDED_DIVIDE_SQRT;

bool query(ca::Feature feature, cl_device_fp_config fp32_config,
           bool fp16_supported, cl_device_fp_config fp16_config) {
  return ca::detail::opencl_fp_config_feature(feature, fp32_config,
                                              fp16_supported, fp16_config);
}
} // namespace

TEST_CASE("opencl_fp_config_feature - fp32", "") {
  const auto [feature, bit] = GENERATE(table<ca::Feature, cl_device_fp_config>(
      {{ca::Feature::fp32_denormals, CL_FP_DENORM},
       {ca::Feature::fp32_correctly_rounded_divide_sqrt,
        CL_FP_CORRECTLY_ROUNDED_DIVIDE_SQRT}}));
  SECTION("bit set") { REQUIRE(query(feature, bit, false, 0)); }
  SECTION("bit clear, every other bit set") {
    REQUIRE_FALSE(query(feature, all_fp_bits & ~bit, true, all_fp_bits));
  }
  SECTION("only the fp16 bit set") {
    REQUIRE_FALSE(query(feature, 0, true, bit));
  }
}

TEST_CASE("opencl_fp_config_feature - fp16", "") {
  const auto [feature, bit] = GENERATE(table<ca::Feature, cl_device_fp_config>(
      {{ca::Feature::fp16_denormals, CL_FP_DENORM},
       {ca::Feature::fp16_round_to_nearest, CL_FP_ROUND_TO_NEAREST},
       {ca::Feature::fp16_round_to_zero, CL_FP_ROUND_TO_ZERO}}));
  SECTION("bit set") { REQUIRE(query(feature, 0, true, bit)); }
  SECTION("bit clear, every other bit set") {
    REQUIRE_FALSE(query(feature, all_fp_bits, true, all_fp_bits & ~bit));
  }
  SECTION("fp16 not supported") {
    REQUIRE_FALSE(query(feature, all_fp_bits, false, all_fp_bits));
  }
}

TEST_CASE("opencl_fp_config_feature - other features", "") {
  REQUIRE_FALSE(query(ca::Feature::fp16, all_fp_bits, true, all_fp_bits));
}
