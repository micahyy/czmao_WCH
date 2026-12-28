# -*- coding: utf-8 -*-
"""
Fusion 360 Script - DC22 键盘外壳参数化建模（AI 代画通道）

数据: board_data.json（由 ../tools/extract_step.py 从 STEP 提取，须与本文件同目录）
运行: Fusion -> Utilities -> Scripts and Add-Ins -> Scripts -> DC22Case -> Run

说明: 输入尺寸全部为 mm；Fusion API 内部单位为 cm，统一由 C() 转换。
      生成的是可编辑参数化特征树（草图 + 拉伸 + 切除），不是导入的网格 STL。
      TODO: 8° 斜底与配重斜面当前按平底处理，需用 loft / 倾斜平面补齐。
"""
import adsk.core
import adsk.fusion
import traceback
import json
import os
import math

APP = adsk.core.Application.get()
UI = APP.userInterface

NEW = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
CUT = adsk.fusion.FeatureOperations.CutFeatureOperation


def C(mm):
    return mm * 0.1


def notify(text, title='DC22Case'):
    try:
        UI.messageBox(str(text), title)
    except Exception:
        pass


# ---- 与 case_dc22.scad 一致的尺寸 (mm) ----
PCB_T       = 1.6
PCGAP       = 3.5
PLATE_T     = 1.5
TOP_H       = 7.0
CAVITY      = 3.0
MIN_FLOOR   = 3.5
PLATE_HOLE  = 14.0
BEZEL       = 6.0
FRAME_R     = 10.0
FRAME_EXTRA = 8.6
SCREW_OFF   = 3.5
M2_R        = 1.25
M2_PILOT_R  = 1.0
TAP_DEPTH   = 4.5
USB_W       = 10.0
BAT_W       = 60.0
BAT_H       = 40.0
BAT_DX      = 22.0
BAT_DY      = -16.0
WEIGHT_T    = 2.5
WEIGHT_LIP  = 4.0
TILT        = 8.0


def load_data():
    cands = []
    try:
        here = os.path.dirname(os.path.abspath(__file__))
        cands.append(os.path.join(here, 'board_data.json'))
    except Exception:
        pass
    cands += [
        r'E:\SynologyDrive\openscad\DS22Lite\fusion360\board_data.json',
        r'E:\SynologyDrive\openscad\DS22Lite\pcb\board_data.json',
    ]
    for path in cands:
        if os.path.isfile(path):
            with open(path, 'r', encoding='utf-8') as f:
                return json.load(f)
    raise RuntimeError('找不到 board_data.json，请把它放在本脚本同目录')


def round_rect_pts(cx, cy, w, h, r, seg=6):
    pts = []
    corners = [
        (cx + w/2 - r, cy + h/2 - r, 0.0),
        (cx - w/2 + r, cy + h/2 - r, 90.0),
        (cx - w/2 + r, cy - h/2 + r, 180.0),
        (cx + w/2 - r, cy - h/2 + r, 270.0),
    ]
    for ccx, ccy, a0 in corners:
        for i in range(seg + 1):
            a = math.radians(a0 + 90.0 * i / seg)
            pts.append((ccx + r * math.cos(a), ccy + r * math.sin(a)))
    return pts


def poly(sk, pts):
    lines = sk.sketchCurves.sketchLines
    p3 = [adsk.core.Point3D.create(C(x), C(y), 0) for x, y in pts]
    for i in range(len(p3)):
        a, b = p3[i], p3[(i + 1) % len(p3)]
        if (b.x - a.x) ** 2 + (b.y - a.y) ** 2 < 1e-12:
            continue
        lines.addByTwoPoints(a, b)


def rect(sk, cx, cy, w, h):
    poly(sk, [(cx - w/2, cy - h/2), (cx + w/2, cy - h/2),
              (cx + w/2, cy + h/2), (cx - w/2, cy + h/2)])


def circle(sk, x, y, r):
    sk.sketchCurves.sketchCircles.addByCenterRadius(
        adsk.core.Point3D.create(C(x), C(y), 0), C(r))


def sketch_at(comp, z_local):
    planes = comp.constructionPlanes
    inp = planes.createInput()
    inp.setByOffset(comp.xYConstructionPlane,
                    adsk.core.ValueInput.createByReal(C(z_local)))
    return comp.sketches.add(planes.add(inp))


def profiles_of(sk):
    col = adsk.core.ObjectCollection.create()
    for i in range(sk.profiles.count):
        col.add(sk.profiles.item(i))
    return col


def do_extrude(comp, sk, depth, op, body=None):
    feats = comp.features.extrudeFeatures
    inp = feats.createInput(profiles_of(sk), op)
    inp.setDistanceExtent(False, adsk.core.ValueInput.createByReal(C(depth)))
    if body is not None:
        try:
            inp.participantBodies = [body]
        except Exception:
            pass
    return feats.add(inp)


def new_component(root, name, z0):
    occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    comp = occ.component
    comp.name = name
    mat = adsk.core.Matrix3D.create()
    mat.translation = adsk.core.Vector3D.create(0, 0, C(z0))
    occ.transform = mat
    return comp


def run(context):
    try:
        d = load_data()
        bb = d['board_bbox']
        cx, cy = (bb[0] + bb[2]) / 2.0, (bb[1] + bb[3]) / 2.0
        bw, bh = bb[2] - bb[0], bb[3] - bb[1]
        x0, x1, y0, y1 = bb[0], bb[2], bb[1], bb[3]
        usb_x = d['usb_xy'][0]
        fw, fh = bw + 2 * FRAME_EXTRA, bh + 2 * FRAME_EXTRA

        bat = next((o for o in d.get('instances', [])
                    if str(o.get('name', '')).startswith('BAT1~')), None)
        if bat and bat.get('xyz'):
            bat_cx, bat_cy = bat['xyz'][0] + BAT_DX, bat['xyz'][1] + BAT_DY
        else:
            bat_cx, bat_cy = cx - 8, cy + 18

        try:
            design = adsk.fusion.Design.cast(APP.activeProduct)
        except Exception:
            design = None
        if design is None:
            APP.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
            design = adsk.fusion.Design.cast(APP.activeProduct)
        root = design.rootComponent

        z_plate_bot = PCB_T + PCGAP
        z_plate_top = z_plate_bot + PLATE_T
        z_bot_bot = -CAVITY - MIN_FLOOR

        screws = [(x0 - SCREW_OFF, y0 - SCREW_OFF),
                  (x1 + SCREW_OFF, y0 - SCREW_OFF),
                  (x1 + SCREW_OFF, y1 + SCREW_OFF),
                  (x0 - SCREW_OFF, y1 + SCREW_OFF)]
        frame = round_rect_pts(cx, cy, fw, fh, FRAME_R)
        opening = round_rect_pts(cx, cy, fw - 2*BEZEL, fh - 2*BEZEL, FRAME_R - BEZEL)

        # 01 下壳：底板 + 侧壁环 + 内腔 + 电池仓 + M2 通孔 + USB 敞口
        b = new_component(root, '01 Bottom', z_bot_bot)
        h_bot = z_plate_bot - z_bot_bot
        sk = sketch_at(b, 0)
        poly(sk, frame)
        body = do_extrude(b, sk, h_bot, NEW).bodies.item(0)

        inner = sketch_at(b, MIN_FLOOR)
        poly(inner, d['board_outline'])
        do_extrude(b, inner, h_bot - MIN_FLOOR + 0.2, CUT, body)

        bc = sketch_at(b, 0)
        rect(bc, bat_cx, bat_cy, BAT_W, BAT_H)
        do_extrude(b, bc, MIN_FLOOR + 0.2, CUT, body)

        sc = sketch_at(b, 0)
        for sx, sy in screws:
            circle(sc, sx, sy, M2_R)
        do_extrude(b, sc, h_bot + 0.2, CUT, body)

        uc = sketch_at(b, MIN_FLOOR + CAVITY + 1.0)
        rect(uc, usb_x, y1 + FRAME_EXTRA/2, USB_W, FRAME_EXTRA + 6)
        do_extrude(b, uc, z_plate_bot - 1.0 + 0.2, CUT, body)

        # 02 定位板：22 个 14x14 轴孔 + M2 过孔
        p = new_component(root, '02 Plate', z_plate_bot)
        sk = sketch_at(p, 0)
        poly(sk, frame)
        pbody = do_extrude(p, sk, PLATE_T, NEW).bodies.item(0)
        holes = sketch_at(p, 0)
        for s in d['switches']:
            rect(holes, s['x'], s['y'], PLATE_HOLE, PLATE_HOLE)
        do_extrude(p, holes, PLATE_T + 0.2, CUT, pbody)
        sc = sketch_at(p, 0)
        for sx, sy in screws:
            circle(sc, sx, sy, M2_R)
        do_extrude(p, sc, PLATE_T + 0.2, CUT, pbody)

        # 03 上壳：等宽边框 + 单个大圆角键区开口 + M2 攻丝盲孔
        t = new_component(root, '03 Top', z_plate_top)
        sk = sketch_at(t, 0)
        poly(sk, frame)
        tbody = do_extrude(t, sk, TOP_H, NEW).bodies.item(0)
        op = sketch_at(t, 0)
        poly(op, opening)
        do_extrude(t, op, TOP_H + 0.2, CUT, tbody)
        sc = sketch_at(t, 0)
        for sx, sy in screws:
            circle(sc, sx, sy, M2_PILOT_R)
        do_extrude(t, sc, TAP_DEPTH, CUT, tbody)

        # 04 配重盖：平板（实际应贴合 8° 斜面）
        w = new_component(root, '04 Weight', z_bot_bot - WEIGHT_T)
        sk = sketch_at(w, 0)
        rect(sk, bat_cx, bat_cy, BAT_W + 2*WEIGHT_LIP, BAT_H + 2*WEIGHT_LIP)
        wbody = do_extrude(w, sk, WEIGHT_T, NEW).bodies.item(0)
        sc = sketch_at(w, 0)
        for dx in (-1, 1):
            for dy in (-1, 1):
                circle(sc, bat_cx + dx*(BAT_W/2 + WEIGHT_LIP/2),
                           bat_cy + dy*(BAT_H/2 + WEIGHT_LIP/2), M2_R)
        do_extrude(w, sc, WEIGHT_T + 0.2, CUT, wbody)

        try:
            APP.activeViewport.fit()
        except Exception:
            pass
        notify('已生成 4 个参数化组件：下壳 / 定位板 / 上壳 / 配重。\n'
               'TODO：8° 斜底与配重斜面当前为平底，需用 loft 或倾斜平面补。')
    except Exception:
        notify('建模失败：\n' + traceback.format_exc(), 'DC22Case ERROR')
