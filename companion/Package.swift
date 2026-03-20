// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "hid-relay",
    platforms: [.macOS(.v13)],
    targets: [
        .executableTarget(
            name: "hid-relay",
            path: "Sources"
        )
    ]
)
