package cn.jieguo.mobile;

final class Engine {
    static { System.loadLibrary("arrow"); }
    static native long open(String json);
    static native int play(long pointer,int tile);
    static native void close(long pointer);
}
