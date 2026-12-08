package com.siemens.mp.game;

import com.nokia.mid.ui.DeviceVibration;

public class Vibrator {
    private Vibrator() {
    }

    public static void startVibrator() {
        DeviceVibration.vibrate(DeviceVibration.UNTIL_STOP_DURATION);
    }

    public static void stopVibrator() {
        DeviceVibration.vibrate(0);
    }

    public static void triggerVibrator(int ms) {
        DeviceVibration.vibrate(ms);
    }
}
