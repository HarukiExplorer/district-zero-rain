#pragma once

#include "../tsukino-font-cache/AssetStream.hpp"
#include <miniaudio.h>

namespace Tsukino::Audio::detail {

// A prepared stream and an overlapping voice may read the same track at
// different positions. Keep one SDL handle per open. The engine's memory VFS
// would synchronously copy the complete score on both Prepare and Play.
inline void InstallAudioStreams(ma_vfs_callbacks& io) {
    io.onOpen = [](ma_vfs*, const char* path, ma_uint32 mode, ma_vfs_file* out) -> ma_result {
        if (!out) return MA_INVALID_ARGS;
        *out = nullptr;
        if (!path) return MA_INVALID_ARGS;
        if (mode & MA_OPEN_MODE_WRITE) return MA_NOT_IMPLEMENTED;
        try {
            *out = Tsukino::IO::detail::OpenForRead(Tsukino::Core::Path(path));
        } catch (...) {
            return MA_ERROR;
        }
        return *out ? MA_SUCCESS : MA_DOES_NOT_EXIST;
    };
    io.onClose = [](ma_vfs*, ma_vfs_file file) -> ma_result {
        return SDL_CloseIO(static_cast<SDL_IOStream*>(file)) ? MA_SUCCESS : MA_IO_ERROR;
    };
    io.onRead = [](ma_vfs*, ma_vfs_file file, void* dst, size_t size, size_t* read) -> ma_result {
        auto* stream = static_cast<SDL_IOStream*>(file);
        const size_t count = size ? SDL_ReadIO(stream, dst, size) : 0;
        if (read) *read = count;
        if (count || !size) return MA_SUCCESS;
        return SDL_GetIOStatus(stream) == SDL_IO_STATUS_EOF ? MA_AT_END : MA_IO_ERROR;
    };
    io.onSeek = [](ma_vfs*, ma_vfs_file file, ma_int64 offset, ma_seek_origin origin) -> ma_result {
        auto* stream = static_cast<SDL_IOStream*>(file);
        const ma_int64 size = SDL_GetIOSize(stream);
        ma_int64 base = 0;
        if (origin == ma_seek_origin_current) base = SDL_TellIO(stream);
        else if (origin == ma_seek_origin_end) base = size;
        else if (origin != ma_seek_origin_start) return MA_INVALID_ARGS;
        // Reject seeks outside the asset before adding a possibly extreme offset.
        if (size < 0 || base < 0 || offset < -base || offset > size - base) return MA_BAD_SEEK;
        const ma_int64 pos = base + offset;
        return SDL_SeekIO(stream, pos, SDL_IO_SEEK_SET) == pos ? MA_SUCCESS : MA_BAD_SEEK;
    };
    io.onTell = [](ma_vfs*, ma_vfs_file file, ma_int64* pos) -> ma_result {
        *pos = SDL_TellIO(static_cast<SDL_IOStream*>(file));
        return *pos >= 0 ? MA_SUCCESS : MA_BAD_SEEK;
    };
    io.onInfo = [](ma_vfs*, ma_vfs_file file, ma_file_info* info) -> ma_result {
        const auto size = SDL_GetIOSize(static_cast<SDL_IOStream*>(file));
        if (size < 0) return MA_IO_ERROR;
        info->sizeInBytes = static_cast<ma_uint64>(size);
        return MA_SUCCESS;
    };
}

} // namespace Tsukino::Audio::detail
