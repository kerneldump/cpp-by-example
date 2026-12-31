// C++17 `std::filesystem::path` (`<filesystem>`) provides portable path
// manipulation comparable to Go's `path/filepath` package.
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    fs::path p{"testdir/subdir1/subdir2/subdir3/file.ext"};

    // `filename`, `parent_path`, and `extension` mirror `filepath.Base`,
    // `filepath.Dir`, and `filepath.Ext`.
    std::cout << p.filename().string() << " Base: file.ext" << std::endl;
    std::cout << p.parent_path().string() << " Dir: ..." << std::endl;
    std::cout << p.extension().string() << " Ext: .ext" << std::endl;

    fs::path abs{"/a/b"}, rel{"a/b"};
    std::cout << std::boolalpha
              << abs.is_absolute() << " IsAbs /a/b" << std::endl;
    std::cout << rel.is_absolute() << " IsAbs a/b" << std::endl;

    // `operator/` joins path segments with the platform separator (`filepath.Join`).
    fs::path joined = fs::path{"testdir"} / "subdir" / "file.ext";
    std::cout << joined.string() << " Join" << std::endl;

    // `lexically_normal` resolves `..` and `.` purely lexically (`filepath.Clean`).
    fs::path messy{"a/b/../c"};
    std::cout << messy.lexically_normal().string() << " Clean" << std::endl;

    std::cout << "Split: dir=" << p.parent_path().string() << "/"
              << " file=" << p.filename().string() << std::endl;
}
