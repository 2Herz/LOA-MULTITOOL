module;

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define NOUSER   // winuser.h 제외: GetClassName 같은 매크로 충돌 방지
#include <Windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

module LostArkMultiTool.Services.WinHTTPClient;

import std;
import LostArkMultiTool.Core.APPExceptions;   // 요청 취소 예외
import LostArkMultiTool.Core.TextTools;   // 양 끝 공백 정리 (공용)

namespace LostArkMultiTool::Services
{
    namespace
    {
        constexpr const wchar_t* USER_AGENT{ L"LostArkMultiTool" };

        constexpr int HTTP_STATUS_SUCCESS_MIN{ 200 };
        constexpr int HTTP_STATUS_SUCCESS_MAX{ 299 };

        constexpr std::string_view TIMEOUT_MESSAGE{ "API 응답 시간이 초과되었습니다." };

        // 헤더 원문 해석
        constexpr std::wstring_view HEADER_LINE_END{ L"\r\n" };
        constexpr wchar_t HEADER_NAME_SEPARATOR{ L':' };
        constexpr std::wstring_view HEADER_SPACES{ L" \t" };

        // SYSTEMTIME(UTC) → UTC 초 변환
        constexpr std::int64_t FILETIME_TICKS_PER_SECOND{ 10'000'000 };        // FILETIME 단위 = 100ns
        constexpr std::int64_t UNIX_EPOCH_FILETIME_SECONDS{ 11'644'473'600 };   // 1601-01-01 → 1970-01-01 (초)
        constexpr unsigned DWORD_BITS{ 32 };

        // WinHTTP 핸들 전용 RAII 래퍼 (소멸 시 WinHttpCloseHandle 호출, 복사 금지 · 이동 허용)
        // unique_ptr의 조건부 생성자(삭제기 기본 생성 검사)에 기대지 않고 핸들 수명을 직접 관리
        class WinHTTPHandle
        {
        public:
            explicit WinHTTPHandle(HINTERNET handle) noexcept
                : m_handle{ handle }
            {}

            ~WinHTTPHandle()
            {
                Close();
            }

            WinHTTPHandle(const WinHTTPHandle&) = delete;
            WinHTTPHandle& operator=(const WinHTTPHandle&) = delete;

            WinHTTPHandle(WinHTTPHandle&& other) noexcept
                : m_handle{ std::exchange(other.m_handle, nullptr) }
            {}

            WinHTTPHandle& operator=(WinHTTPHandle&& other) noexcept
            {
                if (this != &other)
                {
                    Close();
                    m_handle = std::exchange(other.m_handle, nullptr);
                }
                return *this;
            }

            [[nodiscard]] HINTERNET Get() const noexcept
            {
                return m_handle;
            }

        private:
            void Close() noexcept
            {
                if (m_handle != nullptr)
                {
                    ::WinHttpCloseHandle(m_handle);
                    m_handle = nullptr;
                }
            }

            HINTERNET m_handle{ nullptr };
        };

        // 오류 코드 → 예외 (코드를 안 넘기면 방금 실패한 WinHTTP 호출의 코드)
        [[noreturn]] void ThrowNetworkError(DWORD errorCode = ::GetLastError())
        {
            if (errorCode == ERROR_WINHTTP_TIMEOUT) throw HTTPNetworkError{ std::string{ TIMEOUT_MESSAGE } };
            throw HTTPNetworkError{ std::format("API 네트워크 오류 (코드 {})", errorCode) };
        }

        WinHTTPHandle MakeHandle(HINTERNET handle)
        {
            if (handle == nullptr) ThrowNetworkError();
            return WinHTTPHandle{ handle };
        }

        // 응답 헤더 원문 (읽지 못하면 빈 문자열 → 헤더는 참고용이라 실패해도 응답은 그대로 씀)
        std::wstring ReadRawHeaders(HINTERNET request)
        {
            DWORD byteCount{};
            ::WinHttpQueryHeaders(request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, WINHTTP_NO_OUTPUT_BUFFER,
                &byteCount, WINHTTP_NO_HEADER_INDEX);   // 첫 호출은 필요한 크기만 알려 줌 (버퍼 부족 오류가 정상)
            if (::GetLastError() != ERROR_INSUFFICIENT_BUFFER || byteCount == 0) return {};

            std::wstring headers(byteCount / sizeof(wchar_t), L'\0');
            if (!::WinHttpQueryHeaders(request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, headers.data(),
                &byteCount, WINHTTP_NO_HEADER_INDEX))
            {
                return {};
            }
            headers.resize(byteCount / sizeof(wchar_t));   // 끝의 널 문자 제외
            return headers;
        }

        // Date 헤더 → UTC 초 (없거나 형식이 틀리면 nullopt)
        std::optional<std::int64_t> ReadServerTime(HINTERNET request)
        {
            SYSTEMTIME serverTime{};
            DWORD size{ static_cast<DWORD>(sizeof(serverTime)) };
            if (!::WinHttpQueryHeaders(request, WINHTTP_QUERY_DATE | WINHTTP_QUERY_FLAG_SYSTEMTIME, WINHTTP_HEADER_NAME_BY_INDEX,
                &serverTime, &size, WINHTTP_NO_HEADER_INDEX))
            {
                return std::nullopt;
            }

            FILETIME fileTime{};
            if (!::SystemTimeToFileTime(&serverTime, &fileTime)) return std::nullopt;

            const std::uint64_t ticks{ (static_cast<std::uint64_t>(fileTime.dwHighDateTime) << DWORD_BITS) | fileTime.dwLowDateTime };
            return static_cast<std::int64_t>(ticks) / FILETIME_TICKS_PER_SECOND - UNIX_EPOCH_FILETIME_SECONDS;
        }

        // ASCII 대소문자 무시 비교 (헤더 이름은 영문)
        bool EqualsIgnoreCase(std::wstring_view left, std::wstring_view right) noexcept
        {
            return left.size() == right.size()
                && std::equal(left.begin(), left.end(), right.begin(), [](wchar_t a, wchar_t b) { return std::towlower(a) == std::towlower(b); });
        }

        std::wstring_view TrimSpaces(std::wstring_view text) noexcept
        {
            return Core::TextTools::TrimSpaces(text, HEADER_SPACES);   // 공용 함수 (헤더는 공백 · 탭만)
        }
    }

    HTTPNetworkError::HTTPNetworkError(const std::string& message)
        : std::runtime_error{ message }
    {}

    std::optional<std::wstring> FindHeader(const HTTPResponse& response, std::wstring_view name)
    {
        // "이름: 값" 줄을 하나씩 확인 (첫 줄은 "HTTP/1.1 200 OK" 상태 줄이라 구분자가 없어 자연히 건너뜀)
        for (const auto line : std::views::split(std::wstring_view{ response.m_headers }, HEADER_LINE_END))
        {
            const std::wstring_view lineText{ line.begin(), line.end() };
            const std::size_t separator{ lineText.find(HEADER_NAME_SEPARATOR) };
            if (separator == std::wstring_view::npos) continue;

            if (EqualsIgnoreCase(TrimSpaces(lineText.substr(0, separator)), name))
            {
                return std::wstring{ TrimSpaces(lineText.substr(separator + 1)) };
            }
        }
        return std::nullopt;
    }

    namespace
    {
        // 요청 하나의 상태 (Send 스레드와 WinHTTP 콜백 스레드가 함께 씀)
        // 버퍼까지 여기에 두어, 취소로 Send가 먼저 끝나도 WinHTTP가 핸들을 다 정리할 때까지 메모리가 살아 있음
        struct RequestState
        {
            std::mutex m_mutex;                     // 아래 네 값 보호
            std::condition_variable_any m_ready;    // 단계가 끝났음을 알림 (stop_token으로도 깨어남)
            bool m_isDone{};                        // 지금 단계가 끝났는지
            DWORD m_errorCode{ ERROR_SUCCESS };     // 실패 코드 (성공이면 ERROR_SUCCESS)
            DWORD m_length{};                       // 읽을 수 있는 · 읽은 바이트 수

            std::wstring m_headers;                 // 요청 헤더 (보내는 동안 유지)
            std::string m_requestBody;              // 요청 본문 (응답이 올 때까지 유지)
            std::string m_responseBody;             // 응답 본문 (읽기 단계에서만 WinHTTP가 씀)
        };

        using RequestContext = std::shared_ptr<RequestState>;   // 콜백에 넘기는 값 (WinHTTP 몫의 소유권)

        // 단계 하나가 끝났음을 기록하고 Send 스레드를 깨움
        void FinishStep(RequestState& state, DWORD errorCode, DWORD length)
        {
            {
                std::scoped_lock lock{ state.m_mutex };   // 기다리는 쪽과 겹치지 않게
                state.m_errorCode = errorCode;            // 결과 코드
                state.m_length = length;                  // 바이트 수
                state.m_isDone = true;                    // 끝남
            }
            state.m_ready.notify_all();   // 깨우기
        }

        // WinHTTP가 단계가 끝날 때마다 부르는 함수 (작업자 스레드 또는 호출한 스레드에서 바로 불릴 수 있음)
        void CALLBACK OnRequestStatus(HINTERNET, DWORD_PTR contextValue, DWORD status, LPVOID information, DWORD informationLength)
        {
            auto* const context{ reinterpret_cast<RequestContext*>(contextValue) };   // 요청을 만들 때 넘긴 값
            if (context == nullptr) return;   // 값을 걸기 전에 닫힌 핸들

            switch (status)
            {
                case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:    // 보내기 끝
                case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:       // 응답 헤더 도착
                    FinishStep(**context, ERROR_SUCCESS, 0);
                    break;
                case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE:          // 읽을 수 있는 바이트 수
                    FinishStep(**context, ERROR_SUCCESS, *static_cast<const DWORD*>(information));
                    break;
                case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:           // 읽기 끝 (길이 = 읽은 바이트 수)
                    FinishStep(**context, ERROR_SUCCESS, informationLength);
                    break;
                case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:           // 실패 (시간 초과 포함)
                    FinishStep(**context, static_cast<const WINHTTP_ASYNC_RESULT*>(information)->dwError, 0);
                    break;
                case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:          // 이 핸들의 마지막 알림 → WinHTTP 몫의 소유권을 놓음
                    delete context;
                    break;
                default:
                    break;   // 쓰지 않는 알림
            }
        }

        // 요청 핸들에 콜백과 상태를 연결 (성공하면 상태의 소유권 하나가 콜백으로 넘어감 → HANDLE_CLOSING에서 해제)
        [[nodiscard]] DWORD_PTR AttachState(HINTERNET request, const RequestContext& state)
        {
            constexpr DWORD NOTIFICATIONS{ WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES };   // 단계 끝 · 핸들 정리 알림
            constexpr DWORD_PTR RESERVED{ 0 };   // 예약된 인자

            auto context{ std::make_unique<RequestContext>(state) };                 // 콜백 몫
            DWORD_PTR contextValue{ reinterpret_cast<DWORD_PTR>(context.get()) };    // WinHTTP에 넘길 값
            if (::WinHttpSetStatusCallback(request, OnRequestStatus, NOTIFICATIONS, RESERVED) == WINHTTP_INVALID_STATUS_CALLBACK) ThrowNetworkError();   // 콜백 등록
            if (!::WinHttpSetOption(request, WINHTTP_OPTION_CONTEXT_VALUE, &contextValue, static_cast<DWORD>(sizeof(contextValue)))) ThrowNetworkError();   // 상태 연결
            static_cast<void>(context.release());   // 여기부터 HANDLE_CLOSING이 해제
            return contextValue;
        }

        // 응답을 gzip · deflate로 받고 WinHTTP가 풀게 함 (지원하지 않는 윈도우면 실패 → 무시하고 압축 없이 받음)
        // 세션 핸들에 걸면 성공으로 답하지만 요청에 적용되지 않아서(윈도우 11에서 확인) 요청마다 걸어야 함
        void EnableDecompression(HINTERNET request) noexcept
        {
            DWORD decompression{ WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE };   // 받을 수 있는 압축
            static_cast<void>(::WinHttpSetOption(request, WINHTTP_OPTION_DECOMPRESSION, &decompression, static_cast<DWORD>(sizeof(decompression))));   // Accept-Encoding 헤더도 WinHTTP가 붙임
        }

        // WinHTTP 단계 하나를 시작하고 끝날 때까지 기다림 → 바이트 수 (실패 = HTTPNetworkError, 취소 = RequestCanceledException)
        DWORD RunStep(RequestState& state, const std::stop_token& stopToken, const std::function<BOOL()>& startStep)
        {
            if (stopToken.stop_requested()) throw Core::RequestCanceledException{};   // 이미 취소됨 → 시작하지 않음
            {
                std::scoped_lock lock{ state.m_mutex };   // 이전 단계 결과 지움
                state.m_isDone = false;                   // 아직 안 끝남
            }
            if (!startStep()) ThrowNetworkError();   // 바로 실패 (콜백이 이 안에서 불릴 수 있어 잠그지 않음)

            std::unique_lock lock{ state.m_mutex };   // 결과를 기다림
            if (!state.m_ready.wait(lock, stopToken, [&state] { return state.m_isDone; })) throw Core::RequestCanceledException{};   // 취소 신호로 깨어남
            if (state.m_errorCode != ERROR_SUCCESS) ThrowNetworkError(state.m_errorCode);   // 통신 실패
            return state.m_length;
        }
    }

    // ===== 실제 WinHTTP 통신 구현 (비동기 WinHTTP를 기다려서 블로킹처럼 씀) =====
    // 취소 방식: CancelRequests는 stop_source에 신호만 보냄 → 기다리던 Send가 깨어나 "자기가 만든" 요청 핸들을 닫음
    // 핸들을 닫는 스레드가 하나뿐이라 이중 닫기 · 닫힌 번호 재사용 경합이 없음 (동기 요청 핸들은 다른 스레드에서 닫으면 안 됨 → 비동기 모드)
    class WinHTTPClient::Impl
    {
    public:
        Impl(std::wstring_view host, int timeoutMs, const HTTPClientOptions& options);

        [[nodiscard]] HTTPResponse Send(std::wstring_view verb, std::wstring_view path, std::wstring_view headers, std::string body);
        void CancelRequests() noexcept;   // 진행 중 · 이후 요청 모두 취소

    private:
        // 응답 본문을 남은 만큼 전부 읽어 state에 모음
        void ReadBody(HINTERNET request, RequestState& state) const;

        WinHTTPHandle m_session;
        WinHTTPHandle m_connection;
        DWORD m_requestFlags{};      // HTTPS 여부
        bool m_useDecompression{};   // 응답을 압축해서 받을지
        std::stop_source m_stop;     // 취소 신호 (모든 Send가 함께 봄)
    };

    WinHTTPClient::Impl::Impl(std::wstring_view host, int timeoutMs, const HTTPClientOptions& options)
        : m_session{ MakeHandle(::WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC)) }
        , m_connection{ MakeHandle(::WinHttpConnect(m_session.Get(), std::wstring{ host }.c_str(), options.m_port, 0)) }
        , m_requestFlags{ options.m_isSecure ? static_cast<DWORD>(WINHTTP_FLAG_SECURE) : DWORD{} }
        , m_useDecompression{ options.m_useDecompression }
    {
        // 세션에 건 시간 제한은 이후에 만드는 모든 요청에 적용됨
        if (!::WinHttpSetTimeouts(m_session.Get(), timeoutMs, timeoutMs, timeoutMs, timeoutMs))
        {
            ThrowNetworkError();
        }
    }

    void WinHTTPClient::Impl::CancelRequests() noexcept
    {
        m_stop.request_stop();   // 기다리던 Send를 깨우고 이후 단계 · 요청을 막음 (이미 취소했으면 아무 일도 안 함)
    }

    void WinHTTPClient::Impl::ReadBody(HINTERNET request, RequestState& state) const
    {
        const std::stop_token stopToken{ m_stop.get_token() };   // 취소 신호
        while (true)
        {
            const DWORD available{ RunStep(state, stopToken, [request] { return ::WinHttpQueryDataAvailable(request, nullptr); }) };   // 읽을 수 있는 양
            if (available == 0) return;   // 끝

            const std::size_t previousSize{ state.m_responseBody.size() };   // 지금까지 받은 크기
            state.m_responseBody.resize(previousSize + available);           // 자리 늘림
            const DWORD readSize{ RunStep(state, stopToken, [request, &state, previousSize, available]
            {
                return ::WinHttpReadData(request, state.m_responseBody.data() + previousSize, available, nullptr);   // 이어서 읽기 (읽은 양은 콜백으로)
            }) };
            state.m_responseBody.resize(previousSize + readSize);   // 실제로 읽은 만큼만
        }
    }

    HTTPResponse WinHTTPClient::Impl::Send(std::wstring_view verb, std::wstring_view path, std::wstring_view headers, std::string body)
    {
        const std::stop_token stopToken{ m_stop.get_token() };                    // 취소 신호
        if (stopToken.stop_requested()) throw Core::RequestCanceledException{};   // 취소한 뒤에는 연결도 하지 않음

        // WinHTTP는 널 종료 문자열을 받으므로 복사본을 만듦
        const std::wstring verbText{ verb };
        const std::wstring pathText{ path };
        const RequestContext state{ std::make_shared<RequestState>() };   // 콜백과 함께 쓰는 상태
        state->m_headers = headers;                                       // 요청 헤더
        state->m_requestBody = std::move(body);                           // 요청 본문

        WinHTTPHandle request{ MakeHandle(::WinHttpOpenRequest(m_connection.Get(), verbText.c_str(), pathText.c_str(), nullptr,
                                                               WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                               m_requestFlags)) };   // 이 함수를 벗어날 때(취소 · 오류 포함) 이 스레드가 닫음
        const DWORD_PTR contextValue{ AttachState(request.Get(), state) };           // 콜백 · 상태 연결
        if (m_useDecompression) EnableDecompression(request.Get());                  // 압축 응답

        // 헤더·본문이 없으면 nullptr (WINHTTP_NO_ADDITIONAL_HEADERS · WINHTTP_NO_REQUEST_DATA와 같은 값)
        RunStep(*state, stopToken, [&request, &state, contextValue]
        {
            const DWORD bodyLength{ static_cast<DWORD>(state->m_requestBody.size()) };   // 본문 크기
            return ::WinHttpSendRequest(request.Get(),
                state->m_headers.empty() ? nullptr : state->m_headers.c_str(), static_cast<DWORD>(state->m_headers.size()),
                state->m_requestBody.empty() ? nullptr : state->m_requestBody.data(), bodyLength, bodyLength, contextValue);   // 요청 보내기
        });
        RunStep(*state, stopToken, [&request] { return ::WinHttpReceiveResponse(request.Get(), nullptr); });   // 응답 헤더까지 기다림

        DWORD statusCode{};
        DWORD statusSize{ static_cast<DWORD>(sizeof(statusCode)) };
        if (!::WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX))
        {
            ThrowNetworkError();
        }

        ReadBody(request.Get(), *state);   // 응답 본문
        return HTTPResponse{ static_cast<int>(statusCode), std::move(state->m_responseBody), ReadRawHeaders(request.Get()), ReadServerTime(request.Get()) };
    }

    // ===== 공개 인터페이스 (구현은 Impl에 위임) =====
    WinHTTPClient::WinHTTPClient(std::wstring_view host, int timeoutMs, const HTTPClientOptions& options)
        : m_impl{ std::make_unique<Impl>(host, timeoutMs, options) }
    {}

    WinHTTPClient::~WinHTTPClient() = default;

    HTTPResponse WinHTTPClient::Send(std::wstring_view verb, std::wstring_view path, std::wstring_view headers, std::string body)
    {
        return m_impl->Send(verb, path, headers, std::move(body));
    }

    void WinHTTPClient::CancelRequests() noexcept
    {
        m_impl->CancelRequests();   // 진행 중 · 이후 요청 취소
    }

    bool WinHTTPClient::IsSuccessStatus(int statusCode) noexcept
    {
        return statusCode >= HTTP_STATUS_SUCCESS_MIN && statusCode <= HTTP_STATUS_SUCCESS_MAX;
    }
}