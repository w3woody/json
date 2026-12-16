// swift-tools-version: 6.4
// The swift-tools-version declares the minimum version of Swift required to build this package.

import PackageDescription

let package = Package(
    name: "ResilientJSON",
    products: [
        // Products define the executables and libraries a package produces, making them visible to other packages.
        .library(
            name: "ResilientJSON",
            targets: ["ResilientJSON"]
        ),
    ],
    targets: [
        // Targets are the basic building blocks of a package, defining a module or a test suite.
        // Targets can depend on other targets in this package and products from dependencies.
        .target(
            name: "ResilientJSON",
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
            ],
        ),
        // C++ helpers for the test target. These exercise the parser
        // extension point and the stream plumbing that Swift's C++
        // interop cannot express directly: upcasts between stream
        // classes, downcasts across the JSONNode hierarchy, and the
        // fluent JSONBuilder interface.
        .target(
            name: "ResilientJSONTestSupport",
            dependencies: ["ResilientJSON"],
            path: "Tests/ResilientJSONTestSupport",
        ),
        .testTarget(
            name: "ResilientJSONTests",
            dependencies: ["ResilientJSON", "ResilientJSONTestSupport"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ],
        ),
    ],
	cxxLanguageStandard: .cxx17
)
