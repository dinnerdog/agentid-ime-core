import Foundation
import CryptoKit

/// This offer never enters DecodeResult. Only the user-facing list may show it.
struct Mobile25Offer: Equatable {
    let word: String
    let spelling: String
    let prefix: Bool
    var badge: String { prefix ? "补全" : "同音" }
    func canPlace(in words: [PinyinCandidate], code: String, automatic: PinyinCandidate?) -> Bool {
        guard words.count >= 2, word.utf16.count == 2, Self.hanTail(word) == word,
              (prefix ? spelling.count > code.count && spelling.hasPrefix(code) : spelling == code),
              WordReadings71.bundled.matches(word, code: spelling), automatic?.text != word,
              !words.prefix(2).contains(where: { $0.text == word }) else { return false }
        // Never relocate a protected third choice or reinterpret a duplicate
        // that stands for partial input, corrections or a personal phrase.
        if words.count > 2 {
            let old = words[2]
            guard !old.isCustom, !old.touchAssisted, old.correctedSpelling == nil,
                  old.receipt58?.boosted != true, old != automatic else { return false }
        }
        return !words.contains { item in
            item.text == word && (item.isCustom || item.touchAssisted || item.correctedSpelling != nil ||
                item.receipt58?.boosted == true || item.kind == .easter || item.kind == .literal ||
                item.kind == .segment || (item.consumed > 0 && item.consumed != code.utf16.count) ||
                (prefix && item.kind == .exact && !item.tentativeSpelling))
        }
    }
    static func hanTail(_ context: String) -> String {
        let suffix = context.utf16.reversed().prefix(16).prefix { (0x4e00...0x9fff).contains($0) }
        return String(decoding: suffix.reversed(), as: UTF16.self)
    }
}

private final class Mobile25Ticket: @unchecked Sendable {
    private let lock = NSLock()
    private var live = true
    var active: Bool { lock.lock(); defer { lock.unlock() }; return live }
    func cancel() { lock.lock(); live = false; lock.unlock() }
}

/// Owned only by the single serial queue. No typed data is written to disk.
private final class Mobile25Worker: @unchecked Sendable {
    private var handle: UnsafeMutableRawPointer?
    private var table: Data?
    private var checked: Bool?
    private var coolUntil: TimeInterval = 0
    private static let mib: UInt64 = 1 << 20
    private static let manifestDigest = "9af9ac5e949263ac2572939b34615a120a65deed969c83f295855a0463a8b348"
    private static let prefixDigest = "874261e1b7620224951095bce85369d8fe20474295a4ed1b9774aa2cc68a3dd2"
    private static func hex(_ digest: SHA256.Digest) -> String {
        digest.map { String(format: "%02x", $0) }.joined()
    }
    // Stream read-only packaged bytes. Never hash or serialize a user request.
    private static func validate(_ root: URL, scope: Mobile25Ticket) throws -> Bool {
        let manifest = try Data(contentsOf: root.appendingPathComponent("integrity.sha256"))
        guard hex(SHA256.hash(data: manifest)) == manifestDigest else { return false }
        let lines = String(decoding: manifest, as: UTF8.self).split(separator: "\n")
        guard lines.count == 17 else { return false }
        for line in lines {
            let parts = line.split(separator: " ")
            guard parts.count == 2, scope.active else { return false }
            let file = try FileHandle(forReadingFrom: root.appendingPathComponent(String(parts[1])))
            defer { try? file.close() }
            var hash = SHA256()
            while scope.active {
                let block = try autoreleasepool { try file.read(upToCount: 128 * 1024) }
                guard let block, !block.isEmpty else { break }
                hash.update(data: block)
            }
            guard scope.active, hex(hash.finalize()) == String(parts[0]) else { return false }
        }
        return true
    }
    func release(pressure: Bool) {
        if let handle { aid25_reset(handle); aid25_close(handle) }
        handle = nil
        table = nil
        if pressure { coolUntil = ProcessInfo.processInfo.systemUptime + 30 }
    }
    private func ready(_ scope: Mobile25Ticket) -> Bool {
        guard scope.active, ProcessInfo.processInfo.systemUptime >= coolUntil else { return false }
        if handle != nil {
            guard aid25_ios_headroom() >= 16 * Self.mib else { release(pressure: true); return false }
            return true
        }
        // Admission uses the live extension budget, never system-wide free RAM.
        // A rejected start leaves the whole original decoder available.
        guard aid25_ios_headroom() >= 80 * Self.mib,
              let root = Bundle.main.url(forResource: "assets", withExtension: nil) else { return false }
        if checked == nil {
            let valid = (try? Self.validate(root, scope: scope)) == true
            guard scope.active else { return false }
            checked = valid
        }
        guard checked == true, scope.active, aid25_ios_headroom() >= 80 * Self.mib else { return false }
        handle = aid25_open(root.path)
        guard handle != nil, aid25_ios_headroom() >= 16 * Self.mib else {
            release(pressure: true); return false
        }
        return scope.active
    }
    func confirm(_ code: String, _ word: String, _ left: String, scope: Mobile25Ticket) {
        guard ready(scope), let handle else { return }
        _ = aid25_tap(handle, code, word, left)
    }
    func step() { if let handle { aid25_step(handle) } }
    func undo() { if let handle { _ = aid25_undo(handle) } }
    func offer(_ code: String, left: String, homophones: Bool, prefix: Bool,
               scope: Mobile25Ticket, request: Mobile25Ticket) -> Mobile25Offer? {
        guard scope.active, request.active, ProcessInfo.processInfo.systemUptime >= coolUntil else { return nil }
        // A lesson has to exist. Typing a new spelling alone never loads V25.
        if homophones, left.utf16.count >= 5, handle != nil, ready(scope), let handle {
            var bytes = [CChar](repeating: 0, count: 16)
            if aid25_hint(handle, code, left, &bytes) == 1, bytes.last == 0 {
                return Mobile25Offer(word: String(cString: bytes), spelling: code, prefix: false)
            }
        }
        guard prefix, scope.active, request.active, code.utf8.count <= 11,
              aid25_ios_headroom() >= 8 * Self.mib else { return nil }
        if table == nil, let url = Bundle.main.url(forResource: "shared", withExtension: "cdp", subdirectory: "Prefix23"),
           let bytes = try? Data(contentsOf: url, options: .alwaysMapped),
           bytes.count == 1_187_740, Self.hex(SHA256.hash(data: bytes)) == Self.prefixDigest {
            table = bytes
        }
        guard let table else { return nil }
        var word = [UInt16](repeating: 0, count: 2)
        var spelling = [CChar](repeating: 0, count: 16)
        let found = table.withUnsafeBytes { (data: UnsafeRawBufferPointer) in
            aid25_ios_prefix(data.baseAddress, data.count, left.utf16.last ?? 0, code, &word, &spelling)
        }
        guard found == 1, spelling.last == 0 else { return nil }
        return Mobile25Offer(word: String(decoding: word, as: UTF16.self),
                             spelling: String(cString: spelling), prefix: true)
    }
}

/// Scope cancellation is immediate. All native calls, including destruction,
/// remain ordered behind any in-flight work and cannot block keyboard events.
@MainActor
final class Mobile25Lane {
    private let queue = DispatchQueue(label: "AgentID.local.hints", qos: .userInitiated)
    private let worker = Mobile25Worker()
    private var scope = Mobile25Ticket()
    private var request: Mobile25Ticket?
    deinit {
        scope.cancel()
        queue.async { [worker] in worker.release(pressure: false) }
    }
    func cancel() { request?.cancel(); request = nil }
    func reset(pressure: Bool = false) {
        cancel(); scope.cancel(); scope = Mobile25Ticket()
        queue.async { [worker] in worker.release(pressure: pressure) }
    }
    func step() {
        queue.async { [worker, scope] in if scope.active { worker.step() } }
    }
    func confirm(code: String, word: String, left: String) -> () -> Void {
        queue.async { [worker, scope] in worker.confirm(code, word, left, scope: scope) }
        return { [queue, worker, scope] in
            queue.async { if scope.active { worker.undo() } }
        }
    }
    func lookup(code: String, left: String, homophones: Bool, prefix: Bool,
                deliver: @escaping @MainActor (Mobile25Offer) -> Void) {
        cancel()
        let ticket = Mobile25Ticket()
        request = ticket
        queue.async { [worker, scope] in
            guard let result = worker.offer(code, left: left, homophones: homophones, prefix: prefix,
                                            scope: scope, request: ticket) else { return }
            DispatchQueue.main.async {
                guard scope.active, ticket.active else { return }
                deliver(result)
            }
        }
    }
}
