/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <CL/cl.h>
#include <cassian/runtime/feature.hpp>
#include <cassian/runtime/runtime.hpp>
#include <catch2/catch.hpp>
#include <opencl_build_status.hpp>
#include <opencl_fp_config.hpp>
#include <stdexcept>
#include <string>

namespace ca = cassian;

namespace {
constexpr cl_device_fp_config all_fp_bits =
    CL_FP_DENORM | CL_FP_INF_NAN | CL_FP_ROUND_TO_NEAREST |
    CL_FP_ROUND_TO_ZERO | CL_FP_ROUND_TO_INF | CL_FP_FMA | CL_FP_SOFT_FLOAT |
    CL_FP_CORRECTLY_ROUNDED_DIVIDE_SQRT;

bool query(ca::Feature feature, cl_device_fp_config fp32_config,
           bool fp16_supported, cl_device_fp_config fp16_config) {
  return ca::detail::opencl_fp_config_feature(
      feature, fp16_supported, [&] { return fp32_config; },
      [&] { return fp16_config; });
}

struct ReaderFailure : std::runtime_error {
  ReaderFailure() : std::runtime_error("property read failed") {}
};
struct Calls {
  int fp32 = 0;
  int fp16 = 0;
};

// Readers that count their calls; a reader marked as failing throws, like a
// failed clGetDeviceInfo of a property the feature does not need.
bool query_counting(ca::Feature feature, bool fp16_supported, Calls &calls,
                    bool fp32_fails, bool fp16_fails) {
  return ca::detail::opencl_fp_config_feature(
      feature, fp16_supported,
      [&]() -> cl_device_fp_config {
        ++calls.fp32;
        if (fp32_fails) {
          throw ReaderFailure{};
        }
        return all_fp_bits;
      },
      [&]() -> cl_device_fp_config {
        ++calls.fp16;
        if (fp16_fails) {
          throw ReaderFailure{};
        }
        return all_fp_bits;
      });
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

TEST_CASE("opencl_fp_config_feature - reads only the requested property", "") {
  const auto feature =
      GENERATE(ca::Feature::fp32_denormals,
               ca::Feature::fp32_correctly_rounded_divide_sqrt,
               ca::Feature::fp16_denormals, ca::Feature::fp16_round_to_nearest,
               ca::Feature::fp16_round_to_zero);
  const bool is_fp32 =
      feature == ca::Feature::fp32_denormals ||
      feature == ca::Feature::fp32_correctly_rounded_divide_sqrt;
  Calls calls;
  SECTION("fp16 supported, the other property fails") {
    REQUIRE(query_counting(feature, true, calls, !is_fp32, is_fp32));
    REQUIRE(calls.fp32 == (is_fp32 ? 1 : 0));
    REQUIRE(calls.fp16 == (is_fp32 ? 0 : 1));
  }
  SECTION("fp16 not supported, both properties fail") {
    if (is_fp32) {
      REQUIRE(query_counting(feature, false, calls, false, true));
      REQUIRE(calls.fp32 == 1);
    } else {
      REQUIRE_FALSE(query_counting(feature, false, calls, true, true));
      REQUIRE(calls.fp32 == 0);
    }
    REQUIRE(calls.fp16 == 0);
  }
  SECTION("a failure of the requested property propagates") {
    REQUIRE_THROWS_AS(query_counting(feature, true, calls, is_fp32, !is_fp32),
                      ReaderFailure);
  }
}

TEST_CASE(
    "opencl build status - only a rejected build is a CompilationException",
    "") {
  SECTION("CL_BUILD_PROGRAM_FAILURE is a rejected program") {
    REQUIRE(ca::detail::opencl_build_rejected(CL_BUILD_PROGRAM_FAILURE));
    REQUIRE_THROWS_AS(
        ca::detail::throw_opencl_build_error(CL_BUILD_PROGRAM_FAILURE),
        ca::CompilationException);
  }
  SECTION("other statuses are plain runtime errors") {
    const auto status =
        GENERATE(CL_COMPILER_NOT_AVAILABLE, CL_OUT_OF_HOST_MEMORY,
                 CL_OUT_OF_RESOURCES, CL_INVALID_BINARY, CL_INVALID_VALUE);
    REQUIRE_FALSE(ca::detail::opencl_build_rejected(status));
    bool caught_as_compilation = false;
    bool caught_as_runtime = false;
    try {
      ca::detail::throw_opencl_build_error(status);
    } catch (const ca::CompilationException &) {
      caught_as_compilation = true;
    } catch (const ca::RuntimeException &) {
      caught_as_runtime = true;
    }
    REQUIRE(caught_as_runtime);
    REQUIRE_FALSE(caught_as_compilation);
  }
  SECTION("the status is part of the message") {
    REQUIRE_THROWS_WITH(
        ca::detail::throw_opencl_build_error(CL_COMPILER_NOT_AVAILABLE),
        Catch::Matchers::Contains(std::to_string(CL_COMPILER_NOT_AVAILABLE)));
  }
}
