#import "CTEngineBridge.h"
#import <UIKit/UIKit.h>
#include <compression.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "ct_ram.h"
#include "ct_duo_hooks.h"
#include "ct_srm_import.h"

extern "C" {
#include "convert.h"
#include "battle/fighters.h"
#include "btlgfx/btlgfx.h"
#include "data/data.h"
#include "field/field.h"
#include "input/pads.h"
#include "input/touch_game.h"
#include "menu/menu.h"
#include "scene/scene.h"
#include "sound/sound_state.h"
#include "system/game.h"
#include "system/language.h"
#include "system/print.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "world/world.h"
}

namespace {

#include "ct_locations.inc"

constexpr uint32_t kCtCrc = 0x2d206bf7u;      // Chrono Trigger (USA), headerless
constexpr size_t kCtSize = 0x400000;          // 4 MB
constexpr uint32_t kDuoStateMagic = 0x43544431u; // "CTD1"
constexpr size_t kMaxRewindSnapshots = 30;    // 5 minutes at 10s intervals

uint32_t crc32(const uint8_t *d, size_t n) {
    static uint32_t table[256];
    if (!table[1]) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1u) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
    }
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; i++) c = table[(c ^ d[i]) & 0xffu] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

bool fileExists(const std::string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && st.st_size > 0;
}

bool writeFileAtomic(const std::string &path, const uint8_t *data, size_t n) {
    std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char *>(data), (std::streamsize)n);
        if (!f) return false;
    }
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

std::vector<uint8_t> readFile(const std::string &path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

void screenShift(int &dx, int &dy) {
    static const int kOrbit[8][2] = {{0, 0}, {1, 0}, {2, 1}, {2, 2}, {1, 2}, {0, 1}, {1, 1}, {2, 0}};
    int k = static_cast<int>((nowMs() / (3 * 60 * 1000)) % 8);
    dx = kOrbit[k][0];
    dy = kOrbit[k][1];
}

const char *locationNameForId(int id) {
    for (const auto &l : kLocations) {
        if (l.id == id) return l.name;
    }
    return "";
}

std::string decodeCTText(const uint8_t *p, int len) {
    std::string s;
    for (int i = 0; i < len; i++) {
        uint8_t c = p[i];
        if (c == 0x00) break;
        if (c >= 0xA0 && c <= 0xB9) s += char('A' + c - 0xA0);
        else if (c >= 0xBA && c <= 0xD3) s += char('a' + c - 0xBA);
        else if (c >= 0xD4 && c <= 0xDD) s += char('0' + c - 0xD4);
        else if (c == 0xFF) s += ' ';
        else if (c == 0xDE) s += '!';
        else if (c == 0xDF) s += '?';
        else if (c == 0xE0) s += '/';
        else if (c == 0xE1 || c == 0xE2) s += '"';
        else if (c == 0xE3) s += ':';
        else if (c == 0xE4) s += '&';
        else if (c == 0xE5) s += '(';
        else if (c == 0xE6) s += ')';
        else if (c == 0xE7) s += '\'';
        else if (c == 0xE8) s += '.';
        else if (c == 0xE9) s += ',';
        else if (c == 0xEA) s += '=';
        else if (c == 0xEB) s += '-';
        else if (c == 0xEC) s += '+';
        else if (c == 0xED) s += '%';
        else if (c == 0xEE) s += '#';
        else if (c == 0xEF) s += ' ';
    }
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

NSString *ns(const std::string &s) {
    return [NSString stringWithUTF8String:s.c_str()] ?: @"";
}

// Convert Chrono Duo CTButton enum -> native/ct SNES Buttons bitmask.
uint16_t ctButtonToMask(int btn) {
    switch (btn) {
        case CTButtonB:      return BUTTON_B;
        case CTButtonY:      return BUTTON_Y;
        case CTButtonSelect: return BUTTON_SELECT;
        case CTButtonStart:  return BUTTON_START;
        case CTButtonUp:     return BUTTON_UP;
        case CTButtonDown:   return BUTTON_DOWN;
        case CTButtonLeft:   return BUTTON_LEFT;
        case CTButtonRight:  return BUTTON_RIGHT;
        case CTButtonA:      return BUTTON_A;
        case CTButtonX:      return BUTTON_X;
        case CTButtonL:      return BUTTON_L;
        case CTButtonR:      return BUTTON_R;
        default:             return 0;
    }
}

struct NativeMember {
    int id = -1;
    std::string name;
    int hp = 0, maxHp = 0, mp = 0, maxMp = 0;
    int level = 0, exp = 0, expNext = 0, tpNext = 0;
    int power = 0, stamina = 0, speed = 0, magic = 0, hit = 0, evade = 0, mdef = 0;
    int attack = 0, defense = 0;
    int weapon = 0, armor = 0, helmet = 0, accessory = 0;
    int techsLearned = 0;
    uint8_t singleTechMask = 0;
    int atb = -1;
};

struct NativeItem { int id = 0; int count = 0; };
struct NativeEnemy { int slot = 0; int hp = 0; int maxHp = 0; std::string name; };

struct NativeSnapshot {
    bool inGame = false;
    bool fieldIdle = false;
    CTScene scene = CTSceneBoot;
    int party[3] = {-1, -1, -1};
    int reserve[6] = {-1, -1, -1, -1, -1, -1};
    NativeMember chars[7];
    uint8_t dualTechMasks[15] = {};
    uint8_t tripleTechMasks[15] = {};
    int gold = 0;
    int playSeconds = 0;
    int location = -1;
    std::string locationName;
    std::vector<NativeItem> items;
    std::vector<NativeEnemy> enemies;
    uint64_t frame = 0;
};

struct StateFileHeader {
    uint32_t magic;
    uint32_t programPrint;
    uint32_t dataPrint;
    uint32_t rawStateBytes;
    uint32_t payloadBytes;
    uint32_t payloadPrint;
    uint8_t  compressed;
    uint8_t  pad[3];
};

struct CompressedRewind {
    uint32_t rawBytes = 0;
    bool compressed = false;
    std::vector<uint8_t> bytes;
};

enum class EngineCmdType {
    None,
    SaveSlot,
    LoadSlot,
    SaveResume,
    LoadResume,
    Rewind,
    Reset,
    ReloadSaves
};

struct EngineCommand {
    EngineCmdType type = EngineCmdType::None;
    int arg = 0;
    bool done = false;
    bool ok = false;
};

struct ConvertProgressBox {
    void (^block)(double);
};

int onConvertProgress(void *ctx, double frac) {
    auto *box = static_cast<ConvertProgressBox *>(ctx);
    if (box && box->block) {
        double clamped = std::clamp(frac, 0.0, 1.0);
        dispatch_async(dispatch_get_main_queue(), ^{
            box->block(clamped);
        });
    }
    return 1;
}

}  // namespace

// MARK: - Snapshot value objects

@interface CTTechInfo ()
@property (nonatomic, readwrite) NSInteger techId;
@property (nonatomic, readwrite, copy) NSString *name;
@property (nonatomic, readwrite) NSInteger icon;
@property (nonatomic, readwrite) NSInteger mp;
@property (nonatomic, readwrite) BOOL learned;
@property (nonatomic, readwrite) NSArray<NSNumber *> *memberIds;
@end
@implementation CTTechInfo
@end

@interface CTMemberInfo ()
@property (nonatomic, readwrite) NSInteger characterId;
@property (nonatomic, readwrite, copy) NSString *name;
@property (nonatomic, readwrite) NSInteger hp, maxHp, mp, maxMp;
@property (nonatomic, readwrite) NSInteger level, exp, expNext, tpNext;
@property (nonatomic, readwrite) NSInteger power, stamina, speed, magic, hit, evade, magicDefense, attack, defense;
@property (nonatomic, readwrite, copy) NSString *weapon, *armor, *helmet, *accessory;
@property (nonatomic, readwrite) NSInteger weaponIcon, armorIcon, helmetIcon, accessoryIcon;
@property (nonatomic, readwrite) NSInteger techsLearned;
@property (nonatomic, readwrite) NSArray<CTTechInfo *> *singleTechs;
@property (nonatomic, readwrite) NSInteger atb;
@end
@implementation CTMemberInfo
@end

@interface CTItemInfo ()
@property (nonatomic, readwrite) NSInteger itemId;
@property (nonatomic, readwrite, copy) NSString *name;
@property (nonatomic, readwrite) NSInteger count;
@property (nonatomic, readwrite) NSInteger icon;
@end
@implementation CTItemInfo
@end

@interface CTEnemyInfo ()
@property (nonatomic, readwrite) NSInteger slot;
@property (nonatomic, readwrite) NSInteger hp, maxHp;
@property (nonatomic, readwrite, copy) NSString *name;
@end
@implementation CTEnemyInfo
@end

@interface CTGameSnapshot ()
@property (nonatomic, readwrite) BOOL inGame;
@property (nonatomic, readwrite) BOOL fieldIdle;
@property (nonatomic, readwrite) CTScene scene;
@property (nonatomic, readwrite) NSArray<CTMemberInfo *> *party;
@property (nonatomic, readwrite) NSArray<CTMemberInfo *> *reserve;
@property (nonatomic, readwrite) NSArray<CTItemInfo *> *items;
@property (nonatomic, readwrite) NSArray<CTTechInfo *> *dualTechs;
@property (nonatomic, readwrite) NSArray<CTTechInfo *> *tripleTechs;
@property (nonatomic, readwrite) NSArray<CTEnemyInfo *> *enemies;
@property (nonatomic, readwrite) NSInteger gold;
@property (nonatomic, readwrite) NSInteger playSeconds;
@property (nonatomic, readwrite) NSInteger location;
@property (nonatomic, readwrite, copy) NSString *locationName;
@property (nonatomic, readwrite) uint64_t frame;
@end
@implementation CTGameSnapshot
@end

// Global active bridge pointer for game-thread callbacks from main.c.
static std::mutex g_activeBridgeLock;
static __weak CTEngineBridge *g_activeBridge = nil;

@interface CTEngineBridge ()
- (void)handleGameThreadInit;
- (void)handleGameThreadFrame;
@end

extern "C" void duo_on_game_init(void) {
    CTEngineBridge *b = nil;
    {
        std::lock_guard<std::mutex> l(g_activeBridgeLock);
        b = g_activeBridge;
    }
    if (b) [b handleGameThreadInit];
}

extern "C" void duo_on_game_frame(void) {
    CTEngineBridge *b = nil;
    {
        std::lock_guard<std::mutex> l(g_activeBridgeLock);
        b = g_activeBridge;
    }
    if (b) [b handleGameThreadFrame];
}

// MARK: - Bridge

@implementation CTEngineBridge {
    std::string _saveDir;

    std::atomic<bool> _running;
    std::atomic<bool> _gameInited;
    std::atomic<bool> _gameFramed;
    std::atomic<bool> _paused;
    std::atomic<int>  _haptic;
    std::atomic<int>  _scene;
    std::atomic<bool> _fieldIdle;
    std::atomic<bool> _hasWalkTarget;
    std::atomic<float> _walkTargetNormX, _walkTargetNormY;
    std::atomic<bool> _ffToggle, _ffHold;
    std::atomic<int>  _ffSpeed;
    std::atomic<bool> _autoRun;
    std::atomic<bool> _hideBattleHud;
    std::atomic<int>  _topW, _topH;
    std::atomic<uint64_t> _snapGen;
    std::atomic<int64_t>  _lastMotionMs;
    std::atomic<int>  _rewindCount;
    uint64_t _gameFrameCount;
    int _rewindTicks;
    uint32_t _programPrint;
    uint32_t _dataPrint;

    // Input & touch-to-walk state (protected by _inputLock).
    std::mutex _inputLock;
    bool _userHeld[12];
    bool _navHeld[5]; // up, down, left, right, B (run)
    int  _walkMode;   // 0 = off, 1 = tap-to-walk, 2 = follow-finger
    int  _walkTargetWorldX, _walkTargetWorldY;
    int  _stuckRefX, _stuckRefY, _stuckFrames;
    float _followScreenX, _followScreenY;
    int  _playerWorldX, _playerWorldY, _playerScreenX, _playerScreenY;
    bool _canAutoRun;

    // Command queue for game-thread operations (save/load state, rewind, reset).
    std::mutex _cmdLock;
    std::condition_variable _cmdCv;
    std::deque<EngineCommand *> _cmdQueue;
    std::deque<CompressedRewind> _rewindRing; // game-thread only

    // Snapshot & ROM lookup tables (protected by _snapLock).
    std::mutex _snapLock;
    NativeSnapshot _gameSnap;
    std::vector<std::string> _itemNames;
    std::vector<int> _itemIcons;
    std::vector<std::string> _techNames;
    std::vector<int> _techIcons;
    std::vector<int> _techMp;
    std::vector<std::string> _enemyNames;
    std::vector<uint8_t> _font;

    // Haptic tracking (game thread only).
    int _prevScene;
    int _prevLevel[7];
    int _prevHp[7];
    size_t _prevEnemies;
    int _prevMotionX, _prevMotionY;
}

+ (CTRomStatus)checkROMAtPath:(NSString *)path {
    std::ifstream f([path fileSystemRepresentation], std::ios::binary);
    if (!f) return CTRomStatusUnreadable;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    if (data.empty()) return CTRomStatusUnreadable;
    const uint8_t *ptr = data.data();
    size_t sz = data.size();
    if (sz == kCtSize + 512) { ptr += 512; sz -= 512; }
    if (sz != kCtSize) return CTRomStatusWrongSize;
    return crc32(ptr, sz) == kCtCrc ? CTRomStatusOk : CTRomStatusWrongGame;
}

+ (BOOL)needsGameDataConversionForSaveDirectory:(NSString *)saveDir {
    if (!saveDir.length) return YES;
    std::string datPath = std::string([saveDir fileSystemRepresentation]) + "/game.dat";
    return !fileExists(datPath);
}

- (instancetype)init {
    self = [super init];
    if (self) {
        _running.store(false);
        _gameInited.store(false);
        _gameFramed.store(false);
        _paused.store(false);
        _haptic.store(0);
        _scene.store(CTSceneBoot);
        _fieldIdle.store(false);
        _hasWalkTarget.store(false);
        _walkTargetNormX.store(0.5f);
        _walkTargetNormY.store(0.5f);
        _ffToggle.store(false);
        _ffHold.store(false);
        _ffSpeed.store(3);
        _autoRun.store(false);
        _hideBattleHud.store(true);
        _topW.store(256);
        _topH.store(224);
        _snapGen.store(0);
        _lastMotionMs.store(nowMs());
        _rewindCount.store(0);
        _gameFrameCount = 0;
        _rewindTicks = 0;
        _programPrint = 0;
        _dataPrint = 0;
        for (int i = 0; i < 12; i++) _userHeld[i] = false;
        for (int i = 0; i < 5; i++) _navHeld[i] = false;
        _walkMode = 0;
        _walkTargetWorldX = _walkTargetWorldY = 0;
        _stuckRefX = _stuckRefY = _stuckFrames = 0;
        _followScreenX = 128.0f;
        _followScreenY = 112.0f;
        _playerWorldX = _playerWorldY = 0;
        _playerScreenX = 128; _playerScreenY = 112;
        _canAutoRun = false;
        _prevScene = CTSceneBoot;
        _prevEnemies = 0;
        _prevMotionX = _prevMotionY = 0;
        for (int i = 0; i < 7; i++) { _prevLevel[i] = 0; _prevHp[i] = 0; }
    }
    return self;
}

- (void)dealloc {
    [self stop];
}

- (BOOL)isRunning { return _running.load(std::memory_order_acquire); }
- (NSInteger)topWidth { return _topW.load(std::memory_order_relaxed); }
- (NSInteger)topHeight { return _topH.load(std::memory_order_relaxed); }
- (BOOL)isFastForward { return _ffToggle.load(std::memory_order_relaxed); }
- (CTScene)scene { return static_cast<CTScene>(_scene.load(std::memory_order_relaxed)); }
- (BOOL)isFieldIdle { return _fieldIdle.load(std::memory_order_relaxed); }
- (BOOL)hasWalkTarget { return _hasWalkTarget.load(std::memory_order_relaxed); }
- (float)walkTargetNormX { return _walkTargetNormX.load(std::memory_order_relaxed); }
- (float)walkTargetNormY { return _walkTargetNormY.load(std::memory_order_relaxed); }
- (uint64_t)topGeneration { return duo_get_frame_generation(); }
- (uint64_t)snapshotGeneration { return _snapGen.load(std::memory_order_acquire); }
- (NSInteger)rewindCount { return _rewindCount.load(std::memory_order_relaxed); }

- (NSInteger)stillSeconds {
    int64_t t = _lastMotionMs.load(std::memory_order_relaxed);
    return t > 0 ? static_cast<NSInteger>((nowMs() - t) / 1000) : 0;
}

// MARK: - ROM metadata, conversion & launch

- (BOOL)loadROMTablesFromBytes:(const uint8_t *)rom size:(size_t)sz {
    if (sz < kCtSize) return NO;
    std::lock_guard<std::mutex> s(_snapLock);
    _itemNames.assign(256, std::string());
    _itemIcons.assign(256, 0);
    for (int i = 1; i <= 0xF1; i++) {
        const uint8_t *p = rom + ctd::ram::kRomItemNames + static_cast<size_t>(i) * 11;
        _itemIcons[i] = (p[0] >= 0x20 && p[0] < 0x30) ? p[0] : 0;
        _itemNames[i] = decodeCTText(p + 1, 10);
    }
    _techNames.assign(117, std::string());
    _techIcons.assign(117, 0);
    _techMp.assign(57, 0);
    for (int i = 1; i <= 116; i++) {
        const uint8_t *p = rom + ctd::ram::kRomTechNames + static_cast<size_t>(i - 1) * 11;
        _techIcons[i] = (p[0] == 0x2F) ? 0x2F : 0;
        int off = (p[0] == 0x2F) ? 1 : 0;
        _techNames[i] = decodeCTText(p + off, 11 - off);
        if (i <= 56) _techMp[i] = rom[ctd::ram::kRomTechMp + static_cast<size_t>(i - 1)];
    }
    _enemyNames.assign(256, std::string());
    for (int i = 0; i < 256; i++) {
        _enemyNames[i] = decodeCTText(rom + ctd::ram::kRomEnemyNames + static_cast<size_t>(i) * 11, 11);
    }
    if (sz >= ctd::ram::kRomFont8 + 4096) {
        _font.assign(rom + ctd::ram::kRomFont8, rom + ctd::ram::kRomFont8 + 4096);
    }
    return YES;
}

- (BOOL)prepareGameDataFromROMPath:(NSString *)romPath
                     saveDirectory:(NSString *)saveDir
                          progress:(void (^ _Nullable)(double fraction))progress
                             error:(NSString * _Nullable * _Nullable)outError {
    auto data = readFile([romPath fileSystemRepresentation]);
    if (data.empty()) {
        if (outError) *outError = @"Could not read the Chrono Trigger ROM file.";
        return NO;
    }
    const uint8_t *rom = data.data();
    size_t sz = data.size();
    if (sz == kCtSize + 512) { rom += 512; sz -= 512; }
    if (sz != kCtSize || crc32(rom, sz) != kCtCrc) {
        if (outError) *outError = @"Not an unmodified Chrono Trigger (USA) 4 MB ROM.";
        return NO;
    }

    [self loadROMTablesFromBytes:rom size:sz];

    _saveDir = [saveDir fileSystemRepresentation];
    duo_host_set_save_dir(_saveDir.c_str());

    // Migrate v1.0 LakeSnes chrono.srm if present (creating chrono.srm.v1.0-backup first).
    ct_srm_migrate_v1_if_needed(_saveDir.c_str());

    // Clean any legacy LakeSnes quick-save states once (incompatible binary format).
    std::string migratedMark = _saveDir + "/native-v1.1";
    if (!fileExists(migratedMark)) {
        std::remove((_saveDir + "/resume.st").c_str());
        for (int i = 0; i < 3; i++) {
            std::remove((_saveDir + "/state" + std::to_string(i) + ".st").c_str());
        }
        const uint8_t one = '1';
        writeFileAtomic(migratedMark, &one, 1);
    }

    std::string datPath = _saveDir + "/game.dat";
    if (!fileExists(datPath)) {
        size_t datBytes = 0;
        char why[256] = "";
        ConvertProgressBox box{ progress };
        uint8_t *dat = convert_cartridges(rom, nullptr, &datBytes,
                                          progress ? onConvertProgress : nullptr,
                                          progress ? &box : nullptr,
                                          why, sizeof why);
        if (!dat || datBytes == 0) {
            if (outError) {
                *outError = [NSString stringWithFormat:@"Failed to convert ROM: %s", why[0] ? why : "unknown error"];
            }
            free(dat);
            return NO;
        }
        bool ok = writeFileAtomic(datPath, dat, datBytes);
        free(dat);
        if (!ok) {
            if (outError) *outError = @"Could not write converted game.dat to storage.";
            return NO;
        }
    }
    return YES;
}

- (void)launchEngineThread {
    {
        std::lock_guard<std::mutex> l(g_activeBridgeLock);
        g_activeBridge = self;
    }
    _gameInited.store(false, std::memory_order_release);
    _gameFramed.store(false, std::memory_order_release);
    _paused.store(false, std::memory_order_release);
    duo_set_paused(0);
    duo_set_hide_battle_hud(_hideBattleHud.load(std::memory_order_relaxed) ? 1 : 0);
    [self updateEffectiveFFSpeed];
    _lastMotionMs.store(nowMs(), std::memory_order_relaxed);
    _rewindCount.store(0, std::memory_order_relaxed);
    _rewindTicks = 0;
    _gameFrameCount = 0;
    _running.store(true, std::memory_order_release);
    duo_host_start_game_thread();

    // Wait briefly (up to 3s) for init() and the first unpaused frame, which starts the sound program.
    int64_t deadline = nowMs() + 3000;
    while ((!_gameInited.load(std::memory_order_acquire) || !_gameFramed.load(std::memory_order_acquire))
           && duo_host_is_running() && nowMs() < deadline) {
        usleep(2000);
    }
}

- (void)prepareAndStartWithROMPath:(NSString *)romPath
                     saveDirectory:(NSString *)saveDir
                          progress:(void (^ _Nullable)(double fraction))progress
                        completion:(void (^)(BOOL ok, NSString * _Nullable errorMessage))completion {
    if (_running.load(std::memory_order_acquire)) {
        dispatch_async(dispatch_get_main_queue(), ^{ completion(YES, nil); });
        return;
    }
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSString *err = nil;
        BOOL ok = [self prepareGameDataFromROMPath:romPath saveDirectory:saveDir progress:progress error:&err];
        if (ok) {
            [self launchEngineThread];
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(ok, err);
        });
    });
}

- (BOOL)startWithROMPath:(NSString *)romPath saveDirectory:(NSString *)saveDir {
    if (_running.load(std::memory_order_acquire)) return YES;
    NSString *err = nil;
    if (![self prepareGameDataFromROMPath:romPath saveDirectory:saveDir progress:nil error:&err]) {
        return NO;
    }
    [self launchEngineThread];
    return YES;
}

- (void)stop {
    if (!_running.exchange(false, std::memory_order_acq_rel)) return;
    [self suspend];
    duo_set_paused(0);
    duo_host_stop_game_thread();
    {
        std::lock_guard<std::mutex> l(g_activeBridgeLock);
        if (g_activeBridge == self) g_activeBridge = nil;
    }
    {
        std::lock_guard<std::mutex> l(_cmdLock);
        for (auto *cmd : _cmdQueue) {
            cmd->ok = false;
            cmd->done = true;
        }
        _cmdQueue.clear();
        _cmdCv.notify_all();
    }
    _gameInited.store(false, std::memory_order_release);
}

// MARK: - Layer, CRT & Lifecycle

- (void)attachMetalLayer:(nullable id)layer
              pixelWidth:(NSInteger)pw
             pixelHeight:(NSInteger)ph
              pointWidth:(CGFloat)tw
             pointHeight:(CGFloat)th
                   scale:(CGFloat)scale {
    duo_host_set_layer((__bridge void *)layer, (int)pw, (int)ph, (float)tw, (float)th, (float)scale);
}

- (void)resizeMetalLayerPixelWidth:(NSInteger)pw
                       pixelHeight:(NSInteger)ph
                        pointWidth:(CGFloat)tw
                       pointHeight:(CGFloat)th
                             scale:(CGFloat)scale {
    duo_host_resize((int)pw, (int)ph, (float)tw, (float)th, (float)scale);
}

- (void)setCRTMode:(int32_t)mode flags:(int32_t)flags {
    duo_set_crt((int)mode, (int)flags);
}

- (void)setDimmed:(BOOL)dimmed {
    duo_set_dimmed(dimmed ? 1 : 0);
}

- (void)setForce43:(BOOL)force43 {
    duo_set_force_43(force43 ? 1 : 0);
}

- (void)setPaused:(BOOL)paused {
    _paused.store(paused, std::memory_order_release);
    if (paused) {
        [self releaseAllButtons];
        if (_running.load(std::memory_order_acquire) && _gameSnap.inGame) {
            [self runCommand:EngineCmdType::SaveResume arg:0];
        }
    }
    duo_set_paused(paused ? 1 : 0);
}

- (void)setBackgroundActive:(BOOL)active {
    duo_host_set_active(active ? 1 : 0);
}

- (void)suspend {
    if (!_running.load(std::memory_order_acquire)) return;
    bool inGame = false;
    {
        std::lock_guard<std::mutex> l(_snapLock);
        inGame = _gameSnap.inGame;
    }
    if (inGame) {
        [self runCommand:EngineCmdType::SaveResume arg:0];
    }
}

- (void)vsyncWithTimestampNanos:(int64_t)timestampNanos {
    (void)timestampNanos;
    int ox = 0, oy = 0;
    screenShift(ox, oy);
    duo_set_orbit(ox, oy);
}

// MARK: - Input & Direct Touch-to-Walk

- (void)syncPadMaskLocked {
    uint16_t mask = 0;
    for (int i = 0; i < 12; i++) {
        if (_userHeld[i]) mask |= ctButtonToMask(i);
    }
    if (_navHeld[0]) mask |= BUTTON_UP;
    if (_navHeld[1]) mask |= BUTTON_DOWN;
    if (_navHeld[2]) mask |= BUTTON_LEFT;
    if (_navHeld[3]) mask |= BUTTON_RIGHT;
    if (_navHeld[4]) mask |= BUTTON_B;
    bool moving = (mask & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT)) != 0;
    if (_autoRun.load(std::memory_order_relaxed) && moving && _canAutoRun) {
        mask |= BUTTON_B;
    }
    duo_set_pad_mask(mask);
}

- (void)clearNavLocked {
    _walkMode = 0;
    _stuckFrames = 0;
    for (int i = 0; i < 5; i++) _navHeld[i] = false;
    _hasWalkTarget.store(false, std::memory_order_relaxed);
    [self syncPadMaskLocked];
}

- (void)setButton:(CTButton)button pressed:(BOOL)pressed {
    if (button < 0 || button >= 12) return;
    std::lock_guard<std::mutex> g(_inputLock);
    if (pressed && (button == CTButtonUp || button == CTButtonDown || button == CTButtonLeft || button == CTButtonRight)) {
        [self clearNavLocked];
    }
    _userHeld[static_cast<int>(button)] = pressed;
    [self syncPadMaskLocked];
}

- (void)releaseAllButtons {
    std::lock_guard<std::mutex> g(_inputLock);
    for (int i = 0; i < 12; i++) _userHeld[i] = false;
    [self clearNavLocked];
}

- (BOOL)setWalkTargetNormX:(CGFloat)nx y:(CGFloat)ny {
    std::lock_guard<std::mutex> g(_inputLock);
    if (!_fieldIdle.load(std::memory_order_relaxed)) {
        [self clearNavLocked];
        return NO;
    }
    int tw = _topW.load(std::memory_order_relaxed);
    int th = _topH.load(std::memory_order_relaxed);
    float gx = static_cast<float>(std::clamp(nx, 0.0, 1.0)) * tw;
    float gy = static_cast<float>(std::clamp(ny, 0.0, 1.0)) * th;
    float dx = gx - static_cast<float>(_playerScreenX);
    float dy = gy - static_cast<float>(_playerScreenY);
    if (std::hypot(dx, dy) <= 18.0f) {
        [self clearNavLocked];
        return NO;
    }
    _walkTargetWorldX = _playerWorldX + static_cast<int>(std::lround(dx));
    _walkTargetWorldY = _playerWorldY + static_cast<int>(std::lround(dy));
    _stuckRefX = _playerWorldX;
    _stuckRefY = _playerWorldY;
    _stuckFrames = 0;
    _walkMode = 1;
    _walkTargetNormX.store(static_cast<float>(std::clamp(nx, 0.0, 1.0)), std::memory_order_relaxed);
    _walkTargetNormY.store(static_cast<float>(std::clamp(ny, 0.0, 1.0)), std::memory_order_relaxed);
    _hasWalkTarget.store(true, std::memory_order_relaxed);
    return YES;
}

- (void)setFollowFingerNormX:(CGFloat)nx y:(CGFloat)ny {
    std::lock_guard<std::mutex> g(_inputLock);
    _followScreenX = static_cast<float>(std::clamp(nx, 0.0, 1.0)) * _topW.load(std::memory_order_relaxed);
    _followScreenY = static_cast<float>(std::clamp(ny, 0.0, 1.0)) * _topH.load(std::memory_order_relaxed);
    _walkMode = 2;
    _hasWalkTarget.store(false, std::memory_order_relaxed);
}

- (void)clearWalkTarget {
    std::lock_guard<std::mutex> g(_inputLock);
    [self clearNavLocked];
}

- (void)updateEffectiveFFSpeed {
    bool on = _ffToggle.load(std::memory_order_relaxed) || _ffHold.load(std::memory_order_relaxed);
    duo_set_ff_speed(on ? _ffSpeed.load(std::memory_order_relaxed) : 1);
}

- (void)toggleFastForward {
    bool next = !_ffToggle.load(std::memory_order_relaxed);
    _ffToggle.store(next, std::memory_order_relaxed);
    [self updateEffectiveFFSpeed];
}

- (void)setFastForwardToggle:(BOOL)enabled {
    _ffToggle.store(enabled, std::memory_order_relaxed);
    [self updateEffectiveFFSpeed];
}

- (void)setFastForwardHold:(BOOL)held {
    _ffHold.store(held, std::memory_order_relaxed);
    [self updateEffectiveFFSpeed];
}

- (void)setFastForwardSpeed:(NSInteger)speed {
    int s = std::clamp((int)speed, 2, 8);
    _ffSpeed.store(s, std::memory_order_relaxed);
    [self updateEffectiveFFSpeed];
}

- (void)setAutoRun:(BOOL)enabled {
    _autoRun.store(enabled, std::memory_order_relaxed);
    std::lock_guard<std::mutex> g(_inputLock);
    [self syncPadMaskLocked];
}

- (void)setTopExtraColumns:(NSInteger)extraColumns {
    // Kept for backwards API compatibility: extraColumns == 0 enforces 4:3, > 0 unlocks native widescreen.
    duo_set_force_43(extraColumns <= 0 ? 1 : 0);
}

- (void)setHideBattleHud:(BOOL)hide {
    _hideBattleHud.store(hide, std::memory_order_relaxed);
    duo_set_hide_battle_hud(hide ? 1 : 0);
}

- (void)setOverclock:(BOOL)enabled {
    (void)enabled; // native/ct runs natively at 60 FPS with zero hardware slowdown.
}

- (NSInteger)pullAudioFrames:(NSInteger)frameCount intoLeft:(float *)left right:(float *)right {
    return duo_host_pull_audio(left, right, (int)frameCount);
}

- (nullable NSData *)copyFontData {
    std::lock_guard<std::mutex> l(_snapLock);
    if (_font.empty()) return nil;
    return [NSData dataWithBytes:_font.data() length:_font.size()];
}

// MARK: - Save States, Rewind & SRAM Import

- (std::string)statePathForSlot:(int)slot {
    return slot < 0 ? (_saveDir + "/resume.ctstate")
                    : (_saveDir + "/slot" + std::to_string(slot) + ".ctstate");
}

- (BOOL)runCommand:(EngineCmdType)type arg:(int)arg {
    if (!_running.load(std::memory_order_acquire)) return NO;
    EngineCommand cmd;
    cmd.type = type;
    cmd.arg = arg;
    {
        std::lock_guard<std::mutex> l(_cmdLock);
        _cmdQueue.push_back(&cmd);
    }
    std::unique_lock<std::mutex> ul(_cmdLock);
    _cmdCv.wait_for(ul, std::chrono::milliseconds(1500), [&] { return cmd.done || !_running.load(); });
    return cmd.done && cmd.ok;
}

- (BOOL)saveStateSlot:(NSInteger)slot {
    if (slot < 0 || slot >= 3) return NO;
    return [self runCommand:EngineCmdType::SaveSlot arg:(int)slot];
}

- (BOOL)loadStateSlot:(NSInteger)slot {
    if (slot < 0 || slot >= 3) return NO;
    [self clearWalkTarget];
    return [self runCommand:EngineCmdType::LoadSlot arg:(int)slot];
}

- (BOOL)hasStateSlot:(NSInteger)slot {
    if (slot < 0 || slot >= 3 || _saveDir.empty()) return NO;
    return fileExists([self statePathForSlot:(int)slot]);
}

- (BOOL)resumeAvailable {
    if (_saveDir.empty()) return NO;
    std::string p = [self statePathForSlot:-1];
    if (!fileExists(p)) return NO;
    auto bytes = readFile(p);
    if (bytes.size() < sizeof(StateFileHeader)) return NO;
    StateFileHeader h;
    std::memcpy(&h, bytes.data(), sizeof h);
    return h.magic == kDuoStateMagic &&
           (_programPrint == 0 || h.programPrint == _programPrint) &&
           (_dataPrint == 0 || h.dataPrint == _dataPrint);
}

- (BOOL)resumeSuspended {
    [self clearWalkTarget];
    BOOL ok = [self runCommand:EngineCmdType::LoadResume arg:0];
    std::remove([self statePathForSlot:-1].c_str());
    return ok;
}

- (void)discardResume {
    if (!_saveDir.empty()) {
        std::remove([self statePathForSlot:-1].c_str());
    }
}

- (BOOL)rewind {
    [self clearWalkTarget];
    return [self runCommand:EngineCmdType::Rewind arg:(_rewindTicks < 150 ? 1 : 0)];
}

- (void)resetGame {
    [self clearWalkTarget];
    [self runCommand:EngineCmdType::Reset arg:0];
    _rewindCount.store(0, std::memory_order_relaxed);
}

- (NSInteger)importSaveData:(NSData *)data {
    if (!data || _saveDir.empty()) return 3;
    int rc = ct_srm_import_to_dir(static_cast<const uint8_t *>(data.bytes),
                                  static_cast<size_t>(data.length),
                                  _saveDir.c_str());
    if (rc == 0) {
        [self discardResume];
        [self runCommand:EngineCmdType::ReloadSaves arg:0];
        [self runCommand:EngineCmdType::Reset arg:0];
        _rewindCount.store(0, std::memory_order_relaxed);
    }
    return rc;
}

// MARK: - Game-Thread State Serialization Helpers

- (bool)captureCompressedStateGameThread:(CompressedRewind &)out {
    size_t rawSz = state_copy_size();
    if (rawSz == 0) return false;
    std::vector<uint8_t> raw(rawSz);
    if (!state_copy(raw.data())) return false;

    std::vector<uint8_t> comp(rawSz);
    size_t compSz = compression_encode_buffer(comp.data(), comp.size(),
                                              raw.data(), rawSz,
                                              nullptr, COMPRESSION_LZ4);
    out.rawBytes = static_cast<uint32_t>(rawSz);
    if (compSz > 0 && compSz < rawSz) {
        comp.resize(compSz);
        out.compressed = true;
        out.bytes = std::move(comp);
    } else {
        out.compressed = false;
        out.bytes = std::move(raw);
    }
    return true;
}

- (bool)restoreCompressedStateGameThread:(const CompressedRewind &)snap {
    std::vector<uint8_t> raw(snap.rawBytes);
    if (snap.compressed) {
        size_t got = compression_decode_buffer(raw.data(), raw.size(),
                                               snap.bytes.data(), snap.bytes.size(),
                                               nullptr, COMPRESSION_LZ4);
        if (got != snap.rawBytes) return false;
    } else {
        if (snap.bytes.size() != snap.rawBytes) return false;
        std::memcpy(raw.data(), snap.bytes.data(), snap.rawBytes);
    }
    if (!state_take(raw.data(), raw.size())) return false;
    data_language(language_japanese);
    picture_came_back();
    saved_games_read_again();
    sound_state_take(nullptr); // cleanly resumes/restarts the active area/battle track
    return true;
}

- (bool)writeStateFileGameThread:(const std::string &)path {
    CompressedRewind snap;
    if (![self captureCompressedStateGameThread:snap]) return false;
    StateFileHeader h{};
    h.magic = kDuoStateMagic;
    h.programPrint = _programPrint;
    h.dataPrint = _dataPrint;
    h.rawStateBytes = snap.rawBytes;
    h.payloadBytes = static_cast<uint32_t>(snap.bytes.size());
    h.payloadPrint = print_of(snap.bytes.data(), snap.bytes.size());
    h.compressed = snap.compressed ? 1 : 0;

    std::vector<uint8_t> buf(sizeof(h) + snap.bytes.size());
    std::memcpy(buf.data(), &h, sizeof(h));
    std::memcpy(buf.data() + sizeof(h), snap.bytes.data(), snap.bytes.size());
    return writeFileAtomic(path, buf.data(), buf.size());
}

- (bool)readStateFileGameThread:(const std::string &)path {
    auto buf = readFile(path);
    if (buf.size() < sizeof(StateFileHeader)) return false;
    StateFileHeader h{};
    std::memcpy(&h, buf.data(), sizeof(h));
    if (h.magic != kDuoStateMagic || h.programPrint != _programPrint || h.dataPrint != _dataPrint) return false;
    if (buf.size() != sizeof(h) + h.payloadBytes) return false;
    if (print_of(buf.data() + sizeof(h), h.payloadBytes) != h.payloadPrint) return false;

    CompressedRewind snap;
    snap.rawBytes = h.rawStateBytes;
    snap.compressed = (h.compressed != 0);
    snap.bytes.assign(buf.begin() + sizeof(h), buf.end());
    return [self restoreCompressedStateGameThread:snap];
}

// MARK: - Game-Thread Callbacks

- (void)handleGameThreadInit {
    _programPrint = program_print();
    _dataPrint = data_print();
    _gameInited.store(true, std::memory_order_release);
}

- (void)computePlayerCoordsGameThread:(CTScene)sc
                                 outWX:(int &)wx outWY:(int &)wy
                                 outSX:(int &)sx outSY:(int &)sy
                                  topW:(int)tw topH:(int)th {
    int marginCols = 0, marginRows = 0;
    duo_get_view_margins(&marginCols, &marginRows);
    wx = wy = 0;
    sx = tw / 2;
    sy = th / 2;
    if (sc == CTSceneWorldMap) {
        wx = (int)game.travel.walkers[0].x;
        wy = (int)game.travel.walkers[0].y;
        int camX = 0, camY = 0;
        duo_get_world_cam_pos(&camX, &camY);
        int dx = wx - camX;
        int dy = wy - camY;
        // Handle 1536 x 1024 toroidal world wrap
        if (dx > 768) dx -= 1536; else if (dx < -768) dx += 1536;
        if (dy > 512) dy -= 1024; else if (dy < -512) dy += 1024;
        sx = std::clamp(dx + marginCols, 0, tw - 1);
        sy = std::clamp(dy + marginRows, 0, th - 1);
    } else if (sc == CTSceneField) {
        int dx = 0, dy = 0;
        if (duo_get_field_leader_pos(&wx, &wy, &dx, &dy)) {
            sx = std::clamp(dx + marginCols, 0, tw - 1);
            sy = std::clamp(dy + marginRows, 0, th - 1);
        }
    }
}

- (void)publishSnapshotGameThread:(CTScene)sc fieldIdle:(bool)idle {
    NativeSnapshot s;
    s.frame = _gameFrameCount;
    s.scene = sc;
    s.fieldIdle = idle;

    for (int i = 0; i < 3; i++) {
        u8 v = game.march[i];
        s.party[i] = (v < CHARACTERS) ? (int)v : -1;
    }
    for (int i = 0; i < 6; i++) {
        u8 v = game.march[3 + i];
        s.reserve[i] = (v < CHARACTERS) ? (int)v : -1;
    }

    for (int i = 0; i < CHARACTERS; i++) {
        const Character &c = game.characters[i];
        NativeMember &m = s.chars[i];
        m.id = i;
        m.name = decodeCTText(game.names[i], NAME_LETTERS);
        m.hp = c.hp;
        m.maxHp = c.hp_most_with_gear > 0 ? c.hp_most_with_gear : c.hp_most;
        m.mp = c.mp;
        m.maxMp = c.mp_most;
        m.level = c.level;
        m.exp = (int)c.experience;
        m.expNext = c.experience_wanted;
        m.tpNext = c.points_wanted;
        m.power = c.with_gear.power;
        m.stamina = c.with_gear.stamina;
        m.speed = c.with_gear.speed;
        m.magic = c.with_gear.magic;
        m.hit = c.with_gear.accuracy;
        m.evade = c.with_gear.evasion;
        m.mdef = c.with_gear.magic_defence;
        m.attack = c.attack;
        m.defense = c.defence;
        m.weapon = c.weapon;
        m.armor = c.armour;
        m.helmet = c.helmet;
        m.accessory = c.accessory;
        m.techsLearned = game.techniques_counted[i];
        m.singleTechMask = game.techniques[i];
        m.atb = -1;
    }
    std::memcpy(s.dualTechMasks, game.techniques + CHARACTERS, 15);
    std::memcpy(s.tripleTechMasks, game.techniques + CHARACTERS + 15, 15);

    s.gold = (int)game.money;
    s.location = (int)(game.arrival.place & 0x1FFu);
    s.locationName = locationNameForId(s.location);
    {
        auto d = [](int v) { return v > 9 ? 0 : v; };
        s.playSeconds = (d(game.time.hour_tens) * 10 + d(game.time.hour_ones)) * 3600
                      + (d(game.time.minute_tens) * 10 + d(game.time.minute_ones)) * 60
                      + std::min<int>(game.time.seconds, 59);
    }

    if (sc == CTSceneBattle) {
        for (int i = 0; i < MEMBERS; i++) {
            int who = s.party[i];
            if (who < 0 || who >= CHARACTERS) continue;
            const Fighter &f = fighters[i];
            if (f.hp_most > 0 && f.hp_most < 10000) {
                s.chars[who].hp = f.hp;
                s.chars[who].maxHp = f.hp_most;
                s.chars[who].mp = f.mp;
                s.chars[who].maxMp = f.mp_most;
            }
            unsigned len = gauge_length_shown[i];
            unsigned wait = gauge_wait_shown[i];
            if (len == 0) {
                s.chars[who].atb = 0;
            } else if (wait == 0) {
                s.chars[who].atb = 0;
            } else {
                int scaled = (int)((wait * 99u) / len);
                s.chars[who].atb = std::clamp(scaled, 1, 99);
            }
        }
        for (int i = 0; i < ENEMIES; i++) {
            u8 who = who_stands[FIRST_ENEMY + i];
            if (who == WHO_NONE) continue;
            const Fighter &f = fighters[FIRST_ENEMY + i];
            if (f.hp_most == 0 || f.hp == 0) continue;
            std::string ename;
            if (who < _enemyNames.size()) ename = _enemyNames[who];
            s.enemies.push_back({ i, (int)f.hp, (int)f.hp_most, ename });
        }
    }

    for (int i = 0; i < BAG_PLACES; i++) {
        if (game.bag_items[i] != 0 && game.bag_counts[i] != 0) {
            s.items.push_back({ (int)game.bag_items[i], (int)game.bag_counts[i] });
        }
    }

    s.inGame = s.party[0] >= 0 && s.chars[s.party[0]].maxHp > 0 && s.chars[s.party[0]].level > 0
            && sc != CTSceneTitle && sc != CTSceneBoot;

    // Haptics
    if (s.inGame) {
        if (sc == CTSceneBattle && _prevScene != CTSceneBattle) [self raiseHaptic:CTHapticEncounter];
        if (sc == CTSceneBattle && _prevEnemies > 0 && s.enemies.empty()) [self raiseHaptic:CTHapticWin];
        for (int p : s.party) {
            if (p < 0 || p >= 7) continue;
            const auto &m = s.chars[p];
            if (_prevLevel[p] > 0 && m.level > _prevLevel[p]) [self raiseHaptic:CTHapticLevelUp];
            if (sc == CTSceneBattle && _prevHp[p] > 0 && m.hp == 0) [self raiseHaptic:CTHapticMortal];
            else if (sc == CTSceneBattle && m.hp < _prevHp[p]) [self raiseHaptic:CTHapticHit];
        }
        for (int i = 0; i < 7; i++) {
            _prevLevel[i] = s.chars[i].level;
            _prevHp[i] = s.chars[i].hp;
        }
        _prevEnemies = (sc == CTSceneBattle) ? s.enemies.size() : 0;
    }
    _prevScene = static_cast<int>(sc);

    // Auto-rewind ring every 10s of active in-game play (when unpaused)
    if (s.inGame && duo_get_paused() == 0) {
        if (_rewindRing.empty() || ++_rewindTicks >= 600) {
            _rewindTicks = 0;
            CompressedRewind rew;
            if ([self captureCompressedStateGameThread:rew]) {
                _rewindRing.push_back(std::move(rew));
                while (_rewindRing.size() > kMaxRewindSnapshots) _rewindRing.pop_front();
                _rewindCount.store((int)_rewindRing.size(), std::memory_order_relaxed);
            }
        }
    }

    {
        std::lock_guard<std::mutex> l(_snapLock);
        _gameSnap = std::move(s);
        _snapGen.fetch_add(1, std::memory_order_release);
    }
}

- (void)handleGameThreadFrame {
    _gameFramed.store(true, std::memory_order_release);

    // 1. Drain any pending commands from UI thread cleanly on the game thread.
    for (;;) {
        EngineCommand *cmd = nullptr;
        {
            std::lock_guard<std::mutex> l(_cmdLock);
            if (_cmdQueue.empty()) break;
            cmd = _cmdQueue.front();
            _cmdQueue.pop_front();
        }
        bool ok = false;
        switch (cmd->type) {
            case EngineCmdType::SaveSlot:
                ok = [self writeStateFileGameThread:[self statePathForSlot:cmd->arg]];
                break;
            case EngineCmdType::LoadSlot:
                ok = [self readStateFileGameThread:[self statePathForSlot:cmd->arg]];
                break;
            case EngineCmdType::SaveResume:
                ok = [self writeStateFileGameThread:[self statePathForSlot:-1]];
                break;
            case EngineCmdType::LoadResume:
                ok = [self readStateFileGameThread:[self statePathForSlot:-1]];
                break;
            case EngineCmdType::Rewind:
                if (!_rewindRing.empty()) {
                    if (cmd->arg != 0 && _rewindRing.size() >= 2) {
                        _rewindRing.pop_back();
                    }
                    CompressedRewind rew = std::move(_rewindRing.back());
                    _rewindRing.pop_back();
                    ok = [self restoreCompressedStateGameThread:rew];
                    _rewindCount.store((int)_rewindRing.size(), std::memory_order_relaxed);
                    _rewindTicks = 0;
                }
                break;
            case EngineCmdType::Reset:
                system_restart();
                _rewindRing.clear();
                _rewindCount.store(0, std::memory_order_relaxed);
                _rewindTicks = 0;
                ok = true;
                break;
            case EngineCmdType::ReloadSaves:
                saved_games_read_again();
                ok = true;
                break;
            default:
                break;
        }
        {
            std::lock_guard<std::mutex> l(_cmdLock);
            cmd->ok = ok;
            cmd->done = true;
        }
        _cmdCv.notify_all();
    }

    _gameFrameCount++;

    // 2. Track live dimensions from view.c.
    int mc = 0, mr = 0;
    duo_get_view_margins(&mc, &mr);
    int tw = 256 + 2 * mc;
    int th = 224 + 2 * mr;
    _topW.store(tw, std::memory_order_relaxed);
    _topH.store(th, std::memory_order_relaxed);

    // 3. Determine live scene & walkability directly from native/ct.
    const FrameWork *fw = system_frame_work_now();
    CTScene sc = CTSceneOther;
    if (fw == nullptr || scene_title_shows) {
        sc = CTSceneTitle;
    } else if (fw->run == BattleGfxFrameWork) {
        sc = CTSceneBattle;
    } else if (fw->run == MenuFrameWork) {
        sc = CTSceneMenu;
    } else if (fw->run == WorldFrameWork) {
        sc = CTSceneWorldMap;
    } else if (fw->run == FieldFrameWork) {
        sc = CTSceneField;
    } else if (fw->run == SceneFrameWork) {
        sc = CTSceneTitle;
    }

    TouchGame tg = touch_game();
    bool idle = (tg.layout == TOUCH_WALK) && (sc == CTSceneField || sc == CTSceneWorldMap);
    _scene.store(static_cast<int>(sc), std::memory_order_relaxed);
    _fieldIdle.store(idle, std::memory_order_relaxed);

    // 4. Update player coordinates, motion detector & step tap-to-walk navigation.
    int wx = 0, wy = 0, sx = tw / 2, sy = th / 2;
    [self computePlayerCoordsGameThread:sc outWX:wx outWY:wy outSX:sx outSY:sy topW:tw topH:th];
    if (wx != _prevMotionX || wy != _prevMotionY || sc == CTSceneBattle) {
        _prevMotionX = wx;
        _prevMotionY = wy;
        _lastMotionMs.store(nowMs(), std::memory_order_relaxed);
    }

    {
        std::lock_guard<std::mutex> g(_inputLock);
        _playerWorldX = wx;
        _playerWorldY = wy;
        _playerScreenX = sx;
        _playerScreenY = sy;
        _canAutoRun = idle;

        if (_walkMode != 0) {
            if (!idle) {
                if (_walkMode == 1) {
                    [self clearNavLocked];
                } else {
                    for (int i = 0; i < 5; i++) _navHeld[i] = false;
                }
            } else {
                float dx = 0.0f, dy = 0.0f;
                bool sprint = false;
                bool active = true;
                if (_walkMode == 1) {
                    dx = static_cast<float>(_walkTargetWorldX - wx);
                    dy = static_cast<float>(_walkTargetWorldY - wy);
                    float dist = std::hypot(dx, dy);
                    float bsx = static_cast<float>(sx) + dx;
                    float bsy = static_cast<float>(sy) + dy;
                    _walkTargetNormX.store(std::clamp(bsx / std::max(1, tw), 0.0f, 1.0f), std::memory_order_relaxed);
                    _walkTargetNormY.store(std::clamp(bsy / std::max(1, th), 0.0f, 1.0f), std::memory_order_relaxed);
                    _hasWalkTarget.store(true, std::memory_order_relaxed);
                    if (dist <= 6.0f) {
                        [self clearNavLocked];
                        active = false;
                    } else {
                        _stuckFrames++;
                        if (_stuckFrames >= 20) {
                            if (std::abs(wx - _stuckRefX) + std::abs(wy - _stuckRefY) < 2) {
                                [self clearNavLocked];
                                active = false;
                            } else {
                                _stuckRefX = wx;
                                _stuckRefY = wy;
                                _stuckFrames = 0;
                            }
                        }
                        sprint = dist >= 56.0f;
                    }
                } else if (_walkMode == 2) {
                    dx = _followScreenX - static_cast<float>(sx);
                    dy = _followScreenY - static_cast<float>(sy);
                    float dist = std::hypot(dx, dy);
                    _hasWalkTarget.store(false, std::memory_order_relaxed);
                    if (dist < 12.0f) {
                        for (int i = 0; i < 5; i++) _navHeld[i] = false;
                        active = false;
                    }
                    sprint = dist >= 48.0f;
                }
                if (active) {
                    float ax = std::fabs(dx);
                    float ay = std::fabs(dy);
                    _navHeld[0] = (ay > 3.0f && ay > ax * 0.414f && dy < 0);
                    _navHeld[1] = (ay > 3.0f && ay > ax * 0.414f && dy > 0);
                    _navHeld[2] = (ax > 3.0f && ax > ay * 0.414f && dx < 0);
                    _navHeld[3] = (ax > 3.0f && ax > ay * 0.414f && dx > 0);
                    _navHeld[4] = sprint;
                }
            }
        }
        [self syncPadMaskLocked];
    }

    // 5. Publish Companion snapshot (~15 Hz).
    if ((_gameFrameCount & 3) == 0) {
        [self publishSnapshotGameThread:sc fieldIdle:idle];
    }
}

// MARK: - Objective-C Snapshot Marshaling

- (CTMemberInfo *)memberFrom:(const NativeMember &)m {
    CTMemberInfo *o = [CTMemberInfo new];
    o.characterId = m.id;
    o.name = ns(m.name);
    o.hp = m.hp; o.maxHp = m.maxHp; o.mp = m.mp; o.maxMp = m.maxMp;
    o.level = m.level; o.exp = m.exp; o.expNext = m.expNext; o.tpNext = m.tpNext;
    o.power = m.power; o.stamina = m.stamina; o.speed = m.speed; o.magic = m.magic;
    o.hit = m.hit; o.evade = m.evade; o.magicDefense = m.mdef; o.attack = m.attack; o.defense = m.defense;
    auto item = [&](int id) { return (id > 0 && id < (int)_itemNames.size()) ? ns(_itemNames[id]) : @""; };
    auto icon = [&](int id) { return (id > 0 && id < (int)_itemIcons.size()) ? (NSInteger)_itemIcons[id] : (NSInteger)0; };
    o.weaponIcon = icon(m.weapon);
    o.armorIcon = icon(m.armor);
    o.helmetIcon = icon(m.helmet);
    o.accessoryIcon = icon(m.accessory);
    o.weapon = item(m.weapon);
    o.armor = item(m.armor);
    o.helmet = item(m.helmet);
    o.accessory = item(m.accessory);
    o.techsLearned = m.techsLearned;
    NSMutableArray<CTTechInfo *> *singles = [NSMutableArray arrayWithCapacity:8];
    if (m.id >= 0 && m.id < 7) {
        for (int k = 0; k < 8; k++) {
            int tid = m.id * 8 + k + 1;
            CTTechInfo *t = [CTTechInfo new];
            t.techId = tid;
            t.name = (tid < (int)_techNames.size()) ? ns(_techNames[tid]) : @"";
            t.icon = (tid < (int)_techIcons.size()) ? _techIcons[tid] : 0;
            t.mp = (tid < (int)_techMp.size()) ? _techMp[tid] : 0;
            t.learned = ((m.singleTechMask >> (7 - k)) & 1) != 0;
            t.memberIds = @[@(m.id)];
            [singles addObject:t];
        }
    }
    o.singleTechs = singles;
    o.atb = m.atb;
    return o;
}

- (nullable CTGameSnapshot *)copySnapshot {
    static const int kDualPairs[15][2] = {
        {0,1}, {0,2}, {0,3}, {0,4}, {0,5},
        {1,2}, {1,3}, {1,4}, {1,5},
        {2,3}, {2,5}, {3,4}, {3,5}, {4,5}, {2,4}
    };
    static const int kTripleTrios[15][3] = {
        {0,1,2}, {0,1,3}, {0,1,4}, {0,1,5}, {0,2,3},
        {0,2,4}, {0,2,5}, {0,3,4}, {0,3,5}, {0,4,5},
        {1,2,6}, {2,3,6}, {3,4,5}, {1,2,5}, {1,3,4}
    };

    std::lock_guard<std::mutex> l(_snapLock);
    const NativeSnapshot &s = _gameSnap;
    CTGameSnapshot *o = [CTGameSnapshot new];
    o.inGame = s.inGame;
    o.fieldIdle = s.fieldIdle;
    o.scene = s.scene;

    NSMutableArray *party = [NSMutableArray array];
    bool inParty[7] = {};
    for (int p : s.party) {
        if (p < 0 || p >= 7) continue;
        inParty[p] = true;
        [party addObject:[self memberFrom:s.chars[p]]];
    }
    NSMutableArray *reserve = [NSMutableArray array];
    for (int p : s.reserve) {
        if (p < 0 || p >= 7 || inParty[p]) continue;
        [reserve addObject:[self memberFrom:s.chars[p]]];
    }
    NSMutableArray *items = [NSMutableArray arrayWithCapacity:s.items.size()];
    for (const auto &it : s.items) {
        CTItemInfo *i = [CTItemInfo new];
        i.itemId = it.id;
        i.count = it.count;
        i.name = (it.id > 0 && it.id < (int)_itemNames.size()) ? ns(_itemNames[it.id]) : @"";
        i.icon = (it.id > 0 && it.id < (int)_itemIcons.size()) ? _itemIcons[it.id] : 0;
        [items addObject:i];
    }
    NSMutableArray<CTTechInfo *> *duals = [NSMutableArray arrayWithCapacity:45];
    for (int p = 0; p < 15; p++) {
        uint8_t mask = s.dualTechMasks[p];
        for (int k = 0; k < 3; k++) {
            int tid = 57 + p * 3 + k;
            CTTechInfo *t = [CTTechInfo new];
            t.techId = tid;
            t.name = (tid < (int)_techNames.size()) ? ns(_techNames[tid]) : @"";
            t.icon = (tid < (int)_techIcons.size()) ? _techIcons[tid] : 0;
            t.mp = 0;
            t.learned = ((mask >> (7 - k)) & 1) != 0;
            t.memberIds = @[@(kDualPairs[p][0]), @(kDualPairs[p][1])];
            [duals addObject:t];
        }
    }
    NSMutableArray<CTTechInfo *> *triples = [NSMutableArray arrayWithCapacity:15];
    for (int p = 0; p < 15; p++) {
        int tid = 102 + p;
        CTTechInfo *t = [CTTechInfo new];
        t.techId = tid;
        t.name = (tid < (int)_techNames.size()) ? ns(_techNames[tid]) : @"";
        t.icon = (tid < (int)_techIcons.size()) ? _techIcons[tid] : 0;
        t.mp = 0;
        t.learned = ((s.tripleTechMasks[p] >> 7) & 1) != 0;
        t.memberIds = @[@(kTripleTrios[p][0]), @(kTripleTrios[p][1]), @(kTripleTrios[p][2])];
        [triples addObject:t];
    }
    NSMutableArray *enemies = [NSMutableArray array];
    for (const auto &e : s.enemies) {
        CTEnemyInfo *en = [CTEnemyInfo new];
        en.slot = e.slot;
        en.hp = e.hp;
        en.maxHp = e.maxHp;
        en.name = ns(e.name);
        [enemies addObject:en];
    }
    o.party = party;
    o.reserve = reserve;
    o.items = items;
    o.dualTechs = duals;
    o.tripleTechs = triples;
    o.enemies = enemies;
    o.gold = s.gold;
    o.playSeconds = s.playSeconds;
    o.location = s.location;
    o.locationName = ns(s.locationName);
    o.frame = s.frame;
    return o;
}

- (CTHaptic)takeHaptic {
    return static_cast<CTHaptic>(_haptic.exchange(0, std::memory_order_acq_rel));
}

- (void)raiseHaptic:(CTHaptic)h {
    int cur = _haptic.load(std::memory_order_relaxed);
    while (h > cur && !_haptic.compare_exchange_weak(cur, (int)h, std::memory_order_acq_rel)) {}
}

@end
