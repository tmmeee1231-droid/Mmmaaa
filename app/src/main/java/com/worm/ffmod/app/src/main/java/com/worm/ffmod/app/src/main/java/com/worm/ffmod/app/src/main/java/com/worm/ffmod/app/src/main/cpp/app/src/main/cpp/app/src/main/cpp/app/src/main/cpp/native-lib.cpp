#include <jni.h>
#include <android/log.h>
#include <cmath>
#include <thread>
#include <atomic>
#include <vector>

#include "Mem.h"
#include "Offsets.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "FFMOD", __VA_ARGS__)

Mem mem;

std::atomic<bool> g_esp{false};
std::atomic<bool> g_aim{false};
std::atomic<bool> g_fly{false};
std::atomic<bool> g_run{false};

uintptr_t g_base       = 0;
uintptr_t g_localPtr   = 0;
uintptr_t g_entityList = 0;
uintptr_t g_viewMatrix = 0;

std::thread* g_worker = nullptr;

struct Vec3 { float x, y, z; };

static Vec3 ReadVec(uintptr_t addr) {
    Vec3 v{};
    mem.Read(addr, v);
    return v;
}

static uintptr_t GetLocal() {
    if (!g_localPtr) return 0;
    return mem.Read<uintptr_t>(g_localPtr);
}

static bool GetEntityList(uintptr_t& arr, int& count) {
    if (!g_entityList) return false;
    uintptr_t list = mem.Read<uintptr_t>(g_entityList);
    if (!list) return false;
    count = mem.Read<int>(list + Off::List_Count);
    arr   = mem.Read<uintptr_t>(list + Off::List_Array);
    return arr && count > 0 && count <= 64;
}

static bool FindNearestEnemy(Vec3& outRoot, Vec3& outHead, float& outDist) {
    uintptr_t local = GetLocal();
    if (!local) return false;

    uintptr_t ltf = mem.Read<uintptr_t>(local + Off::Player_Transform);
    if (!ltf) return false;
    Vec3 lpos = ReadVec(ltf + Off::Transform_Pos);

    uintptr_t arr; int count;
    if (!GetEntityList(arr, count)) return false;

    bool found = false;
    float bd = 1e9f;

    for (int i = 0; i < count; ++i) {
        uintptr_t ent = mem.Read<uintptr_t>(arr + i * 8);
        if (!ent || ent == local) continue;

        uintptr_t tf = mem.Read<uintptr_t>(ent + Off::Player_Transform);
        if (!tf) continue;

        Vec3 root = ReadVec(tf + Off::Transform_Pos);
        Vec3 head = ReadVec(tf + Off::Transform_Head);

        float dx = root.x - lpos.x;
        float dy = root.y - lpos.y;
        float dz = root.z - lpos.z;
        float d  = sqrtf(dx * dx + dy * dy + dz * dz);

        if (d < bd && d < 300.f) {
            bd = d;
            outRoot = root;
            outHead = head;
            found = true;
        }
    }
    outDist = bd;
    return found;
}

static void DoAimbot() {
    uintptr_t local = GetLocal();
    if (!local) return;

    uintptr_t ltf = mem.Read<uintptr_t>(local + Off::Player_Transform);
    if (!ltf) return;
    Vec3 lpos = ReadVec(ltf + Off::Transform_Pos);

    Vec3 root, head; float d;
    if (!FindNearestEnemy(root, head, d)) return;

    float dx = head.x - lpos.x;
    float dy = head.y - lpos.y;
    float dz = head.z - lpos.z;
    float hyp = sqrtf(dx * dx + dz * dz);

    float yaw   = atan2f(dx, dz) * 57.29578f;
    float pitch = -atan2f(dy, hyp) * 57.29578f;

    uintptr_t cam = mem.Read<uintptr_t>(local + Off::Player_Camera);
    if (!cam) return;

    mem.Write<float>(cam + Off::Camera_Angles,     pitch);
    mem.Write<float>(cam + Off::Camera_Angles + 4, yaw);
}

static void DoFly() {
    uintptr_t local = GetLocal();
    if (!local) return;

    uintptr_t tf = mem.Read<uintptr_t>(local + Off::Player_Transform);
    if (!tf) return;

    Vec3 pos = ReadVec(tf + Off::Transform_Pos);
    pos.y += 2.0f;
    mem.Write<Vec3>(tf + Off::Transform_Pos, pos);
}

static void DoTeleport() {
    uintptr_t local = GetLocal();
    if (!local) return;

    uintptr_t ltf = mem.Read<uintptr_t>(local + Off::Player_Transform);
    if (!ltf) return;

    Vec3 root, head; float d;
    if (!FindNearestEnemy(root, head, d)) return;

    mem.Write<Vec3>(ltf + Off::Transform_Pos, root);
}

static void BuildEsp(std::vector<float>& out, int W, int H) {
    uintptr_t local = GetLocal();
    if (!local) return;

    uintptr_t ltf = mem.Read<uintptr_t>(local + Off::Player_Transform);
    if (!ltf) return;
    Vec3 lpos = ReadVec(ltf + Off::Transform_Pos);

    uintptr_t arr; int count;
    if (!GetEntityList(arr, count)) return;

    float vm[16];
    for (int i = 0; i < 16; ++i) vm[i] = mem.Read<float>(g_viewMatrix + i * 4);

    for (int i = 0; i < count; ++i) {
        uintptr_t ent = mem.Read<uintptr_t>(arr + i * 8);
        if (!ent || ent == local) continue;

        uintptr_t tf = mem.Read<uintptr_t>(ent + Off::Player_Transform);
        if (!tf) continue;

        Vec3 root = ReadVec(tf + Off::Transform_Pos);
        Vec3 head = ReadVec(tf + Off::Transform_Head);

        float dx = root.x - lpos.x;
        float dy = root.y - lpos.y;
        float dz = root.z - lpos.z;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > 400.f) continue;

        float cx = head.x*vm[0] + head.y*vm[4] + head.z*vm[8]  + vm[12];
        float cy = head.x*vm[1] + head.y*vm[5] + head.z*vm[9]  + vm[13];
        float cw = head.x*vm[3] + head.y*vm[7] + head.z*vm[11] + vm[15];
        if (cw < 0.1f) continue;
        float sx = (W * 0.5f) + (cx / cw) * (W * 0.5f);
        float sy = (H * 0.5f) - (cy / cw) * (H * 0.5f);

        float fx = root.x*vm[0] + root.y*vm[4] + root.z*vm[8]  + vm[12];
        float fy = root.x*vm[1] + root.y*vm[5] + root.z*vm[9]  + vm[13];
        float fw = root.x*vm[3] + root.y*vm[7] + root.z*vm[11] + vm[15];
        if (fw < 0.1f) continue;
        float fsy = (H * 0.5f) - (fy / fw) * (H * 0.5f);

        out.push_back(sx);
        out.push_back(fsy);
        out.push_back(sy);
        out.push_back(dist);
        out.push_back(1.f);
    }
}

static void Worker() {
    while (g_run) {
        if (g_aim) DoAimbot();
        if (g_fly) DoFly();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_worm_ffmod_NativeBridge_findGamePid(JNIEnv*, jclass) {
    FILE* f = popen("pidof com.dts.freefireth", "r");
    if (!f) return -1;
    int pid = -1;
    if (fscanf(f, "%d", &pid) != 1) pid = -1;
    pclose(f);
    return pid;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_worm_ffmod_NativeBridge_init(JNIEnv*, jclass, jint pid) {
    if (pid <= 0) return JNI_FALSE;

    mem.pid = pid;
    g_base = mem.GetModuleBase("libil2cpp.so");
    if (!g_base) {
        LOG("libil2cpp.so not found");
        return JNI_FALSE;
    }

    uintptr_t p1 = mem.PatternScan(g_base, 0x800000,
            "48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9");
    if (p1) g_localPtr = mem.ResolveRip(p1, 3, 7);

    uintptr_t p2 = mem.PatternScan(g_base, 0x800000,
            "48 8B 0D ?? ?? ?? ?? 48 8B 01 48 85 C0");
    if (p2) g_entityList = mem.ResolveRip(p2, 3, 7);

    uintptr_t p3 = mem.PatternScan(g_base, 0x800000,
            "F3 0F 10 05 ?? ?? ?? ?? F3 0F 11 45");
    if (p3) g_viewMatrix = mem.ResolveRip(p3, 4, 8);

    if (!g_localPtr || !g_entityList || !g_viewMatrix) {
        LOG("Patterns failed");
        return JNI_FALSE;
    }

    if (!g_run) {
        g_run = true;
        g_worker = new std::thread(Worker);
    }

    LOG("Init OK");
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_worm_ffmod_NativeBridge_setEsp(JNIEnv*, jclass, jboolean on) {
    g_esp = on;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_worm_ffmod_NativeBridge_isEspEnabled(JNIEnv*, jclass) {
    return g_esp ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_worm_ffmod_NativeBridge_setAimbot(JNIEnv*, jclass, jboolean on) {
    g_aim = on;
}

extern "C" JNIEXPORT void JNICALL
Java_com_worm_ffmod_NativeBridge_setFly(JNIEnv*, jclass, jboolean on) {
    g_fly = on;
}

extern "C" JNIEXPORT void JNICALL
Java_com_worm_ffmod_NativeBridge_teleportToNearest(JNIEnv*, jclass) {
    DoTeleport();
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_worm_ffmod_NativeBridge_getEspData(JNIEnv* env, jclass, jint w, jint h) {
    std::vector<float> out;
    if (g_esp && w > 0 && h > 0) {
        BuildEsp(out, w, h);
    }

    jfloatArray arr = env->NewFloatArray((jsize)out.size());
    if (arr && !out.empty()) {
        env->SetFloatArrayRegion(arr, 0, (jsize)out.size(), out.data());
    }
    return arr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_worm_ffmod_NativeBridge_release(JNIEnv*, jclass) {
    g_esp = false;
    g_aim = false;
    g_fly = false;
    g_run = false;

    if (g_worker) {
        if (g_worker->joinable()) g_worker->join();
        delete g_worker;
        g_worker = nullptr;
    }
    g_base = g_localPtr = g_entityList = g_viewMatrix = 0;
}
