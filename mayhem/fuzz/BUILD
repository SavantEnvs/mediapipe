# Fuzz harnesses for MediaPipe (Mayhem integration). Built by mayhem/build.sh,
# which passes --define FUZZ_ENGINE=<link flag> and copies the standalone
# driver to standalone_main.c before building.

FUZZERS = {
    "template_parser_fuzzer": [
        "//mediapipe/framework:calculator_cc_proto",
        "//mediapipe/framework/tool:calculator_graph_template_cc_proto",
        "//mediapipe/framework/tool:template_expander",
        "//mediapipe/framework/tool:template_parser",
        "@com_google_absl//absl/strings",
        "@com_google_protobuf//:protobuf",
    ],
    "template_expander_fuzzer": [
        "//mediapipe/framework:calculator_cc_proto",
        "//mediapipe/framework/tool:calculator_graph_template_cc_proto",
        "//mediapipe/framework/tool:template_expander",
    ],
    "zip_utils_fuzzer": [
        "//mediapipe/tasks/cc/metadata/utils:zip_utils",
        "@com_google_absl//absl/container:flat_hash_map",
        "@com_google_absl//absl/strings",
    ],
    "ngram_tokenize_fuzzer": [
        "//mediapipe/tasks/cc/text/language_detector/custom_ops/utils:ngram_hash_ops_utils",
    ],
    "regex_tokenizer_fuzzer": [
        "//mediapipe/tasks/cc/text/tokenizers:regex_tokenizer",
        "@com_google_absl//absl/strings",
    ],
    "validated_graph_config_fuzzer": [
        "//mediapipe/framework:calculator_cc_proto",
        "//mediapipe/framework:validated_graph_config",
        "//mediapipe/calculators/core:pass_through_calculator",
        "@com_google_protobuf//:protobuf",
    ],
    "profile_reporter_fuzzer": [
        "//mediapipe/framework:calculator_profile_cc_proto",
        "//mediapipe/framework/profiler/reporter:reporter_lib",
    ],
    "sentencepiece_fuzzer": [
        "//mediapipe/tasks/cc/text/custom_ops/sentencepiece:model_converter",
        "//mediapipe/tasks/cc/text/custom_ops/sentencepiece:optimized_encoder",
    ],
    "metadata_extractor_fuzzer": [
        "//mediapipe/tasks/cc/metadata:metadata_extractor",
        "//mediapipe/tasks/metadata:metadata_schema_cc",
    ],
}

cc_library(
    name = "lsan_off",
    srcs = ["lsan_off.cc"],
    alwayslink = 1,
)

cc_library(
    name = "standalone_main",
    srcs = ["standalone_main.c"],
    alwayslink = 1,
)

[cc_binary(
    name = name,
    srcs = [name + ".cc"],
    linkopts = ["$(FUZZ_ENGINE)"],
    deps = deps + [":lsan_off"],
) for name, deps in FUZZERS.items()]

[cc_binary(
    name = name + "-standalone",
    srcs = [name + ".cc"],
    deps = deps + [
        ":lsan_off",
        ":standalone_main",
    ],
) for name, deps in FUZZERS.items()]

filegroup(
    name = "all",
    srcs = [name for name in FUZZERS] + [name + "-standalone" for name in FUZZERS],
)
