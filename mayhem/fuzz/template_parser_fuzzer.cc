// Fuzzes MediaPipe's graph-template text parser (template_parser.cc) and, on
// success, the template expander over the parsed CalculatorGraphTemplate.
// Input: CalculatorGraphTemplate text format, as read from a .pbtxt graph file.
//
// The parser is given an ErrorCollector through its public RecordErrorsTo().
// Without one, ParserImpl::ReportError() logs root_message_type_->full_name(),
// but the Tokenizer member's constructor already reports errors on the first
// token, before root_message_type_ (declared after tokenizer_) is initialized:
// any input whose first token is malformed hits that uninitialized read. That
// one shallow defect fired on about a third of all inputs and kept Mayhem's
// regression phase from fuzzing, so the harness takes the error-collector path.
#include <cstddef>
#include <cstdint>
#include <string>

#include "absl/strings/string_view.h"
#include "google/protobuf/io/tokenizer.h"
#include "mediapipe/framework/calculator.pb.h"
#include "mediapipe/framework/tool/calculator_graph_template.pb.h"
#include "mediapipe/framework/tool/template_expander.h"
#include "mediapipe/framework/tool/template_parser.h"

namespace {
class CountingErrorCollector : public google::protobuf::io::ErrorCollector {
 public:
  void RecordError(int line, int column, absl::string_view message) override {
    ++errors_;
    last_.assign(message.data(), message.size());
  }
  void RecordWarning(int line, int column, absl::string_view message) override {
    ++warnings_;
  }
  int errors_ = 0;
  int warnings_ = 0;
  std::string last_;
};
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  absl::string_view text(reinterpret_cast<const char*>(data), size);
  CountingErrorCollector errors;
  mediapipe::tool::TemplateParser::Parser parser;
  parser.RecordErrorsTo(&errors);
  mediapipe::CalculatorGraphTemplate templ;
  if (!parser.ParseFromString(text, &templ)) return 0;
  mediapipe::tool::TemplateExpander expander;
  mediapipe::CalculatorGraphConfig config;
  (void)expander.ExpandTemplates(mediapipe::TemplateDict(), templ, &config);
  std::string out;
  (void)config.SerializeToString(&out);
  return 0;
}
