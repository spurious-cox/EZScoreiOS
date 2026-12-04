import SwiftUI

// Startup splash and screen saver: the artwork with the app name, version and a
// prompt. In landscape the artwork fills the screen under a dark gradient; in
// portrait it is shown whole with the text below it. A tap or a key press
// dismisses it (the app fades it out).
struct SplashView: View {
    var active: Bool
    var first: Bool
    var quitting = false            // shown after 'quit': tells the user to swipe up to exit
    var onDismiss: () -> Void

    private var version: String {
        Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString") as? String ?? ""
    }
    private var art: UIImage {
        UIImage(contentsOfFile: Bundle.main.path(forResource: "Splash", ofType: "webp") ?? "") ?? UIImage()
    }
    private var titles: some View {
        VStack(spacing: 6) {
            Text("EZScoring").font(.system(size: 54, weight: .bold))
            Text("Meet Competitions").font(.system(size: 28, weight: .medium))
            Text("Version \(version)").font(.system(size: 15)).opacity(0.8).padding(.top, 4)
            Text(quitting ? "Touch to resume match" : (first ? "Touch the screen to begin" : "Touch the screen to continue"))
                .font(.system(size: 22, weight: .semibold)).padding(.top, 22)
            if quitting {
                Text("Swipe up from the bottom to close")
                    .font(.system(size: 22, weight: .semibold)).padding(.top, 4)
            }
        }
        .foregroundColor(.white).shadow(color: .black.opacity(0.8), radius: 6)
    }
    var body: some View {
        GeometryReader { g in
            ZStack {
                Color.black
                if g.size.height > g.size.width {
                    VStack(spacing: 28) {
                        Image(uiImage: art).resizable().scaledToFit()
                        titles
                    }
                } else {
                    Image(uiImage: art).resizable().scaledToFill()
                        .frame(width: g.size.width, height: g.size.height).clipped()
                    LinearGradient(colors: [.clear, .black.opacity(0.75)], startPoint: .center, endPoint: .bottom)
                    VStack { Spacer(); titles.padding(.bottom, 40) }
                }
                if active { KeyCatcher(onKey: onDismiss).allowsHitTesting(false) }
            }
        }
        .ignoresSafeArea()
        .contentShape(Rectangle())
        .onTapGesture { onDismiss() }
    }
}

// An invisible view that takes keyboard focus so a hardware key press dismisses the splash.
private struct KeyCatcher: UIViewRepresentable {
    var onKey: () -> Void
    final class V: UIView {
        var onKey: (() -> Void)?
        override var canBecomeFirstResponder: Bool { true }
        override func didMoveToWindow() {
            super.didMoveToWindow()
            if window != nil { DispatchQueue.main.async { self.becomeFirstResponder() } }
        }
        override func pressesBegan(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
            onKey?()
        }
    }
    func makeUIView(context: Context) -> V { let v = V(); v.onKey = onKey; return v }
    func updateUIView(_ v: V, context: Context) { v.onKey = onKey }
}
