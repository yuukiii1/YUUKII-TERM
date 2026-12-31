// Native macOS Cocoa backend for Yuukii (matches exact FFI ABI in win.blood).
// Blood slices ([u8]) pass as (const uint8_t* ptr, size_t len) or (uint8_t* ptr, size_t len).

#import <Cocoa/Cocoa.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <libproc.h>

static uint64_t write_buf(uint8_t* out, size_t cap, NSString* s) {
    if (!out || cap == 0 || !s) return 0;
    const char* utf8 = [s UTF8String];
    if (!utf8) return 0;
    size_t len = strlen(utf8);
    if (len > cap) len = cap;
    memcpy(out, utf8, len);
    return (uint64_t)len;
}

static NSString* str_from_slice(const uint8_t* ptr, size_t len) {
    if (!ptr || len == 0) return @"";
    return [[NSString alloc] initWithBytes:ptr length:len encoding:NSUTF8StringEncoding] ?: @"";
}

static NSWindow* get_win(uint64_t host) {
    if (host == 0) return [NSApp mainWindow];
    id obj = (__bridge id)(void*)host;
    if ([obj isKindOfClass:[NSWindow class]]) return (NSWindow*)obj;
    if ([obj isKindOfClass:[NSView class]]) return [(NSView*)obj window];
    return [NSApp mainWindow];
}

uint32_t yk_attach(uint64_t host, float left_pt, float bar_pt) {
    (void)left_pt; (void)bar_pt;
    NSWindow* w = get_win(host);
    if (w) {
        w.titlebarAppearsTransparent = YES;
        w.titleVisibility = NSWindowTitleHidden;
        w.styleMask |= NSWindowStyleMaskFullSizeContentView;
        return 1;
    }
    return 0;
}

uint32_t yk_window(uint64_t host, uint32_t cmd) {
    NSWindow* w = get_win(host);
    if (!w) return 0;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (cmd == 0) [w miniaturize:nil];
        else if (cmd == 1) [w zoom:nil];
        else if (cmd == 2) [w close];
    });
    return 1;
}

uint64_t yk_drop(uint8_t* out, size_t cap) {
    (void)out; (void)cap;
    return 0;
}

uint64_t yk_clip(uint8_t* out, size_t cap) {
    NSPasteboard* pb = [NSPasteboard generalPasteboard];
    NSArray<NSURL*>* urls = [pb readObjectsForClasses:@[[NSURL class]] options:@{NSPasteboardURLReadingFileURLsOnlyKey: @YES}];
    if (urls.count > 0) {
        NSMutableArray<NSString*>* quoted = [NSMutableArray arrayWithCapacity:urls.count];
        for (NSURL* u in urls) {
            [quoted addObject:[NSString stringWithFormat:@"\"%@\"", u.path]];
        }
        return write_buf(out, cap, [quoted componentsJoinedByString:@" "]);
    }
    NSData* imgData = [pb dataForType:NSPasteboardTypePNG];
    if (!imgData) {
        NSImage* img = [[NSImage alloc] initWithPasteboard:pb];
        if (img) {
            NSData* tiff = [img TIFFRepresentation];
            NSBitmapImageRep* rep = tiff ? [NSBitmapImageRep imageRepWithData:tiff] : nil;
            imgData = rep ? [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] : nil;
        }
    }
    if (imgData) {
        NSString* path = [NSString stringWithFormat:@"/tmp/yuukii-clip-%llu.png", (unsigned long long)getpid()];
        if ([imgData writeToFile:path atomically:YES]) {
            return write_buf(out, cap, [NSString stringWithFormat:@"\"%@\"", path]);
        }
    }
    return 0;
}

uint32_t yk_shaders(uint64_t host) { (void)host; return 0; }
uint32_t yk_load_shader_file(uint64_t host, const uint8_t* path, size_t len) { (void)host; (void)path; (void)len; return 0; }
uint64_t yk_image(const uint8_t* path, size_t len) { (void)path; (void)len; return 0; }
void yk_free_image(void) {}
uint32_t yk_frame_at(uint64_t ms) { (void)ms; return 0; }
uint32_t yk_frame(uint32_t i, uint8_t* out, size_t cap) { (void)i; (void)out; (void)cap; return 0; }
uint32_t yk_trim_ws(void) { return 0; }
uint64_t yk_sys_stats(uint8_t* out, size_t cap) { (void)out; (void)cap; return 0; }
uint32_t yk_sys_dark(void) { return 1; }
uint32_t yk_context_menu(uint32_t enable) { (void)enable; return 0; }
uint32_t yk_context_menu_on(void) { return 0; }

uint64_t yk_pick(uint64_t host, uint8_t* out, size_t cap) {
    (void)host;
    __block NSString* picked = nil;
    void (^block)(void) = ^{
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        panel.canChooseFiles = YES;
        panel.canChooseDirectories = NO;
        panel.allowsMultipleSelection = NO;
        if ([panel runModal] == NSModalResponseOK && panel.URL) {
            picked = panel.URL.path;
        }
    };
    if ([NSThread isMainThread]) block();
    else dispatch_sync(dispatch_get_main_queue(), block);
    return picked ? write_buf(out, cap, picked) : 0;
}

uint32_t yk_new(const uint8_t* dir, size_t dir_len, uint32_t shell) {
    NSString* d = str_from_slice(dir, dir_len);
    char selfPath[PROC_PIDPATHINFO_MAXSIZE] = {0};
    if (proc_pidpath(getpid(), selfPath, sizeof(selfPath)) <= 0) return 0;
    NSTask* task = [[NSTask alloc] init];
    task.executableURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:selfPath]];
    task.arguments = @[@"--dir", d, @"--shell", [NSString stringWithFormat:@"%u", shell]];
    return [task launchAndReturnError:nil] ? 1 : 0;
}

uint32_t yk_new_at(const uint8_t* dir, size_t dir_len, uint32_t shell, uint32_t use_cursor) {
    (void)use_cursor;
    return yk_new(dir, dir_len, shell);
}

uint32_t yk_move_win(uint64_t host, int32_t x, int32_t y) {
    NSWindow* w = get_win(host);
    if (!w) return 0;
    dispatch_async(dispatch_get_main_queue(), ^{
        [w setFrameOrigin:NSMakePoint(x, y)];
    });
    return 1;
}

uint32_t yk_hotkey(uint64_t host, uint32_t mods, uint32_t vk) { (void)host; (void)mods; (void)vk; return 0; }
uint64_t yk_file_mtime(const uint8_t* path, size_t len) { (void)path; (void)len; return 0; }
uint32_t yk_hotkey_hit(void) { return 0; }
uint32_t yk_dropdown(uint64_t host, uint32_t height_pct) { (void)host; (void)height_pct; return 0; }

uint64_t yk_list_dir(const uint8_t* dir, size_t dir_len, uint8_t* out, size_t cap) {
    NSString* d = str_from_slice(dir, dir_len);
    NSArray<NSString*>* items = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:d error:nil];
    if (!items) return 0;
    NSMutableArray<NSString*>* jsons = [NSMutableArray array];
    for (NSString* name in items) {
        if ([[name lowercaseString] hasSuffix:@".json"]) [jsons addObject:name];
    }
    return jsons.count ? write_buf(out, cap, [jsons componentsJoinedByString:@"\n"]) : 0;
}

uint32_t yk_open_path(const uint8_t* path, size_t len) {
    NSString* s = str_from_slice(path, len);
    if (s.length == 0) return 0;
    NSURL* url = [s containsString:@"://"] ? [NSURL URLWithString:s] : [NSURL fileURLWithPath:s];
    return url && [[NSWorkspace sharedWorkspace] openURL:url] ? 1 : 0;
}

uint32_t yk_drag_preview(uint32_t show, const uint8_t* label, size_t len) { (void)show; (void)label; (void)len; return 0; }
uint32_t yk_dock_at_cursor(const uint8_t* dir, size_t dir_len, uint32_t shell) { (void)dir; (void)dir_len; (void)shell; return 0; }
uint64_t yk_take_docked(uint8_t* out, size_t cap) { (void)out; (void)cap; return 0; }
