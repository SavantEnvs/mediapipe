// Fuzzes TFLite model metadata extraction (metadata_extractor.cc): the model
// flatbuffer, its TFLITE_METADATA buffer, the metadata version check and the
// associated-file zip appended to the model — what every MediaPipe task does
// when it loads an untrusted .tflite model.
#include <cstddef>
#include <cstdint>
#include <string>

#include "mediapipe/tasks/cc/metadata/metadata_extractor.h"

namespace {
using ::mediapipe::tasks::metadata::ModelMetadataExtractor;

volatile size_t sink = 0;

void TouchTensors(
    const ModelMetadataExtractor& e,
    const flatbuffers::Vector<flatbuffers::Offset<tflite::TensorMetadata>>* v) {
  if (v == nullptr) return;
  for (const tflite::TensorMetadata* t : *v) {
    if (t == nullptr) continue;
    if (t->name() != nullptr) sink += t->name()->size();
    for (auto type : {tflite::AssociatedFileType_TENSOR_AXIS_LABELS,
                      tflite::AssociatedFileType_TENSOR_VALUE_LABELS,
                      tflite::AssociatedFileType_VOCABULARY}) {
      std::string name = ModelMetadataExtractor::FindFirstAssociatedFileName(
          *t, type, "en");
      if (!name.empty()) {
        auto file = e.GetAssociatedFile(name);
        if (file.ok()) sink += file->size();
      }
    }
    for (auto opt : {tflite::ProcessUnitOptions_NormalizationOptions,
                     tflite::ProcessUnitOptions_ScoreThresholdingOptions,
                     tflite::ProcessUnitOptions_BertTokenizerOptions}) {
      auto pu = ModelMetadataExtractor::FindFirstProcessUnit(*t, opt);
      if (pu.ok() && *pu != nullptr) sink += 1;
    }
  }
}
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  auto e = ModelMetadataExtractor::CreateFromModelBuffer(
      reinterpret_cast<const char*>(data), size);
  if (!e.ok()) return 0;
  const ModelMetadataExtractor& x = **e;
  auto version = x.GetModelVersion();
  if (version.ok()) sink += version->size();
  sink += x.GetInputTensorCount() + x.GetOutputTensorCount() +
          x.GetInputProcessUnitsCount() + x.GetOutputProcessUnitsCount() +
          x.GetCustomMetadataCount();
  TouchTensors(x, x.GetInputTensorMetadata());
  TouchTensors(x, x.GetOutputTensorMetadata());
  const tflite::ModelMetadata* md = x.GetModelMetadata();
  if (md != nullptr && md->associated_files() != nullptr) {
    for (const tflite::AssociatedFile* f : *md->associated_files()) {
      if (f == nullptr || f->name() == nullptr) continue;
      auto file = x.GetAssociatedFile(f->name()->str());
      if (file.ok()) sink += file->size();
    }
  }
  return 0;
}
