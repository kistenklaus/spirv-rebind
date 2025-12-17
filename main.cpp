#include "spirv-rebind.hpp"
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

static std::vector<uint32_t> read_spirv_file(const char *path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file)
    throw std::runtime_error("failed to open SPIR-V file");

  const std::streamsize size = file.tellg();
  if (size < 0 || (size % sizeof(uint32_t)) != 0)
    throw std::runtime_error("invalid SPIR-V file size");

  std::vector<uint32_t> buffer(static_cast<size_t>(size / sizeof(uint32_t)));

  file.seekg(0, std::ios::beg);
  if (!file.read(reinterpret_cast<char *>(buffer.data()), size))
    throw std::runtime_error("failed to read SPIR-V file");

  return buffer;
}

static void write_spirv_file(const char *path,
                             std::span<const uint32_t> spirv) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file)
    throw std::runtime_error("failed to open SPIR-V output file");

  const std::size_t byte_size = spirv.size() * sizeof(uint32_t);
  if (!file.write(reinterpret_cast<const char *>(spirv.data()), byte_size))
    throw std::runtime_error("failed to write SPIR-V file");
}

int main() {
  std::vector<uint32_t> spirv = read_spirv_file("./test.spv");

  std::vector<SpirvDescriptorRebind> rebinds{
      // ==========================
      // Set 0 → Set 10 (inputs)
      // ==========================
      {.src_set = 0, .src_binding = 0, .dst_set = 10, .dst_binding = 0},
      {.src_set = 0, .src_binding = 1, .dst_set = 10, .dst_binding = 1},
      {.src_set = 0, .src_binding = 2, .dst_set = 10, .dst_binding = 2},
      {.src_set = 0, .src_binding = 3, .dst_set = 10, .dst_binding = 3},
      {.src_set = 0, .src_binding = 4, .dst_set = 10, .dst_binding = 4},
      {.src_set = 0, .src_binding = 5, .dst_set = 10, .dst_binding = 5},
      {.src_set = 0, .src_binding = 6, .dst_set = 10, .dst_binding = 6},
      {.src_set = 0, .src_binding = 7, .dst_set = 10, .dst_binding = 7},

      // ==========================
      // Set 1 → Set 11 (outputs)
      // ==========================
      {.src_set = 1, .src_binding = 0, .dst_set = 11, .dst_binding = 0},
      {.src_set = 1, .src_binding = 1, .dst_set = 11, .dst_binding = 1},
      {.src_set = 1, .src_binding = 2, .dst_set = 11, .dst_binding = 2},
      {.src_set = 1, .src_binding = 3, .dst_set = 11, .dst_binding = 3},

      // ==========================
      // Set 2 → Set 12 (uniforms)
      // ==========================
      {.src_set = 2, .src_binding = 0, .dst_set = 12, .dst_binding = 0},
      {.src_set = 2, .src_binding = 1, .dst_set = 12, .dst_binding = 1},

      // ==========================
      // Set 3 → Set 13 (LUTs)
      // ==========================
      {.src_set = 3, .src_binding = 0, .dst_set = 13, .dst_binding = 0},
      {.src_set = 3, .src_binding = 1, .dst_set = 13, .dst_binding = 1},
      {.src_set = 3, .src_binding = 2, .dst_set = 13, .dst_binding = 2},
  };

  constexpr int iterations = 10'000;
  std::vector<std::vector<std::uint32_t>> samples;
  samples.assign(iterations, spirv);

  // Warm-up (important for realistic timings)
  for (int i = 0; i < 100; ++i) {
    auto tmp = spirv;
    spirv_rebind_descriptors(tmp, rebinds);
  }

  auto start = std::chrono::high_resolution_clock::now();

  for (int i = 0; i < iterations; ++i) {
    spirv_rebind_descriptors(samples[i], rebinds);
  }

  auto end = std::chrono::high_resolution_clock::now();

  std::chrono::duration<double, std::micro> total_us = end - start;
  double avg_us = total_us.count() / iterations;

  std::cout << "Rebind benchmark:\n";
  std::cout << "  iterations: " << iterations << "\n";
  std::cout << "  total time: " << total_us.count() << " us\n";
  std::cout << "  avg time:   " << avg_us << " us per shader\n";

  // Optional: write one rebound shader to disk
  auto rebound = spirv;
  spirv_rebind_descriptors(rebound, rebinds);
  write_spirv_file("./test-rebound.spv", rebound);
}
