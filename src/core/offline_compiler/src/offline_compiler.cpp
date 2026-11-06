/*
 * Copyright (C) 2021-2022 Intel Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <cassian/logging/logging.hpp>
#include <cassian/offline_compiler/offline_compiler.hpp>
#include <cassian/system/factory.hpp>
#include <cassian/system/library.hpp>
#include <cassian/utility/utility.hpp>

namespace cassian {
#if defined(_WIN32)
#define SIGNATURE __cdecl
constexpr char ocloc[] = "ocloc64.dll";
#else
#define SIGNATURE
constexpr char ocloc[] = "libocloc.so";
#endif

class Ocloc {
private:
  // The argument names do not match cassian style guide.
  // This is copy-paste from ocloc_api.h which is a part of ocloc package.
  using oclocInvoke_t = int
  SIGNATURE(unsigned int numArgs, const char *argv[],                 // NOLINT
            const uint32_t numSources,                                // NOLINT
            const uint8_t **dataSources, const uint64_t *lenSources,  // NOLINT
            const char **nameSources, const uint32_t numInputHeaders, // NOLINT
            const uint8_t **dataInputHeaders,                         // NOLINT
            const uint64_t *lenInputHeaders,                          // NOLINT
            const char **nameInputHeaders, uint32_t *numOutputs,      // NOLINT
            uint8_t ***dataOutputs, uint64_t **lenOutputs,            // NOLINT
            char ***nameOutputs);                                     // NOLINT

  using oclocFreeOutput_t = int SIGNATURE(uint32_t *numOutputs,   // NOLINT
                                          uint8_t ***dataOutputs, // NOLINT
                                          uint64_t **lenOutputs,  // NOLINT
                                          char ***nameOutputs);   // NOLINT

  using p_oclocInvoke_t = oclocInvoke_t *;
  using p_oclocFreeOutput_t = oclocFreeOutput_t *;

  std::unique_ptr<Library> library_;

public:
  const p_oclocInvoke_t invoke;   // NOLINT
  const p_oclocFreeOutput_t free; // NOLINT

  Ocloc()
      : library_(load_library(ocloc)),
        invoke(reinterpret_cast<p_oclocInvoke_t>(
            library_->get_function("oclocInvoke"))),
        free(reinterpret_cast<p_oclocFreeOutput_t>(
            library_->get_function("oclocFreeOutput"))) {}
};

namespace {
Ocloc &get_ocloc() {
  static Ocloc ocloc;
  return ocloc;
}

// Mirror ocloc_name_version from ocloc_api.h, which is not available here (see
// Ocloc above). ocloc encodes the version with CL_MAKE_VERSION, so decode it
// with the cl_version bit layout from CL/cl.h. The OpenCL headers are only
// available with BUILD_OCL, which this library does not require.
constexpr size_t ocloc_name_version_max_name_size = 64;
struct OclocNameVersion {
  uint32_t version;
  char name[ocloc_name_version_max_name_size];
};
static_assert(sizeof(OclocNameVersion) ==
              sizeof(uint32_t) + ocloc_name_version_max_name_size);

constexpr uint32_t cl_version_minor_bits = 10;
constexpr uint32_t cl_version_patch_bits = 12;
constexpr uint32_t cl_version_minor_mask = (1U << cl_version_minor_bits) - 1;

constexpr uint32_t cl_version_major(uint32_t version) {
  return version >> (cl_version_minor_bits + cl_version_patch_bits);
}

constexpr uint32_t cl_version_minor(uint32_t version) {
  return (version >> cl_version_patch_bits) & cl_version_minor_mask;
}
} // namespace

std::string generate_spirv(uint32_t ip_version, const std::string &path,
                           const std::string &build_options, bool quiet) {
  static const std::string spv_file = "kernel.spv";

  auto source = load_text_file(path);
  auto spirv =
      generate_spirv_from_source(ip_version, source, build_options, quiet);
  save_binary_file(spirv, spv_file);

  return spv_file;
}

std::vector<uint8_t>
generate_spirv_from_source(uint32_t ip_version, const std::string &source,
                           const std::string &build_options, bool quiet) {
  static const std::string ocloc_cmd = "compile";

  std::vector<uint8_t> source_bytes(source.begin(), source.end());
  source_bytes.push_back(0);
  std::vector<const char *> ocloc_options = {"-spv_only"};
  std::vector<OclocProduct> ocloc_products = generate_offline_compiler_products(
      ip_version, source_bytes, build_options, ocloc_cmd, ocloc_options,
      "source", quiet);

  auto it = std::find_if(std::begin(ocloc_products), std::end(ocloc_products),
                         [](const auto &product) {
                           return product.name.rfind(".spv") ==
                                  product.name.length() - 4;
                         });

  if (it != std::end(ocloc_products)) {
    return it->data;
  }
  return {};
}

std::vector<OclocProduct> generate_offline_compiler_products(
    uint32_t ip_version, const std::vector<uint8_t> &source_bytes,
    const std::string &build_options, const std::string &ocloc_cmd,
    const std::vector<const char *> &ocloc_options,
    const std::string &program_type, bool quiet) {
  Ocloc &ocloc = get_ocloc();
  static const std::string_view log_file = "stdout.log";
  const char *src_file = "program.cl";

  std::string device;
  std::string revision;
  std::vector<const char *> args = {
      "ocloc",
      ocloc_cmd.c_str(),
  };

  if (ocloc_cmd == "compile") {
    if (program_type == "spirv") {
      args.push_back("-spirv_input");
      src_file = "program.spv";
    }
    if (!build_options.empty()) {
      args.push_back("-options");
      args.push_back(build_options.c_str());
    }
  }

  args.push_back("-file");
  args.push_back(src_file);

  if (ip_version != 0) {
    std::ostringstream out;
    out << std::dec << ip_version;
    device = out.str();

    args.push_back("-device");
    args.push_back(device.c_str());
  }

  if (quiet) {
    args.push_back("-q");
  }

  std::copy_if(std::begin(ocloc_options), std::end(ocloc_options),
               std::back_inserter(args),
               [](const char *option) { return std::strlen(option) != 0; });

  const uint32_t num_sources = 1;
  const uint8_t *data_sources[] = {source_bytes.data()};
  const uint64_t len_sources[] = {source_bytes.size()};
  const char *name_sources[] = {src_file};

  const uint32_t num_includes = 0;
  const uint8_t **data_includes = nullptr;
  const uint64_t *len_includes = nullptr;
  const char **name_includes = nullptr;

  uint32_t num_outputs = 0;
  uint8_t **data_outputs = nullptr;
  uint64_t *len_outputs = nullptr;
  char **name_outputs = nullptr;
  std::vector<OclocProduct> ocloc_products;
  auto _ = finally([&]() mutable {
    ocloc.free(&num_outputs, &data_outputs, &len_outputs, &name_outputs);
  });

  int status = ocloc.invoke(
      args.size(), args.data(),                                  // ocloc args
      num_sources, data_sources, len_sources, name_sources,      // source code
      num_includes, data_includes, len_includes, name_includes,  // includes
      &num_outputs, &data_outputs, &len_outputs, &name_outputs); // outputs

  if (status != 0) {
    if (!quiet) {
      auto *logp =
          std::find_if(name_outputs, name_outputs + num_outputs,
                       [&](const char *name) { return name == log_file; });

      assert(logp != name_outputs + num_outputs);
      const auto log_index = logp - name_outputs;
      std::string_view log(reinterpret_cast<char *>(data_outputs[log_index]),
                           len_outputs[log_index]);

      logging::error() << "Build log:\n" << log << '\n';
    }
    throw OfflineCompilerException("Offline compiler operation failed");
  }

  for (uint32_t prod_id = 0; prod_id < num_outputs; prod_id++) {
    OclocProduct new_product = {
        /*.name =*/name_outputs[prod_id],
        /*.data =*/{data_outputs[prod_id],
                    data_outputs[prod_id] + len_outputs[prod_id]}};
    ocloc_products.push_back(std::move(new_product));
  }
  return ocloc_products;
}

std::vector<std::string>
get_offline_compiler_openclc_versions(uint32_t ip_version) {
  Ocloc &ocloc = get_ocloc();
  const std::string query = "CL_DEVICE_OPENCL_C_ALL_VERSIONS";

  std::string device;
  std::vector<const char *> args = {"ocloc", "query", query.c_str()};
  if (ip_version != 0) {
    device = std::to_string(ip_version);
    args.push_back("-device");
    args.push_back(device.c_str());
  }

  uint32_t num_outputs = 0;
  uint8_t **data_outputs = nullptr;
  uint64_t *len_outputs = nullptr;
  char **name_outputs = nullptr;
  auto _ = finally([&]() mutable {
    ocloc.free(&num_outputs, &data_outputs, &len_outputs, &name_outputs);
  });

  const int status =
      ocloc.invoke(args.size(), args.data(),     // ocloc args
                   0, nullptr, nullptr, nullptr, // no sources
                   0, nullptr, nullptr, nullptr, // no includes
                   &num_outputs, &data_outputs, &len_outputs, &name_outputs);

  std::vector<uint8_t> data;
  std::string log;
  bool found = false;
  for (uint32_t i = 0; i < num_outputs; i++) {
    if (query == name_outputs[i]) {
      found = true;
      if (len_outputs[i] != 0) {
        data.assign(data_outputs[i], data_outputs[i] + len_outputs[i]);
      }
    } else if (std::string_view(name_outputs[i]) == "stdout.log" &&
               len_outputs[i] != 0) {
      log.assign(reinterpret_cast<const char *>(data_outputs[i]),
                 len_outputs[i]);
      if (log.back() == '\0') {
        log.pop_back();
      }
    }
  }

  // The query result is an array of ocloc_name_version.
  constexpr size_t entry_size = sizeof(OclocNameVersion);
  std::string error;
  if (status != 0) {
    error = "ocloc returned an error";
  } else if (!found) {
    error = "query output is missing";
  } else if (data.empty() || data.size() % entry_size != 0) {
    // ocloc can return success with an empty result for an invalid device.
    error =
        "invalid OpenCL C version data size: " + std::to_string(data.size());
  }

  std::vector<std::string> versions;
  if (error.empty()) {
    for (size_t offset = 0; offset < data.size(); offset += entry_size) {
      OclocNameVersion entry{};
      std::memcpy(&entry, data.data() + offset, entry_size);
      constexpr char name[] = "OpenCL C";
      if (std::memcmp(entry.name, name, sizeof(name)) != 0) {
        error = "invalid OpenCL C version entry name";
        break;
      }
      versions.push_back(std::to_string(cl_version_major(entry.version)) + "." +
                         std::to_string(cl_version_minor(entry.version)));
    }
  }
  if (!error.empty()) {
    std::string message = "Offline compiler query " + query +
                          " failed for device " +
                          (ip_version == 0 ? "all" : device) + " (status " +
                          std::to_string(status) + "): " + error;
    if (!log.empty()) {
      message += "\n" + log;
    }
    throw OfflineCompilerException(message);
  }
  return versions;
}

} // namespace cassian
