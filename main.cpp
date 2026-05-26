#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <wincodec.h>
#include <DirectXTex.h>

namespace fs = std::filesystem;
using namespace DirectX;

struct Options {
    fs::path outputDir;
    bool overwrite = false;
    bool quiet = false;
};

void printUsage() {
    std::cerr
        << "dds2png — convert DDS textures to PNG\n\n"
        << "Usage: dds2png <paths...> [--output <dir>] [--overwrite] [--quiet]\n\n"
        << "  paths       DDS files or directories (recursively scanned)\n"
        << "  --output    Output directory; preserves folder structure from input dirs\n"
        << "  --overwrite Overwrite existing PNG files instead of skipping\n"
        << "  --quiet     Suppress per-file output, only print errors\n";
}

bool convertFile(const fs::path& input, const fs::path& output, const Options& opts) {
    if (!opts.overwrite && fs::exists(output)) {
        if (!opts.quiet)
            std::cout << input << " -> " << output << " (skipped)\n";
        return true;
    }

    ScratchImage image;
    HRESULT hr = LoadFromDDSFile(input.c_str(), DDS_FLAGS_NONE, nullptr, image);
    if (FAILED(hr)) {
        std::cerr << input << ": failed to load (0x" << std::hex << hr << ")\n";
        return false;
    }

    DXGI_FORMAT fmt = image.GetMetadata().format;
    if (IsCompressed(fmt)) {
        ScratchImage tmp;
        hr = Decompress(image.GetImages(), image.GetImageCount(), image.GetMetadata(),
                        DXGI_FORMAT_R8G8B8A8_UNORM, tmp);
        if (FAILED(hr)) {
            std::cerr << input << ": decompress failed (0x" << std::hex << hr << ")\n";
            return false;
        }
        image = std::move(tmp);
        fmt = image.GetMetadata().format;
    }

    if (fmt != DXGI_FORMAT_R8G8B8A8_UNORM && fmt != DXGI_FORMAT_B8G8R8A8_UNORM) {
        ScratchImage tmp;
        hr = Convert(image.GetImages(), image.GetImageCount(), image.GetMetadata(),
                     DXGI_FORMAT_R8G8B8A8_UNORM, TEX_FILTER_DEFAULT, TEX_THRESHOLD_DEFAULT, tmp);
        if (FAILED(hr)) {
            std::cerr << input << ": convert failed (0x" << std::hex << hr << ")\n";
            return false;
        }
        image = std::move(tmp);
    }

    fs::create_directories(output.parent_path());

    hr = SaveToWICFile(*image.GetImages(), WIC_FLAGS_NONE,
                       GUID_ContainerFormatPng, output.c_str());
    if (FAILED(hr)) {
        std::cerr << input << ": save failed (0x" << std::hex << hr << ")\n";
        return false;
    }

    if (!opts.quiet)
        std::cout << input << " -> " << output << "\n";
    return true;
}

void processPath(const fs::path& path, const Options& opts, int& errors) {
    if (fs::is_regular_file(path)) {
        auto ext = path.extension();
        if (ext == ".dds" || ext == ".DDS") {
            fs::path out = opts.outputDir.empty()
                ? fs::path(path).replace_extension(".png")
                : opts.outputDir / fs::path(path).filename().replace_extension(".png");
            if (!convertFile(path, out, opts))
                ++errors;
        }
    } else if (fs::is_directory(path)) {
        for (auto& entry : fs::recursive_directory_iterator(path)) {
            if (entry.is_regular_file()) {
                auto ext = entry.path().extension();
                if (ext == ".dds" || ext == ".DDS") {
                    fs::path out = opts.outputDir.empty()
                        ? fs::path(entry.path()).replace_extension(".png")
                        : opts.outputDir / fs::relative(entry.path(), path).replace_extension(".png");
                    if (!convertFile(entry.path(), out, opts))
                        ++errors;
                }
            }
        }
    } else {
        std::cerr << path << ": not a valid file or directory\n";
        ++errors;
    }
}

int main(int argc, char* argv[]) {
    Options opts;
    std::vector<fs::path> paths;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--output" && i + 1 < argc) {
            opts.outputDir = argv[++i];
        } else if (arg == "--overwrite") {
            opts.overwrite = true;
        } else if (arg == "--quiet") {
            opts.quiet = true;
        } else if (arg == "--help" || arg == "-h" || arg == "/?") {
            printUsage();
            return 0;
        } else if (arg.size() >= 2 && arg[0] == '-' && arg[1] == '-') {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage();
            return 1;
        } else {
            paths.emplace_back(arg);
        }
    }

    if (paths.empty()) {
        printUsage();
        return 1;
    }

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        std::cerr << "Failed to initialize COM\n";
        return 1;
    }

    int errors = 0;
    for (auto& p : paths)
        processPath(p, opts, errors);

    CoUninitialize();
    return errors > 0 ? 1 : 0;
}
