// A안. 높이는 기존 v2와 같은 좌표계로 계산하고 STL만 출력 자세로 옮긴다.
include <v2_case_dimensions.scad>
use <v2_case.scad>

part = "assembly";
$fn = 40;
compact = !is_undef(compact_width) && compact_width == 43.5;
case_u0 = compact ? 0 : -6;
case_u1 = compact ? compact_width : v2b_width+6;
board_shift = compact ? v2_wall_t+v2b_edge_clear-v2b_board_u : 0;
function lid_xu(a,b) = ttgo_xu(a,b)+[0,board_shift];
wedge_offset = -case_u0-0.04;   // 벽에 0.04 겹쳐 쐐기와 하나의 솔리드로 합친다
tray_fit = 0.3;                   // 분리식 받침과 본체 사이 면당 여유
floor_drop = 1;                   // 기존 포트 높이를 유지하며 홀더 위에 여유 확보
split_z = v2b_layer_v;
lid_under = v2b_height + 1.8;     // XH 선 높이 편차 1 + 배선 여유 0.8
lid_t = 2.6;
lid_top = lid_under + lid_t;
key_h = 1.6;
key_w = 5;
key_u = [v2b_holder_u[0]+4, v2b_pwr_u[0]+3];
hole_x = compact ? [v2b_len-5.1] : [v2b_lintel_x[0]+5.1, v2b_len-5.1];
hole_u = compact ? [case_u1-5] : [-0.9, v2b_width+0.9];
head_depth = 0.45;                // 나사 머리 아래 2.15 mm를 남긴다
corner_r = 3;
rim_bevel = 0.5;
skirt_t = 1.8;
seam = 0.22;                     // 고정벽·받침과 상판의 접합 여유
side_seam = v2b_step_v;
usb_a_mid = v2b_board_top+(v2_usb_a_bottom+v2_usb_a_top)/2;
usb_c_mid = v2b_ttgo_front+v2_usb_c[1]/2;
a_face_x = v2b_len-v2_wall_t;
xh_end = v2b_xh_x+2;
xh_len = 16;
xh_w = 8;
xh_inner = board_shift+v2b_board_u+v2_board[1]+0.3; // 기판을 얹어도 통로 전폭이 남는다
pad_gap = 0.2;
pad_x = [v2b_ttgo_x0-0.25, v2b_ttgo_x0+0.85];
pad_w = 2;
pad_u = [board_shift+v2b_ttgo_u0+1, board_shift+v2b_ttgo_u0+v2_ttgo[0]-1-pad_w];
tray_u = v2_wall_t+tray_fit;

rst_start = v2b_rst_x-v2b_rst_notch[0]/2;
rst_floor = v2b_rst_v[0]-v2b_rst_notch[1];

module span(x0,x1,y0,y1,z0,z1) {
    translate([x0,y0,z0]) cube([x1-x0,y1-y0,z1-z0]);
}
module screw_bores(d,z0,z1) {
    for (x=hole_x, y=hole_u) translate([x,y,z0]) cylinder(d=d,h=z1-z0);
}
// 소형 상판은 USB-C 쪽 옆벽의 탄성 걸림턱과 반대 대각선의 M2로 고정한다.
clip_x = 12.1;
clip_w = 4.8;
clip_z = side_seam+1.35;
module clip_support(gap=0) {
    span(clip_x-clip_w/2-0.8-gap,clip_x+clip_w/2+0.8+gap,0.95-gap,3.9+gap,
         side_seam-2-gap,lid_under+gap);
}
module clip_pocket() {
    span(clip_x-clip_w/2-seam,clip_x+clip_w/2+seam,0.8,skirt_t+1.18,
         clip_z-1.1,clip_z+1.05);
    // 뚜껑을 끼우고 뺄 때 혀가 쐐기 쪽으로 휘는 공간.
    span(clip_x-clip_w/2-seam,clip_x+clip_w/2+seam,-1.0,skirt_t+seam,
         side_seam-seam,lid_under);
}
module clip_slots() {
    for (x=[clip_x-clip_w/2-0.65,clip_x+clip_w/2])
        span(x,x+0.65,-eps,skirt_t+eps,side_seam-eps,lid_under-0.5);
}
module clip_tooth() {
    // 세로로 닫고 열 때 양쪽 경사면을 따라 혀가 바깥으로 휜다.
    translate([clip_x-clip_w/2,0,clip_z]) rotate([90,0,90]) linear_extrude(clip_w)
        polygon([[skirt_t-eps,-1.0],[skirt_t+0.75,-0.1],
                 [skirt_t+0.75,0.25],[skirt_t-eps,0.85]]);
}
module compact_boss(gap=0) {
    translate([hole_x[0],hole_u[0],lid_under-v2b_boss_h-1-gap])
        cylinder(d=6.4+2*gap,h=v2b_boss_h+1+2*gap);
}
module end_keys(gap=0) {
    for (x=[0,v2b_len-v2_wall_t], y=key_u)
        span(x-gap,x+v2_wall_t+gap,y-gap,y+key_w+gap,split_z-eps,split_z+key_h+gap);
}
module rst_access(z) {
    span(rst_start,rst_start+v2b_rst_notch[0],-v2b_width,board_shift+v2b_bay_u[0]+1,z,lid_top+1);
}

// 얇은 외피가 두 끝벽과 긴 옆벽을 함께 감싼다. 같은 형상으로 짝 부품의 자리도 판다.
module skirt_blank(gap) {
    x0 = v2b_lintel_x[0];
    y0 = case_u0;
    y1 = case_u1;
    span(x0-gap,v2b_lintel_x[1]+gap,y0-eps,y1+eps,usb_c_mid-gap,lid_under+eps);
    span(a_face_x-gap,v2b_len+eps,y0-eps,y1+eps,usb_a_mid-gap,lid_under+eps);
    span(x0-gap,v2b_len+eps,y0-eps,y0+skirt_t+gap,side_seam-gap,lid_under+eps);
    span(x0-gap,v2b_len+eps,y1-skirt_t-gap,y1+eps,side_seam-gap,lid_under+eps);
}

module round_rect(x0,x1,y0,y1,r) {
    translate([x0+r,y0+r]) offset(r=r) square([x1-x0-2*r,y1-y0-2*r]);
}
module outline(x0,inset=0) {
    round_rect(x0+inset,v2b_len-inset,case_u0+inset,case_u1-inset,corner_r-inset);
}
module perimeter(x0,z0,z1) {
    translate([0,0,z0]) linear_extrude(z1-z0) outline(x0);
}
module stepped_perimeter() {
    perimeter(0,-floor_drop-eps,v2b_step_v);
    perimeter(v2b_lintel_x[0],v2b_step_v,lid_top+eps);
}
module xh_passage() {
    span(xh_end-xh_len,xh_end,xh_inner,xh_inner+xh_w,v2b_v0-floor_drop,lid_under+eps);
}

module lower_shell() {
    intersection() {
        stepped_perimeter();
        union() {
            span(0,v2b_len,case_u0,case_u1,-floor_drop,v2b_v0-floor_drop);
            span(0,v2b_len,case_u0,v2_wall_t,v2b_v0-floor_drop-eps,lid_under);
            span(0,v2b_len,v2b_width-v2_wall_t,case_u1,v2b_v0-floor_drop-eps,lid_under);
            if (compact) {
                clip_support();
                compact_boss();
            }
            for (x=[0,v2b_len-v2_wall_t])
                span(x,x+v2_wall_t,0,v2b_width,v2b_v0-floor_drop-eps,split_z);
            span(v2b_board_x,v2b_len-v2_wall_t,v2b_div_u[0],v2b_div_u[1],
                 v2b_v0-floor_drop-eps,split_z);
            end_keys();
        }
    }
}

module a_body() {
    difference() {
        union() {
            lower_shell();
            translate([0,-wedge_offset,0]) difference() {
                intersection() {
                    v2b_wedge();
                    linear_extrude(v2b_height+eps) round_rect(0,v2b_len,v2b_wedge_apex[0],corner_r*2,corner_r);
                }
                v2b_slide_groove();
                v2b_latch_channel(v2b_latch_out_angle,1);
            }
        }
        span(-eps,v2_wall_t+eps,v2b_kcd_u[0],v2b_kcd_u[1],v2b_kcd_v[0],v2b_kcd_v[1]);
        span(-eps,v2b_lintel_x[0],-v2b_width,case_u1+1,v2b_step_v,lid_top+1);
        // 레일 장착 시 책상에 닿는 45° 평면 아래로 바닥 모서리가 나오지 않게 한다.
        rotate([90,0,90]) translate([0,0,-eps]) linear_extrude(v2b_len+2*eps)
            polygon([[-v2b_width,-2*v2b_width],[v2b_width,-2*v2b_width],
                     [v2b_width,v2b_v0-wedge_offset-v2b_width],
                     [-v2b_width,v2b_v0-wedge_offset+v2b_width]]);
        rst_access(rst_floor);
        if (compact) clip_pocket();
        skirt_blank(seam);
        xh_passage();
        // 통로 위는 상판의 옆벽이 닫는다. 두 부품 사이에 얇은 막이 남지 않게 한다.
        span(xh_end-xh_len,xh_end,xh_inner,case_u1+eps,side_seam-seam,lid_under+eps);
        screw_bores(v2b_screw_pilot_d,lid_under-v2b_boss_h,lid_under+eps);
    }
}

module a_tray() {
    difference() {
        intersection() {
            translate([0,board_shift,0]) union() { v2b_shell(); v2b_board_posts(); }
            span(0,v2b_len,tray_u,v2b_width-tray_u,split_z,v2b_height);
        }
        span(-eps,v2b_lintel_x[0],0,v2b_width,v2b_step_v,v2b_height+eps);
        skirt_blank(seam);
        // 바깥으로 열린 U홈이라 받침을 옆에서 선에 끼울 수도 있다.
        span(xh_end-xh_len,xh_end,xh_inner,v2b_width,split_z-eps,lid_under+eps);
        end_keys(tray_fit);
        if (compact) {
            clip_support(tray_fit);
            compact_boss(tray_fit);
        }
        // 만능기판 M2가 기둥을 지나 받침판 두께 안까지 들어갈 수 있도록 잇는다.
        for (p=v2b_posts)
            translate([p[0],p[1]+board_shift,split_z-eps]) cylinder(d=v2b_screw_pilot_d,h=v2b_board_v-split_z+2*eps);
    }
}

// 끝면 구멍은 실제 포트와 동축이다. 아래쪽 포트 받침은 기판 받침에 남는다.
module port_windows() {
    ua = board_shift+v2b_board_u+v2_usb_a_side[0];
    span(a_face_x-eps,v2b_len+eps,ua-v2b_usb_a_side_clear,ua+v2_usb_a_w+v2b_usb_a_side_clear,
         v2b_board_top+v2_usb_a_bottom-v2b_usb_a_clear,v2b_board_top+v2_usb_a_top+v2b_usb_a_clear);
    r = v2_usb_c[1]/2+v2b_usbc_clear;
    offset_u = (v2_usb_c_w-v2_usb_c[1])/2;
    hull() for (u=[board_shift+v2b_usbc_u-offset_u,board_shift+v2b_usbc_u+offset_u])
        translate([v2b_lintel_x[0]-eps,u,usb_c_mid]) rotate([0,90,0])
            cylinder(r=r,h=v2b_lintel_x[1]-v2b_lintel_x[0]+2*eps);
}

module top_plate() {
    x0 = v2b_lintel_x[0];
    hull() {
        perimeter(x0,lid_under,lid_top-rim_bevel);
        translate([0,0,lid_top-eps]) linear_extrude(eps) outline(x0,rim_bevel);
    }
}
// 2차 실물의 바깥면~유리 단차를 기준으로 창의 아랫테만 낮춘다.
screen_depth = 5.3;
screen_rim_z = lid_top-screen_depth+1.1;
// 조립도에서 왼쪽은 USB-C(-x), 위쪽은 쐐기 반대편(+u)이다.
screen_left_inset = 5.1;
screen_top_inset = 1.0;
screen_shift_x = 1.0;  // 왼쪽 연결띠를 가리도록 창과 경사를 USB-A 쪽으로 옮긴다.
screen_rim_bottom = screen_rim_z-0.6;  // 가림턱 밑면에서 실측 유리까지 0.5 mm
window0 = lid_xu(v2_ttgo_lcd[0],v2_ttgo_lcd[2]+screen_left_inset);
window1 = lid_xu(v2_ttgo_lcd[1]-screen_top_inset,v2_ttgo_lcd[3]);
module screen_section(z, margins, r) {
    translate([screen_shift_x,0,z]) linear_extrude(eps)
        round_rect(window0[0]-margins[0],window1[0]+margins[1],
                   window0[1]-margins[2],window1[1]+margins[3],r);
}
module screen_rim() {
    hull() {
        screen_section(screen_rim_bottom,[1.8,1.8,1.8,1.8],1.1);
        screen_section(lid_under,[3.1,5.6,5.6,5.6],2);
    }
}
module screen_window() {
    // 버튼 쪽은 경사를 짧게 두어 두 누름판의 뿌리와 창 사이에 벽을 남긴다.
    hull() {
        screen_section(screen_rim_bottom-2*eps,[0.6,0.6,0.6,0.6],0.55);
        screen_section(screen_rim_z,[0.6,0.6,0.6,0.6],0.55);
    }
    hull() {
        screen_section(screen_rim_z,[0.6,0.6,0.6,0.6],0.55);
        screen_section(lid_top+eps,[2.1,4.7,4.7,4.7],1.7);
    }
}

// 리셋은 옆누름 스위치다. 상면의 패드를 누르면 x축의 가는 두 축이 비틀리고,
// 그 아래 경사진 팔 끝이 +u 방향으로 움직인다. 좌우 받침이 과도한 회전을 제한한다.
reset_x = v2b_rst_x-1.0;  // 실물 기준으로 누름판과 접촉 팔을 USB-C 쪽으로 옮긴다.
reset_axis_u = compact ? 6.2 : 3.0;
reset_axis_z = lid_top-0.6;
reset_half = compact ? 2.7 : 3.2;
reset_slot = compact ? 0.8 : 0.65;
reset_pad_t = 1.4;
reset_outer_u = compact ? 1.8 : -3.45;
reset_inner_u = reset_axis_u+1.4;
reset_hinge_half = compact ? 4.65 : 6.4;
reset_hinge_w = compact ? 0.9 : 1.1;
reset_hinge_t = compact ? 1.0 : 1.2;
reset_nose_u = board_shift+v2b_rst_u-0.3;
reset_tip_trim = 0.15;  // 실물 절삭량은 미측정. 누르는 면만 짧게 한다.
reset_nose_z = (v2b_rst_v[0]+v2b_rst_v[1])/2;

module reset_window() {
    span(reset_x-reset_half-reset_slot,reset_x+reset_half+reset_slot,
         reset_outer_u-reset_slot,reset_inner_u+reset_slot,lid_under-eps,lid_top+eps);
    // 넓어진 팔이 지나가는 창 테두리 밑면에 옆면당 0.3 mm를 확보한다.
    if (compact)
        span(reset_x-2.2,reset_x+2.2,reset_outer_u,reset_inner_u+0.8,
             lid_under-1.4,lid_under+eps);
    // 회전할 때 안쪽으로 기우는 팔이 창의 아랫모서리에 닿지 않게 한다.
    span(reset_x-1.8,reset_x+1.8,reset_inner_u,reset_inner_u+1.6,
         lid_under-eps,lid_under+0.85);
    span(reset_x-reset_hinge_half,reset_x+reset_hinge_half,
         reset_axis_u-1.25,reset_axis_u+1.25,lid_under-eps,lid_top+eps);
}
module reset_rocker() {
    translate([0,0,lid_top-reset_pad_t]) linear_extrude(reset_pad_t)
        round_rect(reset_x-reset_half,reset_x+reset_half,reset_outer_u,reset_inner_u,0.8);
    // 소형은 접촉면 위치를 유지하고 키보드 쪽에 삼각 살을 붙여 팔의 휨을 줄인다.
    arm_w = compact ? 3.8 : 2.7;
    root_u = reset_axis_u-(compact ? 2.55 : 0.4);
    heel_u = reset_nose_u-(compact ? 1.85 : 1.5);
    translate([reset_x-arm_w/2,0,0]) rotate([90,0,90]) linear_extrude(arm_w)
        polygon([[root_u,lid_top-reset_pad_t+eps],[reset_axis_u+1.1,lid_top-reset_pad_t+eps],
                 [reset_nose_u-reset_tip_trim,reset_nose_z+0.55],[reset_nose_u-reset_tip_trim,reset_nose_z-0.55],
                 [heel_u,reset_nose_z-0.55],[root_u,lid_top-2.7]]);
}
module reset_hinges() {
    span(reset_x-reset_hinge_half-eps,reset_x+reset_hinge_half+eps,
         reset_axis_u-reset_hinge_w/2,reset_axis_u+reset_hinge_w/2,
         reset_axis_z-reset_hinge_t/2,reset_axis_z+reset_hinge_t/2);
}
module reset_stops() {
    for (side=[-1,1]) translate([reset_x,0,0]) scale([side,1,1])
        span(reset_half-0.75,reset_half+reset_slot+0.8,reset_outer_u+0.3,reset_outer_u+1.3,
             lid_under-0.15,lid_top-reset_pad_t-(compact ? 0.70 : 0.78));
}
// 버튼 바로 위는 상판과 한 몸인 누름판으로 닫는다. 겉면을 베드에 대면 얇은 판도 평평하게 출력된다.
module at_buttons() {
    for (bt=v2_ttgo_buttons) {
        pos = lid_xu(bt[0],bt[1]);
        translate([pos[0],pos[1],0]) scale([1,bt[0]<v2_ttgo[0]/2 ? -1 : 1,1]) children();
    }
}
module button_slots() {
    half_w = 2.4;
    slit = 0.7;
    root = 7.2;
    tip = -2.4;
    at_buttons() {
        for (x=[-half_w-slit,half_w])
            span(x,x+slit,tip-slit,root,lid_under-eps,lid_top+eps);
        span(-half_w-eps,half_w+eps,tip-slit,tip,lid_under-eps,lid_top+eps);
        span(-half_w-slit,half_w+slit,tip,root,lid_under-eps,lid_top-1);
    }
}
module lid_fixed() {
    // 창 경사면 옆의 오른쪽 축 뿌리를, 유효 화면 바깥의 고정 상판에 연결한다.
    if (compact)
        span(reset_x+reset_hinge_half,reset_x+reset_hinge_half+1.7,
             reset_axis_u-3.4,reset_axis_u+0.8,lid_under,lid_top);
    difference() {
        union() {
            difference() { top_plate(); button_slots(); }
            screen_rim();
            at_buttons() span(-1,1,-0.9,0.9,v2b_btn_top+0.3,lid_top-1+eps);
            intersection() { skirt_blank(0); perimeter(v2b_lintel_x[0],usb_a_mid-eps,lid_under+eps); }
            for (y=pad_u)
                span(pad_x[0],pad_x[1],y,y+pad_w,v2b_ttgo_front+pad_gap,lid_under+eps);
            // 끝벽 이외의 두 지점에서도 받침 자체의 들뜸을 제한한다.
            for (x=[rst_start+v2b_rst_notch[0]+2,v2b_len-5],
                 y=[tray_u+0.25,compact ? 33.8 : v2b_width-tray_u-1.25])
                span(x,x+2,y,y+1,v2b_height+0.15,lid_under+eps);
        }
        if (compact) clip_slots();
        screen_window();
        reset_window();
        port_windows();
        screw_bores(v2b_screw_clear_d,lid_under-eps,lid_top+eps);
        screw_bores(v2b_screw_head[0],lid_top-head_depth,lid_top+eps);
    }
}

module a_lid() {
    lid_fixed();
    if (compact) clip_tooth();
    reset_hinges();
    reset_rocker();
    reset_stops();
}

module a_print(name) {
    if (name=="body") translate([0,0,floor_drop]) a_body();
    if (name=="tray") translate([0,0,-split_z]) a_tray();
    if (name=="lid") translate([0,compact ? case_u1 : v2b_width,lid_top]) rotate([180,0,0]) a_lid();
}
for (name=["body","tray","lid"]) {
    if (part==str("test_usba_",name)) intersection() {
        a_print(name);
        span(xh_end-xh_len-3,v2b_len,-v2b_width,2*v2b_width,-eps,lid_top+floor_drop+1);
    }
    if (part==name) a_print(name);
    if (part==str("test_",name)) intersection() {
        a_print(name);
        span(0,rst_start+v2b_rst_notch[0]-1,-v2b_width,2*v2b_width,-eps,lid_top+floor_drop+1);
    }
}
if (part=="assembly") {
    color("Gainsboro") a_body();
    color("LightSlateGray") a_tray();
    v2b_parts(board_shift,compact ? -1 : 0);
    color("DarkSlateGray") a_lid();
}
// 받침과 실제 기판 위치를 포함한 상태에서 XH 시험 블록이 수직으로 지나갈 수 있어야 한다.
if (part=="check_xh") intersection() {
    union() { a_body(); a_tray(); v2b_parts(board_shift,compact ? -1 : 0); }
    span(xh_end-xh_len+0.2,xh_end-0.2,xh_inner+0.2,xh_inner+xh_w-0.2,
         v2b_v0-floor_drop+0.2,lid_top+10);
}
