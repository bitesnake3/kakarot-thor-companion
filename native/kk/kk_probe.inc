// PC-only research probe (compiled with KK_PROBE into the Windows test DLL, never shipped).
// Read-only. Driven by a request file in Eden's working folder:
//   kkprobe.request  "objects"            -> kkprobe-objects.txt: every UObject (index, address, class, outer, name)
//                    "class <Name>"       -> kkprobe-class.txt: live objects whose class or a super class is <Name>
//                    "props <Name>"       -> kkprobe-props.txt: reflected properties of class/struct <Name> (offset, type, name)
//                    "dump <hex> <bytes>" -> kkprobe-dump.txt: raw u64 words
// The answer file ends with a line "done".



namespace probe {

using U = uint64_t;
constexpr U kNames = 0x8FB9E38;  // FNamePool block table (main-relative), as in companion/live.py

struct Ctx {
    const EdenDsmodHostApi* h;
    U base, end;
    template <class T> bool Read(U a, T& v) const { return h->read_memory(h->userdata, a, &v, sizeof v); }
    U P(U a) const { U v = 0; Read(a, v); return v; }
    uint32_t D(U a) const { uint32_t v = 0; Read(a, v); return v; }
    bool InMain(U a) const { return a >= base && a < end; }
    static bool Heap(U a) { return a >= 0x100000000ull && a < 0x8000000000ull && !(a & 7); }
};

std::string Name(const Ctx& c, uint32_t id, uint32_t number = 0) {
    const U block = c.P(c.P(c.base + kNames) + 8ull * (id >> 16));
    if (!block) return "?";
    const U e = block + 2ull * (id & 0xFFFF);
    uint16_t hdr = 0;
    if (!c.Read(e, hdr)) return "?";
    const size_t len = hdr >> 6;
    if (!len || len > 1024 || (hdr & 1)) return "?";
    std::string s(len, '\0');
    if (!c.h->read_memory(c.h->userdata, e + 2, s.data(), len)) return "?";
    if (number) s += "_" + std::to_string(number - 1);
    return s;
}
std::string ObjName(const Ctx& c, U o) {
    if (!o) return "None";
    return Name(c, c.D(o + 0x18), c.D(o + 0x1C));
}

struct Array { U objects = 0; int32_t num = 0; U addr = 0; };

// FUObjectArray::ObjObjects (FChunkedFixedUObjectArray): Objects**, PreAllocated*, Max, Num, MaxChunks, NumChunks.
// An item is {UObject*, flags, cluster, serial} (24 bytes); the object's InternalIndex (+0xC) is its slot.
Array FindArray(const Ctx& c, std::string& log) {
    std::vector<U> buf(1 << 13);
    for (U at = c.base; at < c.end; at += buf.size() * 8) {
        const size_t n = size_t(std::min<U>(buf.size() * 8, c.end - at));
        if (!c.h->read_memory(c.h->userdata, at, buf.data(), n)) continue;
        for (size_t j = 0; j + 4 <= n / 8; ++j) {
            const U objs = buf[j];
            if (!Ctx::Heap(objs)) continue;
            const int32_t mx = int32_t(buf[j + 2]), num = int32_t(buf[j + 2] >> 32);
            const int32_t mxc = int32_t(buf[j + 3]), nc = int32_t(buf[j + 3] >> 32);
            if (mx < 65536 || mx > 8000000 || num < 1000 || num > mx) continue;
            if (mxc != (mx + 65535) / 65536 || nc != (num + 65535) / 65536) continue;
            const U chunk = c.P(objs);
            if (!Ctx::Heap(chunk)) continue;
            int ok = 0;
            for (int i = 1; i < 64; ++i) {
                const U o = c.P(chunk + 24ull * i);
                if (o && c.D(o + 0xC) == uint32_t(i)) ++ok;
            }
            if (ok >= 48) {
                log += "GUObjectArray objects at main+" + std::to_string(at + 8 * j - c.base) + "\n";
                return {objs, num, at + 8 * j};
            }
        }
    }
    return {};
}

template <class F> void ForEach(const Ctx& c, const Array& a, F&& f) {
    for (int32_t i = 0; i < a.num; ++i) {
        const U chunk = c.P(a.objects + 8ull * (i >> 16));
        if (!chunk) { i |= 0xFFFF; continue; }
        const U o = c.P(chunk + 24ull * (i & 0xFFFF));
        if (o) f(i, o);
    }
}

// UStruct::SuperStruct and Children (UE4.22-4.24 UField list); found by layout on a known class.
struct Layout { U super = 0, children = 0, next = 0x28, offset = 0, size = 0; };

void Run(const EdenDsmodHostApi* h) {
    std::ifstream req("kkprobe.request");
    if (!req) return;
    std::string cmd, arg, arg2;
    req >> cmd >> arg >> arg2;
    req.close();
    std::remove("kkprobe.request");
    Ctx c{h, h->main_base, h->main_base + h->main_size};
    std::string log;
    static Array arr;
    if (!arr.objects) arr = FindArray(c, log);
    if (!arr.objects) { std::ofstream("kkprobe-" + cmd + ".txt") << "no GUObjectArray\ndone\n"; return; }
    arr.num = int32_t(c.D(arr.addr + 0x14));  // objects are created all the time
    std::ofstream out("kkprobe-" + cmd + ".txt");
    out << log;
    auto cls = [&](U o) { return c.P(o + 0x10); };
    if (cmd == "objects") {
        ForEach(c, arr, [&](int32_t i, U o) {
            out << i << ' ' << std::hex << o << std::dec << ' ' << ObjName(c, cls(o)) << ' '
                << ObjName(c, c.P(o + 0x20)) << ' ' << ObjName(c, o) << '\n';
        });
    } else if (cmd == "class") {
        // Super chain: find UStruct::SuperStruct by checking which slot of the class leads to "Object".
        ForEach(c, arr, [&](int32_t, U o) {
            U k = cls(o);
            for (int d = 0; d < 16 && k; ++d) {
                if (ObjName(c, k) == arg) {
                    out << std::hex << o << std::dec << ' ' << ObjName(c, cls(o)) << ' ' << ObjName(c, c.P(o + 0x20))
                        << ' ' << ObjName(c, o) << '\n';
                    break;
                }
                // UStruct layout (UE4.2x): +0x40 SuperStruct
                k = c.P(k + 0x40);
            }
        });
    } else if (cmd == "props") {
        // Properties are UObjects whose outer is the struct; print their raw header words so the
        // offset field can be identified, then name, class.
        ForEach(c, arr, [&](int32_t, U o) {
            const U outer = c.P(o + 0x20);
            if (!outer || ObjName(c, outer) != arg) return;
            const std::string k = ObjName(c, cls(o));
            if (k.find("Property") == std::string::npos) return;
            out << ObjName(c, o) << ' ' << k << std::hex;
            for (U w = 0x28; w <= 0x68; w += 8) out << ' ' << c.P(o + w);
            out << std::dec << '\n';
        });
    } else if (cmd == "icons") {
        // ATMapIconComponent: +0xC8 MapIconType, +0xD0 bShowMapIcon, +0xD1 bShowLandmarkIcon, +0xD2 LandmarkType,
        // +0xD3 bIsHiddenTownToFieldIcon. Position: the owning actor's root component (+0x148), world +0x1F0.
        ForEach(c, arr, [&](int32_t, U o) {
            if (ObjName(c, cls(o)) != (arg.empty() ? "ATMapIconComponent" : arg)) return;
            const U actor = c.P(o + 0x20);
            uint8_t b[12] = {};
            c.h->read_memory(c.h->userdata, o + 0xC8, b, sizeof b);
            const U root = c.P(actor + 0x148);
            float xyz[3] = {0, 0, 0};
            if (Ctx::Heap(root)) c.h->read_memory(c.h->userdata, root + 0x1F0, xyz, sizeof xyz);
            out << std::hex << o << std::dec << ' ' << ObjName(c, cls(actor)) << ' ' << ObjName(c, actor)
                << " type=" << int(b[0]) << " show=" << int(b[8]) << " lmshow=" << int(b[9]) << " lm=" << int(b[10])
                << " hidden=" << int(b[11]) << " flags=" << std::hex << c.D(o + 8) << std::dec
                << " pos=" << xyz[0] << ',' << xyz[1] << ',' << xyz[2] << '\n';
        });
    } else if (cmd == "targets") {
        // targets <Class> <hex offset>: each live object of the class, the object it points to at the offset,
        // and that object's world position when it is an actor (root +0x148, world +0x1F0).
        const U off = arg2.empty() ? 0x28 : std::stoull(arg2, nullptr, 16);
        ForEach(c, arr, [&](int32_t, U o) {
            if (ObjName(c, cls(o)) != arg) return;
            const U t = c.P(o + off);
            out << std::hex << o << std::dec << ' ' << ObjName(c, c.P(o + 0x20)) << " -> ";
            if (!Ctx::Heap(t)) { out << "0\n"; return; }
            const U root = c.P(t + 0x148);
            float xyz[3] = {0, 0, 0};
            if (Ctx::Heap(root)) c.h->read_memory(c.h->userdata, root + 0x1F0, xyz, sizeof xyz);
            out << ObjName(c, cls(t)) << ' ' << ObjName(c, t) << " pos=" << xyz[0] << ',' << xyz[1] << ',' << xyz[2] << '\n';
        });
    } else if (cmd == "field") {
        // field <Class> <hex offset>: each live object of the class, its outer actor, position and the u32 there.
        const U off = std::stoull(arg2, nullptr, 16);
        ForEach(c, arr, [&](int32_t, U o) {
            if (ObjName(c, cls(o)) != arg) return;
            const U actor = c.P(o + 0x20);
            const U root = c.P(actor + 0x148);
            float xyz[3] = {0, 0, 0};
            if (Ctx::Heap(root)) c.h->read_memory(c.h->userdata, root + 0x1F0, xyz, sizeof xyz);
            out << std::hex << o << std::dec << ' ' << ObjName(c, cls(actor)) << ' ' << ObjName(c, actor) << " v="
                << c.D(o + off) << " pos=" << xyz[0] << ',' << xyz[1] << ',' << xyz[2] << '\n';
        });
    } else if (cmd == "name") {
        out << Name(c, uint32_t(std::stoul(arg, nullptr, 16))) << '\n';
    } else if (cmd == "enum") {
        // UEnum: Names TArray<TPair<FName, int64>> right after the CppType FString.
        ForEach(c, arr, [&](int32_t, U o) {
            if (ObjName(c, o) != arg || ObjName(c, cls(o)).find("Enum") == std::string::npos) return;
            for (U at = 0x40; at <= 0x60; at += 8) {
                const U data = c.P(o + at);
                const int32_t n = int32_t(c.D(o + at + 8));
                if (!Ctx::Heap(data) || n <= 0 || n > 400) continue;
                out << "names at +" << std::hex << at << std::dec << '\n';
                for (int32_t i = 0; i < n; ++i)
                    out << int64_t(c.P(data + 16ull * i + 8)) << ' ' << Name(c, c.D(data + 16ull * i), c.D(data + 16ull * i + 4)) << '\n';
                break;
            }
        });
    } else if (cmd == "text") {
        // text <word>: main-image addresses holding the word as ASCII or UTF-16.
        std::string wide;
        for (char x : arg) { wide += x; wide += '\0'; }
        std::vector<char> b(1 << 20);
        for (U at = c.base; at < c.end; at += b.size() - 256) {
            const size_t n = size_t(std::min<U>(b.size(), c.end - at));
            if (!c.h->read_memory(c.h->userdata, at, b.data(), n)) continue;
            for (auto* w : {&arg, &wide})
                for (auto i = std::search(b.begin(), b.begin() + n, w->begin(), w->end()); i != b.begin() + n;
                     i = std::search(i + 1, b.begin() + n, w->begin(), w->end()))
                    out << std::hex << at + U(i - b.begin()) << std::dec << (w == &wide ? " wide\n" : " ascii\n");
        }
    } else if (cmd == "xref") {
        // xref <hex>: ADRP pairs, direct branches and data words that lead to the address.
        const U want = std::stoull(arg, nullptr, 16);
        std::vector<uint32_t> b(1 << 18);
        U page[32] = {}, seen[32] = {};
        for (U at = c.base; at < c.end; at += b.size() * 4) {
            const size_t n = size_t(std::min<U>(b.size() * 4, c.end - at)) / 4;
            if (!c.h->read_memory(c.h->userdata, at, b.data(), n * 4)) continue;
            for (size_t i = 0; i < n; ++i) {
                const uint32_t v = b[i];
                const U pc = at + 4 * i;
                if ((v & 0x9F000000) == 0x90000000) {
                    int64_t imm = int64_t((v >> 29) & 3) | (int64_t((v >> 5) & 0x7FFFF) << 2);
                    if (imm & 0x100000) imm -= 0x200000;
                    page[v & 31] = (pc & ~U(0xFFF)) + U(imm * 4096);
                    seen[v & 31] = pc;
                } else {
                    const int rn = (v >> 5) & 31;
                    U hit = 0;
                    if ((v & 0xFFC00000) == 0x91000000) hit = page[rn] + ((v >> 10) & 0xFFF);
                    else if ((v & 0x3B000000) == 0x39000000) hit = page[rn] + (U((v >> 10) & 0xFFF) << (v >> 30));
                    if (hit == want && seen[rn] && pc - seen[rn] < 128) out << std::hex << pc << std::dec << " ref\n";
                    if ((v & 0x7C000000) == 0x14000000) {
                        int64_t imm = v & 0x3FFFFFF;
                        if (imm & 0x2000000) imm -= 0x4000000;
                        if (pc + U(imm * 4) == want) out << std::hex << pc << std::dec << (v >> 31 ? " bl\n" : " b\n");
                    }
                }
                if (!(pc & 7) && i + 1 < n && (U(b[i + 1]) << 32 | v) == want) out << std::hex << pc << std::dec << " word\n";
            }
        }
    } else if (cmd == "slack") {
        // slack <bytes>: reflected arrays of live objects whose block has at least that much and whose
        // contents would fit in 32 bytes. Class, object, outer, property, offset, element, count, max, data.
        const U want = std::stoull(arg), fits = arg2.empty() ? 32 : std::stoull(arg2);
        struct Prop { U off, elem; std::string name; };
        std::map<U, std::vector<Prop>> own;
        ForEach(c, arr, [&](int32_t, U o) {
            if (ObjName(c, cls(o)) != "ArrayProperty") return;
            U inner = 0;
            for (U at = 0x68; at <= 0x80 && !inner; at += 8) {
                const U q = c.P(o + at);
                if (Ctx::Heap(q) && c.P(q + 0x20) == o) inner = q;
            }
            if (inner) own[c.P(o + 0x20)].push_back({c.D(o + 0x44), c.D(inner + 0x34), ObjName(c, o)});
        });
        ForEach(c, arr, [&](int32_t, U o) {
            const std::string name = ObjName(c, o);
            if (name.rfind("Default__", 0) == 0) return;
            U k = cls(o);
            for (int d = 0; d < 24 && k; ++d, k = c.P(k + 0x40)) {
                auto it = own.find(k);
                if (it == own.end()) continue;
                for (auto& p : it->second) {
                    const U data = c.P(o + p.off), n = c.D(o + p.off + 8), m = c.D(o + p.off + 12);
                    if (!Ctx::Heap(data) || n > m || m > 100000 || m * p.elem < want || n * p.elem > fits) continue;
                    out << ObjName(c, cls(o)) << ' ' << name << ' ' << ObjName(c, c.P(o + 0x20)) << ' ' << p.name << std::hex
                        << " +" << p.off << std::dec << " e" << p.elem << ' ' << n << '/' << m << std::hex << ' ' << data << ' ' << o << std::dec << '\n';
                }
            }
        });
    } else if (cmd == "dump") {
        const U a = std::stoull(arg, nullptr, 16);
        const int n = arg2.empty() ? 64 : std::stoi(arg2);
        for (int i = 0; i < n; i += 8) {
            const U v = c.P(a + U(i));
            out << std::hex << "+" << i << ' ' << v;
            if (Ctx::Heap(v) && c.InMain(c.P(v))) out << " -> " << ObjName(c, cls(v)) << ':' << ObjName(c, v);
            float f[2];
            std::memcpy(f, &v, 8);
            out << std::dec << "  f " << f[0] << ' ' << f[1] << '\n';
        }
    }
    out << "done\n";
}

}  // namespace probe
