module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#define WIN32_LEAN_AND_MEAN       // 잘 쓰지 않는 Windows 헤더는 빼고 읽음
#include <Windows.h>              // LoadImageW · GetIconInfo · GetDIBits · DestroyIcon
#include <shellapi.h>             // ExtractIconExW (프로그램 아이콘)

#pragma comment(lib, "shell32.lib")   // ExtractIconExW

module LostArkMultiTool.Views.MainWindowIcon;

import std;
import LostArkMultiTool.Core.Renderer;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 프로그램 아이콘 =====
        constexpr int FIRST_ICON_INDEX{ 0 };                              // exe에 넣은 첫 번째 아이콘
        constexpr WORD PROGRAM_ICON_RESOURCE_ID{ 1 };                     // App_Version.rc의 APP_ICON_ID (프로그램 아이콘)
        constexpr WORD ICON_BITS_PER_PIXEL{ 32 };                         // BGRA
        constexpr WORD ICON_PLANES{ 1 };                                  // 비트맵 면 수
        constexpr int ICON_BYTES_PER_PIXEL{ 4 };                          // B · G · R · A
        constexpr int ICON_ALPHA_CHANNEL{ 3 };                            // 알파 위치
        constexpr int ICON_COLOR_CHANNELS{ 3 };                           // 색 채널 수 (B · G · R)
        constexpr int ICON_CHANNEL_MAX{ 255 };                            // 채널 최댓값
        constexpr std::uint64_t ICON_IMAGE_VERSION{ 1 };                  // 아이콘 그림은 바뀌지 않음
        constexpr UINT ICON_EXTRACT_COUNT{ 1 };                           // 꺼낼 아이콘 수
        constexpr DWORD MAX_PATH_LENGTH{ 32768 };                         // Windows 긴 경로 최대 길이 (글자 수)

        // 실행 파일 경로 (아이콘을 꺼낼 때 사용, 실패하면 빈 문자열)
        std::wstring GetExecutablePath()
        {
            std::wstring path(MAX_PATH, L'\0');
            while (path.size() <= MAX_PATH_LENGTH)
            {
                const DWORD length{ ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())) };
                if (length == 0) return {};
                if (length < path.size())
                {
                    path.resize(length);
                    return path;
                }
                path.resize(path.size() * 2);   // 잘렸으면 버퍼를 늘려 다시 시도
            }
            return {};
        }
    }

    MainWindowIcon::MainWindowIcon() noexcept = default;   // 처음에는 아이콘 없음 (Load에서 채움)

    MainWindowIcon::~MainWindowIcon()
    {
        Release(m_smallIcon, m_isSmallOwned);   // 선언 반대 순서로 해제 (작은 아이콘 먼저)
        Release(m_largeIcon, m_isLargeOwned);   // 큰 아이콘
    }

    void MainWindowIcon::Release(void*& icon, bool& isOwned) noexcept
    {
        if (icon != nullptr && isOwned) ::DestroyIcon(static_cast<HICON>(icon));   // exe에서 꺼낸 아이콘만 해제
        icon = nullptr;                                                           // 빈 상태
        isOwned = false;                                                          // 소유 표시 해제
    }

    void MainWindowIcon::Assign(void*& icon, bool& isOwned, void* newIcon, bool isNewOwned) noexcept
    {
        Release(icon, isOwned);   // 전에 있던 아이콘 놓기
        icon = newIcon;           // 새 아이콘
        isOwned = isNewOwned;     // 직접 해제할지
    }

    // exe에 넣은 아이콘(리소스)을 창 · 트레이에 사용, 없으면 Windows 기본 프로그램 아이콘 (원본 APPIcon과 같은 순서)
    void MainWindowIcon::Load()
    {
        const std::wstring executablePath{ GetExecutablePath() };
        if (!executablePath.empty())
        {
            HICON largeIcon{};
            HICON smallIcon{};
            if (::ExtractIconExW(executablePath.c_str(), FIRST_ICON_INDEX, &largeIcon, &smallIcon, ICON_EXTRACT_COUNT) > 0)
            {
                Assign(m_largeIcon, m_isLargeOwned, largeIcon, true);   // 직접 해제할 아이콘
                Assign(m_smallIcon, m_isSmallOwned, smallIcon, true);   // 직접 해제할 아이콘
            }
        }

        if (m_largeIcon == nullptr) Assign(m_largeIcon, m_isLargeOwned, ::LoadIconW(nullptr, IDI_APPLICATION), false);   // 시스템 공용 아이콘 (해제 안 함)
        if (m_smallIcon == nullptr) Assign(m_smallIcon, m_isSmallOwned, ::LoadIconW(nullptr, IDI_APPLICATION), false);   // 시스템 공용 아이콘 (해제 안 함)
    }

    void* MainWindowIcon::GetLarge() const noexcept
    {
        return m_largeIcon;   // 창 제목줄 · 작업 표시줄
    }

    void* MainWindowIcon::GetSmall() const noexcept
    {
        return m_smallIcon;   // 트레이 · 제목줄 작은 아이콘
    }

    // exe에 넣은 프로그램 아이콘 → BGRA 그림 (미리 곱한 알파, 메뉴 로고에 그림)
    std::optional<Core::ImageData> MainWindowIcon::LoadProgramImage(int pixelSize)
    {
        if (pixelSize <= 0) return std::nullopt;                                                          // 크기 이상
        HICON icon{ static_cast<HICON>(::LoadImageW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(PROGRAM_ICON_RESOURCE_ID), IMAGE_ICON,
            pixelSize, pixelSize, LR_DEFAULTCOLOR)) };                                                    // 가장 가까운 크기 아이콘
        if (icon == nullptr) return std::nullopt;                                                         // 리소스 없음
        ICONINFO info{};                                                                                  // 아이콘 비트맵
        const bool hasInfo{ ::GetIconInfo(icon, &info) != FALSE };                                        // 비트맵 얻기
        std::optional<Core::ImageData> result;                                                            // 결과
        if (hasInfo && info.hbmColor != nullptr)                                                          // 색 비트맵이 있으면
        {
            BITMAPINFO bitmapInfo{};                                                                      // 받을 형식
            bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);                                       // 머리 크기
            bitmapInfo.bmiHeader.biWidth = pixelSize;                                                     // 가로
            bitmapInfo.bmiHeader.biHeight = -pixelSize;                                                   // 음수 = 위에서 아래로
            bitmapInfo.bmiHeader.biPlanes = ICON_PLANES;                                                  // 면
            bitmapInfo.bmiHeader.biBitCount = ICON_BITS_PER_PIXEL;                                        // 32비트
            bitmapInfo.bmiHeader.biCompression = BI_RGB;                                                  // 압축 없음
            Core::ImageData image;                                                                        // 그림
            image.m_width = pixelSize;                                                                    // 가로
            image.m_height = pixelSize;                                                                   // 세로
            image.m_version = ICON_IMAGE_VERSION;                                                         // 버전
            image.m_pixels.resize(static_cast<std::size_t>(pixelSize) * pixelSize * ICON_BYTES_PER_PIXEL);   // 자리
            HDC screen{ ::GetDC(nullptr) };                                                               // 화면 DC
            const int lines{ ::GetDIBits(screen, info.hbmColor, 0, static_cast<UINT>(pixelSize), image.m_pixels.data(), &bitmapInfo, DIB_RGB_COLORS) };   // 픽셀 복사
            ::ReleaseDC(nullptr, screen);                                                                 // DC 놓기
            if (lines == pixelSize)                                                                       // 다 읽었으면
            {
                for (std::size_t offset{}; offset < image.m_pixels.size(); offset += ICON_BYTES_PER_PIXEL)   // 픽셀마다 알파를 색에 미리 곱함
                {
                    const int alpha{ image.m_pixels[offset + ICON_ALPHA_CHANNEL] };                       // 알파
                    for (int channel{}; channel < ICON_COLOR_CHANNELS; ++channel)                         // B · G · R
                        image.m_pixels[offset + channel] = static_cast<std::uint8_t>(image.m_pixels[offset + channel] * alpha / ICON_CHANNEL_MAX);
                }
                result = std::move(image);                                                                // 성공
            }
        }
        if (info.hbmColor != nullptr) ::DeleteObject(info.hbmColor);                                      // 비트맵 해제 (GetIconInfo가 만든 복사본)
        if (info.hbmMask != nullptr) ::DeleteObject(info.hbmMask);
        ::DestroyIcon(icon);                                                                              // 아이콘 해제
        return result;                                                                                    // 그림 (실패하면 nullopt)
    }
}
