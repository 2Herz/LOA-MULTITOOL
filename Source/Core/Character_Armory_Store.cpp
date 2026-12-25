module LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;     // 백그라운드 조회
import LostArkMultiTool.Core.MarketAPI;          // 무기고 조회 API
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고

namespace LostArkMultiTool::Core  // 코어 네임스페이스 시작
{
    // ===================== 저장소 =====================

    CharacterArmoryStore::CharacterArmoryStore() = default;   // 빈 저장소

    CharacterArmoryStore::~CharacterArmoryStore() = default;  // 진행 중인 조회는 BackgroundTask 소멸자가 기다림

    std::shared_ptr<ArmoryRequest> CharacterArmoryStore::Request(MarketAPI& api, const std::string& name)   // 무기고 조회 시작 (같은 이름을 조회 중이면 그 조회에 합류)
    {
        std::erase_if(m_running, [](const std::shared_ptr<ArmoryRequest>& request) { return request->m_isCollected; });   // 끝난 조회 정리
        const auto found{ std::ranges::find_if(m_running, [&name](const std::shared_ptr<ArmoryRequest>& request) { return request->m_name == name; }) };   // 같은 이름을 조회 중인지
        if (found != m_running.end()) return *found;   // 합류 (API를 다시 부르지 않음)

        auto request{ std::make_shared<ArmoryRequest>() };   // 새 조회
        request->m_number = ++m_lastNumber;                  // 순번
        request->m_name = name;                              // 이름
        request->m_task.Start([marketAPI = &api, name] { return marketAPI->GetArmory(name); });   // 백그라운드로 무기고 조회 1회
        m_running.push_back(request);                        // 진행 중 목록에
        return request;   // 탭이 들고 기다릴 조회
    }

    bool CharacterArmoryStore::Collect(ArmoryRequest& request)   // 끝난 조회의 결과 꺼내기 (아직이면 false)
    {
        if (request.m_isCollected) return true;        // 다른 탭이 이미 꺼냄
        if (!request.m_task.IsReady()) return false;   // 아직 조회 중

        request.m_isCollected = true;   // 결과를 꺼냄
        try
        {
            request.m_armory = std::make_shared<const Models::CharacterArmory>(request.m_task.TakeResult());   // 백그라운드 예외는 여기서 다시 던져짐
        }
        catch (...)
        {
            request.m_error = std::current_exception();   // 실패 이유는 기다리던 탭이 TakeResult에서 받음 (마지막 결과는 그대로)
            return true;
        }
        if (request.m_number > m_latestNumber)   // 더 나중에 시작한 조회만 (늦게 끝난 옛 조회가 새 결과를 덮지 않게)
        {
            m_latest = request.m_armory;         // 마지막 결과
            m_latestNumber = request.m_number;   // 그 순번
        }
        return true;
    }

    const SharedArmory& CharacterArmoryStore::GetLatest() const noexcept   // 다른 탭과 나눠 쓰는 마지막 결과
    {
        return m_latest;   // 마지막으로 성공한 결과
    }

    std::uint64_t CharacterArmoryStore::GetLatestNumber() const noexcept   // 새 결과가 있는지 비교할 순번
    {
        return m_latestNumber;   // 그 조회의 순번
    }

    // ===================== 탭 하나의 조회 상태 =====================

    void ArmoryLookup::Start(std::shared_ptr<CharacterArmoryStore> store, MarketAPI& api, const std::string& name)   // 이 탭에서 직접 조회 시작
    {
        if (IsRunning() || store == nullptr) return;   // 이미 조회 중이면 겹치지 않게
        m_store = std::move(store);               // 결과를 꺼낼 저장소
        m_request = m_store->Request(api, name);  // 새 조회 또는 합류
        m_seenNumber = std::max({ m_seenNumber, m_request->m_number, m_store->GetLatestNumber() });   // 직접 조회가 우선 → 그전에 다른 탭이 받은 결과는 지나감
    }

    bool ArmoryLookup::IsRunning() const noexcept   // 이 탭이 조회 결과를 기다리는 중인지
    {
        return m_request != nullptr;   // 기다리는 조회가 있음
    }

    bool ArmoryLookup::IsReady() const   // 결과를 가져갈 수 있는지
    {
        return m_request != nullptr && m_store->Collect(*m_request);   // 끝났으면 결과까지 꺼내 둠
    }

    SharedArmory ArmoryLookup::TakeResult()   // 직접 조회한 결과 가져오기 (실패했으면 예외를 다시 던짐)
    {
        const std::shared_ptr<ArmoryRequest> request{ std::move(m_request) };   // 이 탭은 기다림 끝 (IsRunning = false)
        m_request.reset();                                                      // 옮긴 뒤 확실히 비움
        if (request == nullptr) return nullptr;                                 // 조회한 적 없음
        request->m_task.Wait();                                                 // IsReady를 확인하지 않고 불러도 안전하게
        static_cast<void>(m_store->Collect(*request));                          // 결과 꺼내기 (이미 꺼냈으면 그대로)
        if (request->m_error) std::rethrow_exception(request->m_error);         // 실패 이유를 화면 스레드로
        return request->m_armory;   // 성공한 무기고
    }

    void ArmoryLookup::Wait() const   // 조회가 끝날 때까지 기다림 (탭을 정리할 때)
    {
        if (m_request != nullptr) m_request->m_task.Wait();   // 진행 중인 조회 대기
    }

    SharedArmory ArmoryLookup::TakeShared(const CharacterArmoryStore& store)   // 다른 탭이 조회한 새 결과 가져오기 (없으면 nullptr)
    {
        if (IsRunning() || store.GetLatestNumber() <= m_seenNumber) return nullptr;   // 이 탭이 조회 중이거나 새 결과가 없음
        m_seenNumber = store.GetLatestNumber();   // 한 번만 적용
        return store.GetLatest();   // 공유된 마지막 결과
    }
}
