package com.samsung.util;

import com.nokia.mid.ui.DeviceVibration;

public class Vibration {
    public static void start(int duration, int strength) {
        DeviceVibration.vibrate(duration);
    }

    public static void stop() {
        DeviceVibration.vibrate(0);
    }

    public static boolean isSupported() {
        return DeviceVibration.isSupported();
    }
}
