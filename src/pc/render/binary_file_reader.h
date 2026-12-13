#ifndef AOE2_PC_BINARY_FILE_READER_H
#define AOE2_PC_BINARY_FILE_READER_H

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <cstdint>
#include <cstring>
#include <windows.h>

namespace aoe2::pc {

// Reconstruction of the 0x110-byte reader object used by the render-data
// loader. The target constructor is 0x00542B70, open is 0x00542D10, seek is
// 0x00542E20, read is 0x00542EA0, close is 0x00542DD0, and the in-place
// destructor is 0x00542B90.
class BinaryFileReader {
  public:
    explicit BinaryFileReader(const char *fileName) : path_(), isOpen_(false), handle_(INVALID_HANDLE_VALUE), fileSize_(0xFFFFFFFFu) {
        if (fileName != nullptr) {
            std::strncpy(path_, fileName, sizeof(path_) - 1);
            path_[sizeof(path_) - 1] = '\0';
        }
    }

    BinaryFileReader(const BinaryFileReader &) = delete;
    BinaryFileReader &operator=(const BinaryFileReader &) = delete;

    ~BinaryFileReader() {
        static_cast<void>(Close());
    }

    bool OpenPath(const char *fileName) {
        static_cast<void>(Close());

        // A null argument leaves the previous path unchanged.
        if (fileName != nullptr) {
            std::strncpy(path_, fileName, sizeof(path_) - 1);
            path_[sizeof(path_) - 1] = '\0';
        }
        return Open();
    }

    bool Open() {
        if (isOpen_) {
            // 0x00542D10 seeks but always returns true afterward.
            static_cast<void>(Seek(0));
            return true;
        }

        handle_ = CreateFileA(path_, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE) {
            isOpen_ = false;
            fileSize_ = 0xFFFFFFFFu;
            return false;
        }

        fileSize_ = GetFileSize(handle_, nullptr);
        if (fileSize_ == INVALID_FILE_SIZE) {
            // 0x00542D10 leaves this handle open because the open flag is
            // still false. A later Close call therefore returns false.
            isOpen_ = false;
            return false;
        }

        // 0x00542D10 ignores this result before publishing the open state.
        static_cast<void>(SetFilePointer(handle_, 0, nullptr, FILE_BEGIN));
        isOpen_ = true;
        return true;
    }

    bool Read(void *destination, std::uint32_t size) {
        if (!isOpen_ || handle_ == INVALID_HANDLE_VALUE || size == 0 || size > 0x7fffffffu || destination == nullptr) {
            return false;
        }

        DWORD bytesRead = 0;
        if (!ReadFile(handle_, destination, size, &bytesRead, nullptr) || bytesRead != size) {
            return false;
        }
        return true;
    }

    bool Seek(std::int32_t offset) {
        if (!isOpen_ || handle_ == INVALID_HANDLE_VALUE || offset < 0) {
            return false;
        }

        const LONG result = SetFilePointer(handle_, offset, nullptr, FILE_BEGIN);
        return result != -1 && result == offset;
    }

    bool Close() {
        if (!isOpen_) {
            return false;
        }

        if (handle_ != INVALID_HANDLE_VALUE) {
            static_cast<void>(CloseHandle(handle_));
        }
        handle_ = INVALID_HANDLE_VALUE;
        isOpen_ = false;
        fileSize_ = 0xFFFFFFFFu;
        return true;
    }

    const char *path() const {
        return path_;
    }
    bool isOpen() const {
        return isOpen_;
    }
    std::uint32_t fileSize() const {
        return fileSize_;
    }

  public:
    char path_[0x105];
    bool isOpen_;
    std::uint8_t padding106_[2];
    HANDLE handle_;
    std::uint32_t fileSize_;
};

static_assert(sizeof(BinaryFileReader) >= 0x110);

static_assert(offsetof(BinaryFileReader, isOpen_) == 0x105);
static_assert(offsetof(BinaryFileReader, handle_) == 0x108);
static_assert(offsetof(BinaryFileReader, fileSize_) == 0x10c);
static_assert(sizeof(BinaryFileReader) == 0x110);

} // namespace aoe2::pc

#endif
