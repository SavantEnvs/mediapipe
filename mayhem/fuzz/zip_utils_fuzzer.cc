// Fuzzes the in-memory zip reader used for .task model bundles and TFLite
// metadata associated files (zip_utils.cc + zip_readonly_mem_file.cc, minizip).
#include <cstddef>
#include <cstdint>
#include <string>

#include "absl/container/flat_hash_map.h"
#include "absl/strings/string_view.h"
#include "mediapipe/tasks/cc/metadata/utils/zip_utils.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  absl::flat_hash_map<std::string, absl::string_view> files;
  auto status = mediapipe::tasks::metadata::ExtractFilesfromZipFile(
      reinterpret_cast<const char*>(data), size, &files);
  if (!status.ok()) return 0;
  volatile size_t sum = 0;
  for (const auto& [name, content] : files) {
    sum += name.size();
    for (char c : content) sum += static_cast<unsigned char>(c);
  }
  return 0;
}
