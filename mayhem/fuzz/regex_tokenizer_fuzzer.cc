// Fuzzes the regex tokenizer with an untrusted vocabulary file and input text
// (regex_tokenizer.cc, text/utils/vocab_utils.cc). The split pattern is the
// one MediaPipe's text classifier models use. Input: vocab bytes, a 0x00
// separator, then the text to tokenize.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "absl/strings/string_view.h"
#include "mediapipe/tasks/cc/text/tokenizers/regex_tokenizer.h"

using mediapipe::tasks::text::tokenizers::RegexTokenizer;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const char* p = reinterpret_cast<const char*>(data);
  const void* sep = memchr(p, 0, size);
  if (sep == nullptr) return -1;
  size_t vocab_len = static_cast<const char*>(sep) - p;
  std::string text(p + vocab_len + 1, size - vocab_len - 1);
  RegexTokenizer tokenizer("[^\\w\\']+", p, vocab_len);
  auto result = tokenizer.Tokenize(text);
  for (const auto& sub : result.subwords) {
    int id;
    if (tokenizer.LookupId(sub, &id)) {
      absl::string_view word;
      (void)tokenizer.LookupWord(id, &word);
    }
  }
  int id;
  (void)tokenizer.GetStartToken(&id);
  (void)tokenizer.GetPadToken(&id);
  (void)tokenizer.GetUnknownToken(&id);
  return 0;
}
