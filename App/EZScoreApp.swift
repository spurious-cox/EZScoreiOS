import SwiftUI

@main
struct EZScoreApp: App {
    @StateObject private var engine = Engine()
    @State private var showSplash = true
    var body: some Scene {
        WindowGroup {
            ZStack {
                Color.black.ignoresSafeArea()
                if !showSplash {
                    ContentView().environmentObject(engine).transition(.opacity)
                }
                if showSplash {
                    SplashView()
                        .transition(.opacity)
                        .zIndex(1)
                        .onTapGesture { withAnimation(.easeOut(duration: 0.6)) { showSplash = false } }
                        .task {
                            try? await Task.sleep(nanoseconds: 3_000_000_000)
                            withAnimation(.easeOut(duration: 0.6)) { showSplash = false }
                        }
                }
            }
        }
    }
}
