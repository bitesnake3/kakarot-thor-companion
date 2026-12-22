// Linux test: kk::Library over a local romfs folder. Writes each requested key as <out>/<n>.rgba
// with a <n>.txt "w h" header; tools/rgba2png.py turns them into PNGs.
#include "kk_assets.h"
#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "test_assets ROMFS OUTDIR key...\n"); return 2; }
    const std::string root = argv[1], outdir = argv[2];
    kk::Reader read = [&](const std::string& path, uint64_t off, void* out, size_t n) -> size_t {
        FILE* f = std::fopen((root + "/" + path).c_str(), "rb");
        if (!f) return 0;
        std::fseek(f, 0, SEEK_END);
        const size_t size = size_t(ftello(f));
        if (!out) { std::fclose(f); return size; }
        fseeko(f, off_t(off), SEEK_SET);
        const size_t got = std::fread(out, 1, n, f);
        std::fclose(f);
        return got;
    };
    kk::Library lib;
    std::string log;
    std::printf("paks %d\n%s", lib.Open(read, &log), log.c_str());
    for (int i = 3; i < argc; ++i) {
        std::string key = argv[i];
        if (key.rfind("text:", 0) == 0) { std::printf("text %s = [%s]\n", key.c_str() + 5, lib.Text(key.substr(5)).c_str()); continue; }
        kk::Image img;
        const bool ok = lib.Load(key, img);
        std::printf("%d %s -> %dx%d\n", ok, key.c_str(), img.w, img.h);
        if (!ok) continue;
        const std::string base = outdir + "/" + std::to_string(i - 3);
        FILE* f = std::fopen((base + ".rgba").c_str(), "wb");
        std::fwrite(img.rgba.data(), 1, img.rgba.size(), f);
        std::fclose(f);
        f = std::fopen((base + ".txt").c_str(), "w");
        std::fprintf(f, "%d %d\n", img.w, img.h);
        std::fclose(f);
    }
}
