// Native macOS trackpad pinch-to-zoom monitor (NSEventTypeMagnify).
// Hooks AppKit's documented local event monitor in-process so flex-gui receives
// pinch magnification events without patching read-only pkg/ui sources.
#import <AppKit/AppKit.h>
#include <math.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>

static pthread_mutex_t g_pinch_mu = PTHREAD_MUTEX_INITIALIZER;
static id g_pinch_monitor = nil;
static int g_pinch_pending = 0;
static double g_pinch_x = 0.0;
static double g_pinch_y = 0.0;
static double g_pinch_log_scale = 0.0;

static double clamp_factor(double f) {
    if (!isfinite(f)) return 1.0;
    if (f < 0.5) return 0.5;
    if (f > 2.0) return 2.0;
    return f;
}

void flex_pinch_install(void) {
    if (g_pinch_monitor != nil) return;
    g_pinch_monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskMagnify
                                                            handler:^NSEvent *(NSEvent *event) {
        if (event == nil) return event;
        double mag = event.magnification;
        if (!isfinite(mag) || mag == 0.0) return nil;

        double factor = clamp_factor(1.0 + mag);
        double log_f = log(factor);
        NSWindow *win = event.window != nil ? event.window : [NSApp keyWindow];
        NSView *cv = win != nil ? win.contentView : nil;
        NSPoint loc = event.locationInWindow;
        NSPoint pt = cv != nil ? [cv convertPoint:loc fromView:nil] : loc;
        double x_left = cv != nil ? (pt.x - cv.bounds.origin.x) : pt.x;
        double y_top = cv != nil
            ? (cv.isFlipped ? (pt.y - cv.bounds.origin.y)
                            : (cv.bounds.size.height - (pt.y - cv.bounds.origin.y)))
            : pt.y;

        pthread_mutex_lock(&g_pinch_mu);
        g_pinch_pending = 1;
        g_pinch_x = x_left;
        g_pinch_y = y_top;
        g_pinch_log_scale += log_f;
        if (g_pinch_log_scale > 1.5) g_pinch_log_scale = 1.5;
        if (g_pinch_log_scale < -1.5) g_pinch_log_scale = -1.5;
        pthread_mutex_unlock(&g_pinch_mu);

        // Consume cleanly; pkg/ui's shell_mac.m ignores NSEventTypeMagnify after sendEvent:.
        return nil;
    }];
}

uint32_t flex_pinch_take(double *out, size_t out_len) {
    if (out == NULL || out_len < 3u) return 0u;
    int has = 0;
    double x = 0.0;
    double y = 0.0;
    double log_s = 0.0;

    pthread_mutex_lock(&g_pinch_mu);
    if (g_pinch_pending) {
        has = 1;
        x = g_pinch_x;
        y = g_pinch_y;
        log_s = g_pinch_log_scale;
        g_pinch_pending = 0;
        g_pinch_log_scale = 0.0;
    }
    pthread_mutex_unlock(&g_pinch_mu);

    if (!has) return 0u;
    double factor = exp(log_s);
    if (!isfinite(factor) || factor <= 0.0) return 0u;
    out[0] = x;
    out[1] = y;
    out[2] = factor;
    return 1u;
}
