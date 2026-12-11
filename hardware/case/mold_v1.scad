// v1 개선 몰드 전체. USB-C 쪽 끝을 베드에 놓고 세워서 출력한다.
include <mold.scad>

part = "mold";
check_inset = 0.5; // 간섭 확인 때 v1 윤곽을 줄이는 값. 레일에 끼는 부분은 간섭으로 치지 않는다

if (part == "mold") mold_full(mold_rail_gap);

// 결과가 비어 있어야 정상이다
if (part == "check_inside")
    intersection() {
        mold_full(mold_rail_gap);
        mold_v1_in_place(mold_rail_gap, check_inset);
    }

// 결과가 비어 있어야 정상이다. 셀이 몰드나 기판 아래 납땜에 닿지 않는지 본다
if (part == "check_battery_mold")
    intersection() {
        mold_full(mold_rail_gap);
        mold_battery_in_place(mold_rail_gap, check_inset);
    }

if (part == "check_battery_board")
    intersection() {
        mold_battery_in_place(mold_rail_gap);
        mold_under_battery_in_place(mold_rail_gap);
    }

if (part == "preview") {
    color("white") mold_full(mold_rail_gap);
    color("orange", 0.6) mold_v1_in_place(mold_rail_gap);
    color("blue", 0.6) mold_battery_in_place(mold_rail_gap);
    color("red", 0.6) mold_under_battery_in_place(mold_rail_gap);
}

