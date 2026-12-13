// Fuzzes the SentencePiece model converter (model_converter.cc,
// double_array_trie_builder.cc) and the optimized encoder (normalization and
// trie matching) used by MediaPipe's text custom ops. Input layout: 4-byte
// little-endian length N, N bytes of a serialized SentencePiece ModelProto
// (a .model file), the rest is the text to encode.
#include <cstddef>
#include <cstdint>
#include <string>

#include "mediapipe/tasks/cc/text/custom_ops/sentencepiece/model_converter.h"
#include "mediapipe/tasks/cc/text/custom_ops/sentencepiece/optimized_encoder.h"

namespace sp = mediapipe::tflite_operations::sentencepiece;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 4) return -1;
  uint32_t n = data[0] | (data[1] << 8) | (data[2] << 16) |
               (static_cast<uint32_t>(data[3]) << 24);
  data += 4;
  size -= 4;
  if (n > size) return -1;
  std::string model(reinterpret_cast<const char*>(data), n);
  std::string text(reinterpret_cast<const char*>(data + n), size - n);
  auto fb = sp::ConvertSentencepieceModelToFlatBuffer(model);
  if (!fb.ok()) return 0;
  sp::EncodeString(text, fb->data(), /*add_bos=*/true, /*add_eos=*/true,
                   /*reverse=*/false);
  sp::EncodeString(text, fb->data(), false, false, /*reverse=*/true);
  return 0;
}
