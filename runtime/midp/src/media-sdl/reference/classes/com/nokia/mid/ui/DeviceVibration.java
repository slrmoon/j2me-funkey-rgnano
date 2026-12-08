package com.nokia.mid.ui;

/** Shared vibrator access for the vendor compatibility APIs. */
public final class DeviceVibration {
    // The browser accepts a bounded pulse for APIs with an open-ended start.
    public static final int UNTIL_STOP_DURATION = 10000;

    private DeviceVibration() {
    }

    public static void vibrate(long duration) {
        if (duration >= 0) {
            vibrate0((int)Math.min(duration, Integer.MAX_VALUE));
        }
    }

    public static native boolean isSupported();

    private static native void vibrate0(int duration);
}
