// 전압 → 잔량 계산을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdio>

#include "../../src/core/battery_curve.h"

static const int MV[] = {4200, 4000, 3700, 3300};
static const int PCT[] = {100, 80, 20, 0};
static const size_t N = sizeof(MV) / sizeof(MV[0]);

int main()
{
  // 표 끝을 넘으면 끝 값
  assert(BatteryCurve::level(4300, MV, PCT, N) == 100);
  assert(BatteryCurve::level(3000, MV, PCT, N) == 0);

  // 표의 점은 그 값
  assert(BatteryCurve::level(4200, MV, PCT, N) == 100);
  assert(BatteryCurve::level(4000, MV, PCT, N) == 80);
  assert(BatteryCurve::level(3700, MV, PCT, N) == 20);
  assert(BatteryCurve::level(3300, MV, PCT, N) == 0);

  // 사이는 직선으로 잇는다
  assert(BatteryCurve::level(4100, MV, PCT, N) == 90);
  assert(BatteryCurve::level(3850, MV, PCT, N) == 50);
  assert(BatteryCurve::level(3500, MV, PCT, N) == 10);

  // 빈 표
  assert(BatteryCurve::level(3800, MV, PCT, 0) == 0);

  std::puts("battery_curve: 통과");
  return 0;
}
