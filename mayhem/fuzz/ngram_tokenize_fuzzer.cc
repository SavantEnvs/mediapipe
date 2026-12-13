// Fuzzes the language-detector text preprocessing (ngram_hash_ops_utils.cc and
// its hand-written UTF-8 decoder utils/utf). First byte selects max_tokens and
// the exclude_nonalphaspace_tokens flag; the rest is the input text.
#include <cstddef>
#include <cstdint>
#include <string>

#include "mediapipe/tasks/cc/text/language_detector/custom_ops/utils/ngram_hash_ops_utils.h"

namespace ops = mediapipe::tasks::text::language_detector::custom_ops;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const int max_tokens = (data[0] & 0x7f) + 1;
  const bool exclude = data[0] & 0x80;
  const char* text = reinterpret_cast<const char*>(data + 1);
  const int len = static_cast<int>(size - 1);
  ops::TokenizedOutput out = ops::Tokenize(text, len, max_tokens, exclude);
  volatile size_t sum = 0;
  for (const auto& tok : out.tokens) {
    std::string piece = out.str.substr(tok.first, tok.second);
    std::string lower;
    ops::LowercaseUnicodeStr(piece.data(), static_cast<int>(piece.size()),
                             &lower);
    sum += lower.size();
  }
  std::string lower_all;
  ops::LowercaseUnicodeStr(text, len, &lower_all);
  return 0;
}
