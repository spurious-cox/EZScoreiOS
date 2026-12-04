import Foundation
import UIKit

/// Runs the C scoring engine on a background thread and talks to it over pipes,
/// the same way the Mac app talks to its child process.
final class Engine: ObservableObject {
    @Published var output = ""
    @Published var running = false
    @Published var endedCount = 0      // counts engine sessions that have ended ('quit'), even a restart that ends at once
    @Published var history: [String] = []
    @Published var suggestion = ""          // a corrected command offered for resubmitting
    var pendingPrint: [String] = []          // text files waiting for the print sheet
    var onPrint: ((String) -> Void)?

    private var inPipe = Pipe()
    private var outPipe = Pipe()
    private var carry = ""
    private let maxOutput = 300_000

    let workDir: URL
    let homeDir: URL

    init() {
        let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        workDir = docs.appendingPathComponent("EZScoring", isDirectory: true)
        homeDir = workDir
        try? FileManager.default.createDirectory(at: workDir, withIntermediateDirectories: true)
        // the data folder used to be called .EZScore2: move it across once
        let oldData = workDir.appendingPathComponent(".EZScore2", isDirectory: true)
        let newData = workDir.appendingPathComponent(".EZScoring", isDirectory: true)
        if FileManager.default.fileExists(atPath: oldData.path),
           !FileManager.default.fileExists(atPath: newData.path) {
            try? FileManager.default.moveItem(at: oldData, to: newData)
        }
        // the data folder is now the visible "Meets" folder (the Files app hides dot folders): move it across once
        let data = workDir.appendingPathComponent("Meets", isDirectory: true)
        if FileManager.default.fileExists(atPath: newData.path),
           !FileManager.default.fileExists(atPath: data.path) {
            try? FileManager.default.moveItem(at: newData, to: data)
        }
        try? FileManager.default.createDirectory(at: data, withIntermediateDirectories: true)
        // leftovers from before the rename to EZScoring
        for old in [workDir, data] {
            try? FileManager.default.removeItem(at: old.appendingPathComponent("ezscoring2.hlp"))
        }
        // the help text must sit in the working directory
        if let src = Bundle.main.url(forResource: "ezscoring", withExtension: "hlp") {
            let dst = workDir.appendingPathComponent("ezscoring.hlp")
            try? FileManager.default.removeItem(at: dst)
            try? FileManager.default.copyItem(at: src, to: dst)
        }
        seedFolders()
        history = (try? String(contentsOf: historyURL, encoding: .utf8))?
            .split(separator: "\n").map(String.init) ?? []
        start()
    }

    /// Copies the bundled templates and examples into the data folder; a file that is
    /// already there (possibly edited) is left alone.
    private func seedFolders() {
        let fm = FileManager.default
        guard let seed = Bundle.main.url(forResource: "Seed", withExtension: nil) else { return }
        for sub in ["templates", "examples"] {
            let from = seed.appendingPathComponent(sub)
            let to = workDir.appendingPathComponent("Meets/\(sub)")
            try? fm.createDirectory(at: to, withIntermediateDirectories: true)
            for f in (try? fm.contentsOfDirectory(atPath: from.path)) ?? [] {
                let dst = to.appendingPathComponent(f)
                if !fm.fileExists(atPath: dst.path) {
                    try? fm.copyItem(at: from.appendingPathComponent(f), to: dst)
                }
            }
        }
    }

    private var historyURL: URL { workDir.appendingPathComponent("Meets/.history") }

    func start() {
        guard !running else { return }
        inPipe = Pipe()
        outPipe = Pipe()
        carry = ""
        running = true
        let inFd = inPipe.fileHandleForReading.fileDescriptor
        let outFd = outPipe.fileHandleForWriting.fileDescriptor
        let wd = workDir.path, hd = homeDir.path
        outPipe.fileHandleForReading.readabilityHandler = { [weak self] h in
            let d = h.availableData
            if d.isEmpty { return }
            let s = String(decoding: d, as: UTF8.self)
            DispatchQueue.main.async { self?.receive(s) }
        }
        let t = Thread { [weak self] in
            _ = ez_run(wd, hd, inFd, outFd)
            DispatchQueue.main.async {
                self?.outPipe.fileHandleForReading.readabilityHandler = nil
                self?.running = false
                self?.endedCount += 1
            }
        }
        t.stackSize = 16 * 1024 * 1024
        t.name = "EZScoring engine"
        t.start()
    }

    private func receive(_ chunk: String) {
        var text = carry + chunk
        carry = ""
        // a print job arrives as a line starting with \u{1}PRINT
        if text.contains("\u{1}") {
            if !text.hasSuffix("\n"), let r = text.range(of: "\u{1}", options: .backwards),
               !text[r.lowerBound...].contains("\n") {
                carry = String(text[r.lowerBound...])
                text = String(text[..<r.lowerBound])
            }
            var kept: [Substring] = []
            for line in text.split(separator: "\n", omittingEmptySubsequences: false) {
                if line.hasPrefix("\u{1}PRINT ") {
                    onPrint?(String(line.dropFirst(7)))
                } else if line.hasPrefix("\u{1}EDIT ") {
                    suggestion = String(line.dropFirst(6))
                } else { kept.append(line) }
            }
            text = kept.joined(separator: "\n")
        }
        // drop the system's own log lines that share stderr in a debugger session
        if text.contains(" EZScoring[") {
            text = text.split(separator: "\n", omittingEmptySubsequences: false)
                .filter { !$0.contains(" EZScoring[") && !$0.hasPrefix("CTFont") }
                .joined(separator: "\n")
        }
        output += text
        if output.count > maxOutput { output = String(output.suffix(maxOutput / 2)) }
    }

    func send(_ line: String) {
        if !running { start() }
        if !line.isEmpty, history.last != line {
            history.append(line)
            if history.count > 100 { history.removeFirst(history.count - 100) }
            try? history.joined(separator: "\n").write(to: historyURL, atomically: true, encoding: .utf8)
        }
        NotificationCenter.default.post(name: .ezFollow, object: nil)
        output += "\(line)\n"
        inPipe.fileHandleForWriting.write(Data((line + "\n").utf8))
    }

    func clear() { output = "" }

    private var dataDir: URL { workDir.appendingPathComponent("Meets") }
    private var templateDir: URL { dataDir.appendingPathComponent("templates") }

    private func files(in dir: URL) -> [URL] {
        let all = (try? FileManager.default.contentsOfDirectory(at: dir, includingPropertiesForKeys: nil)) ?? []
        return all.filter { ["ez", "ez2"].contains($0.pathExtension) }
            .sorted { $0.lastPathComponent < $1.lastPathComponent }
    }

    func meetFiles() -> [URL] { files(in: dataDir) }
    func templateFiles() -> [URL] { files(in: templateDir) }

    /// Copies a picked file into the meets folder or the templates folder.
    func importFile(_ url: URL, asTemplate: Bool) {
        let access = url.startAccessingSecurityScopedResource()
        defer { if access { url.stopAccessingSecurityScopedResource() } }
        let dir = asTemplate ? templateDir : dataDir
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        let dst = dir.appendingPathComponent(url.lastPathComponent)
        try? FileManager.default.removeItem(at: dst)
        let base = url.deletingPathExtension().lastPathComponent
        do {
            try FileManager.default.copyItem(at: url, to: dst)
            output += asTemplate
                ? "Imported template \(url.lastPathComponent). TEMplate \(base) starts a new meet from it.\n"
                : "Imported \(url.lastPathComponent). REAd \(base) loads it.\n"
        } catch { output += "Import failed: \(error.localizedDescription)\n" }
    }
}
