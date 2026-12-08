package com.nokia.mid.ui;

public final class DeviceControl {
    private static int lightLevel = 100;

    private DeviceControl() {
    }

    public static void setLights(int num, int level) {
        lightLevel = level;
    }

    public static void startVibra(int frequency, long duration) {
        if (frequency >= 0 && duration >= 0) {
            DeviceVibration.vibrate(frequency == 0 ? 0 : duration);
        }
    }

    public static void stopVibra() {
        DeviceVibration.vibrate(0);
    }

    public static void setLightOn(int num) {
        lightLevel = 100;
    }

    public static int getLightOn() {
        return lightLevel;
    }

    public static void flashLights(long duration) {
    }
}
