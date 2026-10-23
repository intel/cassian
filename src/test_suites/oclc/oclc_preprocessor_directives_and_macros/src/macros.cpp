/*
 * Copyright (C) 2021 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cassian/logging/logging.hpp>
#include <cassian/runtime/openclc_types.hpp>
#include <cassian/runtime/runtime.hpp>
#include <cassian/utility/utility.hpp>
#include <catch2/catch.hpp>
#include <common.hpp>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <test_config.hpp>
#include <tuple>
#include <vector>

namespace ca = cassian;

namespace {

template <typename T>
std::vector<T> test_macro(const TestConfig &config, const std::vector<T> &input,
                          const size_t work_size,
                          const std::string &build_options) {
  const auto kernel_source = ca::load_text_file(ca::get_asset(
      "kernels/oclc_preprocessor_directives_and_macros/test_macros.cl"));
  ca::Runtime *runtime = config.runtime();
  const auto program_type = config.program_type();
  const ca::Kernel kernel = runtime->create_kernel("macro_test", kernel_source,
                                                   build_options, program_type);
  auto output = run_kernel(kernel, input, work_size, runtime);
  runtime->release_kernel(kernel);
  return output;
}

bool is_cl_std_supported(const TestConfig &config, const std::string &cl_std) {
  ca::Runtime *runtime = config.runtime();
  try {
    const bool quiet = true;
    const ca::Kernel kernel = runtime->create_kernel(
        "test", "kernel void test() {}", "-cl-std=CL" + cl_std,
        config.program_type(), std::nullopt, quiet);
    runtime->release_kernel(kernel);
  } catch (const std::runtime_error &) {
    return false;
  }
  return true;
}

TEST_CASE("Preprocessor directives and macros", "") {
  const TestConfig &config = get_test_config();
  const size_t work_size = config.work_size();
  std::stringstream build_options;
  SECTION("String literals") {
    using type = ca::clc_char_t;
    build_options << "-DTYPE=" << type::device_type;
    SECTION("__FILE__") {
      const std::string file_name = ca::convert_to_forward_slashes(__FILE__);
      build_options << " -DFILE_MACRO -DFILE_NAME=" + file_name;
      std::vector<type::host_type> input(work_size * (file_name.length() + 1));
      const auto output =
          test_macro(config, input, work_size, build_options.str());
      REQUIRE_THAT(output,
                   FileMacroMatcher<type::host_type>(file_name, work_size));
    }
  }
  SECTION("Integers") {
    using type = ca::clc_int_t;
    build_options << "-DTYPE=" << type::device_type;
    std::vector<type::host_type> input(work_size);
    SECTION("__OPENCL_C_VERSION__") {
      // OpenCL 3.0 devices must accept CL1.2 and CL3.0, while CL2.0 is
      // optional, and some compilers (e.g. IGC 2.0) reject it outright.
      const std::initializer_list<std::tuple<std::string, int, bool>>
          oclc_version_std_list = {
              {"1.2", 120, false}, {"2.0", 200, true}, {"3.0", 300, false}};
      build_options << " -DOCLC_VERSION_MACRO";
      for (const auto &[cl_std_value, reference_value, is_optional] :
           oclc_version_std_list) {
        DYNAMIC_SECTION("CL" << cl_std_value) {
          if (is_optional && !is_cl_std_supported(config, cl_std_value)) {
            ca::logging::info() << "-cl-std=CL" << cl_std_value
                                << " is not supported, skipping\n";
            continue;
          }
          build_options << " -cl-std=CL" << cl_std_value;
          const auto output =
              test_macro(config, input, work_size, build_options.str());
          std::vector<type::host_type> reference(work_size);
          std::fill(reference.begin(), reference.end(), reference_value);
          REQUIRE_THAT(reference, Catch::Equals(output));
        }
      }
      SECTION("CL default") {
        const auto output =
            test_macro(config, input, work_size, build_options.str());
        REQUIRE_THAT(output, IsBetweenMatcher(120, 300));
      }
    }
  }
}

} // namespace
