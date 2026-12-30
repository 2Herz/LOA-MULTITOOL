module LostArkMultiTool.Views.CalculatorCommon;

// 귀속재료 계산기 매니저 구현 파일들이 함께 쓰는 수량 읽기 정의 (Calculator_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Models.ItemData;

namespace LostArkMultiTool::Views::CalculatorCommon
{
    // 2부 재료는 상위 · 하위 구분이 없음 → 재료 하나의 수량 = 저장 구조(TopQty · BottomQty)의 합
    // 저장소가 불러올 때 하위를 상위로 합쳐 두지만, 혹시 남은 하위 값도 잃지 않도록 항상 더해서 읽음
    double GetQuantity(const Models::ItemData& item) noexcept
    {
        return item.GetTopQty() + item.GetBottomQty();   // 현재 수량
    }
}
