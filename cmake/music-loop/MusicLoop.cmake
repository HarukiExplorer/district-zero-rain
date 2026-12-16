# Extend the pinned engine's existing Play implementation. All consumers see
# the same AudioManager declaration; its layout and four-argument API stay intact.
function(district_enable_music_loops)
    set(module "${engine_dir}/Tsukino.Audio")
    set(header "${module}/include/Tsukino/Audio/AudioManager.hpp")
    set(original "${module}/src/Audio/AudioManager.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${header}" "${original}")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/district-audio")

    set(declaration "void Play(const Tsukino::Asset::AudioAsset& audioAsset, bool isLoop = false, float volume = 1.0f, AudioBus bus = 0);")
    set(signature "void AudioManager::Play(const Tsukino::Asset::AudioAsset& audioAsset, bool isLoop, float volume, AudioBus bus)")
    set(open_sound "ma_sound_init_from_file(
               &m_audioContext->engine, audioAsset.filePath.c_str(), SoundFlags(audioAsset.filePath), &m_audioContext->buses[bus], nullptr, sound.get())")

    set(install_vfs "config.pResourceManagerVFS = &vfs;")
    file(READ "${header}" api)
    file(READ "${original}" source)
    string(FIND "${api}" "${declaration}" decl_pos)
    string(FIND "${source}" "${signature}" impl_pos)
    string(FIND "${source}" "${open_sound}" open_pos)
    string(FIND "${source}" "${install_vfs}" vfs_pos)
    if(decl_pos EQUAL -1 OR impl_pos EQUAL -1 OR open_pos EQUAL -1 OR vfs_pos EQUAL -1)
        message(FATAL_ERROR "Could not locate the pinned engine's audio playback API")
    endif()

    string(REPLACE "${declaration}" "${declaration}

        // Source PCM frames. Play the intro once, then repeat [begin, end).
        struct LoopRegion { u64 beginFrame; u64 endFrame; u32 sampleRate; };
        void Play(const Tsukino::Asset::AudioAsset& audioAsset, bool isLoop, float volume, AudioBus bus,
                  LoopRegion loop, float pan = 0.f, float pitch = 1.f);" api "${api}")
    string(REPLACE "#include <miniaudio.h>" "#include <miniaudio.h>\n#include \"MusicLoopVoice.hpp\"\n#include \"AudioStream.hpp\"" source "${source}")
    string(REPLACE "${install_vfs}" "detail::InstallAudioStreams(vfs.callbacks);\n            ${install_vfs}" source "${source}")
    string(REPLACE "${signature}" "${signature} {
        Play(audioAsset, isLoop, volume, bus, {});
    }

    void AudioManager::Play(const Tsukino::Asset::AudioAsset& audioAsset, bool isLoop, float volume, AudioBus bus,
                            LoopRegion loop, float pan, float pitch)" source "${source}")
    string(REPLACE "${open_sound}" "detail::OpenMusicVoice(
               &m_audioContext->engine, audioAsset.filePath.c_str(), SoundFlags(audioAsset.filePath),
               &m_audioContext->buses[bus], isLoop, loop, sound.get(), pan, pitch)" source "${source}")
    file(CONFIGURE OUTPUT "${output}/include/Tsukino/Audio/AudioManager.hpp" CONTENT "${api}" @ONLY)
    file(CONFIGURE OUTPUT "${output}/AudioManager.cpp" CONTENT "${source}" @ONLY)
    get_target_property(sources Tsukino.Audio SOURCES)
    if(NOT original IN_LIST sources)
        message(FATAL_ERROR "Could not replace AudioManager.cpp in Tsukino.Audio")
    endif()
    list(REMOVE_ITEM sources "${original}")
    list(APPEND sources "${output}/AudioManager.cpp")
    set_property(TARGET Tsukino.Audio PROPERTY SOURCES "${sources}")
    target_include_directories(Tsukino.Audio BEFORE PUBLIC "${output}/include")
    target_include_directories(Tsukino.Audio PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
endfunction()

district_enable_music_loops()
