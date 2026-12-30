export module LostArkMultiTool.Views.CalculatorCommon;

import std;
import LostArkMultiTool.Models.ItemData;

// 귀속재료 계산기 매니저의 구현 파일들(Calculator_Manager*.cpp)이 함께 쓰는 상수 · 수량 읽기
// 귀속재료 계산기 매니저 구현 파일만 import함 → 다른 모듈은 쓰지 않음
export namespace LostArkMultiTool::Views::CalculatorCommon
{
    inline constexpr std::size_t FIRST_MATERIAL_INDEX{ 1 };     // MAT_KEYS 0번은 구분 열
    inline constexpr double EMPTY_QUANTITY{ 0.0 };              // 비운 수량 (하위 칸 · 초기화)

    // 현재 수량 (상위 칸 + 하위 칸)
    [[nodiscard]] double GetQuantity(const Models::ItemData& item) noexcept;
}
