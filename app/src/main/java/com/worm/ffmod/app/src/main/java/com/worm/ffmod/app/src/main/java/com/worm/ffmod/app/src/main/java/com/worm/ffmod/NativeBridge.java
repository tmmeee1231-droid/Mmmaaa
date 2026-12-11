package com.worm.ffmod;

public class NativeBridge {
    static { System.loadLibrary("ffmod"); }

    public static native int findGamePid();
    public static native boolean init(int pid);
    public static native void setEsp(boolean on);
    public static native boolean isEspEnabled();
    public static native void setAimbot(boolean on);
    public static native void setFly(boolean on);
    public static native void teleportToNearest();
    public static native float[] getEspData(int w, int h);
    public static native void release();
}
