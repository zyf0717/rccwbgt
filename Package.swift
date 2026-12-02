// swift-tools-version: 5.9

import PackageDescription

let package = Package(
    name: "rccwbgt",
    products: [.library(name: "CRCCWBGT", targets: ["CRCCWBGT"])],
    targets: [
        .target(
            name: "CRCCWBGT",
            path: ".",
            sources: ["src/rccwbgt.c"],
            publicHeadersPath: "include",
            linkerSettings: [.linkedLibrary("m", .when(platforms: [.linux]))]
        )
    ],
    cLanguageStandard: .c11
)
