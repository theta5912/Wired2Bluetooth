// v2 본체 (안 2). 외부 버튼판 없이 TTGO 내장 버튼만 쓴다(사용자, 2026-11-21).
// 아래층: 쐐기 쪽부터 배터리 홀더 | 칸막이 | 세운 전원 차단 조각. 그 위 바닥판에 기판 칸 벽을 세운다.
// 위층: 기판 칸. 기판을 위에서 내려놓는다(사용자 의견, 2026-11-22). 양쪽 받침 턱에 얹히고, 두 USB는 끝벽의 위가 열린 홈에 들어간다.
// USB-C 쪽은 TTGO 높이 위만 끝면을 안으로 들여(단차) USB-C를 바깥면에 맞추고, 그 끝벽(상인방)이 TTGO 끝을 받친다
// (누름 턱은 기판을 넣을 수 없어 뺐다, 2026-11-23). USB-A 쪽은 만능기판 모서리 구멍에 M2 나사로 바닥판 기둥에 조인다.
// 쐐기는 본체 한 덩어리로, 홀더 쪽 옆면(u = 0)에 붙는다. 쐐기의 키보드 쪽 면에 세로 도브테일 홈이 있어
// 키보드 뒷면에 붙인 레일 판에 위에서 내려 끼운다. 바닥 덮개는 USB-C 쪽 고리 + USB-A 쪽 M2 나사로 막는다.
// 좌표와 값은 params.scad의 v2b_, v2_ttgo 항목을 본다.
include <v2_case_dimensions.scad>

part = "assembly"; // 출력용: "body", "cover"(바닥 덮개), "rail"(키보드 쪽 레일 판). 시험 조각: "test_usbc", "test_usba"(+ "_cover"), "test_slide".
                   // 확인용: "assembly"(부품을 넣은 모습), "section"(cut_x 단면), "placed"(키보드 뒤), "check_*"(간섭)
cut_x = 40;        // section에서 자르는 길이 위치
rail_shrink = v2b_rail_shrink; // "rail"의 레일 단면 줄임. 다른 값으로 시험할 때는 -D로 바꿔 낸다
$fn = 32;

// ---- 도우미 ----

module box(p, s) { translate(p) cube(s); }

// 확인용 색칠. part가 "section"이면 x = cut_x에서 자른 단면(2D)을 u 오른쪽, v 위로 그린다
module paint(col) {
    if (part == "section")
        color(col) rotate([0, 0, -90]) projection(cut = true) rotate([0, -90, 0]) translate([-cut_x, 0, 0]) children();
    else
        color(col) children();
}

module pbox(col, p, s) { paint(col) translate(p) cube(s); }

// ---- 본체 ----

module v2b_shell() {
    difference() {
        box([0, 0, v2b_v0], [v2b_len, v2b_width, v2b_height - v2b_v0]);
        // 아래층 칸: 홀더, 전원 조각 (아래가 열려 바닥 덮개로 막는다)
        box([v2_wall_t, v2b_holder_u[0], v2b_v0 - eps], [v2_inner[0], v2b_holder_u[1] - v2b_holder_u[0], v2b_layer_v - v2b_v0 + eps]);
        box([v2_wall_t, v2b_pwr_u[0], v2b_v0 - eps], [v2_inner[0], v2b_pwr_u[1] - v2b_pwr_u[0], v2b_layer_v - v2b_v0 + eps]);
        // 기판 칸: 기판 위는 넓게, 기판 아래는 받침 턱 사이로
        box([v2b_lintel_x[1], v2b_bay_u[0], v2b_board_v], [v2b_len - v2_wall_t - v2b_lintel_x[1], v2b_bay_u[1] - v2b_bay_u[0], v2b_height]);
        box([v2b_board_x, v2b_under_u[0], v2b_floor_top], [v2b_len - v2_wall_t - v2b_board_x, v2b_under_u[1] - v2b_under_u[0], v2b_board_v - v2b_floor_top + eps]);
        // USB-C 쪽 끝: 바닥판 없이 아래층과 이어 선이 지나간다. 그 위는 만능기판 끝 커넥터의 플러그 칸(지붕 아래)
        box([v2_wall_t, v2_wall_t, v2b_v0 - eps], [v2b_board_x - v2_wall_t, v2b_width - v2_wall_t * 2, v2b_floor_top - v2b_v0 + eps]);
        box([v2_wall_t, v2b_bay_u[0], v2b_v0 - eps], [v2b_board_x - v2_wall_t, v2b_bay_u[1] - v2b_bay_u[0], v2b_plug_top - v2b_v0 + eps]);
        // 상인방 안쪽 ~ 만능기판 끝: TTGO가 나온 자리, 아래까지 열림
        box([v2b_lintel_x[1], v2b_bay_u[0], v2b_v0 - eps], [v2b_board_x - v2b_lintel_x[1] + eps, v2b_bay_u[1] - v2b_bay_u[0], v2b_height]);
        // USB-C 홈 (상인방, 위가 열림). 아래 모서리를 USB-C 모양에 맞게 둥글게 한다
        usbc_hole();
        // USB-A 홈 (끝벽, 위가 열림)
        box([v2b_len - v2_wall_t - eps, v2b_board_u + v2_usb_a_side[0] - v2b_usb_a_side_clear, v2b_board_top + v2_usb_a_bottom - v2b_usb_a_clear],
            [v2_wall_t + eps * 2, v2_usb_a_w + v2b_usb_a_side_clear * 2, v2b_height]);
        // KCD11 구멍 (USB-C 쪽 끝면, 세로)
        box([-eps, v2b_kcd_u[0], v2b_kcd_v[0]], [v2_wall_t + eps * 2, kcd_hole[1], kcd_hole[0]]);
        // RST 앞: 쐐기 쪽 벽을 윗면부터 RST 아래까지 판다
        box([v2b_rst_x - v2b_rst_notch[0] / 2, -eps, v2b_rst_v[0] - v2b_rst_notch[1]],
            [v2b_rst_notch[0], v2b_bay_u[0] + eps * 2, v2b_height]);
        // 전원 조각 → XH 선 통로: 바깥 벽 속을 세로로 지나 기판 옆으로 기판 칸에 나온다
        box([v2b_xh_x - v2b_wire_chan_l / 2, v2b_chan_u[0] - eps, v2b_layer_v - eps],
            [v2b_wire_chan_l, v2b_chan_u[1] - v2b_chan_u[0] + eps, v2b_board_v + v2b_wire_chan_top - v2b_layer_v]);
        // 덮개 고리 홈: USB-C 쪽 끝벽 안쪽 면
        box([v2_wall_t - v2b_cover_hook[3], v2b_hook_u[0] - 0.2, v2b_hook_slot_v[0]],
            [v2b_cover_hook[3] + eps, v2b_hook_u[1] - v2b_hook_u[0] + 0.4, v2b_hook_slot_v[1] - v2b_hook_slot_v[0]]);
        // 덮개 나사 구멍 (기둥 안, 아랫면부터)
        translate([v2b_cover_boss[0], v2b_cover_boss[1], v2b_v0 - eps]) cylinder(d = v2b_screw_pilot_d, h = v2b_boss_h);
    }
}

// USB-C 홈: 폭은 USB-C + 여유, 아래 모서리 반지름은 USB-C 두께의 절반 + 여유, 위는 열려 있다
module usbc_hole() {
    w = v2_usb_c_w + v2b_usbc_clear * 2;
    r = v2_usb_c[1] / 2 + v2b_usbc_clear;
    u0 = v2b_usbc_u - w / 2;
    v0 = v2b_ttgo_front - v2b_usbc_clear;
    l = v2b_lintel_x[1] - v2b_lintel_x[0] + eps * 2;
    translate([v2b_lintel_x[0] - eps, 0, 0]) {
        hull() for (u = [u0 + r, u0 + w - r]) translate([0, u, v0 + r]) rotate([0, 90, 0]) cylinder(r = r, h = l);
        translate([0, u0, v0 + r]) cube([l, w, v2b_height]);
    }
}


// 기판 나사 기둥: 바닥판 위에서 기판 아랫면까지
module v2b_board_posts() {
    difference() {
        for (p = v2b_posts) translate([p[0], p[1], v2b_floor_top - eps]) cylinder(d = v2b_boss_d, h = v2b_board_v - v2b_floor_top + eps);
        for (p = v2b_posts) translate([p[0], p[1], v2b_layer_v]) cylinder(d = v2b_screw_pilot_d, h = v2b_board_v - v2b_layer_v + eps);
    }
}

// 덮개 나사 기둥: 바깥 벽에 반쯤 묻힌 원기둥. 벽 밖으로 나온 부분은 잘라 낸다
module v2b_cover_boss() {
    b = v2b_cover_boss;
    difference() {
        intersection() {
            translate([b[0], b[1], v2b_v0]) cylinder(d = v2b_boss_d, h = v2b_boss_h);
            box([0, 0, v2b_v0], [v2b_len, v2b_width, v2b_boss_h]);
        }
        translate([b[0], b[1], v2b_v0 - eps]) cylinder(d = v2b_screw_pilot_d, h = v2b_boss_h + eps * 2);
    }
}

// 쐐기: 빗변은 본체 옆면, 나머지 두 면이 키보드 뒷면과 책상에 닿는다. 속은 비운다
module v2b_wedge() {
    t = v2_wall_t * sqrt(2);          // 책상 쪽 면: 45° 면의 벽이 v2_wall_t가 되도록 꼭짓점을 옮긴다
    k = v2b_wedge_kb_wall * sqrt(2);  // 키보드 쪽 면: 홈을 팔 만큼 두껍게
    au = (v2b_v0 - v2b_height + t + k) / 2;
    rotate([90, 0, 90]) difference() {
        linear_extrude(v2b_len) polygon([[0, v2b_v0], [0, v2b_height], v2b_wedge_apex]);
        translate([0, 0, v2_wall_t]) linear_extrude(v2b_len - v2_wall_t * 2)
            polygon([[-eps, v2b_v0 + t], [-eps, v2b_height - k], [au, v2b_height + au - k]]);
    }
}

// 쐐기 키보드 쪽 면의 도브테일 홈: 아래 끝(꼭짓점 쪽)은 열려 레일이 들어오고, 위 끝은 막혀 있다
module v2b_slide_groove() {
    multmatrix(v2b_kb_frame) translate([v2b_slide_x, -1, 0]) rotate([-90, 0, 0]) linear_extrude(v2b_slide_len + 1)
        polygon([[-v2b_slide_half_top, -1], [v2b_slide_half_top, -1], [v2b_slide_half_top, 0],
                 [v2b_slide_half_floor, slide_wall_h], [-v2b_slide_half_floor, slide_wall_h], [-v2b_slide_half_top, 0]]);
}

// 걸쇠 돌기 단면 (레일 판 좌표). 아래쪽이 걸림면, 위쪽이 미는 면
module v2b_latch_nub_2d(ang) {
    a = v2b_latch_out; n = v2b_latch_nub; y0 = v2b_latch_nub_y(ang);
    y1 = y0 + n / tan(ang);
    y2 = y1 + v2b_latch_flat;
    // 빔 안으로 1 연장한 점도 같은 면 위에 둔다(기울기 유지). 빔 끝 위로 나가는 부분은 자른다
    intersection() {
        polygon([[a - 1, y0 - 1 / tan(ang)], [a + n, y1], [a + n, y2], [a - 1, y2 + (n + 1) / tan(v2b_latch_in_angle)]]);
        translate([a - 1, 0]) square([n + 2, v2b_latch_end]);
    }
}
// 본체 걸쇠 홈 단면 (레일 판 좌표): 빔이 지나가는 홈에서 바깥 벽의 턱을 남긴다. 턱은 위쪽이 걸림면이다
module v2b_latch_chan_2d(ang) {
    w = v2b_latch_wall; b = v2b_latch_bump; y0 = v2b_latch_bump_y(ang);
    y1 = y0 - b / tan(ang);
    difference() {
        translate([v2b_latch_x - v2b_latch_slit, -1]) square([w - v2b_latch_x + v2b_latch_slit, v2b_latch_end + v2b_latch_chan_top_gap + 1]);
        polygon([[w + 1, y0 + 1 / tan(ang)], [w - b, y1], [w - b, y1 - v2b_latch_flat],
                 [w + 1, y1 - v2b_latch_flat - (b + 1) / tan(v2b_latch_in_angle)]]);
    }
}
// 쐐기 면의 걸쇠 홈. 레일 판 x는 본체 x와 방향이 반대다(v2b_placed_rail). side -1이면 레일 반대쪽
module v2b_latch_channel(ang, side) {
    multmatrix(v2b_kb_frame) translate([v2b_slide_x, 0, -v2b_latch_chan_depth]) mirror([1, 0, 0])
        linear_extrude(v2b_latch_chan_depth + 1) scale([side, 1]) v2b_latch_chan_2d(ang);
}

// 키보드 쪽 레일 판: 판 + 도브테일 레일. 붙이는 면을 베드에 대고 출력한다. y = 0이 책상에 닿는 아래 끝
// shrink: 레일 단면을 면마다 줄이는 값. 0보다 크면 아래 끝에 0.1 단위 개수만큼 표시 홈을 판다
// latch: [걸림면 각도, 방향]. 방향 1이 기본 걸쇠 쪽, -1이 반대쪽
module v2b_rail_plate(shrink = rail_shrink, latch = [v2b_latch_out_angle, 1]) {
    side = latch[1];
    l = v2b_rail_len;
    c = v2b_slide_chamfer;
    // 레일 옆면을 판 안쪽으로 1 연장해 두고 줄여야 뿌리가 판에서 떨어지지 않는다
    root_ext = slide_rail_root - (slide_rail_tip - slide_rail_root) / slide_rail_h;
    marks = round(shrink / 0.1);
    m = v2b_rail_mark;
    difference() {
        union() {
            // 판은 걸쇠 쪽만 빔 바깥 면까지 넓다
            scale([side, 1, 1]) translate([-slide_half, 0, 0]) cube([slide_half + v2b_latch_out, l, slide_plate_t]);
            // 걸쇠 빔과 끝 돌기
            scale([side, 1, 1]) {
                translate([v2b_latch_x, 0, 0]) cube([v2b_latch_w, v2b_latch_end, v2b_latch_top]);
                linear_extrude(v2b_latch_top) v2b_latch_nub_2d(latch[0]);
            }
            translate([0, l, 0]) rotate([90, 0, 0]) linear_extrude(l)
                offset(delta = -shrink)
                    polygon([[-root_ext, slide_plate_t - 1], [root_ext, slide_plate_t - 1],
                             [slide_rail_tip, slide_plate_t + slide_rail_h], [-slide_rail_tip, slide_plate_t + slide_rail_h]]);
        }
        // 위 끝(홈에 먼저 들어가는 쪽) 레일 모서리를 깎는다
        for (sx = [-1, 1]) translate([0, 0, slide_plate_t]) linear_extrude(slide_rail_h + 1) scale([sx, 1])
            polygon([[slide_rail_tip + 1, l - c], [slide_rail_tip + 1, l + 1], [slide_rail_tip - c - 1, l + 1]]);
        scale([side, 1, 1]) {
            // 걸쇠 빔을 판에서 떼는 틈: 빔 안쪽(뿌리 위부터)과 빔 끝 위
            translate([v2b_latch_x - v2b_latch_slit, v2b_latch_root, -1])
                cube([v2b_latch_slit, v2b_latch_end + v2b_latch_end_gap - v2b_latch_root, slide_plate_t + 2]);
            translate([v2b_latch_x - v2b_latch_slit, v2b_latch_end, -1])
                cube([v2b_latch_out - v2b_latch_x + v2b_latch_slit + 1, v2b_latch_end_gap, slide_plate_t + 2]);
            // 여유 표시 홈: 판 아래 끝, 걸쇠 반대쪽 판 위
            if (marks > 0) for (i = [0 : marks - 1])
                translate([-slide_half + m[2] * (i + 1) - m[0], -eps, -eps]) cube([m[0], m[1] + eps, slide_plate_t + eps * 2]);
        }
    }
}

// latches: 걸쇠 홈 목록 [[걸림면 각도, 방향], ...]. 각도·방향을 바꿔 비교 시험 조각을 만들 때 쓴다
module v2b_body(latches = [[v2b_latch_out_angle, 1]]) {
    difference() {
        union() {
            v2b_shell();
            v2b_board_posts();
            v2b_cover_boss();
            v2b_wedge();
        }
        v2b_slide_groove();
        for (lt = latches) v2b_latch_channel(lt[0], lt[1]);
        // USB-C 쪽 단차: TTGO 높이 위는 상인방 바깥면까지 들어간다 (쐐기도 함께)
        translate([-eps, -50, v2b_step_v]) cube([v2b_lintel_x[0] + eps, v2b_width + 100, v2b_height]);
    }
}

// 바닥 덮개: 본체 아랫면(쐐기 제외)을 덮는 판. 바깥면을 베드에 대고 출력한다(머리 자리가 베드 쪽).
// USB-C 쪽 고리를 끝벽 안쪽 홈에 걸고, USB-A 쪽을 나사로 조인다
module v2b_cover() {
    b = v2b_cover_boss;
    h = v2b_cover_hook;
    difference() {
        cube([v2b_len, v2b_width, v2_cover_t]);
        translate([b[0], b[1], -eps]) cylinder(d = v2b_screw_clear_d, h = v2_cover_t + eps * 2);
        translate([b[0], b[1], -eps]) cylinder(d = v2b_screw_head[0], h = v2b_screw_head[1] + eps);
    }
    // 고리 판과 걸림 턱 (턱 아래는 45°)
    box([v2b_hook_x, v2b_hook_u[0], v2_cover_t - eps], [h[1], h[0], h[2] + eps]);
    nub_top = v2b_hook_slot_v[1] - 0.15;
    translate([0, v2b_hook_u[1], 0]) rotate([90, 0, 0]) linear_extrude(h[0])
        polygon([[v2b_hook_x + eps, nub_top - h[3] - 0.1], [v2b_hook_x - h[3] + 0.15, nub_top - 0.1],
                 [v2b_hook_x - h[3] + 0.15, nub_top], [v2b_hook_x + eps, nub_top]]);
}

// ---- 부품 (확인용) ----

module v2b_parts(board_shift=0,reset_shift_x=0) {
    vb = v2b_board_top;
    // 홀더와 셀
    pbox("SteelBlue", [v2b_holder_x, v2b_holder_u[0] + c, v2b_v0],
        [v1_holder_l, v2b_holder_w, v2_holder_pin_h + v2_holder_cell_h]);
    translate([0,board_shift,0]) {
        // 만능기판과 그 위 부품 윤곽(TTGO 뒷면까지)
        pbox("ForestGreen", [v2b_board_x, v2b_board_u, v2b_board_v], v2_board);
        pbox("Gainsboro", [v2b_board_x, v2b_board_u + 3.5, vb], [v2_board[0] - v2_usb_a_l - 2, v2_board[1] - 7, v2b_ttgo_back - vb]);
        // TTGO 기판, 화면, 버튼
        pbox("Black", [v2b_ttgo_x0, v2b_ttgo_u0, v2b_ttgo_back], [v2_ttgo[1], v2_ttgo[0], v2_ttgo[2]]);
        lcd0 = ttgo_xu(v2_ttgo_lcd[0], v2_ttgo_lcd[2]);
        lcd1 = ttgo_xu(v2_ttgo_lcd[1], v2_ttgo_lcd[3]);
        pbox("DarkSlateBlue", [lcd0[0], lcd0[1], v2b_ttgo_front], [lcd1[0] - lcd0[0], lcd1[1] - lcd0[1], v2_ttgo_lcd[4]]);
        for (bt = v2_ttgo_buttons) {
            cc = ttgo_xu(bt[0], bt[1]);
            pbox("White", [cc[0] - v2_ttgo_button[1] / 2, cc[1] - v2_ttgo_button[0] / 2, v2b_ttgo_front], [v2_ttgo_button[1], v2_ttgo_button[0], v2_ttgo_button[2]]);
        }
        // USB-A, USB-C
        pbox("Silver", [v2b_len - v2_wall_t - v2_usb_a_l + v2b_usb_a_overhang, v2b_board_u + v2_usb_a_side[0], vb + v2_usb_a_bottom],
            [v2_usb_a_l, v2_usb_a_w, v2_usb_a_top - v2_usb_a_bottom]);
        // USB-C: 양 끝이 둥근 리셉터클, 끝은 상인방 바깥면(시험으로 맞춘 자리)
        paint("Silver") translate([v2b_lintel_x[0], 0, 0]) hull()
            for (u = [v2b_usbc_u - v2_usb_c_w / 2 + v2_usb_c[1] / 2, v2b_usbc_u + v2_usb_c_w / 2 - v2_usb_c[1] / 2])
                translate([0, u, v2b_ttgo_front + v2_usb_c[1] / 2]) rotate([0, 90, 0]) cylinder(d = v2_usb_c[1], h = v2b_ttgo_x0 - v2b_lintel_x[0] + 7);
        // RST
        pbox("Red", [v2b_rst_x + reset_shift_x - v2b_rst_len / 2, v2b_rst_u, v2b_rst_v[0]], [v2b_rst_len, 1, v2b_rst[3]]);
    }
    // KCD11 (세로, 구멍 안쪽으로)
    pbox("MediumPurple", [v2_wall_t, v2b_kcd_u[0], v2b_kcd_v[0]], [v2_kcd_depth, kcd_hole[1], kcd_hole[0]]);
    // 전원 조각 (세움): 선 여유 포함 블록과 조각
    pbox("Khaki", [v2b_pwr_x, v2b_pwr_u[0], v2b_v0], [v2b_pwr_l, v2b_pwr_u[1] - v2b_pwr_u[0], v2_pwr_board[1] + v2_pwr_gap * 2]);
    pbox("DarkOrange", [v2b_pwr_x + v2_pwr_conn_l, v2b_pwr_u[0] + v2_pwr_gap, v2b_v0 + v2_pwr_gap],
        [v2_pwr_board[0], v2_pwr_board[2], v2_pwr_board[1]]);
}

// ---- 출력 ----

if (part == "body") v2b_body();
if (part == "cover") v2b_cover();
if (part == "rail") v2b_rail_plate();
// 시험 조각: x 범위만 남긴다. 본체는 본체처럼 세워서, 덮개는 바깥면을 베드에 대고 출력한다
module v2b_x_range(r) {
    intersection() {
        children();
        translate([r[0], -50, -1]) cube([r[1] - r[0], 150, 100]);
    }
}
if (part == "test_usbc") v2b_x_range(v2b_test_usbc) v2b_body();
if (part == "test_usbc_cover") v2b_x_range(v2b_test_usbc) v2b_cover();
if (part == "test_usba") v2b_x_range(v2b_test_usba) v2b_body();
if (part == "test_usba_cover") v2b_x_range(v2b_test_usba) v2b_cover();
// 슬라이드 시험 조각: 홈과 걸쇠 홈이 있는 길이 구간에서 쐐기와 쐐기 쪽 벽만 남긴다(벽 아랫면이 베드에 닿는다).
// 걸쇠 쪽은 턱이 붙은 벽을 4 남긴다
if (part == "test_slide")
    intersection() {
        v2b_body();
        translate([v2b_slide_x - v2b_latch_wall - 4, -50, -1]) cube([v2b_latch_wall + v2b_slide_half_floor + 6, 50 + v2b_bay_u[0], 100]);
    }

// 간섭 확인: 결과가 비어 있어야 한다
if (part == "check_cover") intersection() { v2b_body(); v2b_cover(); }
if (part == "check_parts") intersection() { v2b_body(); v2b_parts(); }
if (part == "assembly" || part == "section") {
    paint("WhiteSmoke") v2b_body();
    paint("LightSkyBlue") v2b_cover();
    v2b_parts();
}
// 키보드 뒤에 놓은 모습: 키보드 뒷면(y = 0)에 레일 판을 붙이고, 기기는 판 두께 + 홈과 레일의 틈만큼 뒤에 놓인다.
// 쐐기 꼭짓점이 키보드 뒷면 아래 모서리 높이(책상)에 온다
v2b_place_gap = slide_plate_t + slide_rail_h - slide_wall_h;
module v2b_placed() {
    translate([0, v2b_wedge_h * sin(45) + v2b_place_gap, 0]) rotate([45, 0, 0]) translate([0, 0, -v2b_v0]) children();
}
module v2b_placed_rail(latch = [v2b_latch_out_angle, 1]) {
    translate([v2b_slide_x, 0, 0]) rotate([0, 0, 180]) rotate([90, 0, 0]) v2b_rail_plate(rail_shrink, latch);
}
if (part == "check_slide") intersection() { v2b_placed() v2b_body(); v2b_placed_rail(); }
// 기기를 latch_lift만큼 들어 올린 모습. 기본값(걸림 틈 + 0.2)에서는 걸쇠 돌기와 턱이 겹쳐야 한다(비어 있으면 걸리지 않음).
// 끼우는 중간을 보려면 -D로 바꾼다
latch_lift = v2b_latch_gap + 0.2;
if (part == "check_latch") intersection() { translate([0, 0, latch_lift]) v2b_placed() v2b_body(); v2b_placed_rail(); }
if (part == "placed") {
    color("DimGray", 0.5) box([-10, -60, 0], [v2b_len + 20, 60, v2c_kb_back_h]);
    color("Orange") v2b_placed_rail();
    v2b_placed() {
        color("WhiteSmoke") v2b_body();
        color("LightSkyBlue") v2b_cover();
        v2b_parts();
    }
}

// ---- 확인 값 (음수면 겹친다) ----
echo(str("V2B 본체 ", v2b_len, " x ", v2b_width, " x ", v2b_height, " (바닥 덮개 포함), 쐐기 빗변 ", v2b_wedge_h));
echo(str("V2B 기판 칸 u ", v2b_bay_u[0], " ~ ", v2b_bay_u[1], " (기판 ", v2b_board_u, " ~ ", v2b_board_u + v2_board[1], "), 받침 턱 사이 ",
    v2b_under_u[0], " ~ ", v2b_under_u[1], ", 양쪽 벽 ", v2b_bay_u[0]));
echo(str("V2B 길이: 상인방 바깥면(USB-C 끝) ", v2b_lintel_x[0], ", 안쪽 면 ", v2b_lintel_x[1], " (두께 ", v2b_lintel_x[1] - v2b_lintel_x[0], ")", ", TTGO 끝 ", v2b_ttgo_x0,
    ", 만능기판 ", v2b_board_x, " ~ ", v2b_board_x + v2_board[0], ", USB-A 끝 ", v2b_board_x + v2_board[0] + v2b_usb_a_overhang, " (바깥면 ", v2b_len, ")"));
echo(str("V2B 단차 높이 ", v2b_step_v, " (TTGO 뒷면 ", v2b_ttgo_back, ", 앞면 ", v2b_ttgo_front, "), 플러그 칸 지붕 아래 ", v2b_plug_top,
    " (만능기판 윗면 위 ", v2b_plug_top - v2b_board_top, ")"));
echo(str("V2B 기판 나사 기둥 ", v2b_posts, ", 벽 면까지 ", [for (p = v2b_posts) min(p[1] - v2b_bay_u[0], v2b_bay_u[1] - p[1])],
    ", 머리(3.3)와 벽 ", [for (p = v2b_posts) min(p[1] - v2b_bay_u[0], v2b_bay_u[1] - p[1]) - 1.65]));
echo(str("V2B 바닥판 다리: 홀더 칸 ", v2b_holder_u[1] - v2b_holder_u[0], ", 전원 조각 칸 ", v2b_pwr_u[1] - v2b_pwr_u[0]));
echo(str("V2B 홀더 높이 여유 ", v2b_layer_v - v2b_v0 - v2_holder_pin_h - v2_holder_cell_h,
    ", 세운 전원 조각 높이 여유 ", v2b_layer_v - v2b_v0 - v2_pwr_board[1] - v2_pwr_gap * 2,
    ", 길이 여유 ", v2b_len - v2_wall_t - v2b_pwr_x - v2b_pwr_l));
echo(str("V2B KCD11 구멍 u ", v2b_kcd_u[0], " ~ ", v2b_kcd_u[1], " (전원 조각 칸 ", v2b_pwr_u[0], " ~ ", v2b_pwr_u[1], ")"));
echo(str("V2B RST x ", v2b_rst_x, ", 벽 면 ~ RST ", v2b_rst_u - v2b_bay_u[0], ", RST v ", v2b_rst_v[0], " ~ ", v2b_rst_v[1]));
echo(str("V2B 선 통로 x ", v2b_xh_x - v2b_wire_chan_l / 2, " ~ ", v2b_xh_x + v2b_wire_chan_l / 2,
    ", u ", v2b_chan_u[0], " ~ ", v2b_chan_u[1], " (폭 ", v2b_chan_u[1] - v2b_chan_u[0], ")"));
echo(str("V2B 홀더 x ", v2b_holder_x, " ~ ", v2b_holder_x + v1_holder_l, ", 덮개 고리 판 ~ 홀더 ", v2b_holder_x - (v2b_hook_x + v2b_cover_hook[1])));
echo(str("V2B 덮개 나사 [x, u] ", v2b_cover_boss, ", 머리 자리 ~ 덮개 가장자리 ", v2b_width - v2b_cover_boss[1] - v2b_screw_head[0] / 2,
    ", 나사 구멍 밖 벽 ", v2b_width - v2b_cover_boss[1] - v2b_screw_pilot_d / 2, ", 나사산 길이 ", 4.9 - (v2_cover_t - v2b_screw_head[1])));
echo(str("V2B USB-C 홈 u ", v2b_usbc_u - v2_usb_c_w / 2 - v2b_usbc_clear, " ~ ", v2b_usbc_u + v2_usb_c_w / 2 + v2b_usbc_clear,
    ", 아래 ", v2b_ttgo_front - v2b_usbc_clear, ", 모서리 반지름 ", v2_usb_c[1] / 2 + v2b_usbc_clear,
    ", USB-C 가운데 높이 ", v2b_ttgo_front + v2_usb_c[1] / 2, " ~ 단차 ", v2b_ttgo_front + v2_usb_c[1] / 2 - v2b_step_v, " (플러그 높이 절반 이만큼까지 걸리지 않음)"));
echo(str("V2B 슬라이드: 키보드 쪽 면 길이 ", v2b_kb_face_l, ", 홈 x ", v2b_slide_x - v2b_slide_half_floor, " ~ ", v2b_slide_x + v2b_slide_half_floor,
    ", 홈 길이 ", v2b_slide_len, " (위 막힘 ", v2b_slide_stop, "), 레일 판 ", slide_half * 2, " x ", v2b_rail_len, " x ", slide_plate_t + slide_rail_h,
    ", 홈 뒤 벽 ", v2b_wedge_kb_wall - slide_wall_h, ", 기기가 키보드에서 떨어지는 거리 ", slide_plate_t + slide_rail_h - slide_wall_h));
