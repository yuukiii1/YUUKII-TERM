// macOS Objective-C FFI stub matching all `yk_*` symbols in package.blood.
// Implement these with Cocoa (NSWindow, NSPasteboard, NSOpenPanel) and Metal
// to complete the native macOS backend.

#import <Cocoa/Cocoa.h>
#include <stdint.h>

void     yk_attach(void* host)                                { (void)host; }
uint32_t yk_window(void* host, uint32_t cmd)                  { (void)host; (void)cmd; return 0; }
uint32_t yk_drop(void* host, uint8_t* out, uint32_t cap)      { (void)host; (void)out; (void)cap; return 0; }
uint32_t yk_clip(void* host, uint8_t* out, uint32_t cap)      { (void)host; (void)out; (void)cap; return 0; }
uint32_t yk_shaders(void* host)                               { (void)host; return 0; }
uint64_t yk_image(const uint8_t* path)                        { (void)path; return 0; }
uint32_t yk_frame_at(uint64_t ms)                             { (void)ms; return 0; }
uint32_t yk_frame(uint32_t idx, uint8_t* out)                 { (void)idx; (void)out; return 0; }
uint32_t yk_pick(void* host, uint8_t* out)                    { (void)host; (void)out; return 0; }
uint32_t yk_new(const uint8_t* dir, uint32_t shell)           { (void)dir; (void)shell; return 0; }
uint32_t yk_new_at(const uint8_t* dir, uint32_t sh, int x, int y) { (void)dir; (void)sh; (void)x; (void)y; return 0; }
uint32_t yk_move_win(void* host, int x, int y)                { (void)host; (void)x; (void)y; return 0; }
uint32_t yk_hotkey(void* host, uint32_t mod, uint32_t vk)     { (void)host; (void)mod; (void)vk; return 0; }
uint32_t yk_hotkey_hit(void)                                  { return 0; }
uint32_t yk_dropdown(void* host, uint32_t pct)                { (void)host; (void)pct; return 0; }
uint32_t yk_list_dir(const uint8_t* dir, uint8_t* out, uint32_t cap) { (void)dir; (void)out; (void)cap; return 0; }
uint32_t yk_open_path(const uint8_t* path) {
    if (!path) return 0;
    NSString* s = [NSString stringWithUTF8String:(const char*)path];
    NSURL* url = [s containsString:@"://"] ? [NSURL URLWithString:s] : [NSURL fileURLWithPath:s];
    return url && [[NSWorkspace sharedWorkspace] openURL:url] ? 1 : 0;
}
uint32_t yk_drag_preview(void* host, uint32_t on)             { (void)host; (void)on; return 0; }
uint32_t yk_dock_at_cursor(void* host)                        { (void)host; return 0; }
uint32_t yk_take_docked(uint8_t* out, uint32_t cap)           { (void)out; (void)cap; return 0; }
