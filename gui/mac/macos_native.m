// Native macOS AppKit top menu bar, right-click monitor, wakeup pipe,
// and native NSMenu context-menu popup bridge for flex-gui.
//
// Sync state flag bits (flex_mac_sync_state(uint32_t flags)):
//   bit  0 (1u <<  0): loaded
//   bit  1 (1u <<  1): graph_mode
//   bit  2 (1u <<  2): fear_active
//   bit  3 (1u <<  3): show_hex
//   bit  4 (1u <<  4): hide_casts
//   bit  5 (1u <<  5): entropy_mode
//   bit  6 (1u <<  6): compact_density
//   bit  7 (1u <<  7): dark_theme
//   bit  8 (1u <<  8): left_rail_open
//   bit  9 (1u <<  9): right_inspector_open
//   bit 10 (1u << 10): bottom_dock_open
//   bit 11 (1u << 11): can_invert_branch
//   bit 12 (1u << 12): is_patched_at_cursor
//   bit 13 (1u << 13): has_any_patches
//   bit 14 (1u << 14): hex_edit_mode
//
// Context menu pane codes (flex_mac_popup_context_menu):
//   0 = Disasm / CFG
//   1 = Decompile (C / Fear / IR)
//   2 = Hex View
//   3 = Functions
//   4 = Patches
//   5 = Segments
//   6 = Breakpoints
//   7 = List / Generic (Strings / Imports / Exports / Bookmarks / Xrefs / Problems / Search)
//
// Context menu flag bits (flex_mac_popup_context_menu):
//   bit 0 (1u << 0): is_branch (or can_invert_branch)
//   bit 1 (1u << 1): is_patched
//   bit 2 (1u << 2): has_jump_target
//   bit 3 (1u << 3): is_graph_mode
//   bit 4 (1u << 4): has_any_patches
//   bit 5 (1u << 5): is_call
//   bit 6 (1u << 6): has_func
//   bit 7 (1u << 7): hide_casts
//
// Special context menu return tags (>= 1000); ordinary tags 0..135 match
// workbench.CmdId.id() 1:1.
//   1000: Jump to Target (jump_va)
//   1001: Open Smart Patch at clicked VA
//   1002: Revert Patch at clicked VA
//   1003: Copy clicked VA
//   1004: Toggle Breakpoint at clicked VA
//   1005: Decompile Selected Function
//   1006: Open CFG Graph of Selected Function
//   1007: Revert All Patches
//   1008: Remove Clicked Breakpoint

#import <AppKit/AppKit.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

// ---- Sync State Flag Bits ----
#define FLEX_SYNC_LOADED               (1u << 0)
#define FLEX_SYNC_GRAPH_MODE           (1u << 1)
#define FLEX_SYNC_FEAR_ACTIVE          (1u << 2)
#define FLEX_SYNC_SHOW_HEX             (1u << 3)
#define FLEX_SYNC_HIDE_CASTS           (1u << 4)
#define FLEX_SYNC_ENTROPY_MODE         (1u << 5)
#define FLEX_SYNC_COMPACT_DENSITY      (1u << 6)
#define FLEX_SYNC_DARK_THEME           (1u << 7)
#define FLEX_SYNC_LEFT_RAIL_OPEN       (1u << 8)
#define FLEX_SYNC_RIGHT_INSPECTOR_OPEN (1u << 9)
#define FLEX_SYNC_BOTTOM_DOCK_OPEN     (1u << 10)
#define FLEX_SYNC_CAN_INVERT_BRANCH    (1u << 11)
#define FLEX_SYNC_IS_PATCHED_AT_CURSOR (1u << 12)
#define FLEX_SYNC_HAS_ANY_PATCHES      (1u << 13)
#define FLEX_SYNC_HEX_EDIT_MODE        (1u << 14)

// ---- Context Menu Flag Bits ----
#define FLEX_CTX_IS_BRANCH             (1u << 0)
#define FLEX_CTX_IS_PATCHED            (1u << 1)
#define FLEX_CTX_HAS_JUMP_TARGET       (1u << 2)
#define FLEX_CTX_IS_GRAPH_MODE         (1u << 3)
#define FLEX_CTX_HAS_ANY_PATCHES       (1u << 4)
#define FLEX_CTX_IS_CALL               (1u << 5)
#define FLEX_CTX_HAS_FUNC              (1u << 6)
#define FLEX_CTX_HIDE_CASTS            (1u << 7)

// ---- Context Menu Special Action Tags ----
#define FLEX_CTX_ACT_JUMP_TARGET       1000
#define FLEX_CTX_ACT_SMART_PATCH       1001
#define FLEX_CTX_ACT_REVERT_PATCH      1002
#define FLEX_CTX_ACT_COPY_VA           1003
#define FLEX_CTX_ACT_TOGGLE_BP         1004
#define FLEX_CTX_ACT_DECOMPILE_FUNC    1005
#define FLEX_CTX_ACT_CFG_FUNC          1006
#define FLEX_CTX_ACT_REVERT_ALL        1007
#define FLEX_CTX_ACT_REMOVE_BP         1008

// ---- Exact workbench.CmdId.id() Constants (0..135) ----
#define FLEX_CMD_COMMAND_PALETTE        0
#define FLEX_CMD_GOTO_ADDRESS           1
#define FLEX_CMD_SHOW_XREFS             2
#define FLEX_CMD_RENAME                 3
#define FLEX_CMD_SET_TYPE               4
#define FLEX_CMD_STRUCT_OFFSET          5
#define FLEX_CMD_SYNC_DECOMPILE         6
#define FLEX_CMD_TOGGLE_GRAPH_LINEAR    7
#define FLEX_CMD_TOGGLE_FEAR_MODE       8
#define FLEX_CMD_COMMENT_REPEATABLE     9
#define FLEX_CMD_COMMENT_REGULAR       10
#define FLEX_CMD_COMMENT_DECOMPILER    11
#define FLEX_CMD_OP_HEX                12
#define FLEX_CMD_OP_CHAR               13
#define FLEX_CMD_OP_ENUM               14
#define FLEX_CMD_OP_OFFSET             15
#define FLEX_CMD_OP_INVERT             16
#define FLEX_CMD_MAKE_CODE             17
#define FLEX_CMD_MAKE_DATA             18
#define FLEX_CMD_MAKE_STRING           19
#define FLEX_CMD_UNDEFINE              20
#define FLEX_CMD_MAKE_FUNCTION         21
#define FLEX_CMD_SET_FUNC_END          22
#define FLEX_CMD_HEX_EDIT_TOGGLE       23
#define FLEX_CMD_NAV_BACK              24
#define FLEX_CMD_NAV_FORWARD           25
#define FLEX_CMD_SEARCH_BYTES          26
#define FLEX_CMD_SEARCH_IMMEDIATE      27
#define FLEX_CMD_SEARCH_TEXT           28
#define FLEX_CMD_ADD_BOOKMARK          29
#define FLEX_CMD_OPEN_LOCAL_TYPES      30
#define FLEX_CMD_OPEN_STRUCTS          31
#define FLEX_CMD_OPEN_ENUMS            32
#define FLEX_CMD_OPEN_STACK_FRAME      33
#define FLEX_CMD_OPEN_CALL_GRAPH       34
#define FLEX_CMD_TOGGLE_LEFT_RAIL      35
#define FLEX_CMD_TOGGLE_RIGHT_INSPECT  36
#define FLEX_CMD_TOGGLE_BOTTOM_DOCK    37
#define FLEX_CMD_UNDO                  38
#define FLEX_CMD_REDO                  39
#define FLEX_CMD_SAVE_DB               40
#define FLEX_CMD_OPEN_BINARY           41
#define FLEX_CMD_TOGGLE_THEME          42
#define FLEX_CMD_PRESET_DEFAULT        43
#define FLEX_CMD_PRESET_FEAR           44
#define FLEX_CMD_PRESET_GRAPH          45
#define FLEX_CMD_PRESET_DEBUG          46
#define FLEX_CMD_PRESET_MINIMAL        47
// File
#define FLEX_CMD_OPEN_RAW_BINARY       48
#define FLEX_CMD_LOAD_FLX_DB           49
#define FLEX_CMD_SAVE_FLX_AS           50
#define FLEX_CMD_LOAD_C_HEADER         51
#define FLEX_CMD_EXPORT_C_FILE         52
#define FLEX_CMD_EXPORT_FEAR_WORKSPACE 53
#define FLEX_CMD_EXPORT_PATCHED_BINARY 54
#define FLEX_CMD_TAKE_SNAPSHOT         55
#define FLEX_CMD_RESTORE_SNAPSHOT      56
#define FLEX_CMD_QUIT_APP              57
// Edit
#define FLEX_CMD_COPY_VA               58
#define FLEX_CMD_COPY_DISASM           59
#define FLEX_CMD_COPY_DECOMP           60
#define FLEX_CMD_REBASE_PROGRAM        61
#define FLEX_CMD_MAKE_ARRAY            62
#define FLEX_CMD_TOGGLE_NORETURN       63
#define FLEX_CMD_OP_DEC                64
#define FLEX_CMD_OP_BIN                65
#define FLEX_CMD_OP_OCT                66
// Patch
#define FLEX_CMD_SMART_PATCH           67
#define FLEX_CMD_QUICK_NOP             68
#define FLEX_CMD_INVERT_BRANCH         69
#define FLEX_CMD_FORCE_JUMP            70
#define FLEX_CMD_FORCE_FALLTHROUGH     71
#define FLEX_CMD_PATCH_RET_ZERO        72
#define FLEX_CMD_PATCH_RET_ONE         73
#define FLEX_CMD_PATCH_RET_NEG_ONE     74
#define FLEX_CMD_PATCH_BREAKPOINT      75
#define FLEX_CMD_PATCH_ASSEMBLE        76
#define FLEX_CMD_REVERT_PATCH_AT       77
#define FLEX_CMD_REVERT_ALL_PATCHES    78
#define FLEX_CMD_APPLY_PATCHES_TO_FILE 79
// Jump
#define FLEX_CMD_GOTO_ENTRY            80
#define FLEX_CMD_JUMP_NEXT_FUNC        81
#define FLEX_CMD_JUMP_PREV_FUNC        82
#define FLEX_CMD_JUMP_NEXT_PROBLEM     83
#define FLEX_CMD_JUMP_NEXT_PATCH       84
#define FLEX_CMD_SHOW_XREFS_FROM       85
#define FLEX_CMD_FIND_CALL_PATH        86
#define FLEX_CMD_ADD_USER_XREF         87
// Search
#define FLEX_CMD_SEARCH_NEXT_HIT       88
#define FLEX_CMD_SEARCH_PREV_HIT       89
// View
#define FLEX_CMD_TOGGLE_HEX_VIEW       90
#define FLEX_CMD_TOGGLE_HIDE_CASTS     91
#define FLEX_CMD_TOGGLE_ENTROPY        92
#define FLEX_CMD_TOGGLE_DENSITY        93
#define FLEX_CMD_CFG_ZOOM_IN           94
#define FLEX_CMD_CFG_ZOOM_OUT          95
#define FLEX_CMD_CFG_ZOOM_RESET        96
#define FLEX_CMD_CFG_ZOOM_FIT          97
#define FLEX_CMD_OPEN_FUNCTIONS        98
#define FLEX_CMD_OPEN_STRINGS          99
#define FLEX_CMD_OPEN_IMPORTS         100
#define FLEX_CMD_OPEN_EXPORTS         101
#define FLEX_CMD_OPEN_SEGMENTS        102
#define FLEX_CMD_OPEN_PROBLEMS        103
#define FLEX_CMD_OPEN_BOOKMARKS       104
#define FLEX_CMD_OPEN_PATCHES         105
#define FLEX_CMD_OPEN_SEARCH_RESULTS  106
#define FLEX_CMD_OPEN_TERMINAL        107
#define FLEX_CMD_OPEN_SCRIPT_CONSOLE  108
#define FLEX_CMD_OPEN_BIN_DIFF        109
#define FLEX_CMD_OPEN_AI_ASSIST       110
#define FLEX_CMD_OPEN_FEAR_WAVES      111
#define FLEX_CMD_OPEN_FEAR_ORACLE     112
// Debugger
#define FLEX_CMD_DBG_CONNECT          113
#define FLEX_CMD_DBG_DETACH           114
#define FLEX_CMD_DBG_CONTINUE         115
#define FLEX_CMD_DBG_PAUSE            116
#define FLEX_CMD_DBG_STEP_INTO        117
#define FLEX_CMD_DBG_STEP_OVER        118
#define FLEX_CMD_DBG_TOGGLE_BP        119
#define FLEX_CMD_DBG_SNAPSHOT_TO_FLX  120
#define FLEX_CMD_DBG_APPLY_TRACE      121
#define FLEX_CMD_OPEN_DBG_REGS        122
#define FLEX_CMD_OPEN_DBG_STACK       123
#define FLEX_CMD_OPEN_DBG_BPS         124
// Analysis
#define FLEX_CMD_RUN_FLIRT            125
#define FLEX_CMD_RUN_BIN_DIFF         126
#define FLEX_CMD_RUN_FEAR_CHECK       127
#define FLEX_CMD_RUN_FEAR_TEST        128
#define FLEX_CMD_REANALYZE_FUNC       129
#define FLEX_CMD_REANALYZE_ALL        130
// Options / Windows / Help
#define FLEX_CMD_OPEN_PREFERENCES     131
#define FLEX_CMD_OPEN_SHORTCUTS       132
#define FLEX_CMD_OPEN_ABOUT           133
#define FLEX_CMD_DETACH_ACTIVE_PANE   134
#define FLEX_CMD_RESET_LAYOUT         135

// ---- Thread-safe Wake Pipe, Command Ring, and Pending Right-Click ----
enum { FLEX_CMD_CAP = 64 };

static pthread_mutex_t g_mac_mu = PTHREAD_MUTEX_INITIALIZER;
static int g_wake_pipe[2] = { -1, -1 };
static int32_t g_cmd_ring[FLEX_CMD_CAP];
static uint32_t g_cmd_head = 0u;
static uint32_t g_cmd_tail = 0u;
static uint32_t g_cmd_count = 0u;
static int g_rc_pending = 0;
static double g_rc_x = 0.0;
static double g_rc_y = 0.0;
static uint32_t g_sync_flags = 0u;
static id g_rc_monitor = nil;
static __weak NSWindow *g_rc_window = nil;
static int g_in_ctx_popup = 0;

// ---- Retained Main Menu State (main-thread only) ----
static NSMenu *g_main_menu = nil;
static NSMenu *g_windows_menu = nil;
static NSMenu *g_help_menu = nil;

static NSMenuItem *g_item_graph_mode = nil;
static NSMenuItem *g_item_fear_mode = nil;
static NSMenuItem *g_item_hex_view = nil;
static NSMenuItem *g_item_hide_casts = nil;
static NSMenuItem *g_item_entropy = nil;
static NSMenuItem *g_item_density_view = nil;
static NSMenuItem *g_item_density_opt = nil;
static NSMenuItem *g_item_dark_theme_view = nil;
static NSMenuItem *g_item_dark_theme_opt = nil;
static NSMenuItem *g_item_left_rail = nil;
static NSMenuItem *g_item_right_inspector = nil;
static NSMenuItem *g_item_bottom_dock = nil;
static NSMenuItem *g_item_hex_edit = nil;

static NSMutableArray<NSMenuItem *> *g_loaded_items = nil;
static NSMutableArray<NSMenuItem *> *g_branch_items = nil;
static NSMutableArray<NSMenuItem *> *g_patched_cursor_items = nil;
static NSMutableArray<NSMenuItem *> *g_has_patches_items = nil;

static void set_fd_nonblock_cloexec(int fd) {
    if (fd < 0) return;
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl >= 0) {
        (void)fcntl(fd, F_SETFL, fl | O_NONBLOCK);
    }
    int fdfl = fcntl(fd, F_GETFD, 0);
    if (fdfl >= 0) {
        (void)fcntl(fd, F_SETFD, fdfl | FD_CLOEXEC);
    }
}

static void post_appkit_wake(void) {
    void (^work)(void) = ^{
        if (NSApp == nil) return;
        NSEvent *ev = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                         location:NSZeroPoint
                                    modifierFlags:0
                                        timestamp:0
                                     windowNumber:0
                                          context:nil
                                          subtype:0
                                            data1:0x464C4558
                                            data2:0];
        if (ev != nil) {
            [NSApp postEvent:ev atStart:NO];
        }
    };
    if ([NSThread isMainThread]) {
        work();
    } else {
        dispatch_async(dispatch_get_main_queue(), work);
    }
}

static void signal_wake(void) {
    int wfd = -1;
    pthread_mutex_lock(&g_mac_mu);
    wfd = g_wake_pipe[1];
    pthread_mutex_unlock(&g_mac_mu);
    if (wfd >= 0) {
        uint8_t b = 1u;
        ssize_t n;
        do {
            n = write(wfd, &b, 1u);
        } while (n < 0 && errno == EINTR);
    }
    post_appkit_wake();
}

static void push_cmd(int32_t tag) {
    if (tag < 0) return;
    pthread_mutex_lock(&g_mac_mu);
    if (g_cmd_count < FLEX_CMD_CAP) {
        g_cmd_ring[g_cmd_tail] = tag;
        g_cmd_tail = (g_cmd_tail + 1u) % FLEX_CMD_CAP;
        g_cmd_count += 1u;
    }
    pthread_mutex_unlock(&g_mac_mu);
    signal_wake();
}

@interface FlexMenuTarget : NSObject
- (void)onMenuItem:(NSMenuItem *)sender;
@end

@implementation FlexMenuTarget
- (void)onMenuItem:(NSMenuItem *)sender {
    if (sender == nil) return;
    NSInteger tag = sender.tag;
    if (tag >= 0 && tag <= 135) {
        push_cmd((int32_t)tag);
    }
}
@end

static FlexMenuTarget *g_menu_target = nil;

@interface FlexCtxTarget : NSObject
@property (nonatomic, assign) int32_t chosenTag;
- (void)onCtxItem:(NSMenuItem *)sender;
@end

@implementation FlexCtxTarget
- (instancetype)init {
    self = [super init];
    if (self != nil) {
        _chosenTag = -1;
    }
    return self;
}
- (void)onCtxItem:(NSMenuItem *)sender {
    if (sender == nil) return;
    _chosenTag = (int32_t)sender.tag;
}
@end

static NSString *fkey_str(unichar k) {
    return [NSString stringWithCharacters:&k length:1];
}

static NSString *utf8_to_nsstring(const uint8_t *ptr, size_t len) {
    if (ptr == NULL || len == 0u) return @"";
    NSString *s = [[NSString alloc] initWithBytes:ptr length:len encoding:NSUTF8StringEncoding];
    return s != nil ? s : @"";
}

static NSMenuItem *add_cmd(NSMenu *menu,
                           NSString *title,
                           int32_t tag,
                           NSString *keyEq,
                           NSEventModifierFlags mods,
                           NSMutableArray<NSMenuItem *> *group) {
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title
                                                  action:@selector(onMenuItem:)
                                           keyEquivalent:(keyEq != nil ? keyEq : @"")];
    item.target = g_menu_target;
    item.tag = tag;
    if (keyEq != nil && keyEq.length > 0u) {
        item.keyEquivalentModifierMask = mods;
    }
    item.enabled = YES;
    [menu addItem:item];
    if (group != nil) {
        [group addObject:item];
    }
    return item;
}

static NSMenuItem *add_submenu(NSMenu *parent, NSString *title, NSMenu *sub) {
    [sub setAutoenablesItems:NO];
    NSMenuItem *holder = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    holder.submenu = sub;
    holder.enabled = YES;
    [parent addItem:holder];
    return holder;
}

static NSMenu *add_top_menu(NSMenu *menubar, NSString *title) {
    NSMenuItem *top = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    NSMenu *sub = [[NSMenu alloc] initWithTitle:title];
    [sub setAutoenablesItems:NO];
    top.submenu = sub;
    [menubar addItem:top];
    return sub;
}

static void apply_sync_flags(uint32_t flags) {
    if (g_main_menu == nil) return;
    BOOL loaded = (flags & FLEX_SYNC_LOADED) != 0u;
    BOOL can_invert = (flags & FLEX_SYNC_CAN_INVERT_BRANCH) != 0u;
    BOOL patched_here = (flags & FLEX_SYNC_IS_PATCHED_AT_CURSOR) != 0u;
    BOOL has_patches = (flags & FLEX_SYNC_HAS_ANY_PATCHES) != 0u;

    g_item_graph_mode.state = (flags & FLEX_SYNC_GRAPH_MODE) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_fear_mode.state = (flags & FLEX_SYNC_FEAR_ACTIVE) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_hex_view.state = (flags & FLEX_SYNC_SHOW_HEX) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_hide_casts.state = (flags & FLEX_SYNC_HIDE_CASTS) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_entropy.state = (flags & FLEX_SYNC_ENTROPY_MODE) ? NSControlStateValueOn : NSControlStateValueOff;
    NSControlStateValue density_state = (flags & FLEX_SYNC_COMPACT_DENSITY) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_density_view.state = density_state;
    g_item_density_opt.state = density_state;
    NSControlStateValue dark_state = (flags & FLEX_SYNC_DARK_THEME) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_dark_theme_view.state = dark_state;
    g_item_dark_theme_opt.state = dark_state;
    g_item_left_rail.state = (flags & FLEX_SYNC_LEFT_RAIL_OPEN) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_right_inspector.state = (flags & FLEX_SYNC_RIGHT_INSPECTOR_OPEN) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_bottom_dock.state = (flags & FLEX_SYNC_BOTTOM_DOCK_OPEN) ? NSControlStateValueOn : NSControlStateValueOff;
    g_item_hex_edit.state = (flags & FLEX_SYNC_HEX_EDIT_MODE) ? NSControlStateValueOn : NSControlStateValueOff;

    for (NSMenuItem *item in g_loaded_items) {
        item.enabled = loaded;
    }
    for (NSMenuItem *item in g_branch_items) {
        item.enabled = loaded && can_invert;
    }
    for (NSMenuItem *item in g_patched_cursor_items) {
        item.enabled = loaded && patched_here;
    }
    for (NSMenuItem *item in g_has_patches_items) {
        item.enabled = loaded && has_patches;
    }
}

static void build_main_menu(void) {
    g_menu_target = [[FlexMenuTarget alloc] init];
    g_loaded_items = [NSMutableArray array];
    g_branch_items = [NSMutableArray array];
    g_patched_cursor_items = [NSMutableArray array];
    g_has_patches_items = [NSMutableArray array];

    NSMenu *bar = [[NSMenu alloc] initWithTitle:@"MainMenu"];
    const NSEventModifierFlags CMD = NSEventModifierFlagCommand;
    const NSEventModifierFlags OPT = NSEventModifierFlagOption;
    const NSEventModifierFlags SHF = NSEventModifierFlagShift;

    // 1. App menu (flex)
    NSMenu *app = add_top_menu(bar, @"flex");
    add_cmd(app, @"About flex", FLEX_CMD_OPEN_ABOUT, @"", 0, nil);
    [app addItem:[NSMenuItem separatorItem]];
    add_cmd(app, @"Preferences…", FLEX_CMD_OPEN_PREFERENCES, @",", CMD, nil);
    add_cmd(app, @"Keyboard Shortcuts…", FLEX_CMD_OPEN_SHORTCUTS, @"", 0, nil);
    [app addItem:[NSMenuItem separatorItem]];
    {
        NSMenuItem *hide = [[NSMenuItem alloc] initWithTitle:@"Hide flex" action:@selector(hide:) keyEquivalent:@"h"];
        hide.target = NSApp;
        hide.keyEquivalentModifierMask = CMD;
        [app addItem:hide];

        NSMenuItem *hideOthers = [[NSMenuItem alloc] initWithTitle:@"Hide Others" action:@selector(hideOtherApplications:) keyEquivalent:@"h"];
        hideOthers.target = NSApp;
        hideOthers.keyEquivalentModifierMask = OPT | CMD;
        [app addItem:hideOthers];

        NSMenuItem *showAll = [[NSMenuItem alloc] initWithTitle:@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
        showAll.target = NSApp;
        [app addItem:showAll];
    }
    [app addItem:[NSMenuItem separatorItem]];
    add_cmd(app, @"Quit flex", FLEX_CMD_QUIT_APP, @"q", CMD, nil);

    // 2. File
    NSMenu *file = add_top_menu(bar, @"File");
    add_cmd(file, @"Open Binary…", FLEX_CMD_OPEN_BINARY, @"o", CMD, nil);
    add_cmd(file, @"Open Raw Binary / Firmware…", FLEX_CMD_OPEN_RAW_BINARY, @"", 0, nil);
    add_cmd(file, @"Load .flx Database…", FLEX_CMD_LOAD_FLX_DB, @"", 0, nil);
    [file addItem:[NSMenuItem separatorItem]];
    add_cmd(file, @"Save .flx Database", FLEX_CMD_SAVE_DB, @"s", CMD, g_loaded_items);
    add_cmd(file, @"Save .flx As…", FLEX_CMD_SAVE_FLX_AS, @"s", SHF | CMD, g_loaded_items);
    [file addItem:[NSMenuItem separatorItem]];
    add_cmd(file, @"Load C Header File…", FLEX_CMD_LOAD_C_HEADER, @"", 0, g_loaded_items);
    add_cmd(file, @"Export C Source…", FLEX_CMD_EXPORT_C_FILE, @"", 0, g_loaded_items);
    add_cmd(file, @"Export Fear Mode Workspace…", FLEX_CMD_EXPORT_FEAR_WORKSPACE, @"", 0, g_loaded_items);
    // Uses Cmd+Opt+E to match workbench/keymap.blood and avoid colliding with Apply Patches (Cmd+Shift+E).
    add_cmd(file, @"Export Patched Binary…", FLEX_CMD_EXPORT_PATCHED_BINARY, @"e", OPT | CMD, g_has_patches_items);
    [file addItem:[NSMenuItem separatorItem]];
    add_cmd(file, @"Take Snapshot…", FLEX_CMD_TAKE_SNAPSHOT, @"", 0, g_loaded_items);
    add_cmd(file, @"Restore Snapshot…", FLEX_CMD_RESTORE_SNAPSHOT, @"", 0, g_loaded_items);

    // 3. Edit (never binds bare letters or hijacks Cmd+C/V/X/A)
    NSMenu *edit = add_top_menu(bar, @"Edit");
    add_cmd(edit, @"Undo", FLEX_CMD_UNDO, @"z", CMD, g_loaded_items);
    add_cmd(edit, @"Redo", FLEX_CMD_REDO, @"z", SHF | CMD, g_loaded_items);
    [edit addItem:[NSMenuItem separatorItem]];
    add_cmd(edit, @"Rename…", FLEX_CMD_RENAME, @"", 0, g_loaded_items);
    add_cmd(edit, @"Set Type / Prototype…", FLEX_CMD_SET_TYPE, @"", 0, g_loaded_items);
    add_cmd(edit, @"Apply Struct Offset…", FLEX_CMD_STRUCT_OFFSET, @"", 0, g_loaded_items);
    add_cmd(edit, @"Regular Comment…", FLEX_CMD_COMMENT_REGULAR, @"", 0, g_loaded_items);
    add_cmd(edit, @"Repeatable Comment…", FLEX_CMD_COMMENT_REPEATABLE, @"", 0, g_loaded_items);
    add_cmd(edit, @"Decompiler Comment…", FLEX_CMD_COMMENT_DECOMPILER, @"", 0, g_loaded_items);
    [edit addItem:[NSMenuItem separatorItem]];
    add_cmd(edit, @"Make Code", FLEX_CMD_MAKE_CODE, @"", 0, g_loaded_items);
    add_cmd(edit, @"Make Data", FLEX_CMD_MAKE_DATA, @"", 0, g_loaded_items);
    add_cmd(edit, @"Make String", FLEX_CMD_MAKE_STRING, @"", 0, g_loaded_items);
    add_cmd(edit, @"Make Array…", FLEX_CMD_MAKE_ARRAY, @"", 0, g_loaded_items);
    add_cmd(edit, @"Undefine", FLEX_CMD_UNDEFINE, @"", 0, g_loaded_items);
    add_cmd(edit, @"Create Function", FLEX_CMD_MAKE_FUNCTION, @"", 0, g_loaded_items);
    add_cmd(edit, @"Set Function End", FLEX_CMD_SET_FUNC_END, @"", 0, g_loaded_items);
    add_cmd(edit, @"Toggle Noreturn", FLEX_CMD_TOGGLE_NORETURN, @"", 0, g_loaded_items);
    [edit addItem:[NSMenuItem separatorItem]];
    NSMenu *op_sub = [[NSMenu alloc] initWithTitle:@"Operand Representation"];
    add_cmd(op_sub, @"Hex", FLEX_CMD_OP_HEX, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Decimal", FLEX_CMD_OP_DEC, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Binary", FLEX_CMD_OP_BIN, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Octal", FLEX_CMD_OP_OCT, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Char", FLEX_CMD_OP_CHAR, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Enum", FLEX_CMD_OP_ENUM, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Offset", FLEX_CMD_OP_OFFSET, @"", 0, g_loaded_items);
    add_cmd(op_sub, @"Invert Sign", FLEX_CMD_OP_INVERT, @"", 0, g_loaded_items);
    add_submenu(edit, @"Operand Representation", op_sub);
    [edit addItem:[NSMenuItem separatorItem]];
    add_cmd(edit, @"Rebase Program…", FLEX_CMD_REBASE_PROGRAM, @"", 0, g_loaded_items);
    add_cmd(edit, @"Copy VA", FLEX_CMD_COPY_VA, @"", 0, g_loaded_items);
    add_cmd(edit, @"Copy Disassembly", FLEX_CMD_COPY_DISASM, @"", 0, g_loaded_items);
    add_cmd(edit, @"Copy Decompiled Code", FLEX_CMD_COPY_DECOMP, @"", 0, g_loaded_items);

    // 4. Jump
    NSMenu *jump = add_top_menu(bar, @"Jump");
    add_cmd(jump, @"Goto Address or Symbol…", FLEX_CMD_GOTO_ADDRESS, @"", 0, g_loaded_items);
    add_cmd(jump, @"Jump to Entry Point", FLEX_CMD_GOTO_ENTRY, @"", 0, g_loaded_items);
    add_cmd(jump, @"Navigate Back", FLEX_CMD_NAV_BACK, @"[", CMD, g_loaded_items);
    add_cmd(jump, @"Navigate Forward", FLEX_CMD_NAV_FORWARD, @"]", CMD, g_loaded_items);
    [jump addItem:[NSMenuItem separatorItem]];
    add_cmd(jump, @"Cross-References To…", FLEX_CMD_SHOW_XREFS, @"", 0, g_loaded_items);
    add_cmd(jump, @"Cross-References From…", FLEX_CMD_SHOW_XREFS_FROM, @"", 0, g_loaded_items);
    add_cmd(jump, @"Add User Cross-Reference…", FLEX_CMD_ADD_USER_XREF, @"", 0, g_loaded_items);
    add_cmd(jump, @"Find Shortest Call Path…", FLEX_CMD_FIND_CALL_PATH, @"", 0, g_loaded_items);
    [jump addItem:[NSMenuItem separatorItem]];
    add_cmd(jump, @"Next Function", FLEX_CMD_JUMP_NEXT_FUNC, @"", 0, g_loaded_items);
    add_cmd(jump, @"Previous Function", FLEX_CMD_JUMP_PREV_FUNC, @"", 0, g_loaded_items);
    add_cmd(jump, @"Next Problem", FLEX_CMD_JUMP_NEXT_PROBLEM, @"", 0, g_loaded_items);
    add_cmd(jump, @"Next Patch", FLEX_CMD_JUMP_NEXT_PATCH, @"", 0, g_has_patches_items);
    [jump addItem:[NSMenuItem separatorItem]];
    add_cmd(jump, @"Add Bookmark", FLEX_CMD_ADD_BOOKMARK, @"m", OPT, g_loaded_items);

    // 5. Search
    NSMenu *search = add_top_menu(bar, @"Search");
    add_cmd(search, @"Search Byte Pattern…", FLEX_CMD_SEARCH_BYTES, @"b", OPT, g_loaded_items);
    add_cmd(search, @"Search Immediate Value…", FLEX_CMD_SEARCH_IMMEDIATE, @"i", OPT, g_loaded_items);
    add_cmd(search, @"Search Text / Strings…", FLEX_CMD_SEARCH_TEXT, @"t", OPT, g_loaded_items);
    [search addItem:[NSMenuItem separatorItem]];
    add_cmd(search, @"Next Search Hit", FLEX_CMD_SEARCH_NEXT_HIT, fkey_str(NSF3FunctionKey), 0, g_loaded_items);
    add_cmd(search, @"Previous Search Hit", FLEX_CMD_SEARCH_PREV_HIT, fkey_str(NSF3FunctionKey), SHF, g_loaded_items);
    add_cmd(search, @"Open Search Results", FLEX_CMD_OPEN_SEARCH_RESULTS, @"", 0, nil);

    // 6. View
    NSMenu *view = add_top_menu(bar, @"View");
    g_item_graph_mode = add_cmd(view, @"Graph / CFG Mode", FLEX_CMD_TOGGLE_GRAPH_LINEAR, @"", 0, nil);
    add_cmd(view, @"Sync Decompile", FLEX_CMD_SYNC_DECOMPILE, @"", 0, g_loaded_items);
    g_item_fear_mode = add_cmd(view, @"Fear Mode Studio", FLEX_CMD_TOGGLE_FEAR_MODE, @"", 0, nil);
    g_item_hex_view = add_cmd(view, @"Hex View", FLEX_CMD_TOGGLE_HEX_VIEW, @"", 0, nil);
    g_item_hide_casts = add_cmd(view, @"Hide Casts", FLEX_CMD_TOGGLE_HIDE_CASTS, @"", 0, nil);
    g_item_entropy = add_cmd(view, @"Entropy Nav Band", FLEX_CMD_TOGGLE_ENTROPY, @"", 0, nil);
    g_item_density_view = add_cmd(view, @"Compact Density", FLEX_CMD_TOGGLE_DENSITY, @"", 0, nil);
    g_item_dark_theme_view = add_cmd(view, @"Dark Theme", FLEX_CMD_TOGGLE_THEME, @"l", SHF | CMD, nil);
    [view addItem:[NSMenuItem separatorItem]];
    // Keymap binds Cmd+= for Zoom In, Cmd+- for Zoom Out, Cmd+0 for Reset, Cmd+9 for Fit.
    add_cmd(view, @"Zoom In", FLEX_CMD_CFG_ZOOM_IN, @"=", CMD, nil);
    add_cmd(view, @"Zoom Out", FLEX_CMD_CFG_ZOOM_OUT, @"-", CMD, nil);
    add_cmd(view, @"Actual Size (100%)", FLEX_CMD_CFG_ZOOM_RESET, @"0", CMD, nil);
    add_cmd(view, @"Fit Graph to Window", FLEX_CMD_CFG_ZOOM_FIT, @"9", CMD, nil);
    [view addItem:[NSMenuItem separatorItem]];
    NSMenu *subviews = [[NSMenu alloc] initWithTitle:@"Open Subviews"];
    add_cmd(subviews, @"Functions", FLEX_CMD_OPEN_FUNCTIONS, @"", 0, nil);
    add_cmd(subviews, @"Strings", FLEX_CMD_OPEN_STRINGS, @"", 0, nil);
    add_cmd(subviews, @"Imports", FLEX_CMD_OPEN_IMPORTS, @"", 0, nil);
    add_cmd(subviews, @"Exports", FLEX_CMD_OPEN_EXPORTS, @"", 0, nil);
    add_cmd(subviews, @"Segments", FLEX_CMD_OPEN_SEGMENTS, @"", 0, nil);
    add_cmd(subviews, @"Local Types", FLEX_CMD_OPEN_LOCAL_TYPES, @"", 0, nil);
    add_cmd(subviews, @"Structs", FLEX_CMD_OPEN_STRUCTS, @"", 0, nil);
    add_cmd(subviews, @"Enums", FLEX_CMD_OPEN_ENUMS, @"", 0, nil);
    add_cmd(subviews, @"Stack Frame", FLEX_CMD_OPEN_STACK_FRAME, @"", 0, nil);
    add_cmd(subviews, @"Call Graph", FLEX_CMD_OPEN_CALL_GRAPH, @"", 0, nil);
    add_cmd(subviews, @"Problems", FLEX_CMD_OPEN_PROBLEMS, @"", 0, nil);
    add_cmd(subviews, @"Bookmarks", FLEX_CMD_OPEN_BOOKMARKS, @"", 0, nil);
    add_cmd(subviews, @"Patches", FLEX_CMD_OPEN_PATCHES, @"", 0, nil);
    add_cmd(subviews, @"Search Results", FLEX_CMD_OPEN_SEARCH_RESULTS, @"", 0, nil);
    add_cmd(subviews, @"Terminal", FLEX_CMD_OPEN_TERMINAL, @"", 0, nil);
    add_cmd(subviews, @"Script Console", FLEX_CMD_OPEN_SCRIPT_CONSOLE, @"", 0, nil);
    add_cmd(subviews, @"BinDiff", FLEX_CMD_OPEN_BIN_DIFF, @"", 0, nil);
    add_cmd(subviews, @"AI Assist", FLEX_CMD_OPEN_AI_ASSIST, @"", 0, nil);
    add_submenu(view, @"Open Subviews", subviews);

    // 7. Debugger
    NSMenu *dbg = add_top_menu(bar, @"Debugger");
    add_cmd(dbg, @"Connect GDB RSP…", FLEX_CMD_DBG_CONNECT, @"", 0, nil);
    add_cmd(dbg, @"Detach", FLEX_CMD_DBG_DETACH, @"", 0, nil);
    [dbg addItem:[NSMenuItem separatorItem]];
    add_cmd(dbg, @"Continue", FLEX_CMD_DBG_CONTINUE, fkey_str(NSF9FunctionKey), 0, nil);
    add_cmd(dbg, @"Pause", FLEX_CMD_DBG_PAUSE, @"", 0, nil);
    add_cmd(dbg, @"Step Into", FLEX_CMD_DBG_STEP_INTO, fkey_str(NSF7FunctionKey), 0, nil);
    add_cmd(dbg, @"Step Over", FLEX_CMD_DBG_STEP_OVER, fkey_str(NSF8FunctionKey), 0, nil);
    [dbg addItem:[NSMenuItem separatorItem]];
    add_cmd(dbg, @"Toggle Breakpoint", FLEX_CMD_DBG_TOGGLE_BP, fkey_str(NSF2FunctionKey), OPT, g_loaded_items);
    add_cmd(dbg, @"Apply Trace Overlay to CFG", FLEX_CMD_DBG_APPLY_TRACE, @"", 0, g_loaded_items);
    add_cmd(dbg, @"Memory Snapshot → .flx…", FLEX_CMD_DBG_SNAPSHOT_TO_FLX, @"", 0, g_loaded_items);
    [dbg addItem:[NSMenuItem separatorItem]];
    add_cmd(dbg, @"Registers", FLEX_CMD_OPEN_DBG_REGS, @"", 0, nil);
    add_cmd(dbg, @"Debug Stack", FLEX_CMD_OPEN_DBG_STACK, @"", 0, nil);
    add_cmd(dbg, @"Breakpoints", FLEX_CMD_OPEN_DBG_BPS, @"", 0, nil);

    // 8. Patch
    NSMenu *patch = add_top_menu(bar, @"Patch");
    add_cmd(patch, @"Smart Patch Instruction…", FLEX_CMD_SMART_PATCH, @"p", OPT, g_loaded_items);
    add_cmd(patch, @"Inline Mini-Assembler…", FLEX_CMD_PATCH_ASSEMBLE, @"a", OPT, g_loaded_items);
    g_item_hex_edit = add_cmd(patch, @"Edit Hex Bytes", FLEX_CMD_HEX_EDIT_TOGGLE, fkey_str(NSF2FunctionKey), 0, g_loaded_items);
    [patch addItem:[NSMenuItem separatorItem]];
    add_cmd(patch, @"Quick NOP Instruction", FLEX_CMD_QUICK_NOP, @"n", OPT, g_loaded_items);
    add_cmd(patch, @"Invert Conditional Branch", FLEX_CMD_INVERT_BRANCH, @"v", OPT, g_branch_items);
    add_cmd(patch, @"Force Branch Taken / Jump", FLEX_CMD_FORCE_JUMP, @"j", OPT, g_branch_items);
    add_cmd(patch, @"Force Fallthrough / NOP", FLEX_CMD_FORCE_FALLTHROUGH, @"f", OPT, g_branch_items);
    [patch addItem:[NSMenuItem separatorItem]];
    add_cmd(patch, @"Force Return 0", FLEX_CMD_PATCH_RET_ZERO, @"0", OPT | SHF, g_loaded_items);
    add_cmd(patch, @"Force Return 1", FLEX_CMD_PATCH_RET_ONE, @"1", OPT | SHF, g_loaded_items);
    add_cmd(patch, @"Force Return -1", FLEX_CMD_PATCH_RET_NEG_ONE, @"-", OPT | SHF, g_loaded_items);
    add_cmd(patch, @"Insert Breakpoint", FLEX_CMD_PATCH_BREAKPOINT, @"b", OPT | SHF, g_loaded_items);
    [patch addItem:[NSMenuItem separatorItem]];
    add_cmd(patch, @"Revert Patch at Cursor", FLEX_CMD_REVERT_PATCH_AT, @"u", OPT, g_patched_cursor_items);
    add_cmd(patch, @"Revert All Patches", FLEX_CMD_REVERT_ALL_PATCHES, @"u", OPT | SHF, g_has_patches_items);
    add_cmd(patch, @"Apply Patches to Binary…", FLEX_CMD_APPLY_PATCHES_TO_FILE, @"e", SHF | CMD, g_has_patches_items);

    // 9. Analysis
    NSMenu *analysis = add_top_menu(bar, @"Analysis");
    add_cmd(analysis, @"Apply FLIRT Signatures…", FLEX_CMD_RUN_FLIRT, @"", 0, g_loaded_items);
    add_cmd(analysis, @"Compare Binary (BinDiff)…", FLEX_CMD_RUN_BIN_DIFF, @"", 0, g_loaded_items);
    [analysis addItem:[NSMenuItem separatorItem]];
    add_cmd(analysis, @"Run Fear blood check", FLEX_CMD_RUN_FEAR_CHECK, @"", 0, g_loaded_items);
    add_cmd(analysis, @"Run Fear blood test", FLEX_CMD_RUN_FEAR_TEST, @"", 0, g_loaded_items);
    [analysis addItem:[NSMenuItem separatorItem]];
    add_cmd(analysis, @"Reanalyze Current Function", FLEX_CMD_REANALYZE_FUNC, @"", 0, g_loaded_items);
    add_cmd(analysis, @"Reanalyze Entire Binary", FLEX_CMD_REANALYZE_ALL, @"", 0, g_loaded_items);

    // 10. Options
    NSMenu *options = add_top_menu(bar, @"Options");
    add_cmd(options, @"Preferences…", FLEX_CMD_OPEN_PREFERENCES, @"", 0, nil);
    add_cmd(options, @"Keyboard Shortcuts…", FLEX_CMD_OPEN_SHORTCUTS, @"", 0, nil);
    g_item_dark_theme_opt = add_cmd(options, @"Toggle Dark / Light Theme", FLEX_CMD_TOGGLE_THEME, @"", 0, nil);
    g_item_density_opt = add_cmd(options, @"Toggle Compact Density", FLEX_CMD_TOGGLE_DENSITY, @"", 0, nil);

    // 11. Window
    NSMenu *win = add_top_menu(bar, @"Window");
    g_windows_menu = win;
    g_item_left_rail = add_cmd(win, @"Toggle Left Rail", FLEX_CMD_TOGGLE_LEFT_RAIL, @"", 0, nil);
    g_item_right_inspector = add_cmd(win, @"Toggle Right Inspector", FLEX_CMD_TOGGLE_RIGHT_INSPECT, @"", 0, nil);
    g_item_bottom_dock = add_cmd(win, @"Toggle Bottom Dock", FLEX_CMD_TOGGLE_BOTTOM_DOCK, @"j", CMD, nil);
    add_cmd(win, @"Detach Active Pane", FLEX_CMD_DETACH_ACTIVE_PANE, @"", 0, nil);
    add_cmd(win, @"Reset Layout", FLEX_CMD_RESET_LAYOUT, @"", 0, nil);
    [win addItem:[NSMenuItem separatorItem]];
    NSMenu *presets = [[NSMenu alloc] initWithTitle:@"Layout Presets"];
    add_cmd(presets, @"Default Reverse", FLEX_CMD_PRESET_DEFAULT, @"", 0, nil);
    add_cmd(presets, @"Graph Focus", FLEX_CMD_PRESET_GRAPH, @"", 0, nil);
    add_cmd(presets, @"Fear Studio", FLEX_CMD_PRESET_FEAR, @"", 0, nil);
    add_cmd(presets, @"Debug Live", FLEX_CMD_PRESET_DEBUG, @"", 0, nil);
    add_cmd(presets, @"Minimal Split", FLEX_CMD_PRESET_MINIMAL, @"", 0, nil);
    add_submenu(win, @"Layout Presets", presets);
    [win addItem:[NSMenuItem separatorItem]];
    {
        NSMenuItem *mini = [[NSMenuItem alloc] initWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
        mini.keyEquivalentModifierMask = CMD;
        [win addItem:mini];

        NSMenuItem *zoom = [[NSMenuItem alloc] initWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
        [win addItem:zoom];
    }

    // 12. Help
    NSMenu *help = add_top_menu(bar, @"Help");
    g_help_menu = help;
    add_cmd(help, @"Keyboard Shortcuts…", FLEX_CMD_OPEN_SHORTCUTS, @"", 0, nil);
    add_cmd(help, @"Command Palette", FLEX_CMD_COMMAND_PALETTE, @"k", CMD, nil);
    [help addItem:[NSMenuItem separatorItem]];
    add_cmd(help, @"About flex", FLEX_CMD_OPEN_ABOUT, @"", 0, nil);

    g_main_menu = bar;
    pthread_mutex_lock(&g_mac_mu);
    uint32_t flags = g_sync_flags;
    pthread_mutex_unlock(&g_mac_mu);
    apply_sync_flags(flags);
}

static NSMenuItem *ctx_add(NSMenu *menu, FlexCtxTarget *target, NSString *title, int32_t tag) {
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title
                                                  action:@selector(onCtxItem:)
                                           keyEquivalent:@""];
    item.target = target;
    item.tag = tag;
    item.enabled = YES;
    [menu addItem:item];
    return item;
}

static void ctx_add_submenu(NSMenu *parent, NSString *title, NSMenu *sub) {
    [sub setAutoenablesItems:NO];
    NSMenuItem *holder = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    holder.submenu = sub;
    holder.enabled = YES;
    [parent addItem:holder];
}

// ---- Exported C ABI (flex_mac_*) ----

uint32_t flex_mac_is_native(void) {
    return 1u;
}

void flex_mac_install(void) {
    pthread_mutex_lock(&g_mac_mu);
    if (g_wake_pipe[0] < 0 || g_wake_pipe[1] < 0) {
        int fds[2] = { -1, -1 };
        if (pipe(fds) == 0) {
            set_fd_nonblock_cloexec(fds[0]);
            set_fd_nonblock_cloexec(fds[1]);
            g_wake_pipe[0] = fds[0];
            g_wake_pipe[1] = fds[1];
        }
    }
    if (g_rc_monitor != nil) {
        pthread_mutex_unlock(&g_mac_mu);
        return;
    }
    pthread_mutex_unlock(&g_mac_mu);

    id monitor = [NSEvent addLocalMonitorForEventsMatchingMask:(NSEventMaskRightMouseDown | NSEventMaskLeftMouseDown)
                                                       handler:^NSEvent *(NSEvent *event) {
        if (event == nil || g_in_ctx_popup) return event;
        BOOL is_right = (event.type == NSEventTypeRightMouseDown);
        BOOL is_ctrl_left = (event.type == NSEventTypeLeftMouseDown &&
                             (event.modifierFlags & NSEventModifierFlagControl) != 0);
        if (!is_right && !is_ctrl_left) return event;

        NSWindow *win = event.window != nil ? event.window : [NSApp keyWindow];
        if (win == nil) return event;
        NSView *cv = win.contentView;
        if (cv == nil) return event;

        NSPoint loc = event.locationInWindow;
        NSPoint pt = [cv convertPoint:loc fromView:nil];
        double x_left = pt.x - cv.bounds.origin.x;
        double y_top = cv.isFlipped
            ? (pt.y - cv.bounds.origin.y)
            : (cv.bounds.size.height - (pt.y - cv.bounds.origin.y));

        // Ignore titlebar clicks (top 32pt) and clicks outside the content view.
        if (y_top < 32.0 || x_left < 0.0 ||
            x_left > cv.bounds.size.width || y_top > cv.bounds.size.height) {
            return event;
        }

        g_rc_window = win;
        pthread_mutex_lock(&g_mac_mu);
        g_rc_pending = 1;
        g_rc_x = x_left;
        g_rc_y = y_top;
        pthread_mutex_unlock(&g_mac_mu);
        signal_wake();
        return nil;
    }];

    pthread_mutex_lock(&g_mac_mu);
    if (g_rc_monitor == nil) {
        g_rc_monitor = monitor;
    } else if (monitor != nil) {
        [NSEvent removeMonitor:monitor];
    }
    pthread_mutex_unlock(&g_mac_mu);
}

void flex_mac_ensure_menubar(void) {
    if (NSApp == nil) return;
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{
            flex_mac_ensure_menubar();
        });
        return;
    }
    if (g_main_menu == nil) {
        build_main_menu();
    }
    if ([NSApp mainMenu] != g_main_menu) {
        [NSApp setMainMenu:g_main_menu];
        [NSApp setWindowsMenu:g_windows_menu];
        [NSApp setHelpMenu:g_help_menu];
    }
}

void flex_mac_sync_state(uint32_t flags) {
    pthread_mutex_lock(&g_mac_mu);
    g_sync_flags = flags;
    pthread_mutex_unlock(&g_mac_mu);

    if ([NSThread isMainThread]) {
        apply_sync_flags(flags);
    } else {
        dispatch_async(dispatch_get_main_queue(), ^{
            apply_sync_flags(flags);
        });
    }
}

int32_t flex_mac_wake_fd(void) {
    int fd = -1;
    pthread_mutex_lock(&g_mac_mu);
    fd = g_wake_pipe[0];
    pthread_mutex_unlock(&g_mac_mu);
    return (int32_t)fd;
}

void flex_mac_drain_wake(void) {
    int rfd = -1;
    pthread_mutex_lock(&g_mac_mu);
    rfd = g_wake_pipe[0];
    pthread_mutex_unlock(&g_mac_mu);
    if (rfd < 0) return;

    uint8_t buf[64];
    for (;;) {
        ssize_t n = read(rfd, buf, sizeof(buf));
        if (n > 0) continue;
        if (n < 0 && errno == EINTR) continue;
        break;
    }
}

int32_t flex_mac_take_cmd(void) {
    int32_t tag = -1;
    pthread_mutex_lock(&g_mac_mu);
    if (g_cmd_count > 0u) {
        tag = g_cmd_ring[g_cmd_head];
        g_cmd_head = (g_cmd_head + 1u) % FLEX_CMD_CAP;
        g_cmd_count -= 1u;
    }
    pthread_mutex_unlock(&g_mac_mu);
    return tag;
}

uint32_t flex_mac_take_right_click(double *out, size_t out_len) {
    if (out == NULL || out_len < 2u) return 0u;
    int has = 0;
    double x = 0.0;
    double y = 0.0;

    pthread_mutex_lock(&g_mac_mu);
    if (g_rc_pending) {
        has = 1;
        x = g_rc_x;
        y = g_rc_y;
        g_rc_pending = 0;
    }
    pthread_mutex_unlock(&g_mac_mu);

    if (!has) return 0u;
    out[0] = x;
    out[1] = y;
    return 1u;
}

int32_t flex_mac_popup_context_menu(double x,
                                    double y,
                                    uint32_t pane_code,
                                    uint32_t flags,
                                    const uint8_t *header_utf8,
                                    size_t header_len,
                                    const uint8_t *jump_utf8,
                                    size_t jump_len) {
    if (NSApp == nil || ![NSThread isMainThread]) return -1;
    NSWindow *win = g_rc_window;
    if (win == nil) win = [NSApp keyWindow];
    if (win == nil) win = [NSApp mainWindow];
    if (win == nil) win = [NSApp windows].firstObject;
    NSView *cv = win != nil ? win.contentView : nil;
    if (cv == nil) return -1;
    if (![NSApp isActive]) {
        [NSApp activateIgnoringOtherApps:YES];
    }
    if (!win.isKeyWindow) {
        [win makeKeyAndOrderFront:nil];
    }

    NSPoint pt = NSMakePoint(
        x + cv.bounds.origin.x,
        cv.isFlipped ? (y + cv.bounds.origin.y)
                     : (cv.bounds.size.height - y + cv.bounds.origin.y)
    );

    NSString *header = utf8_to_nsstring(header_utf8, header_len);
    NSString *jump = utf8_to_nsstring(jump_utf8, jump_len);

    BOOL is_branch = (flags & FLEX_CTX_IS_BRANCH) != 0u;
    BOOL is_patched = (flags & FLEX_CTX_IS_PATCHED) != 0u;
    BOOL has_jump = (flags & FLEX_CTX_HAS_JUMP_TARGET) != 0u;
    BOOL has_any_patches = (flags & FLEX_CTX_HAS_ANY_PATCHES) != 0u;
    BOOL hide_casts = (flags & FLEX_CTX_HIDE_CASTS) != 0u;

    FlexCtxTarget *target = [[FlexCtxTarget alloc] init];
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@"Context"];
    [menu setAutoenablesItems:NO];

    if (header.length > 0u) {
        NSMenuItem *hdr = [[NSMenuItem alloc] initWithTitle:header action:nil keyEquivalent:@""];
        hdr.enabled = NO;
        [menu addItem:hdr];
        [menu addItem:[NSMenuItem separatorItem]];
    }

    switch (pane_code) {
        case 0u: { // Disasm / CFG
            ctx_add(menu, target, @"Smart Patch Instruction…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Quick NOP Instruction", FLEX_CMD_QUICK_NOP);
            if (is_branch) {
                ctx_add(menu, target, @"Invert Conditional Branch", FLEX_CMD_INVERT_BRANCH);
                ctx_add(menu, target, @"Force Branch Taken / Jump", FLEX_CMD_FORCE_JUMP);
                ctx_add(menu, target, @"Force Fallthrough / NOP", FLEX_CMD_FORCE_FALLTHROUGH);
            }
            NSMenu *ret_sub = [[NSMenu alloc] initWithTitle:@"Quick Return & Trap"];
            ctx_add(ret_sub, target, @"Force Return 0", FLEX_CMD_PATCH_RET_ZERO);
            ctx_add(ret_sub, target, @"Force Return 1", FLEX_CMD_PATCH_RET_ONE);
            ctx_add(ret_sub, target, @"Force Return -1", FLEX_CMD_PATCH_RET_NEG_ONE);
            ctx_add(ret_sub, target, @"Insert Breakpoint", FLEX_CMD_PATCH_BREAKPOINT);
            ctx_add(ret_sub, target, @"Inline Mini-Assembler…", FLEX_CMD_PATCH_ASSEMBLE);
            ctx_add_submenu(menu, @"Quick Return & Trap", ret_sub);
            if (is_patched) {
                ctx_add(menu, target, @"Revert Patch Here", FLEX_CTX_ACT_REVERT_PATCH);
            }
            [menu addItem:[NSMenuItem separatorItem]];
            if (has_jump) {
                NSString *jlabel = jump.length > 0u
                    ? [NSString stringWithFormat:@"Jump to %@", jump]
                    : @"Jump to Target";
                ctx_add(menu, target, jlabel, FLEX_CTX_ACT_JUMP_TARGET);
            }
            ctx_add(menu, target, @"Cross-References To…", FLEX_CMD_SHOW_XREFS);
            ctx_add(menu, target, @"Cross-References From…", FLEX_CMD_SHOW_XREFS_FROM);
            ctx_add(menu, target, @"Add Bookmark", FLEX_CMD_ADD_BOOKMARK);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Rename…", FLEX_CMD_RENAME);
            ctx_add(menu, target, @"Set Type / Prototype…", FLEX_CMD_SET_TYPE);
            ctx_add(menu, target, @"Comment…", FLEX_CMD_COMMENT_REPEATABLE);
            ctx_add(menu, target, @"Apply Struct Offset…", FLEX_CMD_STRUCT_OFFSET);
            NSMenu *redef_sub = [[NSMenu alloc] initWithTitle:@"Redefine Item"];
            ctx_add(redef_sub, target, @"Make Code", FLEX_CMD_MAKE_CODE);
            ctx_add(redef_sub, target, @"Make Data", FLEX_CMD_MAKE_DATA);
            ctx_add(redef_sub, target, @"Make String", FLEX_CMD_MAKE_STRING);
            ctx_add(redef_sub, target, @"Make Array", FLEX_CMD_MAKE_ARRAY);
            ctx_add(redef_sub, target, @"Undefine", FLEX_CMD_UNDEFINE);
            ctx_add(redef_sub, target, @"Create Function", FLEX_CMD_MAKE_FUNCTION);
            ctx_add(redef_sub, target, @"Set Function End", FLEX_CMD_SET_FUNC_END);
            ctx_add(redef_sub, target, @"Toggle Noreturn", FLEX_CMD_TOGGLE_NORETURN);
            ctx_add_submenu(menu, @"Redefine Item", redef_sub);
            NSMenu *fmt_sub = [[NSMenu alloc] initWithTitle:@"Operand Format"];
            ctx_add(fmt_sub, target, @"Hex", FLEX_CMD_OP_HEX);
            ctx_add(fmt_sub, target, @"Decimal", FLEX_CMD_OP_DEC);
            ctx_add(fmt_sub, target, @"Binary", FLEX_CMD_OP_BIN);
            ctx_add(fmt_sub, target, @"Char", FLEX_CMD_OP_CHAR);
            ctx_add(fmt_sub, target, @"Enum", FLEX_CMD_OP_ENUM);
            ctx_add(fmt_sub, target, @"Offset", FLEX_CMD_OP_OFFSET);
            ctx_add(fmt_sub, target, @"Invert Sign", FLEX_CMD_OP_INVERT);
            ctx_add_submenu(menu, @"Operand Format", fmt_sub);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Toggle Breakpoint", FLEX_CTX_ACT_TOGGLE_BP);
            ctx_add(menu, target, @"Toggle Graph / Linear", FLEX_CMD_TOGGLE_GRAPH_LINEAR);
            ctx_add(menu, target, @"Open in Hex View", FLEX_CMD_TOGGLE_HEX_VIEW);
            NSMenu *copy_sub = [[NSMenu alloc] initWithTitle:@"Copy"];
            ctx_add(copy_sub, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            ctx_add(copy_sub, target, @"Copy Disassembly", FLEX_CMD_COPY_DISASM);
            ctx_add(copy_sub, target, @"Copy Decompiled Code", FLEX_CMD_COPY_DECOMP);
            ctx_add_submenu(menu, @"Copy", copy_sub);
            break;
        }
        case 1u: { // Decompiler (C / Fear / IR)
            ctx_add(menu, target, @"Rename…", FLEX_CMD_RENAME);
            ctx_add(menu, target, @"Set Type / Prototype…", FLEX_CMD_SET_TYPE);
            ctx_add(menu, target, @"Decompiler Comment…", FLEX_CMD_COMMENT_DECOMPILER);
            NSMenuItem *hc = ctx_add(menu, target, @"Hide Casts", FLEX_CMD_TOGGLE_HIDE_CASTS);
            hc.state = hide_casts ? NSControlStateValueOn : NSControlStateValueOff;
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Smart Patch at VA…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Sync Disassembly / CFG", FLEX_CMD_TOGGLE_GRAPH_LINEAR);
            ctx_add(menu, target, @"Run Fear blood check", FLEX_CMD_RUN_FEAR_CHECK);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Copy Decompiled Code", FLEX_CMD_COPY_DECOMP);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        case 2u: { // Hex View
            ctx_add(menu, target, @"Edit Hex Bytes (F2)", FLEX_CMD_HEX_EDIT_TOGGLE);
            ctx_add(menu, target, @"Smart Patch at VA…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Quick NOP", FLEX_CMD_QUICK_NOP);
            if (is_patched) {
                ctx_add(menu, target, @"Revert Patch Here", FLEX_CTX_ACT_REVERT_PATCH);
            }
            if (has_any_patches) {
                ctx_add(menu, target, @"Apply Patches to Binary…", FLEX_CMD_APPLY_PATCHES_TO_FILE);
            }
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Make Code", FLEX_CMD_MAKE_CODE);
            ctx_add(menu, target, @"Make Data", FLEX_CMD_MAKE_DATA);
            ctx_add(menu, target, @"Make String", FLEX_CMD_MAKE_STRING);
            ctx_add(menu, target, @"Undefine", FLEX_CMD_UNDEFINE);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Cross-References To…", FLEX_CMD_SHOW_XREFS);
            ctx_add(menu, target, @"Add Bookmark", FLEX_CMD_ADD_BOOKMARK);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        case 3u: { // Functions
            ctx_add(menu, target, @"Decompile Function", FLEX_CTX_ACT_DECOMPILE_FUNC);
            ctx_add(menu, target, @"Open in CFG Graph", FLEX_CTX_ACT_CFG_FUNC);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Rename Function…", FLEX_CMD_RENAME);
            ctx_add(menu, target, @"Set Prototype…", FLEX_CMD_SET_TYPE);
            ctx_add(menu, target, @"Toggle Noreturn", FLEX_CMD_TOGGLE_NORETURN);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Cross-References To…", FLEX_CMD_SHOW_XREFS);
            ctx_add(menu, target, @"Call Graph", FLEX_CMD_OPEN_CALL_GRAPH);
            ctx_add(menu, target, @"Find Shortest Call Path…", FLEX_CMD_FIND_CALL_PATH);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Smart Patch Function Entry…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Apply FLIRT Signatures…", FLEX_CMD_RUN_FLIRT);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        case 4u: { // Patches
            ctx_add(menu, target, @"Jump to Patch Address", FLEX_CTX_ACT_JUMP_TARGET);
            ctx_add(menu, target, @"Smart Patch Here…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Revert This Patch", FLEX_CTX_ACT_REVERT_PATCH);
            ctx_add(menu, target, @"Revert All Patches", FLEX_CTX_ACT_REVERT_ALL);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Apply Patches to Binary…", FLEX_CMD_APPLY_PATCHES_TO_FILE);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        case 5u: { // Segments
            ctx_add(menu, target, @"Jump to Segment Start", FLEX_CTX_ACT_JUMP_TARGET);
            ctx_add(menu, target, @"Open in Hex View", FLEX_CMD_TOGGLE_HEX_VIEW);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Rebase Program…", FLEX_CMD_REBASE_PROGRAM);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        case 6u: { // Breakpoints
            ctx_add(menu, target, @"Jump to Breakpoint", FLEX_CTX_ACT_JUMP_TARGET);
            ctx_add(menu, target, @"Toggle Enable / Disable", FLEX_CTX_ACT_TOGGLE_BP);
            ctx_add(menu, target, @"Remove Breakpoint", FLEX_CTX_ACT_REMOVE_BP);
            [menu addItem:[NSMenuItem separatorItem]];
            ctx_add(menu, target, @"Continue", FLEX_CMD_DBG_CONTINUE);
            ctx_add(menu, target, @"Step Into", FLEX_CMD_DBG_STEP_INTO);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
        default: { // 7 = Generic List (Strings / Imports / Exports / Bookmarks / Xrefs / Problems / Search)
            ctx_add(menu, target, @"Jump to Address", FLEX_CTX_ACT_JUMP_TARGET);
            ctx_add(menu, target, @"Cross-References To…", FLEX_CMD_SHOW_XREFS);
            ctx_add(menu, target, @"Smart Patch Here…", FLEX_CTX_ACT_SMART_PATCH);
            ctx_add(menu, target, @"Rename…", FLEX_CMD_RENAME);
            ctx_add(menu, target, @"Comment…", FLEX_CMD_COMMENT_REGULAR);
            ctx_add(menu, target, @"Add Bookmark", FLEX_CMD_ADD_BOOKMARK);
            ctx_add(menu, target, @"Copy Address", FLEX_CTX_ACT_COPY_VA);
            break;
        }
    }

    g_in_ctx_popup = 1;
    (void)[menu popUpMenuPositioningItem:nil atLocation:pt inView:cv];
    g_in_ctx_popup = 0;
    return target.chosenTag;
}
