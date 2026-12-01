import SwiftUI

@main
struct EZScoreApp: App {
    @StateObject private var engine = Engine()
    var body: some Scene {
        WindowGroup {
            ContentView().environmentObject(engine)
        }
    }
}
