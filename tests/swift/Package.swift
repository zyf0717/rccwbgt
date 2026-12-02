// swift-tools-version: 5.9

import PackageDescription

let package = Package(
    name: "Consumer",
    dependencies: [.package(name: "rccwbgt", path: "../..")],
    targets: [
        .testTarget(
            name: "ConsumerTests",
            dependencies: [.product(name: "CRCCWBGT", package: "rccwbgt")]
        )
    ]
)
