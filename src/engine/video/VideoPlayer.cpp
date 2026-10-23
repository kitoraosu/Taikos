#include "VideoPlayer.hpp"
#include <algorithm>
#include <vector>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <propvarutil.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "propsys.lib")

struct VideoPlayer::Impl {
    bool m_coInitialized = false;
    bool m_mfStarted = false;
    bool m_loaded = false;
    bool m_hasFrame = false;
    bool m_eof = false;
    bool m_isBottomUp = false;

    int m_offsetMs = 0;
    int m_lastDecodedMs = -999999;
    uint32_t m_width = 0;
    uint32_t m_height = 0;

    ComPtr<IMFSourceReader> m_reader;
    sf::Texture m_texture;
    std::vector<uint8_t> m_pixelBuffer;

    Impl() = default;

    ~Impl() {
        unload();
    }

    void unload() {
        m_reader.Reset();
        m_pixelBuffer.clear();
        m_loaded = false;
        m_hasFrame = false;
        m_eof = false;
        m_lastDecodedMs = -999999;
        m_width = 0;
        m_height = 0;

        if (m_mfStarted) {
            MFShutdown();
            m_mfStarted = false;
        }
        if (m_coInitialized) {
            CoUninitialize();
            m_coInitialized = false;
        }
    }

    bool load(const std::filesystem::path& videoPath, int videoOffsetMs) {
        unload();
        m_offsetMs = videoOffsetMs;

        HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        m_coInitialized = SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE;

        hr = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);
        if (FAILED(hr)) return false;
        m_mfStarted = true;

        ComPtr<IMFAttributes> pAttributes;
        MFCreateAttributes(&pAttributes, 2);
        if (pAttributes) {
            pAttributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
            pAttributes->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
        }

        hr = MFCreateSourceReaderFromURL(videoPath.wstring().c_str(), pAttributes.Get(), &m_reader);
        if (FAILED(hr) || !m_reader) return false;

        // Deselect audio stream completely for silent playback!
        m_reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
        m_reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE);

        // Configure RGB32 uncompressed output
        ComPtr<IMFMediaType> pPartialType;
        MFCreateMediaType(&pPartialType);
        if (pPartialType) {
            pPartialType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            pPartialType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
            m_reader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), NULL, pPartialType.Get());
        }

        // Query actual frame dimensions
        ComPtr<IMFMediaType> pCurrentType;
        hr = m_reader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), &pCurrentType);
        if (FAILED(hr) || !pCurrentType) return false;

        UINT32 w = 0, h = 0;
        MFGetAttributeSize(pCurrentType.Get(), MF_MT_FRAME_SIZE, &w, &h);
        if (w == 0 || h == 0) return false;

        m_width = w;
        m_height = h;

        LONG defaultStride = 0;
        m_isBottomUp = false;
        if (SUCCEEDED(pCurrentType->GetUINT32(MF_MT_DEFAULT_STRIDE, reinterpret_cast<UINT32*>(&defaultStride)))) {
            if (defaultStride < 0) m_isBottomUp = true;
        }

        if (!m_texture.resize({ m_width, m_height })) {
            return false;
        }
        m_texture.setSmooth(true);
        m_pixelBuffer.assign(static_cast<size_t>(m_width) * m_height * 4, 0);

        m_loaded = true;
        m_hasFrame = false;
        m_eof = false;
        m_lastDecodedMs = -999999;

        // Decode initial frame
        decodeNextFrame();

        return true;
    }

    bool decodeNextFrame() {
        if (!m_reader || m_eof) return false;

        DWORD streamIndex = 0, flags = 0;
        LONGLONG timestamp100ns = 0;
        ComPtr<IMFSample> pSample;

        HRESULT hr = m_reader->ReadSample(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
            0, &streamIndex, &flags, &timestamp100ns, &pSample
        );

        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
            m_eof = true;
            return false;
        }

        if (pSample) {
            m_lastDecodedMs = static_cast<int>(timestamp100ns / 10000);

            ComPtr<IMFMediaBuffer> pBuffer;
            if (SUCCEEDED(pSample->ConvertToContiguousBuffer(&pBuffer))) {
                BYTE* pData = nullptr;
                DWORD currentLength = 0;
                if (SUCCEEDED(pBuffer->Lock(&pData, nullptr, &currentLength))) {
                    copyBgraToRgba(pData, currentLength);
                    pBuffer->Unlock();
                    m_texture.update(m_pixelBuffer.data());
                    m_hasFrame = true;
                    return true;
                }
            }
        }
        return false;
    }

    void copyBgraToRgba(const uint8_t* src, DWORD length) {
        size_t totalPixels = static_cast<size_t>(m_width) * m_height;
        if (length < totalPixels * 4) return;

        uint8_t* dst = m_pixelBuffer.data();

        if (!m_isBottomUp) {
            for (size_t i = 0; i < totalPixels; ++i) {
                dst[i * 4 + 0] = src[i * 4 + 2]; // R
                dst[i * 4 + 1] = src[i * 4 + 1]; // G
                dst[i * 4 + 2] = src[i * 4 + 0]; // B
                dst[i * 4 + 3] = 255;            // A
            }
        } else {
            // Invert vertically for bottom-up buffers
            for (size_t y = 0; y < m_height; ++y) {
                size_t srcRow = (m_height - 1 - y) * m_width * 4;
                size_t dstRow = y * m_width * 4;
                for (size_t x = 0; x < m_width; ++x) {
                    size_t si = srcRow + x * 4;
                    size_t di = dstRow + x * 4;
                    dst[di + 0] = src[si + 2];
                    dst[di + 1] = src[si + 1];
                    dst[di + 2] = src[si + 0];
                    dst[di + 3] = 255;
                }
            }
        }
    }

    void seek(int targetTimeMs) {
        if (!m_reader) return;

        PROPVARIANT var;
        PropVariantInit(&var);
        var.vt = VT_I8;
        var.hVal.QuadPart = static_cast<LONGLONG>(std::max(0, targetTimeMs)) * 10000;
        m_reader->SetCurrentPosition(GUID_NULL, var);
        PropVariantClear(&var);

        m_lastDecodedMs = targetTimeMs;
        m_eof = false;
        decodeNextFrame();
    }

    void update(int audioPosMs) {
        if (!m_loaded || !m_reader) return;

        int targetTimeMs = audioPosMs - m_offsetMs;
        if (targetTimeMs < 0) return;

        // If audio jumped significantly (restart, seek, or rewind)
        if (targetTimeMs < m_lastDecodedMs - 80 || targetTimeMs > m_lastDecodedMs + 1500) {
            seek(targetTimeMs);
        }

        // Decode frames to keep pace with audio position
        int framesDecoded = 0;
        while (m_lastDecodedMs < targetTimeMs && !m_eof && framesDecoded < 8) {
            if (!decodeNextFrame()) break;
            framesDecoded++;
            if (m_lastDecodedMs >= targetTimeMs - 33) break;
        }
    }

    void draw(sf::RenderTarget& target, float dim) {
        if (!m_hasFrame) return;

        sf::Sprite sprite(m_texture);
        sf::Vector2u size = m_texture.getSize();
        if (size.x == 0 || size.y == 0) return;

        float sx = 1280.0f / static_cast<float>(size.x);
        float sy = 720.0f / static_cast<float>(size.y);
        float s = std::max(sx, sy); // cover screen 16:9
        sprite.setScale({ s, s });

        float w = static_cast<float>(size.x) * s;
        float h = static_cast<float>(size.y) * s;
        sprite.setPosition({ (1280.0f - w) / 2.0f, (720.0f - h) / 2.0f });
        target.draw(sprite);

        if (dim > 0.0f) {
            sf::RectangleShape dimRect({ 1280.0f, 720.0f });
            uint8_t a = static_cast<uint8_t>(std::clamp(dim, 0.0f, 1.0f) * 255.0f);
            dimRect.setFillColor(sf::Color(0, 0, 0, a));
            target.draw(dimRect);
        }
    }
};

#else

// Non-Windows stub for clean cross-platform builds (Linux / macOS in CI)
struct VideoPlayer::Impl {
    bool load(const std::filesystem::path&, int) { return false; }
    void unload() {}
    void update(int) {}
    void draw(sf::RenderTarget&, float) {}
    bool isLoaded() const { return false; }
    bool hasVideo() const { return false; }
};

#endif

VideoPlayer::VideoPlayer() : m_impl(std::make_unique<Impl>()) {}
VideoPlayer::~VideoPlayer() = default;

bool VideoPlayer::load(const std::filesystem::path& videoPath, int videoOffsetMs) {
    return m_impl->load(videoPath, videoOffsetMs);
}

void VideoPlayer::unload() {
    m_impl->unload();
}

void VideoPlayer::update(int audioPosMs) {
    m_impl->update(audioPosMs);
}

void VideoPlayer::draw(sf::RenderTarget& target, float dim) {
    m_impl->draw(target, dim);
}

bool VideoPlayer::isLoaded() const {
#ifdef _WIN32
    return m_impl->m_loaded;
#else
    return false;
#endif
}

bool VideoPlayer::hasVideo() const {
#ifdef _WIN32
    return m_impl->m_hasFrame;
#else
    return false;
#endif
}

