// 기존 v2와 상판형 A안이 공유하는 기판·포트·장착 기준 좌표 (mm).
include <params.scad>

// ---- 치수 ----
c = v2b_fit;
v2b_len = v2_inner[0] + v2_wall_t * 2;      // 바깥 길이
v2b_v0 = v2_cover_t;                         // 본체 아랫면 (바닥 덮개는 그 아래 따로)
// 아래층 폭(u): 벽 | 홀더 칸 | 칸막이 | 전원 조각 칸(조각을 세운다) | 벽
v2b_holder_u = [v2_wall_t, v2_wall_t + v2b_holder_w + c * 2];
v2b_div_u = [v2b_holder_u[1], v2b_holder_u[1] + v2b_divider_t];
v2b_pwr_u = [v2b_div_u[1], v2b_div_u[1] + v2_pwr_board[2] + v2_pwr_gap * 2];
v2b_width = v2b_pwr_u[1] + v2_wall_t;
// 위층: 기판을 폭 가운데에 둔다. 기판 위 칸 벽은 가장자리 밖으로 물리고, 기판 아래는 받침 턱만큼 좁다
v2b_board_u = (v2b_width - v2_board[1]) / 2;
v2b_bay_u = [v2b_board_u - v2b_edge_clear, v2b_board_u + v2_board[1] + v2b_edge_clear];
v2b_under_u = [v2b_bay_u[0] + v2b_ledge_w, v2b_bay_u[1] - v2b_ledge_w];
// 높이(v)
v2b_layer_v = v2_cover_t + v2_holder_pin_h + v2_holder_cell_h + v2_holder_gap;  // 아래층 윗면 = 바닥판 아랫면
v2b_floor_top = v2b_layer_v + v2_floor_t;
v2b_board_v = v2b_floor_top + v2_under_solder_h;                                 // 기판 아랫면 = 받침 턱 윗면
v2b_board_top = v2b_board_v + v2_board[2];
v2b_height = v2b_board_top + max(v2_stack_h, v2_usb_a_top);                      // 벽 높이 = 가장 높은 부품(USB-C 윗면)
// 길이(x): 기판은 USB-A 쪽 끝벽 안쪽과 USB-C 쪽 상인방 사이에 놓인다
v2b_board_x = v2b_len - v2_wall_t - v2_board[0];
// TTGO: USB-C 쪽 끝 x, 쐐기 쪽 가장자리 u, 앞면(화면 쪽) v. TTGO 좌표 [a, b] → 본체 [x, u]
v2b_ttgo_x0 = v2b_board_x - v2_ttgo_overhang;
v2b_ttgo_u0 = v2b_board_u + v2_ttgo_side;
v2b_ttgo_front = v2b_board_top + v2_usb_c[0];
v2b_ttgo_back = v2b_ttgo_front - v2_ttgo[2];
function ttgo_xu(a, b) = [v2b_ttgo_x0 + b, v2b_ttgo_u0 + a];
v2b_usbc_u = v2b_ttgo_u0 + v2_ttgo[0] / 2 + v2b_usbc_u_fix;   // USB-C 가운데 (STEP으로는 TTGO 가운데, 시험으로 보정)
v2b_btn_top = v2b_ttgo_front + v2_ttgo_button[2];
// USB-C 쪽 단차와 상인방: 바깥면은 USB-C 끝, 안쪽 면은 TTGO 끝 앞
v2b_lintel_x = [v2b_ttgo_x0 - v2_usb_c[2], v2b_ttgo_x0 - v2b_lintel_gap];   // [바깥면 = USB-C 끝, 안쪽 면]
v2b_step_v = v2b_ttgo_back - v2b_lintel_below;                                 // 이 높이 위가 안으로 들어간다
v2b_plug_top = v2b_step_v - v2b_roof_t;                                         // 플러그 칸 지붕 아랫면
// 기판 나사 기둥 [x, u]: 만능기판 모서리 구멍 가운데
v2b_hole_c = v2b_board_hole[1] + v2b_board_hole[0] / 2;
function v2b_post(k) = k == "a0" ? [v2b_len - v2_wall_t - v2b_hole_c, v2b_board_u + v2b_hole_c]
                                 : [v2b_len - v2_wall_t - v2b_hole_c, v2b_board_u + v2_board[1] - v2b_hole_c];
v2b_posts = [for (k = v2b_board_posts) v2b_post(k)];
// 전원 조각(세움): 선 여유를 양 끝에 둔 길이, KCD11 뒤에 놓는다
v2b_pwr_l = v2_pwr_board[0] + v2_pwr_conn_l * 2;
v2b_pwr_x = v2_wall_t + v2_kcd_depth + 2;
// KCD11: 전원 조각 칸에 세로로 세운다(칸 폭이 구멍 긴 변보다 좁다)
v2b_kcd_u = [(v2b_pwr_u[0] + v2b_pwr_u[1]) / 2 - kcd_hole[1] / 2, (v2b_pwr_u[0] + v2b_pwr_u[1]) / 2 + kcd_hole[1] / 2];
v2b_kcd_v = [v2b_v0 + 3, v2b_v0 + 3 + kcd_hole[0]];
// RST (TTGO 옆면, 쐐기 쪽 벽을 향함)
v2b_rst_x = v2b_board_x + v2b_rst[0] + v2b_rst_len / 2;   // RST 가운데
v2b_rst_u = v2b_board_u + v2b_rst[1];
v2b_rst_v = [v2b_board_top + v2b_rst[2] - v2b_rst[3], v2b_board_top + v2b_rst[2]];
// 전원 조각 → XH 선 통로 폭(u): 기판 칸 벽 면 ~ 전원 조각 칸 끝
v2b_chan_u = [v2b_bay_u[1], v2b_pwr_u[1]];
// 쐐기: 본체 옆면(아랫면 ~ 윗면)이 빗변이다. 꼭짓점(키보드 뒷면 아래 모서리)과 키보드 쪽 면 길이
v2b_wedge_h = v2b_height - v2b_v0;
v2b_wedge_apex = [-v2b_wedge_h / 2, v2b_v0 + v2b_wedge_h / 2];   // [u, v]
v2b_kb_face_l = v2b_wedge_h / sqrt(2);                          // 키보드 쪽 면 길이 (꼭짓점 ~ 본체 윗면 모서리)
// 키보드 쪽 면 좌표: X는 길이(x), Y는 면을 따라 꼭짓점에서 위로, Z는 면 바깥쪽. 이 좌표에서 홈과 레일을 만든다
v2b_kb_frame = [[1, 0, 0, 0],
                [0, 1 / sqrt(2), -1 / sqrt(2), v2b_wedge_apex[0]],
                [0, 1 / sqrt(2), 1 / sqrt(2), v2b_wedge_apex[1]],
                [0, 0, 0, 1]];
v2b_slide_len = v2b_kb_face_l - v2b_slide_stop;                  // 홈 길이 (아래 끝은 열림)
v2b_rail_len = v2b_slide_len - v2b_slide_rail_gap;
// 홈 단면 반폭: 면에서는 레일 뿌리 쪽, 바닥에서는 레일 끝 + 여유 (시험편 slide_wall과 같다)
v2b_slide_half_top = slide_rail_tip - slide_wall_h * (slide_rail_tip - slide_rail_root) / slide_rail_h + slide_clearance;
v2b_slide_half_floor = slide_rail_tip + slide_clearance;
// 걸쇠 (레일 판 좌표 [x, y]). 빔 바깥 면, 돌기 아래 끝, 본체 홈 바깥 벽, 턱 높이, 턱 위 끝
v2b_latch_out = v2b_latch_x + v2b_latch_w;
v2b_latch_wall = v2b_latch_out + v2b_latch_nub + v2b_latch_clear;
v2b_latch_bump = v2b_latch_clear + v2b_latch_overlap;
// 걸림면 각도 a에 따라 바뀌는 값: 돌기 길이, 돌기 아래 끝, 턱 위 끝
function v2b_latch_nub_len(a) = v2b_latch_nub / tan(a) + v2b_latch_flat + v2b_latch_nub / tan(v2b_latch_in_angle);
function v2b_latch_nub_y(a) = v2b_latch_end - v2b_latch_nub_margin - v2b_latch_nub_len(a);
// 턱 걸림면을 돌기 걸림면과 나란히 두고, 미끄럼 방향으로 v2b_latch_gap만큼 아래에 놓는다
function v2b_latch_bump_y(a) = v2b_latch_nub_y(a) + (v2b_latch_wall - v2b_latch_out) / tan(a) - v2b_latch_gap;
// 홀더: USB-A 쪽 끝벽에 붙여 USB-C 쪽에 덮개 고리 자리를 낸다
v2b_holder_x = v2b_len - v2_wall_t - v2b_holder_end_gap - v1_holder_l;
// 덮개 나사 기둥 [x, u] (USB-A 쪽). 덮개 가장자리에서 머리 자리 + 여유만큼 안에 둔다
v2b_cover_boss = [v2b_boss_x_a, v2b_width - v2b_cover_hole_margin - v2b_screw_head[0] / 2];
// 덮개 고리: 홀더 칸 가운데, USB-C 쪽 끝벽 안쪽
v2b_hook_u = [(v2b_holder_u[0] + v2b_holder_u[1]) / 2 - v2b_cover_hook[0] / 2, (v2b_holder_u[0] + v2b_holder_u[1]) / 2 + v2b_cover_hook[0] / 2];
v2b_hook_x = v2_wall_t + slide_clearance;                     // 고리 판 바깥면 (끝벽 안쪽 면에서 여유만큼)
v2b_hook_slot_v = [v2b_v0 + 0.85, v2b_v0 + 0.85 + v2b_cover_hook[4] + 0.3];
