export module LostArkMultiTool.Vision.CharacterDetector;  // 현재 접속 캐릭터 인식기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

// 게임 화면에서 지금 접속한 캐릭터 알아내기 (원정대 캐릭터 이름 목록과만 비교)
// 1) 로딩 화면: 아래쪽이 까맣고 진행 막대만 있음 (픽셀로 판단, OCR 없음) → 캐릭터가 바뀌었을 수 있으니 다시 확인하라는 신호
// 2) 머리 위 이름표: 내 이름만 연한 노란색 → 색으로 잘라 기억한 모양과 비교 (OCR 없음, 가장 빠름)
// 3) 처음 보는 이름표: 이름표만 3배로 OCR → 원정대 이름과 맞으면 그 모양을 기억
// 4) 캐릭터 정보 창(P): "Lv." 줄 바로 위가 이름 (화면 전체 OCR, 이름표가 안 보일 때)
//    이름표로 찾았어도 화면 전체를 읽는 차례에는 정보 창을 먼저 믿음 (이름표를 잘못 읽어도 정보 창을 열면 바로잡힘)
// 5) 캐릭터 선택 화면: 아래쪽 "게임시작" · "서버 선택" 같은 버튼 글자 → 아직 접속 전이라 캐릭터를 정하지 않음 (화면 전체 OCR, 정보 창 · 이름표보다 먼저)
// - 이름 비교는 한글 자모(초성 · 중성 · 종성) 단위 → "숡"을 "숙"으로 읽는 OCR 실수는 한 글자 차이로 봄
// - 직접 고른 캐릭터(별칭): OCR이 늘 다르게 읽는 이름은 "읽은 글자 → 캐릭터" 짝으로 기억해 정확히 같으면 바로 알아봄
// 구현 파일: Character_Detector.cpp(이름 비교 · 로딩/선택 화면 · Detect), _Parse.cpp(화면 전체 글자 해석), _Info_Window.cpp(2부 정보 창), _Precheck.cpp(화면 전체 OCR 앞 사전 확인)
// 커서 위치와 상관없이 감시 스레드가 몇 초마다 화면 전체를 한 번 OCR해서 부름
export namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 내보내기 시작
{
    // 화면에서 찾은 신호 종류
    enum class CharacterSignal
    {
        SIGNAL_NONE,       // 아무것도 못 찾음 (전투 중 · 이름표가 가려짐 등 → 지금 캐릭터 유지)
        SIGNAL_NAME,       // 원정대 캐릭터 이름을 찾음
        SIGNAL_LOADING,    // 로딩 화면 (캐릭터가 바뀌었을 수 있음)
        SIGNAL_LOBBY       // 캐릭터 선택 화면 (아직 접속 전 → 캐릭터를 정하지 않음)
    };

    // 신호를 찾은 곳
    enum class CharacterSource
    {
        SOURCE_NONE,           // 없음
        SOURCE_INFO_WINDOW,    // 캐릭터 정보 창
        SOURCE_NAMEPLATE       // 머리 위 이름표
    };

    // 한 번 읽은 결과
    struct CharacterReading
    {
        CharacterSignal m_signal{ CharacterSignal::SIGNAL_NONE };   // 신호
        CharacterSource m_source{ CharacterSource::SOURCE_NONE };   // 찾은 곳
        std::wstring m_name;                                        // 찾은 캐릭터 이름 (원정대 목록의 이름 그대로)
        std::optional<double> m_itemLevel;                          // 캐릭터 정보 창의 장착 아이템 레벨 (창이 없거나 못 읽으면 nullopt)
        std::wstring m_unknownName;                                 // 이름 자리에서 읽었지만 원정대와 안 맞은 글자 (직접 고를 때 별칭으로 기억)
        bool m_hasUnknownPlate{};                                   // 내 이름표는 보이지만 누군지 모름 (모양은 기억 대기 → 직접 고르면 기억)
        std::optional<PixelRect> m_plateBounds;                     // 찾은 내 이름표 위치 (설정 탭 미리 보기용)
        bool m_isFullScanned{};                                     // 이번에 화면 전체 OCR을 돌렸는지 (선택 화면인지 확인했는지, Detect만 채움)
        bool m_isExact{};                                           // 읽은 글자가 이름과 똑같았는지 (이름표만 채움, 비슷하게 맞춘 이름은 덜 믿음)
    };

    // 별칭 하나 (OCR이 읽은 글자 → 원정대 캐릭터 이름)
    struct CharacterAlias
    {
        std::wstring m_readText;   // OCR이 읽은 글자 (띄어쓰기 없이)
        std::wstring m_name;       // 원정대 캐릭터 이름
    };

    // 현재 캐릭터 인식기
    class CharacterDetector
    {
    public:
        static constexpr std::string_view SCREEN_NAME{ "character" };                  // 감시 결과 화면 이름: 캐릭터 확정
        static constexpr std::string_view LOADING_SCREEN_NAME{ "character_loading" };  // 감시 결과 화면 이름: 로딩 화면
        static constexpr std::string_view UNKNOWN_SCREEN_NAME{ "character_unknown" };  // 감시 결과 화면 이름: 정보 창 이름을 못 맞춤
        static constexpr std::string_view SOURCE_VALUE_KEY{ "source" };                // 결과 값: 찾은 곳 (CharacterSource 번호)
        static constexpr std::string_view ITEM_LEVEL_VALUE_KEY{ "item_level" };        // 결과 값: 아이템 레벨 × ITEM_LEVEL_SCALE
        static constexpr int ITEM_LEVEL_SCALE{ 100 };                                  // 아이템 레벨 소수 둘째 자리까지 정수로

        // 원정대 이름 · 별칭 · 이름표 모양 기억 (기억이 없으면 모양 비교 · 학습을 하지 않음)
        // itemLevels: 저장된 아이템 레벨 (이름과 같은 순서, 정보 창에서 비슷한 이름을 가릴 때만 씀, 비면 안 씀)
        CharacterDetector(std::vector<std::wstring> names, std::vector<CharacterAlias> aliases = {}, std::shared_ptr<NameplateMemory> memory = nullptr, std::vector<double> itemLevels = {});   // 생성자

        [[nodiscard]] bool HasNames() const noexcept;                  // 비교할 이름이 있는지

        // 프레임 한 장 읽기 (감시 스레드에서만), isFullScanAllowed가 false면 화면 전체 OCR(정보 창 찾기)을 건너뜀 (무거워서 가끔만)
        // isFullScanAllowed면 이름표로 이름을 찾아도 화면 전체를 봄 → 선택 화면이면 SIGNAL_LOBBY, 정보 창이 열려 있으면 정보 창 이름이 먼저
        // isVerifyRequired: 시작 · 로딩 직후 (지금은 화면 전체를 보면 늘 확인하므로 결과가 같음, 부르는 쪽 형식 유지용)
        [[nodiscard]] CharacterReading Detect(const FrameImage& frame, const TextRecognizer& text, bool isFullScanAllowed = true, bool isVerifyRequired = false) const;

        // OCR 결과 해석 (위치는 프레임 기준, frame이 있으면 이름표 글자색도 봄, 자체 검사용으로도 공개)
        [[nodiscard]] CharacterReading Parse(const TextResult& text, int frameWidth, int frameHeight, const FrameImage* frame = nullptr) const;

        // 단어 하나가 원정대 이름 중 하나인지 (별칭 · 자모 거리, 애매하면 nullopt) → (이름, 자모 거리)
        [[nodiscard]] std::optional<std::pair<std::wstring, std::size_t>> MatchName(std::wstring_view word) const;

        [[nodiscard]] static std::size_t FindJamoDistance(std::wstring_view name, std::wstring_view text);   // text 안 어딘가와 name의 자모 편집 거리
        [[nodiscard]] static std::optional<double> ParseItemLevel(std::wstring_view text);                  // "1775.00" · "1,775.00" · "I775.0O" → 1775.0
        [[nodiscard]] static bool IsOwnNameColor(const FrameImage& frame, const PixelRect& bounds) noexcept; // 글자가 연한 노란색(내 이름표)인지
        [[nodiscard]] static bool IsLoadingScreen(const FrameImage& frame) noexcept;                        // 로딩 화면인지 (아래쪽 검은 띠 + 진행 막대)
        [[nodiscard]] static bool IsLobbyScreen(const TextResult& text, int frameHeight);                   // 캐릭터 선택 화면인지 (아래쪽 버튼 글자 두 개 이상)
        // 화면 전체 OCR을 할 만한지 가볍게 보기 (감시기가 평소 상태에서만 씀, 못 잡는 경우는 감시기의 느린 안전망이 맡음)
        [[nodiscard]] static bool HasInfoPanel(const FrameImage& frame);                                    // 2부 정보 창이 열린 것 같은지 ("전투력" 제목 띠 색 · 모양, OCR 없음, 창 위치 상관없음)
        [[nodiscard]] static bool IsLobbyShown(const FrameImage& frame, const TextRecognizer& text);        // 선택 화면 같은지 가운데 아래 "게임시작" 버튼 자리만 OCR로 봄 (못 읽으면 true)

    private:
        // 1부 정보 창 ("Lv." 줄 바로 위 이름)을 찾아 reading에 채움, 원정대 이름이면 true (안 맞으면 읽은 글자만 별칭 후보로)
        [[nodiscard]] bool ReadInfoWindow(const TextResult& text, int frameHeight, CharacterReading& reading) const;   // 1부 정보 창
        // 화면 가운데 근처의 이름표 글자에서 원정대 이름을 찾아 reading에 채움 (못 찾으면 그대로)
        void ReadPlateWords(const TextResult& text, int frameWidth, int frameHeight, const FrameImage* frame, CharacterReading& reading) const;   // 이름표 글자
        // 내 이름표만 잘라 확대해 읽기, 원정대 이름이 아니면 nullopt + reading에 별칭 후보 · 모르는 이름표 표시 (모양은 기억 대기)
        [[nodiscard]] std::optional<CharacterReading> ReadPlate(const FrameImage& frame, const TextRecognizer& text, const NameplateBlob& blob, CharacterReading& reading) const;   // 이름표 OCR
        // 화면 전체 OCR로 선택 화면 · 정보 창 · 이름표 순서로 정하기, 못 정하면 nullopt + reading에 별칭 후보 (plateReading: 이름표로 먼저 찾은 이름)
        [[nodiscard]] std::optional<CharacterReading> ReadWholeScreen(const FrameImage& frame, const TextRecognizer& text, const std::optional<NameplateBlob>& blob,
            const std::optional<CharacterReading>& plateReading, CharacterReading& reading) const;   // 화면 전체
        // 2부 정보 창 읽기 (제목 위치 기준), 원정대 이름이 아니면 nullopt + unknownName에 읽은 글자
        [[nodiscard]] std::optional<CharacterReading> ReadPart2Window(const FrameImage& frame, const TextRecognizer& text, const PixelRect& title, std::wstring& unknownName) const;   // 2부 정보 창
        // 읽은 글자들과 비슷한 이름 중 저장된 레벨이 화면 레벨과 맞는 단 하나의 캐릭터 번호 (없거나 둘 이상이면 nullopt)
        [[nodiscard]] std::optional<std::size_t> FindByLevel(std::span<const std::wstring> reads, double itemLevel) const;   // 레벨로 가리기

        std::vector<std::wstring> m_names;          // 원정대 이름 (원래 글자)
        std::vector<std::wstring> m_compactNames;   // 띄어쓰기를 뺀 비교용 이름 (같은 순서)
        std::vector<double> m_itemLevels;           // 저장된 아이템 레벨 (이름과 같은 순서, 비어 있을 수 있음)
        std::vector<CharacterAlias> m_aliases;      // 별칭 (읽은 글자는 띄어쓰기 없이)
        std::shared_ptr<NameplateMemory> m_memory;  // 이름표 모양 기억 (화면 스레드와 함께 씀, 잠금은 기억이 함)
    };
}

// 구현 파일들이 함께 쓰는 상수 · 도우미 (내보내지 않음 → 이 모듈 안에서만 보임)
namespace LostArkMultiTool::Vision::CharacterDetail
{
    inline constexpr std::size_t MIN_NAME_LENGTH{ 2 };                    // 이름 글자 수 하한 (별칭 후보)
    inline constexpr std::size_t MAX_NAME_LENGTH{ 12 };                   // 이름 글자 수 상한 (별칭 후보)
    inline constexpr std::size_t SHORT_NAME_MAX_DISTANCE{ 1 };            // 짧은 이름 허용 자모 거리
    inline constexpr int BRIGHTNESS_CHANNELS{ 3 };                        // 밝기 평균에 쓰는 채널 수
    inline constexpr double HALF{ 0.5 };                                  // 절반

    [[nodiscard]] inline double CenterX(const PixelRect& rect) noexcept { return rect.m_x + rect.m_width * HALF; }   // 사각형 가운데 X
    [[nodiscard]] inline double CenterY(const PixelRect& rect) noexcept { return rect.m_y + rect.m_height * HALF; }   // 사각형 가운데 Y

    // 글자 → 비교 토큰 (한글은 초성 · 중성 · 종성 세 개, 영문은 소문자, 나머지는 그대로)
    [[nodiscard]] std::vector<int> Tokenize(std::wstring_view text);   // 자모 토큰
    // 이름표에서 읽은 글자가 맞춘 이름 하나에만 가까운지 (다른 원정대 이름도 비슷하게 가까우면 false → 이름표만으로 정하지 않음)
    [[nodiscard]] bool IsClearName(std::span<const std::wstring> names, std::wstring_view matched, std::wstring_view read);   // 확실한 이름인지
    // 2부 정보 창의 "장착 아이템 레벨" 제목 위치 (옆 글자가 한 줄로 합쳐져도 제목 단어들만 골라냄, 없으면 nullopt)
    [[nodiscard]] std::optional<PixelRect> FindPart2Title(const TextResult& text);   // 제목 찾기
    // 창고 창이 열려 있는지 (창고 창 제목 줄이 보이는지)
    [[nodiscard]] bool IsStorageOpen(const TextResult& text);   // 창고 창 확인
}
