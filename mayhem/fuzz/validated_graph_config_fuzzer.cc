// Fuzzes graph-config validation: a text CalculatorGraphConfig (as read from a
// .pbtxt graph file) is parsed and handed to ValidatedGraphConfig::Initialize,
// which expands subgraphs, parses tag/index stream names, resolves executors,
// stream handlers and side packets, and topologically sorts the nodes. Core
// calculators are linked so node names resolve.
#include <cstddef>
#include <cstdint>
#include <string>

#include "google/protobuf/text_format.h"
#include "mediapipe/framework/calculator.pb.h"
#include "mediapipe/framework/validated_graph_config.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string text(reinterpret_cast<const char*>(data), size);
  mediapipe::CalculatorGraphConfig config;
  if (!google::protobuf::TextFormat::ParseFromString(text, &config)) return -1;
  mediapipe::ValidatedGraphConfig validated;
  (void)validated.Initialize(config);
  return 0;
}
