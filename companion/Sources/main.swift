import Foundation
import IOKit.hid
import IOKit.pwr_mgt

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

private let kHIDPageKeyboardOrKeypad: UInt32 = 0x07
private let kFKeyUsageMin: UInt32 = 0x6F
private let kFKeyUsageMax: UInt32 = 0x72

private func matchingRawHid(vid: Int, pid: Int) -> CFDictionary {
    [
        kIOHIDVendorIDKey: vid,
        kIOHIDProductIDKey: pid,
        kIOHIDPrimaryUsagePageKey: kRawUsagePage,
        kIOHIDPrimaryUsageKey: kRawUsage,
    ] as CFDictionary
}

private func effectiveUsagePage(for element: IOHIDElement) -> UInt32 {
    var el: IOHIDElement? = element
    while let cur = el {
        let p = IOHIDElementGetUsagePage(cur)
        if p != 0 { return p }
        el = IOHIDElementGetParent(cur)
    }
    return 0
}

private var managers: [IOHIDManager] = []

private let removalCallback: IOHIDDeviceCallback = { _, _, _, _ in
    fputs("hid-relay: device disconnected, exiting for restart\n", stderr)
    exit(0)
}

private func findDevice(vid: Int, pid: Int, label: String) -> IOHIDDevice? {
    let manager = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))
    IOHIDManagerSetDeviceMatching(manager, matchingRawHid(vid: vid, pid: pid))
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

private func sendMode(_ mode: UInt8, to trackball: IOHIDDevice, source: String) {
    var out = [UInt8](repeating: 0, count: kReportSize)
    out[0] = kRelayTo
    out[1] = kPointing
    out[2] = mode

    fputs("hid-relay: forwarding mode \(mode) to trackball (\(source))\n", stderr)

    let r = out.withUnsafeMutableBytes { ptr -> IOReturn in
        guard let base = ptr.baseAddress else { return kIOReturnError }
        return IOHIDDeviceSetReport(trackball, kIOHIDReportTypeOutput, 0, base, kReportSize)
    }
    if r != kIOReturnSuccess {
        fputs("hid-relay: IOHIDDeviceSetReport failed: \(r), exiting for restart\n", stderr)
        exit(0)
    }
}

private func forwardFromRawRelay(to trackball: IOHIDDevice, report: UnsafeMutablePointer<UInt8>, length: CFIndex) {
    let n = min(Int(length), kReportSize)
    guard n >= 3 else { return }
    if report[0] != kRelayFrom || report[1] != kPointing { return }
    sendMode(report[2], to: trackball, source: "RAW HID")
}

private func setupKeyboardFKeyRelay(trackball: IOHIDDevice) {
    let manager = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))
    IOHIDManagerSetDeviceMatching(manager, nil)
    IOHIDManagerScheduleWithRunLoop(manager, CFRunLoopGetCurrent(), CFRunLoopMode.defaultMode.rawValue)
    IOHIDManagerOpen(manager, IOOptionBits(kIOHIDOptionsTypeNone))

    let tbRef = Unmanaged.passUnretained(trackball).toOpaque()

    let valueCallback: IOHIDValueCallback = { context, result, sender, value in
        guard result == kIOReturnSuccess, let context = context else { return }
        guard let sender = sender else { return }
        let device = Unmanaged<IOHIDDevice>.fromOpaque(sender).takeUnretainedValue()
        guard IOHIDDeviceConformsTo(device, UInt32(kHIDPage_GenericDesktop), UInt32(kHIDUsage_GD_Keyboard)) else { return }

        let tb = Unmanaged<IOHIDDevice>.fromOpaque(context).takeUnretainedValue()

        let element = IOHIDValueGetElement(value)
        let page = effectiveUsagePage(for: element)
        let usage = IOHIDElementGetUsage(element)

        guard page == kHIDPageKeyboardOrKeypad else { return }
        guard usage >= kFKeyUsageMin && usage <= kFKeyUsageMax else { return }
        guard IOHIDValueGetIntegerValue(value) > 0 else { return }

        let mode = UInt8(usage - kFKeyUsageMin)
        sendMode(mode, to: tb, source: "F-key")
    }

    IOHIDManagerRegisterInputValueCallback(manager, valueCallback, tbRef)
    managers.append(manager)
    fputs("hid-relay: F20–F23 keyboard relay enabled\n", stderr)
}

private let kMsgSystemWillSleep:    UInt32 = 0xe0000280
private let kMsgCanSystemSleep:    UInt32 = 0xe0000270
private let kMsgSystemHasPoweredOn: UInt32 = 0xe0000300

private var powerRootPort: io_connect_t = 0

private func setupWakeHandler() {
    var portRef: IONotificationPortRef?
    var notifier: io_object_t = 0

    let callback: IOServiceInterestCallback = { _, _, messageType, messageArgument in
        switch messageType {
        case kMsgSystemWillSleep, kMsgCanSystemSleep:
            IOAllowPowerChange(powerRootPort, Int(bitPattern: messageArgument))
        case kMsgSystemHasPoweredOn:
            fputs("hid-relay: system woke from sleep, exiting for restart\n", stderr)
            exit(0)
        default:
            break
        }
    }

    powerRootPort = IORegisterForSystemPower(nil, &portRef, callback, &notifier)
    guard powerRootPort != 0, let port = portRef else {
        fputs("hid-relay: warning: could not register for wake notifications\n", stderr)
        return
    }
    CFRunLoopAddSource(
        CFRunLoopGetCurrent(),
        IONotificationPortGetRunLoopSource(port).takeUnretainedValue(),
        .defaultMode
    )
    fputs("hid-relay: registered for sleep/wake notifications\n", stderr)
}

func main() {
    guard let trackball = findDevice(vid: kTrackballVID, pid: kTrackballPID, label: "Trackball") else {
        exit(1)
    }

    setupKeyboardFKeyRelay(trackball: trackball)

    if let corne = findDevice(vid: kCorneVID, pid: kCornePID, label: "Corne") {
        IOHIDDeviceScheduleWithRunLoop(corne, CFRunLoopGetCurrent(), CFRunLoopMode.defaultMode.rawValue)

        let bufferPtr = UnsafeMutablePointer<UInt8>.allocate(capacity: kReportSize)
        bufferPtr.initialize(repeating: 0, count: kReportSize)

        let reportCallback: IOHIDReportCallback = { refcon, result, _, _, _, report, reportLength in
            guard result == kIOReturnSuccess, let refcon = refcon else { return }
            let tb = Unmanaged<IOHIDDevice>.fromOpaque(refcon).takeUnretainedValue()
            forwardFromRawRelay(to: tb, report: report, length: reportLength)
        }

        let tbRef = Unmanaged.passUnretained(trackball).toOpaque()
        IOHIDDeviceRegisterInputReportCallback(
            corne,
            bufferPtr,
            kReportSize,
            reportCallback,
            tbRef
        )
        fputs("hid-relay: Corne RAW HID relay enabled\n", stderr)
    } else {
        fputs("hid-relay: Corne not found — only F20–F23 relay active\n", stderr)
    }

    setupWakeHandler()
    fputs("hid-relay: relay → Trackball (Ctrl+C to quit)\n", stderr)
    CFRunLoopRun()
}

main()
