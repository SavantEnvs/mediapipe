// Fuzzes MediaPipe's template expander (template_expander.cc) with a binary
// CalculatorGraphTemplate and TemplateDict, the serialized forms graph
// templates are shipped in (e.g. .binarypb produced by text_to_binary_graph).
// Input layout: 4-byte little-endian length N, N bytes of serialized
// TemplateDict, the rest a serialized CalculatorGraphTemplate.
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "mediapipe/framework/calculator.pb.h"
#include "mediapipe/framework/tool/calculator_graph_template.pb.h"
#include "mediapipe/framework/tool/template_expander.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 4) return -1;
  uint32_t n = data[0] | (data[1] << 8) | (data[2] << 16) |
               (static_cast<uint32_t>(data[3]) << 24);
  data += 4;
  size -= 4;
  if (n > size) return -1;
  mediapipe::TemplateDict dict;
  mediapipe::CalculatorGraphTemplate templ;
  if (!dict.ParseFromArray(data, static_cast<int>(n))) return -1;
  if (!templ.ParseFromArray(data + n, static_cast<int>(size - n))) return -1;
  mediapipe::tool::TemplateExpander expander;
  mediapipe::CalculatorGraphConfig config;
  (void)expander.ExpandTemplates(dict, templ, &config);
  return 0;
}
