cc_library(
    name = "interfaces",
    hdrs = glob(["interfaces/*.hpp"]),
    visibility = ["//visibility:public"],
)

cc_binary(
    name = "ENCODE",
    srcs = [
        "main.cpp",
        "HitMapGenerator.hpp",
        "Bitstream.hpp",
	"BinaryTree.hpp",
        "Encoder.hpp",
	"Decoder.hpp",
	"HitMap.hpp",
	"HistogramOutput.hpp",
        "MemoryWrapper.hpp",
    ],
    deps = [
        ":interfaces",
    ],
    copts = [
        "-std=c++20",
        "-O3",
    ],
)
