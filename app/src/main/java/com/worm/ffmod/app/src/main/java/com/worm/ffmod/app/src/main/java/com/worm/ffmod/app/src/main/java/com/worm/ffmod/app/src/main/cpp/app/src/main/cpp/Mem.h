#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <sys/uio.h>
#include <unistd.h>

class Mem {
public:
    int pid = 0;

    template <class T>
    bool Read(uintptr_t addr, T& out) {
        struct iovec local { &out, sizeof(T) };
        struct iovec remote { (void*)addr, sizeof(T) };
        return process_vm_readv(pid, &local, 1, &remote, 1, 0) == (ssize_t)sizeof(T);
    }

    template <class T>
    T Read(uintptr_t addr) {
        T v{};
        Read(addr, v);
        return v;
    }

    template <class T>
    bool Write(uintptr_t addr, T v) {
        struct iovec local { &v, sizeof(T) };
        struct iovec remote { (void*)addr, sizeof(T) };
        return process_vm_writev(pid, &local, 1, &remote, 1, 0) == (ssize_t)sizeof(T);
    }

    uintptr_t GetModuleBase(const char* name) {
        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/maps", pid);
        FILE* f = fopen(path, "r");
        if (!f) return 0;

        char line[512];
        uintptr_t base = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, name)) {
                sscanf(line, "%lx-", &base);
                break;
            }
        }
        fclose(f);
        return base;
    }

    std::vector<uint8_t> ReadBytes(uintptr_t addr, size_t n) {
        std::vector<uint8_t> b(n);
        struct iovec local { b.data(), n };
        struct iovec remote { (void*)addr, n };
        process_vm_readv(pid, &local, 1, &remote, 1, 0);
        return b;
    }

    uintptr_t PatternScan(uintptr_t base, size_t size, const char* pat) {
        std::vector<int> bytes;
        const char* p = pat;
        while (*p) {
            if (*p == '?') {
                bytes.push_back(-1);
                p++;
            } else {
                bytes.push_back((int)strtol(p, (char**)&p, 16));
            }
            while (*p == ' ') p++;
        }
        auto data = ReadBytes(base, size);
        for (size_t i = 0; i + bytes.size() < data.size(); ++i) {
            bool ok = true;
            for (size_t j = 0; j < bytes.size(); ++j) {
                if (bytes[j] != -1 && data[i + j] != bytes[j]) {
                    ok = false;
                    break;
                }
            }
            if (ok) return base + i;
        }
        return 0;
    }

    uintptr_t ResolveRip(uintptr_t addr, int dispOffset, int instrLen) {
        int32_t disp = Read<int32_t>(addr + dispOffset);
        return addr + instrLen + disp;
    }
};
