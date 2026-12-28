import SwiftUI
import UniformTypeIdentifiers

struct RootView: View {
    @Bindable var session: EmulatorSession
    @Environment(\.scenePhase) private var scenePhase

    @State private var coverFocusCompanion = false
    @State private var showCompactCompanion = false

    var body: some View {
        GeometryReader { geo in
            // Test switches:
            // -ChronoDuoCover 1 forces the cover screen layout
            // -ChronoDuoPreview 1 simulates the inner display (669x951 portrait clamshell)
            // -ChronoDuoPreviewSize WxH simulates any screen size (e.g. 951x669)
            let forcedCover = UserDefaults.standard.bool(forKey: "ChronoDuoCover")
            let preview = UserDefaults.standard.bool(forKey: "ChronoDuoPreview")
            let custom = UserDefaults.standard.string(forKey: "ChronoDuoPreviewSize")?
                .split(separator: "x").compactMap { Double($0) }
            let isSimulatedSize = preview || custom?.count == 2
            let size: CGSize = custom?.count == 2
                ? CGSize(width: custom![0], height: custom![1])
                : preview ? CGSize(width: 669, height: 951) : geo.size
            let topInset: CGFloat = isSimulatedSize ? 0 : geo.safeAreaInsets.top
            let leadingInset: CGFloat = isSimulatedSize ? 0 : geo.safeAreaInsets.leading
            let trailingInset: CGFloat = isSimulatedSize ? 0 : geo.safeAreaInsets.trailing
            let isCover = forcedCover || DuoDevice.isCover(size)
            let isLandscape = size.width > size.height
            let isUnfoldedInner = !isCover && min(size.width, size.height) >= DuoDevice.coverLimit
            let isCompactPortrait = !isUnfoldedInner && !isLandscape
            let isCompactLandscape = !isUnfoldedInner && isLandscape
            let isUnfoldedLandscape = isUnfoldedInner && isLandscape

            ZStack {
                Color.black.ignoresSafeArea()

                HingeSensorView(observer: session.hinge)
                    .frame(width: 1, height: 1)
                    .allowsHitTesting(false)

                if session.isConvertingROM {
                    convertingRomOverlay(progress: session.conversionProgress)
                        .padding(.top, topInset)
                } else if !session.isRunning {
                    RomPickerView(session: session, compact: isCover || size.width < 460)
                        .padding(.top, topInset)
                } else if isUnfoldedInner && !isLandscape {
                    // iPhone Duo Unfolded Portrait / Clamshell — Nintendo DS layout
                    unfoldedPortraitLayout(size: size, topInset: topInset)
                } else if isUnfoldedInner && isLandscape {
                    // iPhone Duo Unfolded Landscape — centered handheld stage with left/right control flanks
                    unfoldedLandscapeLayout(
                        size: size,
                        topInset: topInset,
                        leadingInset: leadingInset,
                        trailingInset: trailingInset
                    )
                } else if isLandscape {
                    // Cover screen or slab iPhone in landscape: zero-overlap full-width game + slim bottom rail
                    compactLandscapeLayout(
                        size: size,
                        leadingInset: leadingInset,
                        trailingInset: trailingInset
                    )
                } else {
                    // Cover screen or slab iPhone in portrait
                    compactPortraitLayout(size: size, topInset: topInset)
                }

                if session.presentResumePrompt {
                    resumePromptOverlay(
                        size: size,
                        topInset: topInset,
                        isUnfoldedInner: isUnfoldedInner,
                        isLandscape: isLandscape
                    )
                    .transition(.opacity)
                }

                if let banner = session.statusBanner {
                    VStack {
                        Text(banner)
                            .font(.system(size: 13, weight: .semibold))
                            .foregroundStyle(.white)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 8)
                            .background(.ultraThinMaterial, in: Capsule())
                            .overlay(Capsule().stroke(Color.white.opacity(0.2), lineWidth: 1))
                            .padding(.top, max(12, topInset + 4))
                        Spacer()
                    }
                    .transition(.move(edge: .top).combined(with: .opacity))
                    .allowsHitTesting(false)
                }
            }
            .frame(width: size.width, height: size.height)
            .scaleEffect(isSimulatedSize
                         ? min(geo.size.width / size.width, geo.size.height / size.height)
                         : 1.0)
            .frame(width: geo.size.width, height: geo.size.height)
            .onChange(of: geo.size, initial: true) { _, newSize in
                DuoDevice.recordScreenSize(newSize)
            }
            .onChange(of: isCompactPortrait, initial: true) { _, compact in
                session.noteCompactPortrait(compact)
            }
            .onChange(of: isCompactLandscape, initial: true) { _, compactLand in
                session.noteCompactLandscape(compactLand)
            }
            .onChange(of: isUnfoldedLandscape, initial: true) { _, unfoldedLand in
                session.noteUnfoldedLandscape(unfoldedLand)
            }
        }
        .ignoresSafeArea()
        .background(Color.black.ignoresSafeArea())
        .statusBarHidden()
        .persistentSystemOverlays(.hidden)
        .defersSystemGestures(on: .all)
        .onChange(of: scenePhase) { _, phase in
            session.handleScenePhase(phase)
        }
        .sheet(item: activeSheetBinding) { sheet in
            switch sheet {
            case .romPicker:
                DocumentPickerSheet(
                    contentTypes: DocumentPickerSheet.romContentTypes,
                    onPick: { url in
                        session.presentRomPicker = false
                        session.importAndStartROM(from: url)
                    },
                    onCancel: {
                        session.presentRomPicker = false
                    }
                )
                .ignoresSafeArea()
            case .saveImporter:
                DocumentPickerSheet(
                    contentTypes: DocumentPickerSheet.saveContentTypes,
                    onPick: { url in
                        session.presentSaveImporter = false
                        session.importBatterySave(from: url)
                    },
                    onCancel: {
                        session.presentSaveImporter = false
                    }
                )
                .ignoresSafeArea()
            case .quickMenu:
                quickMenuSheet
            }
        }
    }

    private enum ActiveSheet: Identifiable {
        case romPicker
        case saveImporter
        case quickMenu

        var id: Int { hashValue }
    }

    private var activeSheetBinding: Binding<ActiveSheet?> {
        Binding(
            get: {
                if session.presentRomPicker { return .romPicker }
                if session.presentSaveImporter { return .saveImporter }
                if session.presentQuickMenu { return .quickMenu }
                return nil
            },
            set: { newValue in
                if newValue == nil {
                    session.presentRomPicker = false
                    session.presentSaveImporter = false
                    session.presentQuickMenu = false
                }
            }
        )
    }

    /// True when the dedicated bottom 1/3 touch control deck should be reserved below the companion.
    private var showBottomTouchDeck: Bool {
        #if DEBUG
        if UserDefaults.standard.bool(forKey: "ChronoDuoForceDeck") { return true }
        #endif
        return session.directTouchEnabled && !session.gamepad.hasPhysicalController
    }

    /// Hinge seam spacing and inner corner radius for unfolded dual-screen layouts,
    /// mirroring the iPhone Duo's outer hardware corners across the center fold.
    private let duoHingeGap: CGFloat = 18
    private let duoHingeRadius: CGFloat = 26

    // MARK: - Unfolded Duo Portrait / Clamshell (50/50 Framed Dual-Screen Hinge)

    @ViewBuilder
    private func unfoldedPortraitLayout(size: CGSize, topInset: CGFloat) -> some View {
        let upperH = floor((size.height - duoHingeGap) * 0.5)
        let lowerH = size.height - duoHingeGap - upperH
        let stripH: CGFloat = showBottomTouchDeck ? 0 : 24
        let upperClip = UnevenRoundedRectangle(
            topLeadingRadius: 0,
            bottomLeadingRadius: duoHingeRadius,
            bottomTrailingRadius: duoHingeRadius,
            topTrailingRadius: 0,
            style: .continuous
        )
        let lowerClip = UnevenRoundedRectangle(
            topLeadingRadius: duoHingeRadius,
            bottomLeadingRadius: 0,
            bottomTrailingRadius: 0,
            topTrailingRadius: duoHingeRadius,
            style: .continuous
        )

        if session.swapScreens {
            // Companion fills the upper rounded screen; lower rounded screen holds Game + Deck.
            VStack(spacing: 0) {
                VStack(spacing: 0) {
                    ZStack {
                        CTTheme.bg
                        bottomScreenView
                            .padding(.top, topInset)
                            .padding(.bottom, 6)
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                    }
                    if stripH > 0 {
                        hingeControlStrip(compact: false)
                            .frame(width: size.width, height: stripH)
                    }
                }
                .frame(width: size.width, height: upperH)
                .clipShape(upperClip)

                Color.black
                    .frame(width: size.width, height: duoHingeGap)

                swappedLowerGamePane(size: CGSize(width: size.width, height: lowerH), compact: false)
                    .clipShape(lowerClip)
            }
            .background(Color.black)
        } else {
            // Game fills the upper rounded screen at its exact square-pixel aspect ratio;
            // lower rounded screen holds full-bleed Companion + pixelated touch control deck.
            VStack(spacing: 0) {
                VStack(spacing: 0) {
                    topScreenContainer
                        .padding(.top, topInset)
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                    if stripH > 0 {
                        hingeControlStrip(compact: false)
                            .frame(width: size.width, height: stripH)
                    }
                }
                .frame(width: size.width, height: upperH)
                .background(Color.black)
                .clipShape(upperClip)

                Color.black
                    .frame(width: size.width, height: duoHingeGap)

                bottomPaneContainer(size: CGSize(width: size.width, height: lowerH), compact: false, topPad: 6)
                    .clipShape(lowerClip)
            }
            .background(Color.black)
        }
    }

    @ViewBuilder
    private func swappedLowerGamePane(size: CGSize, compact: Bool) -> some View {
        if showBottomTouchDeck {
            let deckH = round(size.height / 3.0)
            let gameH = max(120, size.height - deckH)
            VStack(spacing: 0) {
                topScreenContainer
                    .frame(width: size.width, height: gameH)
                    .background(Color.black)
                deckView(compact: compact)
                    .frame(width: size.width, height: deckH)
            }
            .frame(width: size.width, height: size.height)
        } else if session.showTouchPad {
            let flankW = max(116, min(142, size.width * 0.20))
            ZStack {
                Color.black
                HStack(spacing: 4) {
                    leftFlankControls(width: flankW)
                    topScreenContainer
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                    rightFlankControls(width: flankW)
                }
                .padding(.horizontal, 6)
                .padding(.vertical, 4)
            }
            .frame(width: size.width, height: size.height)
        } else {
            topScreenContainer
                .frame(width: size.width, height: size.height)
                .background(Color.black)
        }
    }

    @ViewBuilder
    private func deckUtilityBar(compact: Bool, topPad: CGFloat = 6, bottomPad: CGFloat = 5) -> some View {
        DeckUtilityBar(
            compact: compact,
            isAutoRun: session.autoRun,
            isFastForward: session.isFastForward,
            canRewind: session.rewindCount > 0,
            topPad: topPad,
            bottomPad: bottomPad,
            onPulseButton: { btn in
                session.gamepad.pulseButton(btn)
            },
            onToggleAutoRun: {
                session.toggleAutoRun()
            },
            onToggleFastForward: {
                session.toggleFastForward()
            },
            onRewind: {
                session.rewind()
            },
            onSwapScreens: {
                session.swapScreens.toggle()
                session.noteInputActivity()
            },
            onOpenMenu: {
                session.presentQuickMenu = true
            }
        )
    }

    @ViewBuilder
    private func deckView(compact: Bool, showUtilityBar: Bool = true) -> some View {
        TouchControlDeck(
            compact: compact,
            showStick: session.controlMode == .hybrid,
            showUtilityBar: showUtilityBar,
            isAutoRun: session.autoRun,
            isFastForward: session.isFastForward,
            onHoldButton: { btn, down in
                session.gamepad.setButton(btn, down: down)
            },
            onPulseButton: { btn in
                session.gamepad.pulseButton(btn)
            },
            onToggleAutoRun: {
                session.toggleAutoRun()
            },
            onToggleFastForward: {
                session.toggleFastForward()
            },
            onSwapScreens: {
                session.swapScreens.toggle()
                session.noteInputActivity()
            },
            onOpenMenu: {
                session.presentQuickMenu = true
            }
        )
    }

    @ViewBuilder
    private func bottomPaneContainer(size: CGSize, compact: Bool, topPad: CGFloat = 0) -> some View {
        if showBottomTouchDeck {
            let barTop = max(4, topPad + 2)
            let barBottom: CGFloat = compact ? 4 : 5
            let barH = (compact ? 28.0 : 34.0) + barTop + barBottom
            let isHybrid = session.controlMode == .hybrid
            let padH: CGFloat = compact
                ? round(min(138, max(112, size.height * (isHybrid ? 0.34 : 0.27))))
                : round(min(180, max(134, size.height * (isHybrid ? 0.37 : 0.29))))
            let compH = max(120, size.height - barH - padH)

            VStack(spacing: 0) {
                deckUtilityBar(compact: compact, topPad: barTop, bottomPad: barBottom)
                    .frame(width: size.width, height: barH)

                ZStack {
                    CTTheme.bg
                    bottomScreenView
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                }
                .frame(width: size.width, height: compH)

                deckView(compact: compact, showUtilityBar: false)
                    .frame(width: size.width, height: padH)
            }
            .frame(width: size.width, height: size.height)
        } else {
            ZStack {
                CTTheme.bg

                if session.showTouchPad {
                    let flankW = max(116, min(142, size.width * 0.20))
                    HStack(spacing: 4) {
                        leftFlankControls(width: flankW)
                        bottomScreenView
                            .padding(.top, topPad)
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                        rightFlankControls(width: flankW)
                    }
                    .padding(.horizontal, 6)
                    .padding(.vertical, 4)
                } else {
                    bottomScreenView
                        .padding(.top, topPad)
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                }
            }
            .frame(width: size.width, height: size.height)
        }
    }

    // MARK: - Unfolded Duo Landscape (Centered Handheld Stage + Left/Right Dark Stone Control Flanks)

    @ViewBuilder
    private func unfoldedLandscapeLayout(
        size: CGSize,
        topInset: CGFloat,
        leadingInset: CGFloat,
        trailingInset: CGFloat
    ) -> some View {
        let compVisible = session.showLandscapeCompanion
        let is43 = session.is43Mode

        if showBottomTouchDeck {
            // Trim flanks when Companion is hidden so the game maximizes its screen real estate.
            let isSlimFlank = !compVisible
            let defaultFlankW = isSlimFlank
                ? round(min(130, max(122, size.width * 0.13)))
                : round(min(158, max(132, size.width * 0.165)))
            let defaultLeftW = defaultFlankW + leadingInset
            let defaultRightW = defaultFlankW + trailingInset
            let defaultCenterW = max(300, size.width - defaultLeftW - defaultRightW)

            // In 4:3 mode with Companion open, size the game pane to the exact 4:3 height of centerW
            // (clamping if the display is unusually short and widening flanks to absorb leftover width)
            // so there are zero horizontal or vertical black bars.
            let minCompH: CGFloat = 156
            let defaultCompH = round(min(248, max(188, size.height * 0.34)))
            let maxGameH = max(180, size.height - minCompH - 2)
            let (gameH, compH, centerW): (CGFloat, CGFloat, CGFloat) = {
                if compVisible && is43 {
                    let wantedGameH = round(defaultCenterW * 3.0 / 4.0)
                    if wantedGameH <= maxGameH {
                        let gH = wantedGameH
                        return (gH, max(minCompH, size.height - gH - 2), defaultCenterW)
                    } else {
                        let gH = maxGameH
                        return (gH, max(minCompH, size.height - gH - 2), min(defaultCenterW, round(gH * 4.0 / 3.0)))
                    }
                } else {
                    return (max(180, size.height - defaultCompH - 2), defaultCompH, defaultCenterW)
                }
            }()

            let extraFlankW = max(0, defaultCenterW - centerW)
            let leftFlankW = defaultLeftW + floor(extraFlankW * 0.5)
            let rightFlankW = size.width - centerW - leftFlankW

            let pillPx: CGFloat = isSlimFlank ? 1.15 : 1.25
            let utilBtnH: CGFloat = 32
            let tabBtnH = round(min(48, max(38, (size.height - 365) / 5.5)))
            let flankTopPad = max(12, topInset + 6)
            let flankBottomPad: CGFloat = 14
            let hPad: CGFloat = isSlimFlank ? 8 : 10
            let isHybrid = session.controlMode == .hybrid
            let actionPadH = round(min(132, max(92, size.height * 0.185)))
            let singlePadH = round(min(156, max(110, size.height * 0.24)))

            HStack(spacing: 0) {
                // Left dark-stone handheld flank: ••• + Comp, Menu, tall PARTY/ITEMS/SAVE tabs, floating analog stick below
                VStack(spacing: 0) {
                    VStack(spacing: 0) {
                        VStack(spacing: 6) {
                            HStack(spacing: isSlimFlank ? 4 : 6) {
                                EBIconButton(icon: .more, accessibilityLabel: "Options", pixelSize: pillPx) {
                                    session.presentQuickMenu = true
                                }
                                .frame(width: isSlimFlank ? 32 : 38)

                                DeckPillButton(
                                    "Comp",
                                    icon: .companion,
                                    active: compVisible,
                                    pixelSize: pillPx
                                ) {
                                    session.toggleLandscapeCompanion()
                                }
                            }
                            .frame(height: utilBtnH)

                            DeckPillButton("Menu", icon: .menu, active: false, pixelSize: pillPx) {
                                session.gamepad.pulseButton(.X)
                            }
                            .frame(height: utilBtnH)
                        }

                        VStack(spacing: 6) {
                            LandscapeTabButton(
                                "PARTY",
                                active: compVisible && session.companionTab == .party
                            ) {
                                selectLandscapeTab(.party)
                            }
                            .frame(height: tabBtnH)

                            LandscapeTabButton(
                                "ITEMS",
                                active: compVisible && session.companionTab == .items
                            ) {
                                selectLandscapeTab(.items)
                            }
                            .frame(height: tabBtnH)

                            LandscapeTabButton(
                                "SAVE",
                                active: compVisible && session.companionTab == .save
                            ) {
                                selectLandscapeTab(.save)
                            }
                            .frame(height: tabBtnH)
                        }
                        .padding(.top, 10)
                    }
                    .padding(.leading, hPad + leadingInset)
                    .padding(.trailing, hPad)

                    if isHybrid {
                        TouchAnalogStickView(
                            isAutoRun: session.autoRun,
                            restTopInset: 6,
                            restBottomInset: flankBottomPad,
                            restYFromBottom: round(size.height * 0.202)
                        ) { btn, down in
                            session.gamepad.setButton(btn, down: down)
                        }
                        .padding(.leading, leadingInset)
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                    } else {
                        Spacer(minLength: 16)
                        DeckMomentaryButton(title: "Back", subtitle: nil, accent: false, isCompact: isSlimFlank) { down in
                            session.gamepad.setButton(.B, down: down)
                        }
                        .frame(height: singlePadH)
                        .padding(.leading, hPad + leadingInset)
                        .padding(.trailing, hPad)
                        .padding(.bottom, flankBottomPad)
                    }
                }
                .padding(.top, flankTopPad)
                .frame(width: leftFlankW, height: size.height)
                .background(EBCheckerBackground(topDivider: false))
                .overlay(alignment: .trailing) {
                    Color.black.frame(width: 1)
                }

                // Center stage: maximized game above toggleable wide Companion (tabs live on flanks)
                VStack(spacing: 0) {
                    if compVisible {
                        if session.swapScreens {
                            ZStack {
                                CTTheme.bg
                                bottomScreenView(hideTabBar: true)
                                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                            }
                            .frame(width: centerW, height: compH)

                            Color.black.frame(width: centerW, height: 2)

                            topScreenContainer
                                .frame(width: centerW, height: gameH)
                                .background(Color.black)
                        } else {
                            topScreenContainer
                                .frame(width: centerW, height: gameH)
                                .background(Color.black)

                            Color.black.frame(width: centerW, height: 2)

                            ZStack {
                                CTTheme.bg
                                bottomScreenView(hideTabBar: true)
                                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                            }
                            .frame(width: centerW, height: compH)
                        }
                    } else {
                        // Companion hidden: fill edge-to-edge in native widescreen, or fit 4:3 cleanly on dark stone.
                        let fitW: CGFloat = is43 ? min(centerW, round(size.height * 4.0 / 3.0)) : centerW
                        let fitH: CGFloat = is43 ? min(size.height, round(fitW * 3.0 / 4.0)) : size.height
                        ZStack {
                            EBCheckerBackground(topDivider: false)
                            topScreenContainer
                                .frame(width: fitW, height: fitH)
                                .overlay(Rectangle().stroke(Color.black, lineWidth: is43 ? 1 : 0))
                        }
                        .frame(width: centerW, height: size.height)
                    }
                }
                .frame(width: centerW, height: size.height)
                .background(Color.black)

                // Right dark-stone handheld flank: Rew + FF, Run, tall TECH/ORDER tabs, thin Start, Talk / OK + Back pads
                VStack(spacing: 0) {
                    VStack(spacing: 6) {
                        HStack(spacing: isSlimFlank ? 4 : 6) {
                            DeckPillButton(
                                "Rew",
                                icon: .rewind,
                                active: false,
                                dimmed: session.rewindCount == 0,
                                pixelSize: pillPx
                            ) {
                                session.rewind()
                            }

                            DeckPillButton("FF", icon: .ff, active: session.isFastForward, pixelSize: pillPx) {
                                session.toggleFastForward()
                            }
                        }
                        .frame(height: utilBtnH)

                        DeckPillButton("Run", icon: .run, active: session.autoRun, pixelSize: pillPx) {
                            session.toggleAutoRun()
                        }
                        .frame(height: utilBtnH)
                    }

                    VStack(spacing: 6) {
                        LandscapeTabButton(
                            "TECH",
                            active: compVisible && session.companionTab == .tech
                        ) {
                            selectLandscapeTab(.tech)
                        }
                        .frame(height: tabBtnH)

                        LandscapeTabButton(
                            "ORDER",
                            active: compVisible && session.companionTab == .order
                        ) {
                            selectLandscapeTab(.order)
                        }
                        .frame(height: tabBtnH)
                    }
                    .padding(.top, 10)

                    DeckPillButton("Start", icon: nil, active: false, pixelSize: 1.15) {
                        session.gamepad.pulseButton(.start)
                    }
                    .frame(height: 24)
                    .padding(.top, 10)

                    Spacer(minLength: 10)

                    if isHybrid {
                        VStack(spacing: 10) {
                            DeckMomentaryButton(title: "Talk / OK", subtitle: nil, accent: true, isCompact: isSlimFlank) { down in
                                session.gamepad.setButton(.A, down: down)
                            }
                            .frame(height: actionPadH)

                            DeckMomentaryButton(title: "Back", subtitle: nil, accent: false, isCompact: isSlimFlank, bottomRightRadius: 24) { down in
                                session.gamepad.setButton(.B, down: down)
                            }
                            .frame(height: actionPadH)
                        }
                    } else {
                        DeckMomentaryButton(title: "Talk / OK", subtitle: nil, accent: true, isCompact: isSlimFlank) { down in
                            session.gamepad.setButton(.A, down: down)
                        }
                        .frame(height: singlePadH)
                    }
                }
                .padding(.top, flankTopPad)
                .padding(.bottom, flankBottomPad)
                .padding(.leading, hPad)
                .padding(.trailing, hPad + trailingInset)
                .frame(width: rightFlankW, height: size.height)
                .background(EBCheckerBackground(topDivider: false))
                .overlay(alignment: .leading) {
                    Color.black.frame(width: 1)
                }
            }
            .frame(width: size.width, height: size.height)
            .background(Color.black)
        } else {
            // Physical controller or classic SNES TouchPad mode: centered game + optional companion
            let stripH: CGFloat = 28 + topInset
            let bodyH = max(200, size.height - stripH)
            let minCompBodyH: CGFloat = 156
            let defaultCompBodyH = round(min(252, max(230, bodyH * 0.37)))

            VStack(spacing: 0) {
                hingeControlStrip(compact: false, showCompanionToggle: true)
                    .padding(.top, topInset)
                    .frame(width: size.width, height: stripH)
                    .background(Color(red: 0.07, green: 0.07, blue: 0.11))

                if session.showTouchPad {
                    let flankW = max(122, min(148, size.width * 0.16))
                    let availCenterW = max(300, size.width - flankW * 2 - max(6, leadingInset) - max(6, trailingInset) - 12)
                    let maxGameH = max(160, bodyH - minCompBodyH - 2)
                    let gameBodyH = (compVisible && is43)
                        ? min(maxGameH, round(availCenterW * 3.0 / 4.0))
                        : max(160, bodyH - defaultCompBodyH - 2)
                    let compBodyH = max(minCompBodyH, bodyH - gameBodyH - 2)

                    HStack(spacing: 6) {
                        leftFlankControls(width: flankW)
                            .padding(.leading, max(6, leadingInset))
                        VStack(spacing: 0) {
                            if compVisible {
                                let fitW = is43 ? min(availCenterW, round(gameBodyH * 4.0 / 3.0)) : availCenterW
                                ZStack {
                                    EBCheckerBackground(topDivider: false)
                                    topScreenContainer
                                        .frame(width: fitW, height: gameBodyH)
                                }
                                .frame(maxWidth: .infinity)
                                .frame(height: gameBodyH)
                                Color.black.frame(height: 2)
                                ZStack {
                                    CTTheme.bg
                                    bottomScreenView
                                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                                }
                                .frame(maxWidth: .infinity)
                                .frame(height: compBodyH)
                            } else {
                                let fitW = is43 ? min(availCenterW, round(bodyH * 4.0 / 3.0)) : availCenterW
                                let fitH = is43 ? min(bodyH, round(fitW * 3.0 / 4.0)) : bodyH
                                ZStack {
                                    EBCheckerBackground(topDivider: false)
                                    topScreenContainer
                                        .frame(width: fitW, height: fitH)
                                }
                                .frame(maxWidth: .infinity, maxHeight: .infinity)
                            }
                        }
                        .frame(maxWidth: .infinity)
                        .frame(height: bodyH)
                        rightFlankControls(width: flankW)
                            .padding(.trailing, max(6, trailingInset))
                    }
                    .frame(width: size.width, height: bodyH)
                    .background(EBCheckerBackground(topDivider: false))
                } else {
                    // Physical controller: fill full width in native widescreen, or maximize 4:3 on dark stone
                    let maxGameH = max(160, bodyH - minCompBodyH - 2)
                    let gameBodyH = (compVisible && is43)
                        ? min(maxGameH, round(size.width * 3.0 / 4.0))
                        : max(160, bodyH - defaultCompBodyH - 2)
                    let compBodyH = max(minCompBodyH, bodyH - gameBodyH - 2)

                    VStack(spacing: 0) {
                        if compVisible {
                            let fitW = is43 ? min(size.width, round(gameBodyH * 4.0 / 3.0)) : size.width
                            let gameStage = ZStack {
                                EBCheckerBackground(topDivider: false)
                                topScreenContainer
                                    .frame(width: fitW, height: gameBodyH)
                            }
                            .frame(width: size.width, height: gameBodyH)

                            if session.swapScreens {
                                ZStack {
                                    CTTheme.bg
                                    bottomScreenView
                                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                                }
                                .frame(width: size.width, height: compBodyH)
                                Color.black.frame(width: size.width, height: 2)
                                gameStage
                            } else {
                                gameStage
                                Color.black.frame(width: size.width, height: 2)
                                ZStack {
                                    CTTheme.bg
                                    bottomScreenView
                                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                                }
                                .frame(width: size.width, height: compBodyH)
                            }
                        } else {
                            let fitW = is43 ? min(size.width, round(bodyH * 4.0 / 3.0)) : size.width
                            let fitH = is43 ? min(bodyH, round(fitW * 3.0 / 4.0)) : bodyH
                            ZStack {
                                EBCheckerBackground(topDivider: false)
                                topScreenContainer
                                    .frame(width: fitW, height: fitH)
                            }
                            .frame(width: size.width, height: bodyH)
                        }
                    }
                    .frame(width: size.width, height: bodyH)
                    .background(EBCheckerBackground(topDivider: false))
                }
            }
            .frame(width: size.width, height: size.height)
            .background(Color.black)
        }
    }

    // MARK: - Cover Screen / Slab iPhone (Portrait)

    @ViewBuilder
    private func compactPortraitLayout(size: CGSize, topInset: CGFloat) -> some View {
        let usableH = max(320, size.height - topInset)
        let minLowerH: CGFloat = showBottomTouchDeck
            ? (session.controlMode == .hybrid ? 250 : 216)
            : 170
        let maxTopH = max(200, usableH - minLowerH)
        let naturalTopH: CGFloat = {
            if session.is43Mode {
                return min(maxTopH, round(size.width * 3.0 / 4.0))
            } else {
                return min(maxTopH, round(usableH * 0.48))
            }
        }()
        let topRegionH = naturalTopH + topInset

        if showBottomTouchDeck {
            let remainingH = max(200, size.height - topRegionH)
            let isHybrid = session.controlMode == .hybrid

            VStack(spacing: 0) {
                if session.swapScreens {
                    let deckH = round(min(isHybrid ? 168 : 130, max(isHybrid ? 136 : 104, remainingH * (isHybrid ? 0.50 : 0.38))))
                    let compH = max(92, remainingH - deckH)
                    ZStack {
                        CTTheme.bg
                        bottomScreenView
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                    }
                    .padding(.top, topInset)
                    .frame(width: size.width, height: compH + topInset)
                    .background(CTTheme.bg)

                    topScreenContainer
                        .frame(width: size.width, height: naturalTopH)
                        .background(Color.black)

                    deckView(compact: true)
                        .frame(width: size.width, height: deckH)
                } else {
                    let barH: CGFloat = 34
                    let padH = round(min(isHybrid ? 136 : 96, max(isHybrid ? 108 : 82, remainingH * (isHybrid ? 0.41 : 0.30))))
                    let midCompH = max(92, remainingH - barH - padH)

                    topScreenContainer
                        .padding(.top, topInset)
                        .frame(width: size.width, height: topRegionH)
                        .background(Color.black)

                    deckUtilityBar(compact: true, topPad: 3, bottomPad: 3)
                        .frame(width: size.width, height: barH)

                    ZStack {
                        CTTheme.bg
                        bottomScreenView
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                    }
                    .frame(width: size.width, height: midCompH)

                    deckView(compact: true, showUtilityBar: false)
                        .frame(width: size.width, height: padH)
                }
            }
        } else {
            VStack(spacing: 0) {
                if !session.swapScreens {
                    topScreenContainer
                        .padding(.top, topInset)
                        .frame(width: size.width, height: topRegionH)
                        .background(Color.black)
                } else {
                    ZStack {
                        Color(red: 0.05, green: 0.05, blue: 0.08)
                        bottomScreenView
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                    }
                    .padding(.top, topInset)
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                    .background(Color(red: 0.05, green: 0.05, blue: 0.08))
                }

                HStack(spacing: 8) {
                    if session.showTouchPad {
                        Button {
                            coverFocusCompanion.toggle()
                        } label: {
                            Label(coverFocusCompanion ? "Controls" : "Full Companion",
                                  systemImage: coverFocusCompanion ? "gamecontroller" : "rectangle.expand.vertical")
                                .font(.system(size: 11, weight: .semibold))
                                .foregroundStyle(.white)
                                .padding(.horizontal, 10)
                                .padding(.vertical, 4)
                                .background(Color.white.opacity(0.12), in: Capsule())
                        }
                        .buttonStyle(.plain)
                    }

                    Spacer()

                    if let name = session.gamepad.connectedControllerName {
                        Label(name, systemImage: "gamecontroller.fill")
                            .font(.system(size: 10, weight: .medium))
                            .foregroundStyle(Color(red: 0.96, green: 0.77, blue: 0.26))
                            .lineLimit(1)
                    }

                    Button {
                        session.swapScreens.toggle()
                    } label: {
                        Image(systemName: "arrow.up.arrow.down")
                            .font(.system(size: 12, weight: .bold))
                            .foregroundStyle(Color(white: 0.85))
                    }
                    .buttonStyle(.plain)

                    menuButton
                }
                .padding(.horizontal, 10)
                .frame(width: size.width, height: 28)
                .background(Color(red: 0.07, green: 0.07, blue: 0.10))

                if session.swapScreens {
                    topScreenContainer
                        .frame(width: size.width, height: naturalTopH)
                        .background(Color.black)
                } else {
                    ZStack {
                        Color(red: 0.05, green: 0.05, blue: 0.08)
                        bottomScreenView
                            .frame(maxWidth: .infinity, maxHeight: .infinity)
                    }
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                }

                if !coverFocusCompanion && session.showTouchPad {
                    compactBottomGamepadRow(height: min(172, size.height * 0.27))
                        .padding(.horizontal, 8)
                        .padding(.vertical, 6)
                        .background(Color(red: 0.07, green: 0.07, blue: 0.11))
                }
            }
        }
    }

    // MARK: - Cover Screen / Slab iPhone (Landscape)

    @ViewBuilder
    private func compactLandscapeLayout(size: CGSize, leadingInset: CGFloat, trailingInset: CGFloat) -> some View {
        let controllerOnly = session.gamepad.hasPhysicalController || session.controlMode == .controllerOnly
        let companionVisible = showCompactCompanion

        if session.is43Mode {
            // 4:3 mode: full-height centered 4:3 game flanked by dark-stone handheld controls (zero black bars).
            let minInner: CGFloat = controllerOnly ? 86 : 112
            let maxCenterW = max(240, size.width - (minInner + leadingInset) - (minInner + trailingInset))
            let gameW = min(maxCenterW, round(size.height * 4.0 / 3.0))
            let gameH = min(size.height, round(gameW * 3.0 / 4.0))
            let extraW = max(0, size.width - gameW - leadingInset - trailingInset)
            let leftFlankW = leadingInset + floor(extraW * 0.5)
            let rightFlankW = size.width - gameW - leftFlankW
            let hPad: CGFloat = 8
            let pillPx: CGFloat = 1.15
            let isHybrid = session.controlMode == .hybrid

            HStack(spacing: 0) {
                // Left dark-stone flank: ••• + Comp, Menu, analog stick below
                VStack(spacing: 5) {
                    VStack(spacing: 5) {
                        HStack(spacing: 4) {
                            EBIconButton(icon: .more, accessibilityLabel: "Options", pixelSize: 1.1) {
                                session.presentQuickMenu = true
                            }
                            .frame(width: 32)

                            DeckPillButton(
                                "Comp",
                                icon: .companion,
                                active: companionVisible,
                                pixelSize: 1.1
                            ) {
                                withAnimation(.easeInOut(duration: 0.16)) {
                                    showCompactCompanion.toggle()
                                }
                                session.noteInputActivity()
                            }
                        }
                        .frame(height: 28)

                        DeckPillButton("Menu", icon: .menu, active: false, pixelSize: 1.1) {
                            session.gamepad.pulseButton(.X)
                        }
                        .frame(height: 28)
                    }
                    .padding(.leading, hPad + leadingInset)
                    .padding(.trailing, hPad)

                    if controllerOnly {
                        Spacer()
                        if let name = session.gamepad.connectedControllerName {
                            Label(name, systemImage: "gamecontroller.fill")
                                .font(.system(size: 10, weight: .semibold))
                                .foregroundStyle(CTTheme.accent)
                                .lineLimit(2)
                                .multilineTextAlignment(.center)
                                .padding(.leading, hPad + leadingInset)
                                .padding(.trailing, hPad)
                                .padding(.bottom, 12)
                        }
                    } else if isHybrid {
                        TouchAnalogStickView(
                            isAutoRun: session.autoRun,
                            restTopInset: 4,
                            restBottomInset: 10,
                            restYFromBottom: round(size.height * 0.28)
                        ) { btn, down in
                            session.gamepad.setButton(btn, down: down)
                        }
                        .padding(.leading, leadingInset)
                        .frame(maxWidth: .infinity, maxHeight: .infinity)
                    } else {
                        Spacer(minLength: 10)
                        DeckMomentaryButton(title: "Back", subtitle: nil, accent: false, isCompact: true) { down in
                            session.gamepad.setButton(.B, down: down)
                        }
                        .frame(height: round(min(130, max(84, size.height * 0.30))))
                        .padding(.leading, hPad + leadingInset)
                        .padding(.trailing, hPad)
                        .padding(.bottom, 12)
                    }
                }
                .padding(.top, 10)
                .frame(width: leftFlankW, height: size.height)
                .background(EBCheckerBackground(topDivider: false))
                .overlay(alignment: .trailing) {
                    Color.black.frame(width: 1)
                }

                // Center full-height 4:3 game (or overlay companion when Comp toggled)
                ZStack(alignment: .topTrailing) {
                    EBCheckerBackground(topDivider: false)
                    topScreenContainer(holdJoystick: false)
                        .frame(width: gameW, height: gameH)

                    if companionVisible {
                        ZStack {
                            CTTheme.bg
                            bottomScreenView
                                .frame(maxWidth: .infinity, maxHeight: .infinity)
                        }
                        .frame(width: gameW, height: size.height)
                        .transition(.opacity)

                        DeckPillButton("Game", icon: .close, active: false, pixelSize: pillPx) {
                            withAnimation(.easeInOut(duration: 0.16)) {
                                showCompactCompanion = false
                            }
                            session.noteInputActivity()
                        }
                        .frame(width: 72, height: 26)
                        .padding(.top, 8)
                        .padding(.trailing, 8)
                    }
                }
                .frame(width: gameW, height: size.height)

                // Right dark-stone flank: Rew + FF, Run, thin Start, Talk / OK + Back
                VStack(spacing: 5) {
                    HStack(spacing: 4) {
                        DeckPillButton(
                            "Rew",
                            icon: .rewind,
                            active: false,
                            dimmed: session.rewindCount == 0,
                            pixelSize: 1.1
                        ) {
                            session.rewind()
                        }

                        DeckPillButton("FF", icon: .ff, active: session.isFastForward, pixelSize: 1.1) {
                            session.toggleFastForward()
                        }
                    }
                    .frame(height: 28)

                    DeckPillButton("Run", icon: .run, active: session.autoRun, pixelSize: 1.1) {
                        session.toggleAutoRun()
                    }
                    .frame(height: 28)

                    DeckPillButton("Start", icon: nil, active: false, pixelSize: 1.05) {
                        session.gamepad.pulseButton(.start)
                    }
                    .frame(height: 22)
                    .padding(.top, 2)

                    Spacer(minLength: 6)

                    if !controllerOnly {
                        let padH = round(min(104, max(72, (size.height - 134) * 0.45)))
                        if isHybrid {
                            VStack(spacing: 8) {
                                DeckMomentaryButton(title: "Talk / OK", subtitle: nil, accent: true, isCompact: true) { down in
                                    session.gamepad.setButton(.A, down: down)
                                }
                                .frame(height: padH)

                                DeckMomentaryButton(title: "Back", subtitle: nil, accent: false, isCompact: true, bottomRightRadius: 24) { down in
                                    session.gamepad.setButton(.B, down: down)
                                }
                                .frame(height: padH)
                            }
                        } else {
                            DeckMomentaryButton(title: "Talk / OK", subtitle: nil, accent: true, isCompact: true) { down in
                                session.gamepad.setButton(.A, down: down)
                            }
                            .frame(height: round(min(130, max(84, size.height * 0.30))))
                        }
                    }
                }
                .padding(.top, 10)
                .padding(.bottom, 12)
                .padding(.leading, hPad)
                .padding(.trailing, hPad + trailingInset)
                .frame(width: rightFlankW, height: size.height)
                .background(EBCheckerBackground(topDivider: false))
                .overlay(alignment: .leading) {
                    Color.black.frame(width: 1)
                }
            }
            .frame(width: size.width, height: size.height)
            .background(Color.black)
        } else {
            let naturalLeftover = floor(size.height - (size.width / session.topAspectRatio))
            let railH: CGFloat = controllerOnly
                ? max(38, min(48, naturalLeftover))
                : max(66, min(84, naturalLeftover))
            let stageH = max(160, size.height - railH)

            VStack(spacing: 0) {
                ZStack(alignment: .topTrailing) {
                    topScreenContainer(holdJoystick: !controllerOnly)
                        .frame(width: size.width, height: stageH)
                        .background(Color.black)

                    if companionVisible {
                        ZStack {
                            Color(red: 0.05, green: 0.05, blue: 0.08)
                            bottomScreenView
                                .frame(maxWidth: .infinity, maxHeight: .infinity)
                        }
                        .frame(width: size.width, height: stageH)
                        .transition(.opacity)

                        do {
                            DeckPillButton("Game", icon: .close, active: false) {
                                withAnimation(.easeInOut(duration: 0.16)) {
                                    showCompactCompanion = false
                                }
                                session.noteInputActivity()
                            }
                            .frame(width: 78, height: 28)
                            .padding(.top, 8)
                            .padding(.trailing, max(10, trailingInset))
                        }
                    }
                }
                .frame(width: size.width, height: stageH)

                CompactLandscapeRail(
                    controllerOnly: controllerOnly,
                    controllerName: session.gamepad.connectedControllerName,
                    isAutoRun: session.autoRun,
                    isFastForward: session.isFastForward,
                    companionOpen: companionVisible,
                    leadingInset: leadingInset,
                    trailingInset: trailingInset,
                    onHoldButton: { btn, down in
                        session.gamepad.setButton(btn, down: down)
                    },
                    onPulseButton: { btn in
                        session.gamepad.pulseButton(btn)
                    },
                    onToggleAutoRun: {
                        session.toggleAutoRun()
                    },
                    onToggleFastForward: {
                        session.toggleFastForward()
                    },
                    onToggleCompanion: {
                        withAnimation(.easeInOut(duration: 0.16)) {
                            showCompactCompanion.toggle()
                        }
                        session.noteInputActivity()
                    },
                    onOpenMenu: {
                        session.presentQuickMenu = true
                    }
                )
                .frame(width: size.width, height: railH)
            }
            .frame(width: size.width, height: size.height)
        }
    }

    // MARK: - Shared Screen & Control Subviews

    private var topScreenContainer: some View {
        topScreenContainer(holdJoystick: false)
    }

    private func topScreenContainer(holdJoystick: Bool) -> some View {
        GeometryReader { geo in
            ZStack {
                Color.black
                topScreenView
                if holdJoystick || session.controlMode != .controllerOnly {
                    GameTouchSurface(
                        bridge: session.bridge,
                        isFieldIdle: session.isFieldIdle,
                        holdJoystickMode: holdJoystick,
                        gameAspect: session.is43Mode ? (4.0 / 3.0) : nil,
                        walkTarget: session.walkTarget,
                        onHoldButton: { btn, down in
                            session.gamepad.setButton(btn, down: down)
                        },
                        onPulseButton: { btn in
                            session.gamepad.pulseButton(btn)
                        },
                        onInputActivity: {
                            session.noteInputActivity()
                        }
                    )
                }
            }
            .frame(width: geo.size.width, height: geo.size.height)
            .onChange(of: geo.size, initial: true) { _, newSize in
                session.noteTopContainerSize(newSize)
            }
        }
    }

    @ViewBuilder
    private var topScreenView: some View {
        if session.is43Mode {
            ScreenMetalView(bridge: session.bridge, crtFilter: session.crtFilter, crtFlags: session.crtFlags)
                .aspectRatio(4.0 / 3.0, contentMode: .fit)
                .opacity(session.isDimmed ? 0.35 : 1)
        } else {
            ScreenMetalView(bridge: session.bridge, crtFilter: session.crtFilter, crtFlags: session.crtFlags)
                .frame(maxWidth: .infinity, maxHeight: .infinity)
                .opacity(session.isDimmed ? 0.35 : 1)
        }
    }

    private func convertingRomOverlay(progress: Double) -> some View {
        let gold = Color(red: 0.96, green: 0.82, blue: 0.36)
        return ZStack {
            EBCheckerBackground(topDivider: false).ignoresSafeArea()
            VStack(spacing: 14) {
                Image("AppLogo")
                    .resizable()
                    .interpolation(.high)
                    .scaledToFit()
                    .frame(width: 68, height: 68)
                    .clipShape(RoundedRectangle(cornerRadius: 14, style: .continuous))
                    .overlay(RoundedRectangle(cornerRadius: 14, style: .continuous)
                        .stroke(gold.opacity(0.85), lineWidth: 2))

                Text("Preparing Native Game Data")
                    .font(.system(size: 16, weight: .bold))
                    .foregroundStyle(gold)

                Text("Building widescreen scenery & assets from your ROM (one-time)...")
                    .font(.system(size: 12))
                    .foregroundStyle(Color.white.opacity(0.8))
                    .multilineTextAlignment(.center)
                    .frame(maxWidth: 260)

                ProgressView(value: min(max(progress, 0.02), 1.0))
                    .tint(gold)
                    .frame(width: 220)

                Text("\(Int((progress * 100).rounded()))%")
                    .font(.system(size: 12, weight: .semibold, design: .monospaced))
                    .foregroundStyle(Color.white.opacity(0.75))
            }
            .padding(24)
            .background(Color(red: 0.10, green: 0.12, blue: 0.17).opacity(0.95),
                        in: RoundedRectangle(cornerRadius: 16, style: .continuous))
            .overlay(RoundedRectangle(cornerRadius: 16, style: .continuous)
                .stroke(Color.white.opacity(0.25), lineWidth: 1.5))
        }
    }

    private var bottomScreenView: some View {
        bottomScreenView(hideTabBar: false)
    }

    private func bottomScreenView(hideTabBar: Bool) -> some View {
        CompanionView(session: session, hideTabBar: hideTabBar)
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .opacity(session.isDimmed ? 0.35 : 1)
    }

    private func selectLandscapeTab(_ tab: CompanionTab) {
        session.companionTab = tab
        if !session.showLandscapeCompanion {
            session.showLandscapeCompanion = true
        }
        session.haptics.play(.tick)
        session.noteInputActivity()
    }

    private func hingeControlStrip(compact: Bool, showCompanionToggle: Bool = false) -> some View {
        HStack(spacing: compact ? 5 : 8) {
            if session.hinge.isClamshell, let deg = session.hinge.angleDegrees {
                Label("\(Int(deg.rounded()))°", systemImage: "laptopcomputer")
                    .font(.system(size: 10, weight: .semibold, design: .monospaced))
                    .foregroundStyle(Color(white: 0.6))
            }
            if let name = session.gamepad.connectedControllerName {
                Label(name, systemImage: "gamecontroller.fill")
                    .font(.system(size: 10, weight: .semibold))
                    .foregroundStyle(Color(red: 0.96, green: 0.77, blue: 0.26))
                    .lineLimit(1)
            }
            Spacer()
            if showCompanionToggle {
                Button {
                    session.toggleLandscapeCompanion()
                } label: {
                    Label(session.showLandscapeCompanion ? "Hide Comp" : "Show Comp",
                          systemImage: "rectangle.bottomthird.inset.filled")
                        .font(.system(size: 10, weight: .semibold))
                        .foregroundStyle(session.showLandscapeCompanion ? Color(red: 0.96, green: 0.77, blue: 0.26) : Color(white: 0.85))
                        .padding(.horizontal, 8)
                        .padding(.vertical, 3)
                        .background(Color.white.opacity(0.10), in: Capsule())
                }
                .buttonStyle(.plain)
            }
            Button {
                session.swapScreens.toggle()
                session.noteInputActivity()
            } label: {
                Label("Swap", systemImage: "arrow.up.arrow.down")
                    .font(.system(size: 10, weight: .semibold))
                    .foregroundStyle(Color(white: 0.85))
                    .padding(.horizontal, 8)
                    .padding(.vertical, 3)
                    .background(Color.white.opacity(0.10), in: Capsule())
            }
            .buttonStyle(.plain)

            Button {
                session.controlMode = .hybrid
                session.noteInputActivity()
            } label: {
                Label("Hybrid", systemImage: "dpad")
                    .font(.system(size: 10, weight: .semibold))
                    .foregroundStyle(Color(white: 0.85))
                    .padding(.horizontal, 9)
                    .padding(.vertical, 3)
                    .background(Color.white.opacity(0.10), in: Capsule())
            }
            .buttonStyle(.plain)

            menuButton
        }
        .padding(.horizontal, compact ? 8 : 12)
        .background(Color(red: 0.07, green: 0.07, blue: 0.11))
    }

    private var menuButton: some View {
        Button {
            session.presentQuickMenu = true
        } label: {
            Image(systemName: "ellipsis.circle.fill")
                .font(.system(size: 16))
                .foregroundStyle(Color(white: 0.82))
        }
        .buttonStyle(.plain)
    }

    private func leftFlankControls(width: CGFloat) -> some View {
        VStack(spacing: 10) {
            TouchPillButton("L") { down in
                session.gamepad.setButton(.L, down: down)
            }
            .frame(height: 28)

            Spacer(minLength: 4)

            TouchDPadView { btn, down in
                session.gamepad.setButton(btn, down: down)
            }
            .frame(width: width - 8, height: width - 8)

            Spacer(minLength: 4)

            TouchPillButton("SELECT") { down in
                session.gamepad.setButton(.select, down: down)
            }
            .frame(height: 26)
        }
        .frame(width: width)
    }

    private func rightFlankControls(width: CGFloat) -> some View {
        VStack(spacing: 10) {
            TouchPillButton("R") { down in
                session.gamepad.setButton(.R, down: down)
            }
            .frame(height: 28)

            Spacer(minLength: 4)

            TouchFaceButtonsView { btn, down in
                session.gamepad.setButton(btn, down: down)
            }
            .frame(width: width - 8, height: width - 8)

            Spacer(minLength: 4)

            TouchPillButton("START") { down in
                session.gamepad.setButton(.start, down: down)
            }
            .frame(height: 26)
        }
        .frame(width: width)
    }

    private func compactBottomGamepadRow(height: CGFloat) -> some View {
        let padSide = min(132, height - 26)
        return VStack(spacing: 6) {
            HStack(spacing: 12) {
                TouchPillButton("L") { session.gamepad.setButton(.L, down: $0) }
                    .frame(width: 76, height: 24)
                Spacer()
                TouchPillButton("SELECT") { session.gamepad.setButton(.select, down: $0) }
                    .frame(width: 68, height: 24)
                TouchPillButton("START") { session.gamepad.setButton(.start, down: $0) }
                    .frame(width: 68, height: 24)
                Spacer()
                TouchPillButton("R") { session.gamepad.setButton(.R, down: $0) }
                    .frame(width: 76, height: 24)
            }
            HStack {
                TouchDPadView { session.gamepad.setButton($0, down: $1) }
                    .frame(width: padSide, height: padSide)
                Spacer()
                TouchFaceButtonsView { session.gamepad.setButton($0, down: $1) }
                    .frame(width: padSide, height: padSide)
            }
        }
        .frame(height: height)
    }

    // MARK: - Sheets

    private var quickMenuSheet: some View {
        NavigationStack {
            List {
                Section {
                    Picker("Control Style", selection: $session.controlMode) {
                        ForEach(ControlMode.allCases) { mode in
                            Text(mode.label).tag(mode)
                        }
                    }
                    .pickerStyle(.segmented)

                    Toggle("Widescreen", isOn: $session.widescreen)

                    Toggle("Closed Portrait 4:3", isOn: $session.coverPortrait43)

                    Toggle("Hide Battle HUD", isOn: $session.hideBattleHud)

                    Toggle("Permanent Run", isOn: $session.autoRun)

                    Toggle("Game on Bottom", isOn: $session.swapScreens)

                    HStack {
                        Text("Physical Controller")
                        Spacer()
                        Text(session.gamepad.connectedControllerName ?? "None connected")
                            .foregroundStyle(.secondary)
                    }
                    if session.hinge.available {
                        HStack {
                            Text("Hinge")
                            Spacer()
                            Text("\(session.hinge.status.rawValue) (\(Int((session.hinge.angleDegrees ?? 0).rounded()))°)")
                                .foregroundStyle(.secondary)
                        }
                    }
                } header: {
                    Text("Display & Controls")
                }

                Section {
                    Picker("CRT Preset", selection: $session.crtFilter) {
                        ForEach(CRTFilter.allCases) { f in
                            Text(f.label).tag(f)
                        }
                    }
                    .pickerStyle(.segmented)

                    Toggle("Scanlines", isOn: $session.crtScanlines)
                    Toggle("Phosphor Mask", isOn: $session.crtMask)
                    Toggle("Glow / Bloom", isOn: $session.crtGlow)
                    Toggle("Curvature", isOn: $session.crtCurvature)
                } header: {
                    Text("CRT Filter")
                } footer: {
                    Text("Pick a preset or toggle individual CRT effects live.")
                }

                Section {
                    HStack {
                        VStack(alignment: .leading, spacing: 2) {
                            Text("Rewind (~10s)")
                                .font(.system(size: 15, weight: .semibold))
                            Text(session.rewindCount > 0
                                 ? "\(session.rewindCount) auto-snapshots ready (every 10s)"
                                 : "Snapshots capture every 10s while playing")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                        }
                        Spacer()
                        Button("Rewind") {
                            session.rewind()
                            session.presentQuickMenu = false
                        }
                        .buttonStyle(.borderedProminent)
                        .disabled(session.rewindCount == 0)
                    }

                    ForEach(0..<3, id: \.self) { slot in
                        HStack {
                            Text("Slot \(slot + 1)")
                                .font(.system(size: 15, weight: .semibold))
                            Spacer()
                            Button("Save") {
                                session.saveState(slot)
                            }
                            .buttonStyle(.bordered)
                            Button("Load") {
                                session.loadState(slot)
                                session.presentQuickMenu = false
                            }
                            .buttonStyle(.borderedProminent)
                            .disabled(!session.stateSlotsUsed[slot])
                        }
                    }
                } header: {
                    Text("Quick Save")
                } footer: {
                    Text("Quick saves capture the exact moment. Your in-game saves at save points are kept separately and are never rolled back by loading one.")
                }

                Section {
                    Stepper("Fast-forward: \(session.fastForwardSpeed)×", value: $session.fastForwardSpeed, in: 2...6)
                    Toggle("Show enemy HP", isOn: $session.revealEnemyHP)
                    Button {
                        session.presentQuickMenu = false
                        session.gamepad.pulseButton(.X)
                    } label: {
                        Label("Open In-Game Menu (X)", systemImage: "line.3.horizontal")
                    }
                } header: {
                    Text("Game")
                } footer: {
                    Text("Enemy HP is hidden by default, as the game intends.")
                }

                if session.controlMode == .hybrid || session.controlMode == .touchScreen {
                    Section("Touch Controls") {
                        controlRow("Drag on game", "Move · pull further to run")
                        controlRow("Tap on game", "A: talk, check, confirm")
                        controlRow("Two-finger tap", "B: cancel")
                        controlRow("Menu", "X: open the game menu")
                        controlRow("FF", "Toggle fast-forward")
                    }
                } else {
                    Section("Controller") {
                        controlRow("A (Right)", "Talk, check, confirm")
                        controlRow("B (Bottom)", "Cancel · hold to run")
                        controlRow("X (Top)", "Menu")
                        controlRow("L + R", "Run from battle")
                        controlRow("R2", "Hold to fast-forward")
                        controlRow("L2", "Next companion tab")
                    }
                }

                Section("ROM & Saves") {
                    Button {
                        session.presentQuickMenu = false
                        DispatchQueue.main.asyncAfter(deadline: .now() + 0.25) {
                            session.presentSaveImporter = true
                        }
                    } label: {
                        Label("Import SNES Save (.srm)", systemImage: "square.and.arrow.down")
                    }

                    Button {
                        session.presentQuickMenu = false
                        DispatchQueue.main.asyncAfter(deadline: .now() + 0.25) {
                            session.presentRomPicker = true
                        }
                    } label: {
                        Label("Change ROM File", systemImage: "folder")
                    }

                    Button(role: .destructive) {
                        session.resetGame()
                        session.presentQuickMenu = false
                    } label: {
                        Label("Reset Game (unsaved progress is lost)", systemImage: "arrow.counterclockwise")
                    }
                }
            }
            .navigationTitle("Chrono Duo")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) {
                    Button("Done") { session.presentQuickMenu = false }
                }
            }
            .onAppear { session.refreshStateSlots() }
        }
        .preferredColorScheme(.dark)
        .presentationDetents([.medium, .large])
    }

    @ViewBuilder
    private func resumePromptOverlay(size: CGSize, topInset: CGFloat, isUnfoldedInner: Bool, isLandscape: Bool) -> some View {
        let fontRev = CTPixelFont.shared.revision
        let cardW = min(336, max(260, size.width - 36))
        let card = VStack(spacing: 12) {
            // App logo framed inside a crisp Chrono gold-beveled pixel window
            ZStack {
                CTPixelSurface(pixelSize: 1.5, fontRevision: fontRev) { c in
                    c.gameWindow(0, 0, c.width, c.height, lit: false, accent: true)
                }
                Image("AppLogo")
                    .resizable()
                    .interpolation(.high)
                    .scaledToFill()
                    .padding(5)
                    .clipped()
            }
            .frame(width: 72, height: 72)

            // Title + prompt copy in the game's 8x8 ROM pixel font
            VStack(spacing: 6) {
                ctPixelText("CHRONO DUO", palette: CTTheme.textGold, pixelSize: 1.667, fontRev: fontRev)
                    .frame(height: 16)
                ctPixelText("Continue from where", palette: CTTheme.textWhite, pixelSize: 1.333, fontRev: fontRev)
                    .frame(height: 13)
                ctPixelText("you left off?", palette: CTTheme.textWhite, pixelSize: 1.333, fontRev: fontRev)
                    .frame(height: 13)
            }
            .padding(.top, 2)

            // Primary & secondary Chrono stone window buttons (matching Talk / OK & Back)
            VStack(spacing: 9) {
                CTPixelDialogButton(title: "Continue", accent: true, fontRev: fontRev) {
                    session.chooseResumeContinue()
                }
                .frame(height: 44)

                CTPixelDialogButton(title: "Start New Game", accent: false, fontRev: fontRev) {
                    session.chooseStartNewGame()
                }
                .frame(height: 42)
            }
            .padding(.top, 4)

            ctPixelText("In-game saves stay safe.", palette: CTTheme.textGrey, pixelSize: 1.15, fontRev: fontRev)
                .frame(height: 12)
                .padding(.top, 2)
        }
        .padding(.horizontal, 18)
        .padding(.vertical, 18)
        .frame(width: cardW)
        .background(
            CTPixelSurface(pixelSize: 1.5, fontRevision: fontRev) { c in
                c.gameWindow(0, 0, c.width, c.height, lit: false)
            }
        )
        .shadow(color: .black.opacity(0.75), radius: 18, y: 8)

        ZStack {
            Color.black.opacity(0.68)
                .ignoresSafeArea()
                .contentShape(Rectangle())

            if isUnfoldedInner && !isLandscape {
                let upperH = floor((size.height - duoHingeGap) * 0.5)
                let lowerH = size.height - duoHingeGap - upperH
                VStack(spacing: 0) {
                    ZStack { card }
                        .padding(.top, topInset)
                        .frame(width: size.width, height: upperH)
                    Spacer().frame(height: duoHingeGap + lowerH)
                }
            } else {
                card
            }
        }
    }

    private func ctPixelText(
        _ text: String,
        palette: (UInt32, UInt32, UInt32),
        pixelSize: CGFloat,
        fontRev: Int
    ) -> some View {
        CTPixelSurface(pixelSize: pixelSize, fontRevision: fontRev) { c in
            let font = CTPixelFont.shared
            let tw = font.measure(text)
            let x = max(0, (c.width - tw) / 2)
            let y = max(0, (c.height - font.lineHeight) / 2)
            font.drawGame(text, at: x, y: y, palette: palette, into: &c)
        }
        .allowsHitTesting(false)
    }

    private func controlRow(_ key: String, _ desc: String) -> some View {
        HStack {
            Text(key).font(.system(size: 13, weight: .semibold, design: .monospaced))
            Spacer()
            Text(desc).font(.system(size: 13)).foregroundStyle(.secondary)
                .multilineTextAlignment(.trailing)
        }
    }
}

/// Tall Chrono stone companion tab button for the open-landscape handheld flanks.
private struct LandscapeTabButton: View {
    let title: String
    let active: Bool
    let action: () -> Void

    init(_ title: String, active: Bool, action: @escaping () -> Void) {
        self.title = title
        self.active = active
        self.action = action
    }

    var body: some View {
        let font = CTPixelFont.shared
        Button {
            action()
        } label: {
            CTPixelSurface(pixelSize: 1.45, fontRevision: font.revision) { c in
                let bg = active ? CTTheme.hexPanelHi : CTTheme.hexPanel
                let border = active ? CTTheme.hexAccent : CTTheme.hexBorder
                let fg = active ? CTTheme.hexAccent : CTTheme.hexText
                c.panel(0, 0, c.width, c.height, bg: bg, border: border, doubleEdge: false)
                let tw = font.measure(title, scale: 1)
                let tx = max(3, (c.width - tw) / 2)
                let ty = max(2, (c.height - font.lineHeight) / 2)
                font.draw(title, at: tx, y: ty, color: fg, shadow: nil, scale: 1, into: &c)
            }
        }
        .buttonStyle(.plain)
    }
}

/// Chrono Trigger stone-framed pixel-art dialog button matching the companion & touch deck.
private struct CTPixelDialogButton: View {
    let title: String
    let accent: Bool
    let fontRev: Int
    let action: () -> Void

    @State private var isPressed = false

    var body: some View {
        CTPixelSurface(pixelSize: 1.5, fontRevision: fontRev) { c in
            let lit = isPressed || accent
            c.gameWindow(0, 0, c.width, c.height, lit: lit, pressed: isPressed, accent: accent)
            let font = CTPixelFont.shared
            let tw = font.measure(title)
            let x = max(4, (c.width - tw) / 2)
            let y = max(3, (c.height - font.lineHeight) / 2 + (isPressed ? 1 : 0))
            let pal = accent ? CTTheme.textGold : CTTheme.textWhite
            font.drawGame(title, at: x, y: y, palette: pal, into: &c)
        }
        .contentShape(Rectangle())
        .gesture(
            DragGesture(minimumDistance: 0)
                .onChanged { value in
                    isPressed = value.location.x >= 0 && value.location.y >= 0
                }
                .onEnded { value in
                    let inside = value.location.x >= -12 && value.location.y >= -12
                    isPressed = false
                    if inside { action() }
                }
        )
    }
}
