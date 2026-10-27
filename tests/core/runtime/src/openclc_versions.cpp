/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cassian/offline_compiler/offline_compiler.hpp>
#include <cassian/runtime/mocks/dummy_runtime.hpp>
#include <catch2/catch.hpp>

namespace ca = cassian;

namespace {
class VersionQueryRuntime : public ca::DummyRuntime {
public:
  int ip_version = 0;
  bool source_supported = true;
  mutable int source_queries = 0;
  mutable int device_queries = 0;

  int get_device_property(ca::DeviceProperty property) const override {
    REQUIRE(property == ca::DeviceProperty::ip_version);
    ++device_queries;
    return ip_version;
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
    runtime.ip_version = 2;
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
    runtime.ip_version = 1;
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
    uint32_t device;
    const char *reason;
  };
  for (const auto &failure : {
           Failure{2, "status -7"},
           Failure{3, "query output is missing"},
           Failure{4, "invalid OpenCL C version data size: 0"},
           Failure{5, "invalid OpenCL C version data size: 1"},
           Failure{6, "invalid OpenCL C version data size: 69"},
           Failure{7, "invalid OpenCL C version entry name"},
       }) {
    DYNAMIC_SECTION("Device " << failure.device) {
      REQUIRE_THROWS_AS(
          ca::get_offline_compiler_openclc_versions(failure.device),
          ca::OfflineCompilerException);
      REQUIRE_THROWS_WITH(
          ca::get_offline_compiler_openclc_versions(failure.device),
          Catch::Contains("CL_DEVICE_OPENCL_C_ALL_VERSIONS") &&
              Catch::Contains("device " + std::to_string(failure.device)) &&
              Catch::Contains(failure.reason) &&
              Catch::Contains("mock query diagnostic"));

      VersionQueryRuntime runtime;
      runtime.ip_version = static_cast<int>(failure.device);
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
  REQUIRE_THROWS_WITH(ca::get_offline_compiler_openclc_versions(8),
                      Catch::Contains("device 8") &&
                          Catch::Contains("query output is missing"));
}
