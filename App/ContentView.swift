import SwiftUI
import UniformTypeIdentifiers

struct ContentView: View {
    @EnvironmentObject var engine: Engine
    @State private var line = ""
    @State private var histPos = 0
    @State private var importing = false
    @State private var exporting: URL?
    @State private var picked: URL?

    private let quick = ["?", "help", "d", "t", "e", "info", "save", "rotate"]

    var body: some View {
        VStack(spacing: 0) {
            OutputView(text: engine.output)
                .frame(maxWidth: .infinity, maxHeight: .infinity)   // fill the space and scroll inside it, not grow to the text's height
                .clipped()        // output stops at the status bar (time, date, battery) instead of scrolling under it
            Divider()
            ScrollView(.horizontal, showsIndicators: false) {
                HStack {
                    Button("<") { line = "< " }.buttonStyle(.bordered)
                    Button(">") { line = "> " }.buttonStyle(.bordered)
                    ForEach(quick, id: \.self) { c in
                        Button(c) { engine.send(c) }.buttonStyle(.bordered)
                    }
                    Divider().frame(height: 20)
                    Button("Import…") { importing = true }.buttonStyle(.bordered)
                    Menu("Export") {
                        Section("Meets") {
                            ForEach(engine.meetFiles(), id: \.self) { u in
                                Button(u.lastPathComponent) { exporting = u }
                            }
                        }
                        Section("Templates") {
                            ForEach(engine.templateFiles(), id: \.self) { u in
                                Button(u.lastPathComponent) { exporting = u }
                            }
                        }
                    }.buttonStyle(.bordered)
                    Button("Clear") { engine.clear() }.buttonStyle(.bordered)
                }.padding(.horizontal, 10).padding(.vertical, 6)
            }
            HStack {
                HStack(spacing: 8) {
                    Image(uiImage: UIImage(contentsOfFile: Bundle.main.path(forResource: "EZScoringMark", ofType: "jpg") ?? "") ?? UIImage())
                        .resizable().scaledToFit().frame(width: 24, height: 24)
                    CommandField(text: $line, onSubmit: submit, onStep: step)
                }
                .padding(.horizontal, 8).frame(height: 38)
                .overlay(RoundedRectangle(cornerRadius: 7).stroke(Color.secondary.opacity(0.5)))
                Button { step(-1) } label: { Image(systemName: "arrow.up") }
                    .buttonStyle(.bordered)
                Button { step(1) } label: { Image(systemName: "arrow.down") }
                    .buttonStyle(.bordered)
                Button("Send") { submit() }.buttonStyle(.borderedProminent)
            }.padding(10)
        }
        .onChange(of: engine.suggestion) { _, v in
            if !v.isEmpty { line = v; engine.suggestion = "" }
        }
        .onAppear {
            engine.onPrint = { path in PrintHelper.print(file: path) }
            histPos = engine.history.count
        }
        .fileImporter(isPresented: $importing, allowedContentTypes: [.data]) { r in
            if case .success(let u) = r { picked = u }
        }
        .confirmationDialog("Import \(picked?.lastPathComponent ?? "") as", isPresented: Binding(
            get: { picked != nil }, set: { if !$0 { picked = nil } }), titleVisibility: .visible) {
            Button("Meet") { if let u = picked { engine.importFile(u, asTemplate: false) }; picked = nil }
            Button("Template") { if let u = picked { engine.importFile(u, asTemplate: true) }; picked = nil }
            Button("Cancel", role: .cancel) { picked = nil }
        }
        .sheet(item: Binding(get: { exporting.map(ExportItem.init) }, set: { _ in exporting = nil })) { item in
            ShareSheet(url: item.url)
        }
    }

    private func submit() {
        let s = line.trimmingCharacters(in: .newlines)
        // unpublished command: bring up the screen saver now (not sent to the engine)
        if s.trimmingCharacters(in: .whitespaces).lowercased() == "sleep" {
            line = ""
            NotificationCenter.default.post(name: .ezSleep, object: nil)
            return
        }
        if historyCommand(s) { return }
        engine.send(s)
        line = ""
        histPos = engine.history.count
    }

    /// HIStory [n | text] lists the remembered commands, the newest (number 1) last, each with its
    /// number; % <n> puts that numbered command in the command field. Handled here because the history lives
    /// in the app; neither is remembered or sent to the engine.
    private func historyCommand(_ raw: String) -> Bool {
        let t = raw.trimmingCharacters(in: .whitespaces)
        let h = engine.history
        if t.hasPrefix("%") {
            let arg = t.dropFirst().trimmingCharacters(in: .whitespaces)
            if let n = Int(arg), n >= 1, n <= h.count {
                line = h[h.count - n]        // 1 is the newest
                histPos = h.count
            } else {
                engine.output += "\(t)\nNo history entry '\(arg)'. HIStory lists them.\n"
                line = ""
            }
            return true
        }
        let parts = t.split(separator: " ", maxSplits: 1, omittingEmptySubsequences: true)
        guard let w = parts.first?.lowercased(), w.count >= 3, "history".hasPrefix(w) else { return false }
        let rest = parts.count > 1 ? parts[1].trimmingCharacters(in: .whitespaces) : ""
        var idx = Array(h.indices)                 // oldest first: number 1 ends up at the bottom
        if let n = Int(rest) {
            idx = Array(idx.suffix(max(0, n)))
        } else if !rest.isEmpty {
            idx = idx.filter { h[$0].range(of: rest, options: .caseInsensitive) != nil }
        }
        var out = "\(t)\n"
        if idx.isEmpty { out += (rest.isEmpty || Int(rest) != nil) ? "History is empty.\n" : "No history entries match '\(rest)'.\n" }
        for i in idx { out += String(format: "%4d  %@\n", h.count - i, h[i]) }
        engine.output += out
        line = ""
        return true
    }

    private func step(_ d: Int) {
        let h = engine.history
        guard !h.isEmpty else { return }
        histPos = max(0, min(h.count, histPos + d))
        line = histPos < h.count ? h[histPos] : ""
    }
}

/// The scrolling output as a read-only UIKit text view, so a long press selects words and lines
/// (drag the handles, then Copy), unlike SwiftUI's Text, which can only copy the whole block.
struct OutputView: UIViewRepresentable {
    let text: String

    final class Coordinator: NSObject, UITextViewDelegate {
        var following = true            // true while the view shows the end of the output
        var force = false               // a command was just sent: show the end whatever the scroll position
        var moving = false              // we are scrolling it ourselves: ignore the scroll callbacks
        var observer: NSObjectProtocol?
        deinit { if let o = observer { NotificationCenter.default.removeObserver(o) } }
        func scrollViewDidScroll(_ s: UIScrollView) {
            if moving { return }
            following = s.contentOffset.y >= s.contentSize.height - s.bounds.height - 60
        }
    }

    func makeCoordinator() -> Coordinator { Coordinator() }

    func makeUIView(context: Context) -> UITextView {
        let v = UITextView()
        v.isEditable = false
        v.isSelectable = true
        v.alwaysBounceVertical = true
        v.backgroundColor = .clear
        v.font = UIFont.monospacedSystemFont(ofSize: 15, weight: .regular)
        v.textColor = .label
        v.textContainerInset = UIEdgeInsets(top: 10, left: 6, bottom: 10, right: 6)
        v.delegate = context.coordinator
        v.setContentCompressionResistancePriority(.defaultLow, for: .vertical)
        v.setContentHuggingPriority(.defaultLow, for: .vertical)
        let c = context.coordinator
        c.observer = NotificationCenter.default.addObserver(forName: .ezFollow, object: nil, queue: .main) { _ in
            c.force = true              // sending a command always brings the end into view
        }
        return v
    }

    func updateUIView(_ v: UITextView, context: Context) {
        guard v.text != text else { return }
        let c = context.coordinator
        let follow = c.following || c.force      // decided before the new text changes the scroll position
        c.force = false
        c.moving = true
        v.text = text
        guard follow else { c.moving = false; return }
        // measure after the new text is laid out, then go to the end
        DispatchQueue.main.async {
            v.layoutManager.ensureLayout(for: v.textContainer)
            let end = max(-v.adjustedContentInset.top,
                          v.contentSize.height - v.bounds.height + v.adjustedContentInset.bottom)
            v.setContentOffset(CGPoint(x: 0, y: end), animated: false)
            c.following = true
            c.moving = false
        }
    }
}

struct ExportItem: Identifiable { let url: URL; var id: URL { url } }

struct ShareSheet: UIViewControllerRepresentable {
    let url: URL
    func makeUIViewController(context: Context) -> UIActivityViewController {
        UIActivityViewController(activityItems: [url], applicationActivities: nil)
    }
    func updateUIViewController(_ vc: UIActivityViewController, context: Context) {}
}

enum PrintHelper {
    /// Shows the system print sheet for a text report the engine produced.
    static func print(file path: String) {
        DispatchQueue.main.async {
            let info = UIPrintInfo(dictionary: nil)
            info.outputType = .general
            info.jobName = "EZScoring"
            // label sheets arrive as a PDF: print it as is, at actual size
            if let data = try? Data(contentsOf: URL(fileURLWithPath: path)), data.starts(with: Array("%PDF".utf8)) {
                let pc = UIPrintInteractionController.shared
                pc.printInfo = info
                pc.printingItem = data
                pc.present(animated: true) { _, _, _ in try? FileManager.default.removeItem(atPath: path) }
                return
            }
            guard let text = try? String(contentsOfFile: path, encoding: .isoLatin1) else { return }
            let fmt = UISimpleTextPrintFormatter(text: text)
            fmt.font = UIFont.monospacedSystemFont(ofSize: 7.5, weight: .regular)
            fmt.perPageContentInsets = UIEdgeInsets(top: 30, left: 24, bottom: 30, right: 24)
            let pc = UIPrintInteractionController.shared
            pc.printInfo = info
            pc.printFormatter = fmt
            pc.present(animated: true) { _, _, _ in try? FileManager.default.removeItem(atPath: path) }
        }
    }
}

/// A plain UIKit text field: no smart quotes or dashes (the engine needs straight
/// quotes), no autocorrect, and the hardware up/down arrows walk the history.
struct CommandField: UIViewRepresentable {
    @Binding var text: String
    var onSubmit: () -> Void
    var onStep: (Int) -> Void

    final class Field: UITextField {
        var onStep: ((Int) -> Void)?
        override var keyCommands: [UIKeyCommand]? {
            [UIKeyCommand(input: UIKeyCommand.inputUpArrow, modifierFlags: [], action: #selector(up)),
             UIKeyCommand(input: UIKeyCommand.inputDownArrow, modifierFlags: [], action: #selector(down))]
        }
        @objc func up() { onStep?(-1) }
        @objc func down() { onStep?(1) }
    }

    func makeUIView(context: Context) -> Field {
        let f = Field()
        f.delegate = context.coordinator
        f.placeholder = "type a command - 'help' lists them all"
        f.font = UIFont.monospacedSystemFont(ofSize: 17, weight: .regular)
        f.autocapitalizationType = .none
        f.autocorrectionType = .no
        f.spellCheckingType = .no
        f.smartQuotesType = .no
        f.smartDashesType = .no
        f.smartInsertDeleteType = .no
        f.returnKeyType = .send
        f.clearButtonMode = .whileEditing
        f.onStep = onStep
        f.addTarget(context.coordinator, action: #selector(Coordinator.changed(_:)), for: .editingChanged)
        context.coordinator.focusObserver = NotificationCenter.default.addObserver(
            forName: .ezFocus, object: nil, queue: .main) { [weak f] _ in f?.becomeFirstResponder() }
        return f
    }

    func updateUIView(_ f: Field, context: Context) {
        if f.text != text { f.text = text }
        f.onStep = onStep
        context.coordinator.parent = self
    }

    func makeCoordinator() -> Coordinator { Coordinator(self) }

    final class Coordinator: NSObject, UITextFieldDelegate {
        var parent: CommandField
        var focusObserver: NSObjectProtocol?
        init(_ p: CommandField) { parent = p }
        deinit { if let o = focusObserver { NotificationCenter.default.removeObserver(o) } }
        @objc func changed(_ f: UITextField) { parent.text = f.text ?? "" }
        func textFieldShouldReturn(_ f: UITextField) -> Bool {
            parent.onSubmit()
            f.text = ""
            return false   // keep the keyboard up
        }
    }
}
