import SwiftUI

@main
struct EZScoreApp: App {
    @StateObject private var engine = Engine()
    @State private var showSplash = true     // the splash is up
    @State private var started = false       // the command window has been shown once
    var body: some Scene {
        WindowGroup {
            ZStack {
                Color(.systemBackground).ignoresSafeArea()
                if started {
                    ContentView().environmentObject(engine).transition(.opacity)
                }
                if showSplash {
                    SplashView(onDismiss: dismissSplash)
                        .transition(.opacity)
                        .zIndex(1)
                }
            }
            .task {
                // screen saver: bring the splash back after a period of inactivity
                try? await Task.sleep(nanoseconds: 500_000_000)
                IdleMonitor.shared.install()
                while !Task.isCancelled {
                    try? await Task.sleep(nanoseconds: 1_000_000_000)
                    if started && !showSplash && IdleMonitor.shared.idle > IdleMonitor.timeout {
                        UIApplication.shared.sendAction(#selector(UIResponder.resignFirstResponder),
                                                        to: nil, from: nil, for: nil)
                        withAnimation(.easeInOut(duration: 1.0)) { showSplash = true }
                    }
                }
            }
        }
    }

    private func dismissSplash() {
        guard showSplash else { return }
        IdleMonitor.shared.touch()
        withAnimation(.easeInOut(duration: 1.8)) { started = true; showSplash = false }
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.6) {
            NotificationCenter.default.post(name: .ezFocus, object: nil)
        }
    }
}
