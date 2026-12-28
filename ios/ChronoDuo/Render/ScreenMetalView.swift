import QuartzCore
import SwiftUI
import UIKit

/// Native Metal layer host for nativeshvc's Metal renderer + Chrono Duo's CRT post-pass.
struct ScreenMetalView: UIViewRepresentable {
    let bridge: CTEngineBridge
    let crtFilter: CRTFilter
    let crtFlags: Int32

    func makeUIView(context: Context) -> DuoMetalHostView {
        let view = DuoMetalHostView(bridge: bridge)
        bridge.setCRTMode(crtFilter.shaderMode, flags: crtFlags)
        return view
    }

    func updateUIView(_ uiView: DuoMetalHostView, context: Context) {
        uiView.bridge = bridge
        bridge.setCRTMode(crtFilter.shaderMode, flags: crtFlags)
        uiView.syncLayerSizeIfNeeded()
    }

    static func dismantleUIView(_ uiView: DuoMetalHostView, coordinator: ()) {
        uiView.detachIfCurrent()
    }
}

final class DuoMetalHostView: UIView {
    override class var layerClass: AnyClass { CAMetalLayer.self }

    var bridge: CTEngineBridge
    private var lastPixelSize: CGSize = .zero
    private var lastPointSize: CGSize = .zero
    private var lastScale: CGFloat = 0
    private var attached = false

    private var metalLayer: CAMetalLayer { layer as! CAMetalLayer }

    init(bridge: CTEngineBridge) {
        self.bridge = bridge
        super.init(frame: .zero)
        backgroundColor = .black
        isUserInteractionEnabled = false
        metalLayer.pixelFormat = .bgra8Unorm
        metalLayer.framebufferOnly = false
        metalLayer.magnificationFilter = .nearest
        metalLayer.isOpaque = true
    }

    @available(*, unavailable)
    required init?(coder: NSCoder) { fatalError() }

    override func didMoveToWindow() {
        super.didMoveToWindow()
        if window != nil {
            syncLayerSizeIfNeeded(forceAttach: true)
        }
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        syncLayerSizeIfNeeded(forceAttach: !attached)
    }

    func syncLayerSizeIfNeeded(forceAttach: Bool = false) {
        let sc = window?.windowScene?.screen.nativeScale ?? UIScreen.main.nativeScale
        let scale = sc > 0 ? sc : 1.0
        let b = bounds.size
        guard b.width >= 1, b.height >= 1 else { return }

        contentScaleFactor = scale
        metalLayer.contentsScale = scale
        let want = CGSize(width: floor(b.width * scale + 0.5),
                          height: floor(b.height * scale + 0.5))
        guard want.width >= 1, want.height >= 1 else { return }

        if !CGSizeEqualToSize(metalLayer.drawableSize, want) {
            metalLayer.drawableSize = want
        }

        if forceAttach || !attached {
            attached = true
            lastPixelSize = want
            lastPointSize = b
            lastScale = scale
            bridge.attachMetalLayer(metalLayer,
                                    pixelWidth: Int(want.width),
                                    pixelHeight: Int(want.height),
                                    pointWidth: b.width,
                                    pointHeight: b.height,
                                    scale: scale)
        } else if !CGSizeEqualToSize(want, lastPixelSize)
                    || !CGSizeEqualToSize(b, lastPointSize)
                    || abs(scale - lastScale) > 0.01 {
            lastPixelSize = want
            lastPointSize = b
            lastScale = scale
            bridge.resizeMetalLayerPixelWidth(Int(want.width),
                                              pixelHeight: Int(want.height),
                                              pointWidth: b.width,
                                              pointHeight: b.height,
                                              scale: scale)
        }
    }

    func detachIfCurrent() {
        attached = false
    }
}
