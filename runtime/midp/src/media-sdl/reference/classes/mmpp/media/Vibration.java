package mmpp.media;

import com.nokia.mid.ui.DeviceVibration;

public class Vibration {
    public Vibration() {
    }

    public static void start(int level, int ms) {
        DeviceVibration.vibrate(ms);
    }

    public static void stop() {
        DeviceVibration.vibrate(0);
    }
}
