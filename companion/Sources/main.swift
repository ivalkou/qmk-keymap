import Foundation
import IOKit.hid

private let kRelayFrom: UInt8 = 0xCC
private let kRelayTo: UInt8 = 0xCD
private let kPointing: UInt8 = 0x0A

private let kCorneVID: Int = 0x4653
private let kCornePID: Int = 0x0001
private let kTrackballVID: Int = 0xE126
private let kTrackballPID: Int = 0x0090

private let kRawUsagePage: Int = 0xFF60
private let kRawUsage: Int = 0x61

private let kReportSize = 32

private func matching(vid: Int, pid: Int) -> CFDictionary {
    [
        kIOHIDVendorIDKey: vid,
        kIOHIDProductIDKey: pid,
        kIOHIDPrimaryUsagePageKey: kRawUsagePage,
        kIOHIDPrimaryUsageKey: kRawUsage,
    ] as CFDictionary
}

private var managers: [IOHIDManager] = []

private let removalCallback: IOHIDDeviceCallback = { context, result, sender, device in
    fputs("hid-relay: device disconnected, exiting for restart\n", stderr)
    exit(0)
}

private func findDevice(vid: Int, pid: Int, label: String) -> IOHIDDevice? {
    let manager = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))
    IOHIDManagerSetDeviceMatching(manager, matching(vid: vid, pid: pid))
    IOHIDManagerScheduleWithRunLoop(manager, CFRunLoopGetCurrent(), CFRunLoopMode.defaultMode.rawValue)
    IOHIDManagerOpen(manager, IOOptionBits(kIOHIDOptionsTypeNone))
    let set = IOHIDManagerCopyDevices(manager)
    guard let devices = set as? Set<IOHIDDevice>, let dev = devices.first else {
        fputs("hid-relay: \(label) not found (VID \(String(vid, radix: 16)) PID \(String(pid, radix: 16)))\n", stderr)
        return nil
    }
    IOHIDManagerRegisterDeviceRemovalCallback(manager, removalCallback, nil)
    managers.append(manager)
    return dev
}

private func forward(to trackball: IOHIDDevice, report: UnsafeMutablePointer<UInt8>, length: CFIndex) {
    let n = min(Int(length), kReportSize)
    guard n >= 3 else { return }
    if report[0] != kRelayFrom || report[1] != kPointing { return }
    var out = [UInt8](repeating: 0, count: kReportSize)
    for i in 0 ..< n {
        out[i] = report[i]
    }
    out[0] = kRelayTo

    fputs("hid-relay: forwarding mode \(out[2]) to trackball\n", stderr)

    let r = out.withUnsafeMutableBytes { ptr -> IOReturn in
        guard let base = ptr.baseAddress else { return kIOReturnError }
        return IOHIDDeviceSetReport(trackball, kIOHIDReportTypeOutput, 0, base, kReportSize)
    }
    if r != kIOReturnSuccess {
        fputs("hid-relay: IOHIDDeviceSetReport failed: \(r), exiting for restart\n", stderr)
        exit(0)
    }
}

func main() {
    guard let corne = findDevice(vid: kCorneVID, pid: kCornePID, label: "Corne") else {
        exit(1)
    }
    guard let trackball = findDevice(vid: kTrackballVID, pid: kTrackballPID, label: "Trackball") else {
        exit(1)
    }

    IOHIDDeviceScheduleWithRunLoop(corne, CFRunLoopGetCurrent(), CFRunLoopMode.defaultMode.rawValue)

    let bufferPtr = UnsafeMutablePointer<UInt8>.allocate(capacity: kReportSize)
    bufferPtr.initialize(repeating: 0, count: kReportSize)

    let callback: IOHIDReportCallback = { refcon, result, sender, reportType, reportID, report, reportLength in
        guard result == kIOReturnSuccess, let refcon = refcon else { return }
        let tb = Unmanaged<IOHIDDevice>.fromOpaque(refcon).takeUnretainedValue()
        forward(to: tb, report: report, length: reportLength)
    }

    let tbRef = Unmanaged.passUnretained(trackball).toOpaque()
    IOHIDDeviceRegisterInputReportCallback(
        corne,
        bufferPtr,
        kReportSize,
        callback,
        tbRef
    )

    fputs("hid-relay: relay Corne → Trackball (Ctrl+C to quit)\n", stderr)
    CFRunLoopRun()
}

main()
