import AppKit
import UniformTypeIdentifiers
import WebKit

@MainActor
final class LiveApp: NSObject, NSApplicationDelegate, NSWindowDelegate, WKNavigationDelegate,
                     WKUIDelegate, WKScriptMessageHandler {
    private let server = Process()
    private let lifetime = Pipe()
    private var stageURL: URL?
    private var window: NSWindow!
    private var web: WKWebView!
    private var audio: SystemAudio?
    private var quitting = false

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApp.appearance = NSAppearance(named: .darkAqua)
        installMenus()
        let frame = NSScreen.main?.visibleFrame ?? NSRect(x: 0, y: 0, width: 1280, height: 800)
        let bounds = NSRect(x: 0, y: 0, width: min(1360, frame.width * 0.92),
                            height: min(850, frame.height * 0.88))
        window = NSWindow(contentRect: bounds, styleMask: [.titled, .closable, .miniaturizable, .resizable],
                          backing: .buffered, defer: false)
        window.title = "Cloudy LIVE"
        window.backgroundColor = NSColor(srgbRed: 0.055, green: 0.047, blue: 0.10, alpha: 1)
        window.titlebarAppearsTransparent = true
        window.contentMinSize = NSSize(width: 820, height: 520)
        window.isReleasedWhenClosed = false
        window.delegate = self
        window.center()
        window.setFrameAutosaveName("LiveStage")
        let config = WKWebViewConfiguration()
        config.mediaTypesRequiringUserActionForPlayback = []
        config.userContentController.add(self, name: "cloudyLive")
        web = WKWebView(frame: bounds, configuration: config)
        web.navigationDelegate = self
        web.uiDelegate = self
        web.underPageBackgroundColor = window.backgroundColor
        window.contentView = web
        window.makeKeyAndOrderFront(nil)
        window.makeFirstResponder(web)
        NSApp.activate(ignoringOtherApps: true)
        startService()
    }

    private func startService() {
        let output = Pipe()
        server.executableURL = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers/node")
        server.currentDirectoryURL = Bundle.main.resourceURL
        server.arguments = ["macos/service.mjs"]
        server.environment = ["NODE_ENV": "production", "WS_NO_BUFFER_UTIL": "1",
                              "WS_NO_UTF_8_VALIDATE": "1"]
        server.standardInput = lifetime
        server.standardOutput = output
        server.terminationHandler = { _ in
            DispatchQueue.main.async { self.fail("本机服务已停止，请重新打开 Cloudy LIVE。") }
        }
        do {
            try server.run()
        } catch {
            return fail("启动本机服务失败。\n\(error.localizedDescription)")
        }
        DispatchQueue.global().async {
            let data = output.fileHandleForReading.availableData
            let line = String(decoding: data, as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
            DispatchQueue.main.async {
                guard !self.quitting, self.server.isRunning, let port = UInt16(line) else { return }
                let url = URL(string: "http://127.0.0.1:\(port)/")!
                self.stageURL = url
                self.web.load(URLRequest(url: url, cachePolicy: .reloadIgnoringLocalCacheData))
            }
        }
        DispatchQueue.main.asyncAfter(deadline: .now() + 12) {
            if self.stageURL == nil { self.fail("本机服务启动超时，请重新打开应用。") }
        }
    }

    private func fail(_ reason: String) {
        guard !quitting else { return }
        quitting = true
        let alert = NSAlert()
        alert.messageText = "无法打开舞台"
        alert.informativeText = reason
        alert.runModal()
        NSApp.terminate(nil)
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }

    func applicationWillTerminate(_ notification: Notification) {
        quitting = true
        audio?.stop()
        try? lifetime.fileHandleForWriting.close()
        if server.isRunning { server.terminate() }
    }

    func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction,
                 decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        let allowed = action.targetFrame?.isMainFrame == true && action.request.url == stageURL
        decisionHandler(allowed ? .allow : .cancel)
    }

    func webView(_ webView: WKWebView, didFailProvisionalNavigation navigation: WKNavigation!,
                 withError error: Error) {
        fail(error.localizedDescription)
    }

    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
        audio?.stop()
        audio = nil
        webView.reload()
    }

    func webView(_ webView: WKWebView, runOpenPanelWith parameters: WKOpenPanelParameters,
                 initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping ([URL]?) -> Void) {
        let picker = NSOpenPanel()
        picker.allowedContentTypes = [.audio]
        picker.allowsMultipleSelection = parameters.allowsMultipleSelection
        picker.prompt = "添加音乐"
        picker.beginSheetModal(for: window) { result in
            completionHandler(result == .OK ? picker.urls : nil)
        }
    }

    private func dispatch(_ event: String, _ values: [Float] = []) {
        guard web.url == stageURL, server.isRunning else { return }
        web.callAsyncJavaScript("window.cloudyMac?.(event, values)",
            arguments: ["event": event, "values": values], in: nil, in: .page, completionHandler: nil)
    }

    func userContentController(_ controller: WKUserContentController, didReceive message: WKScriptMessage) {
        guard message.frameInfo.isMainFrame, message.frameInfo.request.url == stageURL,
              web.url == stageURL, server.isRunning else { return }
        switch message.body as? String {
        case "fullscreen": window.toggleFullScreen(nil)
        case "capture":
            guard audio == nil else { return }
            let session = SystemAudio { [weak self] event, values in
                self?.dispatch(event, values)
                if event == "failed" { self?.audio = nil }
            }
            audio = session
            Task { await session.start() }
        case "stop":
            audio?.stop()
            audio = nil
        default: break
        }
    }

    func windowDidEnterFullScreen(_ notification: Notification) { dispatch("expanded") }
    func windowDidExitFullScreen(_ notification: Notification) { dispatch("windowed") }

    @objc private func command(_ sender: NSMenuItem) {
        if let action = sender.representedObject as? String { dispatch(action) }
    }

    private func installMenus() {
        let bar = NSMenu()
        func menu(_ name: String) -> NSMenu {
            let item = bar.addItem(withTitle: name, action: nil, keyEquivalent: "")
            let submenu = NSMenu(title: name)
            item.submenu = submenu
            return submenu
        }
        func stageItem(_ menu: NSMenu, _ title: String, _ key: String, _ event: String) {
            let item = menu.addItem(withTitle: title, action: #selector(command(_:)), keyEquivalent: key)
            item.target = self
            item.representedObject = event
        }
        let app = menu("Cloudy LIVE")
        app.addItem(withTitle: "关于 Cloudy LIVE", action: #selector(NSApplication.orderFrontStandardAboutPanel(_:)), keyEquivalent: "")
        stageItem(app, "演出设置…", ",", "settings")
        app.addItem(.separator())
        app.addItem(withTitle: "隐藏 Cloudy LIVE", action: #selector(NSApplication.hide(_:)), keyEquivalent: "h")
        app.addItem(withTitle: "退出 Cloudy LIVE", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
        let file = menu("文件")
        stageItem(file, "添加音乐…", "o", "open")
        stageItem(file, "选择音源…", "i", "source")
        file.addItem(withTitle: "关闭窗口", action: #selector(NSWindow.performClose(_:)), keyEquivalent: "w")
        let edit = menu("编辑")
        for (title, action, key) in [("撤销", "undo:", "z"), ("剪切", "cut:", "x"),
                                     ("拷贝", "copy:", "c"), ("粘贴", "paste:", "v"),
                                     ("全选", "selectAll:", "a")] {
            edit.addItem(withTitle: title, action: Selector(action), keyEquivalent: key)
        }
        let view = menu("演出")
        stageItem(view, "播放列表", "l", "queue")
        stageItem(view, "一起听", "j", "room")
        stageItem(view, "选择机位", "1", "camera")
        stageItem(view, "舞台色彩", "2", "color")
        view.addItem(.separator())
        view.addItem(withTitle: "切换全屏", action: #selector(NSWindow.toggleFullScreen(_:)),
                     keyEquivalent: "f").keyEquivalentModifierMask = [.command, .control]
        let windows = menu("窗口")
        windows.addItem(withTitle: "最小化", action: #selector(NSWindow.performMiniaturize(_:)), keyEquivalent: "m")
        windows.addItem(withTitle: "缩放", action: #selector(NSWindow.performZoom(_:)), keyEquivalent: "")
        NSApp.windowsMenu = windows
        NSApp.mainMenu = bar
    }
}

@main
enum Launcher {
    @MainActor static func main() {
        let app = NSApplication.shared
        let delegate = LiveApp()
        app.delegate = delegate
        app.setActivationPolicy(.regular)
        withExtendedLifetime(delegate) { app.run() }
    }
}
