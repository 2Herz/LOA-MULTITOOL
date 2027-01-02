module;   // 전역 모듈 조각 (Windows 소켓 헤더)

#define NOMINMAX               // min · max 매크로 끔
#define WIN32_LEAN_AND_MEAN    // 안 쓰는 Windows 기능 제외
#include <winsock2.h>          // 검사용 서버 소켓
#include <ws2tcpip.h>          // 주소 형식

#pragma comment(lib, "ws2_32.lib")   // 소켓 라이브러리

module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 통신 (취소 · 압축 · 시간 초과, 이 컴퓨터 안의 검사용 서버만)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.APPExceptions;   // 요청 취소 예외
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Services.WinHTTPClient;  // 검사 대상

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr std::wstring_view LOOPBACK_HOST{ L"127.0.0.1" };   // 이 컴퓨터만
        constexpr std::size_t REQUEST_BUFFER{ 4096 };                // 요청을 읽는 버퍼
        constexpr DWORD RECEIVE_LIMIT_MS{ 1000 };                    // 요청을 기다리는 최대 시간
        constexpr int SERVER_TIMEOUT_MS{ 15000 };                    // 취소 검사용 긴 시간 제한
        constexpr int NORMAL_TIMEOUT_MS{ 5000 };                     // 정상 응답 시간 제한
        constexpr std::chrono::milliseconds CONNECT_LIMIT{ 3000 };   // 연결을 기다리는 최대 시간
        constexpr std::chrono::milliseconds POLL_STEP{ 10 };         // 확인 간격
        constexpr std::chrono::milliseconds SETTLE_TIME{ 100 };      // 응답 대기에 들어갈 시간

        // 127.0.0.1의 빈 포트에서만 듣는 검사용 서버 (응답이 빈 글자면 연결만 받고 아무것도 안 보냄)
        class LocalServer final   // 검사용 서버
        {
        public:   // 공개
            explicit LocalServer(std::string response) : m_response{ std::move(response) }   // 보낼 응답
            {
                WSADATA data{};                                                  // 소켓 정보
                m_isStarted = ::WSAStartup(MAKEWORD(2, 2), &data) == 0;          // 소켓 시작
                m_listen = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);          // 듣는 소켓
                sockaddr_in address{};                                           // 주소
                address.sin_family = AF_INET;                                    // IPv4
                address.sin_addr.s_addr = ::htonl(INADDR_LOOPBACK);              // 이 컴퓨터만
                int size{ sizeof(address) };                                     // 주소 크기
                if (::bind(m_listen, reinterpret_cast<sockaddr*>(&address), size) == 0 && ::listen(m_listen, SOMAXCONN) == 0   // 주소 · 대기 · 포트
                    && ::getsockname(m_listen, reinterpret_cast<sockaddr*>(&address), &size) == 0) m_port = ::ntohs(address.sin_port);   // 받은 포트
                m_thread = std::jthread{ [this] { Accept(); } };                 // 받기 시작
            }
            ~LocalServer()   // 정리
            {
                ::closesocket(m_listen);                                  // accept를 깨움
                m_thread.join();                                          // 받기 끝
                for (const SOCKET client : m_clients) ::closesocket(client);   // 연결 닫기
                if (m_isStarted) ::WSACleanup();                          // 소켓 끝
            }
            LocalServer(const LocalServer&) = delete;              // 복사 금지
            LocalServer& operator=(const LocalServer&) = delete;   // 대입 금지

            [[nodiscard]] Services::HTTPClientOptions MakeOptions(bool useDecompression = false) const noexcept   // 이 서버에 붙는 설정
            {
                return Services::HTTPClientOptions{ .m_port = m_port, .m_isSecure = false, .m_useDecompression = useDecompression };   // 평문 HTTP
            }
            [[nodiscard]] int GetAccepted() const noexcept { return m_accepted; }            // 받은 연결 수
            [[nodiscard]] const std::string& GetLastRequest() const noexcept { return m_lastRequest; }   // 응답을 받은 뒤에 읽을 것

        private:   // 내부
            void Accept()   // 연결 받기
            {
                for (SOCKET client{}; (client = ::accept(m_listen, nullptr, nullptr)) != INVALID_SOCKET;)   // 닫힐 때까지
                {
                    m_clients.push_back(client);   // 나중에 닫음
                    if (!m_response.empty())       // 응답하는 서버
                    {
                        ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&RECEIVE_LIMIT_MS), sizeof(RECEIVE_LIMIT_MS));   // 빈 연결에 안 묶이게
                        std::array<char, REQUEST_BUFFER> buffer{};   // 요청
                        const int length{ ::recv(client, buffer.data(), static_cast<int>(buffer.size()), 0) };   // 읽기
                        m_lastRequest.assign(buffer.data(), static_cast<std::size_t>(std::max(length, 0)));      // 기록
                        ::send(client, m_response.data(), static_cast<int>(m_response.size()), 0);              // 응답
                    }
                    ++m_accepted;   // 받은 수
                }
            }

            std::string m_response;          // 보낼 응답
            std::string m_lastRequest;       // 마지막 요청
            std::vector<SOCKET> m_clients;   // 받은 연결
            SOCKET m_listen{};               // 듣는 소켓
            std::atomic<int> m_accepted{};   // 받은 연결 수
            std::uint16_t m_port{};          // 포트
            bool m_isStarted{};              // 소켓 시작 여부
            std::jthread m_thread;           // 받는 스레드
        };

        // 여러 스레드가 응답을 기다리는 중에 취소 → 모두 취소 예외 · 빠르게 끝남 · 이후 요청은 연결도 안 함
        void CheckCancelWhile(Reporter& reporter, std::string_view name, std::string response, int threadCount)   // 취소 검사 본체
        {
            constexpr std::chrono::milliseconds CANCEL_LIMIT{ 500 };   // 취소 허용 시간
            constexpr int MIN_CONNECTIONS{ 2 };                        // 취소 전에 확인할 연결 수
            LocalServer server{ std::move(response) };                 // 서버
            Services::WinHTTPClient client{ LOOPBACK_HOST, SERVER_TIMEOUT_MS, server.MakeOptions() };   // 클라이언트
            std::atomic<int> canceled{};      // 취소 예외 수
            std::atomic<int> unexpected{};    // 다른 결과 수
            std::vector<std::jthread> workers;   // 요청 스레드
            for (int index{}; index < threadCount; ++index) workers.emplace_back([&] {   // 스레드마다 요청
                try { static_cast<void>(client.Send(L"GET", L"/", {}, {})); ++unexpected; }   // 끝나면 안 됨
                catch (const RequestCanceledException&) { ++canceled; }                       // 취소
                catch (const std::exception&) { ++unexpected; } });                           // 다른 오류
            const auto waitStart{ std::chrono::steady_clock::now() };   // 연결 대기 시작
            while (server.GetAccepted() < std::min(threadCount, MIN_CONNECTIONS) && std::chrono::steady_clock::now() - waitStart < CONNECT_LIMIT) std::this_thread::sleep_for(POLL_STEP);   // 연결될 때까지
            std::this_thread::sleep_for(SETTLE_TIME);                   // 응답 대기에 들어가게
            const auto start{ std::chrono::steady_clock::now() };       // 취소 시각
            client.CancelRequests();                                    // 취소
            client.CancelRequests();                                    // 두 번 불러도 됨
            workers.clear();                                            // 모두 끝날 때까지
            const auto took{ std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start) };   // 걸린 시간
            reporter.Check(canceled == threadCount && unexpected == 0 && took < CANCEL_LIMIT, std::format("통신 · {} 취소가 500ms 안", name),   // 취소 결과
                std::format("{}ms · {}/{}", took.count(), canceled.load(), threadCount));   // 결과

            std::this_thread::sleep_for(SETTLE_TIME);   // 밀려 있던 연결까지 다 받은 뒤에 셈
            const int before{ server.GetAccepted() };   // 지금까지 연결 수
            bool isBlocked{};                           // 막힘
            try { static_cast<void>(client.Send(L"GET", L"/", {}, {})); }   // 취소 뒤 요청
            catch (const RequestCanceledException&) { isBlocked = true; }   // 막힘
            std::this_thread::sleep_for(SETTLE_TIME);                       // 연결이 왔다면 잡히게
            reporter.Check(isBlocked && server.GetAccepted() == before, std::format("통신 · {} 취소 뒤 새 요청은 연결 없이 취소 예외", name),   // 막힘 결과
                std::format("연결 {} → {}", before, server.GetAccepted()));   // 결과
        }

        // 압축 켬 · 끔: 켜면 풀린 본문, 끄면 압축 바이트 그대로
        void CheckCompression(Reporter& reporter)   // 압축 검사 본체
        {
            constexpr std::array<std::uint8_t, 93> COMPRESSED{   // gzip: {"Items":[ + "1," 20000번 + "1]}
            31, 139, 8, 0, 0, 0, 0, 0, 2, 255, 237, 194, 161, 21, 0, 16, 20, 0, 192, 93,   // 압축 바이트
            126, 86, 84, 27, 152, 193, 19, 69, 137, 230, 217, 93, 51, 197, 189, 187, 19, 117, 143, 185,   // 압축 바이트
            162, 180, 156, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,   // 압축 바이트
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,   // 압축 바이트
            0, 128, 175, 223, 7, 250, 213, 55, 146, 77, 156, 0, 0,   // 압축 바이트
            };
            constexpr int ITEM_COUNT{ 20000 };   // 반복 수
            constexpr int STATUS_OK{ 200 };      // 성공 상태
            const std::string raw{ reinterpret_cast<const char*>(COMPRESSED.data()), COMPRESSED.size() };   // 압축 바이트
            std::string plain{ "{\"Items\":[" };                          // 풀린 본문
            for (int index{}; index < ITEM_COUNT; ++index) plain += "1,";   // 반복
            plain += "1]}";                                                 // 끝
            for (const bool isOn : { true, false })   // 켬 · 끔
            {
                LocalServer server{ std::format("HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nX-Test: 7\r\nContent-Length: {}\r\n\r\n", raw.size()) + raw };   // 압축 응답
                Services::WinHTTPClient client{ LOOPBACK_HOST, NORMAL_TIMEOUT_MS, server.MakeOptions(isOn) };   // 클라이언트
                const Services::HTTPResponse response{ client.Send(L"GET", L"/", {}, {}) };   // 요청
                reporter.Check(response.m_body == (isOn ? plain : raw) && response.m_statusCode == STATUS_OK && Services::FindHeader(response, L"x-test") == L"7"   // 본문 · 상태 · 헤더
                    && server.GetLastRequest().contains("Accept-Encoding") == isOn,   // 압축 요청 헤더
                    isOn ? "통신 · 압축 켬 = 풀린 본문 (Accept-Encoding 보냄 · 상태 · 헤더)" : "통신 · 압축 끔 = 받은 바이트 그대로 (Accept-Encoding 안 보냄)",   // 검사 이름
                    std::format("{} → {}바이트", raw.size(), response.m_body.size()));   // 결과
            }
        }
    }

    // 통신: 취소 · 압축 · 정상 응답 · 시간 초과 (127.0.0.1만)
    void CheckHTTPClient(Reporter& reporter)   // 통신 검사 본체
    {
        constexpr int REQUEST_THREADS{ 8 };      // 동시 요청
        constexpr int BODY_THREADS{ 2 };         // 본문 중간 요청
        constexpr int SHORT_TIMEOUT_MS{ 300 };   // 시간 초과 검사
        constexpr int STATUS_OK{ 200 };          // 성공 상태
        try   // 예외는 실패로
        {
            CheckCancelWhile(reporter, "응답 없는 요청 8개", {}, REQUEST_THREADS);   // 헤더 대기 중
            CheckCancelWhile(reporter, "본문 중간에서 멈춘 요청 2개", "HTTP/1.1 200 OK\r\nContent-Length: 100000\r\n\r\npartial", BODY_THREADS);   // 본문 대기 중
            CheckCompression(reporter);   // 압축
            {
                LocalServer server{ "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok" };   // 정상 서버
                Services::WinHTTPClient client{ LOOPBACK_HOST, NORMAL_TIMEOUT_MS, server.MakeOptions() };   // 클라이언트
                const Services::HTTPResponse response{ client.Send(L"POST", L"/", {}, "body") };   // 요청
                reporter.Check(response.m_statusCode == STATUS_OK && response.m_body == "ok", "통신 · 정상 응답 (POST 본문)", response.m_body);   // 결과
            }
            LocalServer silent{ {} };   // 응답 없는 서버
            Services::WinHTTPClient client{ LOOPBACK_HOST, SHORT_TIMEOUT_MS, silent.MakeOptions() };   // 짧은 제한
            std::string text;           // 예외 문구
            try { static_cast<void>(client.Send(L"GET", L"/", {}, {})); }   // 요청
            catch (const Services::HTTPNetworkError& error) { text = error.what(); }   // 시간 초과
            reporter.Check(text == "API 응답 시간이 초과되었습니다.", "통신 · 시간 초과 문구", text);   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "통신 검사", error.what()); }   // 예외
    }
}
