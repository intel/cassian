/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cassian/offline_compiler/offline_compiler.hpp>
#include <cassian/runtime/mocks/dummy_runtime.hpp>
#include <cassian/runtime/openclc_utils.hpp>
#include <catch2/catch.hpp>

#include "ocloc_query_mock.hpp"

namespace ca = cassian;

namespace {
class VersionQueryRuntime : public ca::DummyRuntime {
public:
  MockDevice device = MockDevice::no_filter;
  bool source_supported = true;
  mutable int source_queries = 0;
  mutable int device_queries = 0;

  int get_device_property(ca::DeviceProperty property) const override {
    REQUIRE(property == ca::DeviceProperty::ip_version);
    ++device_queries;
    return static_cast<int>(to_ip_version(device));
  }

protected:
  std::vector<std::string> get_source_openclc_versions() const override {
    ++source_queries;
    if (!source_supported) {
      throw ca::RuntimeException("Compilation from source is not supported");
    }
    return {"2.0"};
  }
};
} // namespace

TEST_CASE("OpenCL C versions follow the compilation path",
          "[openclc_versions]") {
  VersionQueryRuntime runtime;
  SECTION("Source versions come from the runtime") {
    // Querying ocloc would fail with this device.
    runtime.device = MockDevice::ocloc_error;
    REQUIRE(runtime.get_openclc_versions("source") ==
            std::vector<std::string>{"2.0"});
    CHECK(runtime.source_queries == 1);
    CHECK(runtime.device_queries == 0);
  }
  SECTION("SPIR-V versions come from ocloc, not the source compiler") {
    REQUIRE(runtime.get_openclc_versions("spirv") ==
            std::vector<std::string>{"1.2", "3.0"});
    CHECK(runtime.source_queries == 0);
    CHECK(runtime.device_queries == 1);
  }
  SECTION("The selected device can advertise OpenCL C 2.0") {
    runtime.device = MockDevice::with_openclc_2_0;
    REQUIRE(runtime.get_openclc_versions("spirv") ==
            std::vector<std::string>{"1.2", "2.0", "3.0"});
    CHECK(runtime.source_queries == 0);
  }
  SECTION("SPIR-V does not require source compilation support") {
    runtime.source_supported = false;
    REQUIRE(runtime.get_openclc_versions("spirv") ==
            std::vector<std::string>{"1.2", "3.0"});
    CHECK(runtime.source_queries == 0);
  }
  SECTION("Unsupported source compilation fails explicitly") {
    runtime.source_supported = false;
    REQUIRE_THROWS_AS(runtime.get_openclc_versions("source"),
                      ca::RuntimeException);
    CHECK(runtime.device_queries == 0);
  }
  SECTION("Other program types come from ocloc") {
    REQUIRE(runtime.get_openclc_versions("pisa") ==
            std::vector<std::string>{"1.2", "3.0"});
    CHECK(runtime.source_queries == 0);
    CHECK(runtime.device_queries == 1);
  }
}

TEST_CASE("Offline OpenCL C version errors retain diagnostics",
          "[openclc_versions]") {
  struct Failure {
    MockDevice device;
    std::string reason;
  };
  for (const auto &failure : {
           Failure{MockDevice::ocloc_error,
                   "status " + std::to_string(mock_ocloc_error_status)},
           Failure{MockDevice::missing_output, "query output is missing"},
           Failure{MockDevice::empty_output,
                   "invalid OpenCL C version data size: 0"},
           Failure{MockDevice::truncated_output,
                   "invalid OpenCL C version data size: 1"},
           Failure{MockDevice::trailing_byte,
                   "invalid OpenCL C version data size: 69"},
           Failure{MockDevice::invalid_name,
                   "invalid OpenCL C version entry name"},
       }) {
    const uint32_t ip_version = to_ip_version(failure.device);
    DYNAMIC_SECTION("Device " << ip_version) {
      REQUIRE_THROWS_AS(ca::get_offline_compiler_openclc_versions(ip_version),
                        ca::OfflineCompilerException);
      REQUIRE_THROWS_WITH(
          ca::get_offline_compiler_openclc_versions(ip_version),
          Catch::Contains("CL_DEVICE_OPENCL_C_ALL_VERSIONS") &&
              Catch::Contains("device " + std::to_string(ip_version)) &&
              Catch::Contains(failure.reason) &&
              Catch::Contains("mock query diagnostic"));

      VersionQueryRuntime runtime;
      runtime.device = failure.device;
      REQUIRE_THROWS_AS(runtime.get_openclc_versions("spirv"),
                        ca::RuntimeException);
      REQUIRE_THROWS_WITH(runtime.get_openclc_versions("spirv"),
                          Catch::Contains(failure.reason) &&
                              Catch::Contains("mock query diagnostic"));
    }
  }
}

TEST_CASE("Offline OpenCL C query errors do not require a log output",
          "[openclc_versions]") {
  const uint32_t ip_version = to_ip_version(MockDevice::no_outputs);
  REQUIRE_THROWS_WITH(ca::get_offline_compiler_openclc_versions(ip_version),
                      Catch::Contains("device " + std::to_string(ip_version)) &&
                          Catch::Contains("query output is missing"));
}

TEST_CASE("Pre-OpenCL 3.0 devices support all earlier OpenCL C versions",
          "[openclc_versions]") {
  REQUIRE(ca::get_pre_opencl_3_0_openclc_versions("OpenCL C 1.0") ==
          std::vector<std::string>{"1.0"});
  REQUIRE(ca::get_pre_opencl_3_0_openclc_versions("OpenCL C 1.2 vendor") ==
          std::vector<std::string>{"1.0", "1.1", "1.2"});
  REQUIRE(ca::get_pre_opencl_3_0_openclc_versions("OpenCL C 2.0 ") ==
          std::vector<std::string>{"1.0", "1.1", "1.2", "2.0"});
  for (const std::string invalid :
       {"", "OpenCL C", "OpenCL C 1", "OpenCL C 1,2", "OpenCL 1.2",
        "OpenCL C 3.0", "OpenCL C 0.0", "OpenCL C -1.2", "OpenCL C 2.-1",
        "OpenCL C 2.0garbage"}) {
    DYNAMIC_SECTION("Invalid: '" << invalid << "'") {
      REQUIRE_THROWS_AS(ca::get_pre_opencl_3_0_openclc_versions(invalid),
                        ca::RuntimeException);
    }
  }
}
