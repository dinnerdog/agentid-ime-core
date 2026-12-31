package com.ime8814.android;

/** One editor scope per handle. Only OfflineHints calls these on its serial worker. */
final class Aid25Native {
    private Aid25Native() {}
    static { System.loadLibrary("aid25_jni"); }
    static native long open(String root);
    static native void close(long id);
    static native void reset(long id);
    static native int tap(long id, String pin, String word, String left);
    static native void step(long id);
    static native int undo(long id);
    static native String hint(long id, String pin, String left);
}
