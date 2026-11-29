//--------------------------------------------------------------
//! @file   DynamicFontLoader.cpp
//! @brief  動的フォントアセットローダーの実装
//! @author 山﨑愛
//--------------------------------------------------------------
#include <Tsukino/Engine/Asset/Font/DynamicFontLoader.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontAsset.hpp>

#include <Tsukino/Core/Log.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// 名前空間 Tsukino::Asset
namespace Tsukino::Asset {
    //--------------------------------------------------------------
    //! @brief 対応する拡張子か判定する関数
    //--------------------------------------------------------------
    bool DynamicFontLoader::CanLoad(const std::string& ext) const {
        return ext == ".dfont";
    }

    //--------------------------------------------------------------
    //! @brief .dfont キャッシュファイルを読み込み DynamicFontAsset を生成する関数
    //--------------------------------------------------------------
    Tsukino::Core::Ref<IAsset> DynamicFontLoader::Load(const Tsukino::Core::Path& path) {
        const std::vector<std::uint8_t> bytes = Tsukino::IO::FileSystem::ReadBinary(path);
        if(bytes.empty()) {
            Tsukino::Core::Log::Error("Failed to open dfont: " + path.string());
            return nullptr;
        }
        //--------------------------------------------------------------
        // フォーマット: [u32 faceNameLen][faceName utf-8 bytes][float pixelSize][u32 fontDataLen][fontData bytes]
        //--------------------------------------------------------------
        constexpr std::size_t fixedSize = sizeof(uint32_t) * 2 + sizeof(float);
        if(bytes.size() < fixedSize) {
            Tsukino::Core::Log::Error("Invalid dfont (header): " + path.string());
            return nullptr;
        }

        uint32_t faceNameLen = 0;
        std::memcpy(&faceNameLen, bytes.data(), sizeof(faceNameLen));
        if(faceNameLen > bytes.size() - fixedSize) {
            Tsukino::Core::Log::Error("Invalid dfont (faceName): " + path.string());
            return nullptr;
        }

        const auto* faceName    = bytes.data() + sizeof(faceNameLen);
        const auto* metadata    = faceName + faceNameLen;
        float       pixelSize   = 0.0f;
        uint32_t    fontDataLen = 0;
        std::memcpy(&pixelSize, metadata, sizeof(pixelSize));
        std::memcpy(&fontDataLen, metadata + sizeof(pixelSize), sizeof(fontDataLen));
        if(fontDataLen > bytes.size() - fixedSize - faceNameLen) {
            Tsukino::Core::Log::Error("Invalid dfont (fontData): " + path.string());
            return nullptr;
        }

        //--------------------------------------------------------------
        // DynamicFontAsset 生成
        //--------------------------------------------------------------
        Tsukino::Core::Ref<DynamicFontAsset> asset    = Tsukino::Core::CreateRef<DynamicFontAsset>();
        const auto*                          fontData = metadata + sizeof(pixelSize) + sizeof(fontDataLen);
        asset->faceName.assign(reinterpret_cast<const char*>(faceName), faceNameLen);
        asset->pixelSize = pixelSize;
        asset->fontFileData.assign(fontData, fontData + fontDataLen);

        return asset;
    }

}    // namespace Tsukino::Asset
