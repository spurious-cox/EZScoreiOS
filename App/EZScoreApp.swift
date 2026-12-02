import SwiftUI

@main
struct EZScoreApp: App {
    @StateObject private var engine = Engine()
    @State private var splashActive = true    // the splash is up and takes the touch
    @State private var firstSplash = true     // startup splash (not yet dismissed once)
    var body: some Scene {
        WindowGroup {
            ZStack {
                Color(.systemBackground).ignoresSafeArea()
                ContentView().environmentObject(engine)
                SplashView(active: splashActive, first: firstSplash, onDismiss: dismissSplash)
                    .opacity(splashActive ? 1 : 0)
                    .animation(.easeInOut(duration: splashActive ? 1.0 : 3.0), value: splashActive)
                    .allowsHitTesting(splashActive)
                    .zIndex(1)
            }
            .onReceive(NotificationCenter.default.publisher(for: .ezSleep)) { _ in startScreenSaver() }
        }
    }

    private func startScreenSaver() {
        guard !splashActive else { return }
        UIApplication.shared.sendAction(#selector(UIResponder.resignFirstResponder),
                                        to: nil, from: nil, for: nil)
        splashActive = true
    }

    private func dismissSplash() {
        guard splashActive else { return }
        splashActive = false
        firstSplash = false
        DispatchQueue.main.asyncAfter(deadline: .now() + 3.0) {
            NotificationCenter.default.post(name: .ezFocus, object: nil)
        }
    }
}
