import UIKit

extension Notification.Name {
    static let ezFocus = Notification.Name("EZFocusCommand")   // put the cursor back in the command field
    static let ezSleep = Notification.Name("EZSleep")          // show the screen saver now
}

// Tracks the last time the user did anything, so the splash can return as a
// screen saver. Touches anywhere in the window count; typing and engine output
// are reported by ContentView.
final class IdleMonitor {
    static let shared = IdleMonitor()
    static let timeout: TimeInterval = 300      // seconds of inactivity before the splash returns
    private var last = Date()
    private var installed = false

    func touch() { last = Date() }
    var idle: TimeInterval { Date().timeIntervalSince(last) }

    // Adds a passive touch recognizer to the app's window (it never takes a touch).
    func install() {
        guard !installed else { return }
        let window = UIApplication.shared.connectedScenes
            .compactMap { $0 as? UIWindowScene }.flatMap { $0.windows }.first
        guard let w = window else { return }
        let spy = TouchSpy(target: nil, action: nil)
        spy.cancelsTouchesInView = false
        spy.delaysTouchesBegan = false
        spy.delaysTouchesEnded = false
        w.addGestureRecognizer(spy)
        installed = true
    }
}

private final class TouchSpy: UIGestureRecognizer {
    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent) {
        IdleMonitor.shared.touch()
        state = .failed
    }
}
