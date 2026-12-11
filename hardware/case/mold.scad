// v1 개선 몰드 단면. 지금 몰드처럼 위가 열린 U자에 45도 받침을 합친다.
// 단면을 세워서 출력하므로 레일이 레이어 면 안에서 휜다.
// 좌표: 몸체 좌표는 x가 폭, y가 바닥에서 위. 최종 좌표는 x = 0이 키보드 뒷면, y = 0이 책상이다.
include <params.scad>

function mold_body_width(gap) = gap + mold_wall_t * 2;

// 만능기판 두께 중심 높이
mold_rail_y = mold_board_under + mold_board_t / 2;

// 몸체 안쪽 공간의 오른쪽 절반 (x, y). 입구가 넓은 레일로 튜브 곡면을 피한다.
function mold_cavity_half(gap, ledge = mold_ledge_depth) =
    let (
        wall_x = gap / 2,
        tip_x = wall_x - mold_slot_depth,
        ledge_x = wall_x - ledge,
        low = mold_rail_y - mold_slot_mouth / 2,
        high = mold_rail_y + mold_slot_mouth / 2
    ) [
        [0, mold_wall_t],
        [wall_x, mold_wall_t],
        [wall_x, low - mold_lip_tip - ledge],
        [ledge_x, low - mold_lip_tip],
        [ledge_x, low],
        [wall_x, mold_rail_y - mold_slot_root / 2],
        [wall_x, mold_rail_y + mold_slot_root / 2],
        [tip_x, high],
        [tip_x, high + mold_upper_lip_tip],
        [wall_x, high + mold_upper_lip_tip + mold_slot_depth],
        [wall_x, mold_height + 1],
        [0, mold_height + 1]
    ];

module mold_cavity(gap, ledge = mold_ledge_depth) {
    half = mold_cavity_half(gap, ledge);
    polygon(concat(half, [for (i = [len(half) - 1 : -1 : 0]) [-half[i][0], half[i][1]]]));
}

module mold_body_outer(gap) {
    width = mold_body_width(gap);
    translate([-width / 2, 0]) square([width, mold_height]);
}

// 몸체 좌표를 최종 좌표로 옮기는 값
function mold_offset(gap) =
    let (
        width = mold_body_width(gap),
        c = cos(mold_angle),
        s = sin(mold_angle)
    ) [mold_key_gap + c * width / 2 + s * mold_height, s * width / 2];

module mold_place(gap) {
    translate(mold_offset(gap)) rotate(mold_angle) children();
}

// 키보드 뒷면, 책상, 몸체 바닥을 잇는 받침의 바깥 모양
module mold_support(gap) {
    width = mold_body_width(gap);
    c = cos(mold_angle);
    s = sin(mold_angle);
    low_x = mold_offset(gap)[0] - c * width / 2;
    foot_y = (mold_foot_x - low_x) * s / c;
    polygon([
        [0, 0],
        [mold_foot_x, 0],
        [mold_foot_x, foot_y],
        // 몸체 모서리와 정확히 겹치면 STL에 찢어진 면이 생겨 몸체 안쪽으로 조금 넣는다
        [mold_key_gap + eps, c * mold_height - eps],
        [0, mold_key_face_h]
    ]);
}

// 최종 단면. marks는 시험편 구분용 홈 개수다.
module mold_section(gap, marks = 0, ledge = mold_ledge_depth) {
    difference() {
        union() {
            mold_support(gap);
            mold_place(gap) mold_body_outer(gap);
        }
        // 받침 속을 비운다. 몸체 벽을 함께 써서 벽이 두꺼워지지 않게 한다
        difference() {
            offset(delta = -mold_wall_t) mold_support(gap);
            mold_place(gap) mold_body_outer(gap);
        }
        mold_place(gap) mold_cavity(gap, ledge);
        for (i = [0 : 1 : marks - 1])
            translate([mold_foot_x - 0.8, 3 + i * 3]) square([1, 1.5]);
    }
}

// 전체 몰드 길이 방향 치수. z = 0이 USB-C 쪽 끝이고, 이 끝을 베드에 놓고 출력한다.
mold_inner_length = v1_tube_l + mold_length_clearance;
mold_total_length = mold_end_t + mold_inner_length + mold_stop_t;

// USB-C 쪽 끝판의 단면. 플러그를 꽂는 힘을 받는 멈춤이다.
// 바깥쪽 레일과 떨어뜨려 벽을 벌릴 때 끝판이 잡지 않게 한다.
module mold_end_face(gap) {
    plate_right = gap / 2 - max(mold_slot_depth, mold_ledge_depth) - mold_end_slit;
    mold_section(gap);
    // 받침 속을 채워 베드에 닿는 면을 넓힌다
    difference() {
        mold_support(gap);
        mold_place(gap) mold_body_outer(gap);
    }
    mold_place(gap)
        translate([-gap / 2 - eps, mold_wall_t - eps])
            square([gap / 2 + eps + plate_right, mold_height - mold_wall_t + eps]);
}

// USB-A 쪽 레일 홈을 막는 멈춤 (몸체 좌표). 플러그를 뽑는 힘을 받는다.
// 아래쪽을 45도로 만들어 서포트 없이 출력한다.
module mold_rail_stops(gap) {
    wall_x = gap / 2;
    tip_x = wall_x - mold_slot_depth;
    low = mold_rail_y - mold_slot_mouth / 2;
    high = mold_rail_y + mold_slot_mouth / 2;
    stop_z = mold_total_length - mold_stop_t;
    for (side = [-1, 1])
        // 레일 입구 모서리와 정확히 겹치면 STL에 찢어진 면이 생겨 위아래로 조금 넘긴다
        translate([0, high + eps, 0])
            rotate([90, 0, 0])
                linear_extrude(high - low + eps * 2)
                    scale([side, 1])
                        polygon([
                            [wall_x + eps, stop_z - mold_slot_depth],
                            [wall_x + eps, mold_total_length],
                            [tip_x, mold_total_length],
                            [tip_x, stop_z]
                        ]);
}

// 전체 몰드. USB-C 쪽은 끝판, USB-A 쪽은 레일 멈춤으로 기판을 앞뒤로 잡는다.
module mold_full(gap) {
    linear_extrude(mold_total_length) mold_section(gap);
    linear_extrude(mold_end_t) mold_end_face(gap);
    mold_place(gap) mold_rail_stops(gap);
}

// 튜브 씌운 v1을 제자리에 놓은 모양. offset_mm만큼 줄여 간섭 확인에 쓴다.
module mold_v1_in_place(gap, offset_mm = 0) {
    mold_place(gap)
        translate([0, -offset_mm, mold_end_t + mold_length_clearance / 2 + offset_mm])
            linear_extrude(v1_tube_l - offset_mm * 2)
                offset(delta = -offset_mm) mold_v1_outline();
}

// 끝판 쪽 바닥에 붙인 홀더와 셀 (몸체 좌표). 테이프까지 포함한 높이다.
module mold_battery_in_place(gap, offset_mm = 0) {
    mold_place(gap)
        translate([-v1_holder_w / 2 + offset_mm, mold_wall_t + offset_mm, mold_end_t + offset_mm])
            cube([v1_holder_w - offset_mm * 2, v1_cell_stack_h - offset_mm * 2, v1_holder_l - offset_mm * 2]);
}

// 배터리 쪽 기판 아래로 나오는 전선, 납땜, 튜브 (몸체 좌표)
module mold_under_battery_in_place(gap, offset_mm = 0) {
    mold_place(gap)
        translate([-v1_under_battery_w / 2 + offset_mm, mold_board_under - v1_under_battery_h + offset_mm, mold_end_t + offset_mm])
            cube([v1_under_battery_w - offset_mm * 2, v1_under_battery_h - offset_mm * 2, v1_holder_l - offset_mm * 2]);
}

// 튜브 씌운 v1의 단면 (몸체 좌표). 간섭 확인용이며 윤곽은 측정값과 사진으로 잡은 근사다.
module mold_v1_outline() {
    board_top = mold_board_under + mold_board_t;
    translate([-v1_tube_w / 2, mold_board_under - v1_tube_t])
        square([v1_tube_w, mold_board_t + v1_tube_t * 2]);
    // 만능기판 위 기판
    translate([-v1_stack_w / 2, board_top]) square([v1_stack_w, v1_stack_h]);
    // USB-A
    translate([-v1_usb_a_w / 2, board_top + v1_usb_a_bottom])
        square([v1_usb_a_w, v1_usb_a_top - v1_usb_a_bottom]);
    // DC-DC
    translate([-v1_dcdc_w / 2, mold_board_under - v1_under_h]) square([v1_dcdc_w, v1_under_h]);
}
