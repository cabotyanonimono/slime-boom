"""宝箱モデル (ASCII FBX 7.4) とテクスチャを生成するスクリプト。

出力: Resources/TreasureChest/treasure_chest.fbx, treasure_chest.png, preview.png
- Body と Lid の2メッシュ。Lid の原点は後ろ側のヒンジ位置なので X 軸回転で開閉できる。
- 単位はメートル (UnitScaleFactor=100)。幅 1.0 x 奥行 0.7 x 高さ約 0.85。Y-up、正面は +Z。
- テクスチャはパレットアトラス（木2色・金・黒）。各面は自分の色セルの中に平面投影 UV。
使い方: python Tools/make_treasure_chest.py
"""
import math
import os
import sys

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "Resources", "TreasureChest")

# ---- パレットアトラス (2x2 セル) ----
TEX = 256
CELLS = {"wood": (0, 0), "wood_dark": (1, 0), "gold": (0, 1), "black": (1, 1)}


def make_texture(path):
    rng = np.random.default_rng(7)
    h = TEX // 2
    img = np.zeros((TEX, TEX, 3), np.float32)
    y, x = np.mgrid[0:h, 0:h].astype(np.float32)

    def wood(base, dark):
        # 横方向の木目 + 板の継ぎ目
        grain = np.sin(y * 0.9 + np.sin(x * 0.05) * 3 + rng.normal(0, 0.3, (h, h)).cumsum(1) * 0.02)
        t = 0.5 + 0.5 * grain
        c = np.array(base) * (1 - 0.25 * t)[..., None]
        seam = (y.astype(int) % 32) < 2
        c[seam] = np.array(dark)
        return c

    def metal(base):
        n = rng.normal(0, 0.04, (h, h))
        c = np.array(base) * (1 + n)[..., None]
        edge = np.minimum(np.minimum(x, h - 1 - x), np.minimum(y, h - 1 - y))
        c *= (0.75 + 0.25 * np.clip(edge / 10, 0, 1))[..., None]
        return c

    tiles = {
        "wood": wood((0.62, 0.38, 0.2), (0.3, 0.17, 0.08)),
        "wood_dark": wood((0.42, 0.24, 0.12), (0.2, 0.11, 0.05)),
        "gold": metal((0.95, 0.74, 0.25)),
        "black": np.full((h, h, 3), 0.05, np.float32),
    }
    for k, (cx, cy) in CELLS.items():
        img[cy * h:(cy + 1) * h, cx * h:(cx + 1) * h] = tiles[k]
    # PIL は sRGB チャンクを付けない（付けるとエンジンで暗くなる）
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(path)


def cell_uv(cell, u, v):
    cx, cy = CELLS[cell]
    pad = 0.06
    u = pad + (1 - 2 * pad) * (u % 1.0)
    v = pad + (1 - 2 * pad) * (v % 1.0)
    # FBX の V は下が 0、画像の行は上から
    return ((cx + u) / 2, 1 - (cy + v) / 2)


class Mesh:
    def __init__(self):
        self.tris = []  # (p0,p1,p2, n, uv0,uv1,uv2)

    def quad(self, a, b, c, d, cell, uvscale=1.0):
        a, b, c, d = map(np.array, (a, b, c, d))
        n = np.cross(b - a, d - a)
        n = n / (np.linalg.norm(n) + 1e-12)
        ex = (b - a) / (np.linalg.norm(b - a) + 1e-12)
        ey = np.cross(n, ex)
        uv = [cell_uv(cell, np.dot(p - a, ex) * uvscale, np.dot(p - a, ey) * uvscale) for p in (a, b, c, d)]
        self.tris.append((a, b, c, n, uv[0], uv[1], uv[2]))
        self.tris.append((a, c, d, n, uv[0], uv[2], uv[3]))

    def quad_smooth(self, ps, ns, uvs):
        (a, b, c, d), (na, nb, nc, nd) = ps, ns
        self.tris.append(((a, b, c), (na, nb, nc), (uvs[0], uvs[1], uvs[2])))
        self.tris.append(((a, c, d), (na, nc, nd), (uvs[0], uvs[2], uvs[3])))

    def box(self, mn, mx, cell, uvscale=1.0):
        x0, y0, z0 = mn
        x1, y1, z1 = mx
        q = self.quad
        q((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), cell, uvscale)  # +Z
        q((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), cell, uvscale)  # -Z
        q((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), cell, uvscale)  # +X
        q((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), cell, uvscale)  # -X
        q((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), cell, uvscale)  # +Y
        q((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), cell, uvscale)  # -Y

    def arch(self, x0, x1, cz, cy, r, cell, seg=16, uvscale=1.0, caps=True, inward=False):
        """X 方向に伸びる半円柱 (中心 (cy,cz)、0..180度で +Z 側 → 上 → -Z 側)。"""
        angs = [math.pi * i / seg for i in range(seg + 1)]
        pts = [(cy + r * math.sin(a), cz + r * math.cos(a)) for a in angs]
        nrm = [(0.0, math.sin(a), math.cos(a)) for a in angs]
        L = r * math.pi
        for i in range(seg):
            (y0, z0), (y1, z1) = pts[i], pts[i + 1]
            v0, v1 = L * i / seg * uvscale, L * (i + 1) / seg * uvscale
            ps = [np.array(p) for p in ((x0, y0, z0), (x1, y0, z0), (x1, y1, z1), (x0, y1, z1))]
            ns = [np.array(nrm[i]), np.array(nrm[i]), np.array(nrm[i + 1]), np.array(nrm[i + 1])]
            uvs = [cell_uv(cell, 0, v0), cell_uv(cell, (x1 - x0) * uvscale, v0),
                   cell_uv(cell, (x1 - x0) * uvscale, v1), cell_uv(cell, 0, v1)]
            # 外向きになる順序: a=(x0,i) b=(x1,i) c=(x1,i+1) d=(x0,i+1) → 法線は外向き
            if inward:
                self.quad_smooth(ps[::-1], [-n for n in ns[::-1]], uvs[::-1])
            else:
                self.quad_smooth(ps, ns, uvs)
        if caps:
            for x, sgn in ((x1, 1), (x0, -1)):
                n = np.array((float(sgn), 0, 0))
                c = np.array((x, cy, cz))
                for i in range(seg):
                    p0 = np.array((x, *pts[i]))
                    p1 = np.array((x, *pts[i + 1]))
                    uv = lambda p: cell_uv(cell, (p[2] - cz) * uvscale + 0.5, (p[1] - cy) * uvscale)
                    if sgn > 0:
                        tri = (c, p1, p0)
                    else:
                        tri = (c, p0, p1)
                    self.tris.append((tri, (n, n, n), tuple(uv(p) for p in tri)))

    def flat(self):
        """全三角形を (positions[3], normals[3], uvs[3]) 形式にそろえる。"""
        out = []
        for t in self.tris:
            if len(t) == 7:
                a, b, c, n, u0, u1, u2 = t
                out.append(((a, b, c), (n, n, n), (u0, u1, u2)))
            else:
                ps, ns, uvs = t
                out.append((tuple(map(np.array, ps)), tuple(map(np.array, ns)), uvs))
        return out


# ---- 形状 ----
W, D, H = 1.0, 0.7, 0.5         # 本体の幅・奥行・高さ
R = D / 2                       # フタの半径
T = 0.03                        # 金具の厚み
HINGE = np.array((0.0, H, -D / 2))  # フタの回転軸 (本体座標)


def build_body():
    m = Mesh()
    hw, hd = W / 2, D / 2
    WT = 0.05  # 壁の厚み
    m.box((-hw, 0, -hd), (hw, WT, hd), "wood", 1.0)                 # 底
    m.box((-hw, 0, hd - WT), (hw, H, hd), "wood", 1.0)              # 前
    m.box((-hw, 0, -hd), (hw, H, -hd + WT), "wood", 1.0)            # 後
    m.box((-hw, 0, -hd), (-hw + WT, H, hd), "wood", 1.0)            # 左
    m.box((hw - WT, 0, -hd), (hw, H, hd), "wood", 1.0)              # 右
    # 中身の金貨の山
    m.box((-hw + WT, WT, -hd + WT), (hw - WT, H - 0.12, hd - WT), "wood_dark", 1.0)
    for i, (cx, cz2, s) in enumerate([(-0.2, 0.0, 0.16), (0.12, -0.08, 0.2), (0.05, 0.12, 0.12), (-0.05, -0.12, 0.14)]):
        m.box((cx - s, H - 0.12, cz2 - s * 0.7), (cx + s, H - 0.12 + s * 0.45, cz2 + s * 0.7), "gold", 8)
    # 角の補強・底・上縁の金具
    for sx in (-1, 1):
        x = sx * hw
        m.box((min(x, x - sx * 0.08) - (T if sx < 0 else 0), -0.01, -hd - T),
              (max(x, x - sx * 0.08) + (T if sx > 0 else 0), H, -hd + 0.08), "gold", 4)
        m.box((min(x, x - sx * 0.08) - (T if sx < 0 else 0), -0.01, hd - 0.08),
              (max(x, x - sx * 0.08) + (T if sx > 0 else 0), H, hd + T), "gold", 4)
    # 縦の帯 2本
    for bx in (-0.28, 0.28):
        m.box((bx - 0.05, 0, -hd - T * 0.6), (bx + 0.05, H, hd + T * 0.6), "wood_dark", 2)
    # 上縁の帯
    e = T * 0.5
    m.box((-hw - e, H - 0.06, hd - 0.04), (hw + e, H, hd + e), "gold", 4)
    m.box((-hw - e, H - 0.06, -hd - e), (hw + e, H, -hd + 0.04), "gold", 4)
    m.box((-hw - e, H - 0.06, -hd), (-hw + 0.04, H, hd), "gold", 4)
    m.box((hw - 0.04, H - 0.06, -hd), (hw + e, H, hd), "gold", 4)
    # 錠前
    m.box((-0.07, H - 0.2, hd), (0.07, H - 0.02, hd + 0.05), "gold", 6)
    m.box((-0.015, H - 0.15, hd + 0.05), (0.015, H - 0.08, hd + 0.052), "black", 6)
    return m


def build_lid():
    """原点 = ヒンジ。閉じた状態で本体の上に乗る形。"""
    m = Mesh()
    hw = W / 2
    cz = R   # ヒンジ (z=-D/2) から見た中心
    m.arch(-hw, hw, cz, 0.0, R, "wood", seg=18, uvscale=1.0)
    for bx in (-0.28, 0.28):
        m.arch(bx - 0.05, bx + 0.05, cz, 0.0, R + T * 0.6, "wood_dark", seg=18, uvscale=2, caps=True)
    for sx in (-1, 1):
        x0, x1 = (hw - 0.08, hw + T) if sx > 0 else (-hw - T, -hw + 0.08)
        m.arch(x0, x1, cz, 0.0, R + T, "gold", seg=18, uvscale=4)
    # 下縁の帯と錠前の留め具
    e = T * 0.5
    m.arch(-hw + 0.02, hw - 0.02, cz, 0.0, R - 0.02, "wood_dark", seg=18, caps=False, inward=True)
    m.box((-hw - e, 0, D - 0.04), (hw + e, 0.04, D + e), "gold", 4)
    m.box((-hw - e, 0, -e), (hw + e, 0.04, 0.04), "gold", 4)
    m.box((-hw - e, 0, 0), (-hw + 0.04, 0.04, D), "gold", 4)
    m.box((hw - 0.04, 0, 0), (hw + e, 0.04, D), "gold", 4)
    m.box((-0.05, -0.05, D), (0.05, 0.09, D + 0.06), "gold", 6)
    return m


# ---- FBX 出力 ----
def geom_block(gid, name, tris):
    pos, idx, nrm, uv = [], [], [], []
    for k, (ps, ns, uvs) in enumerate(tris):
        for j in range(3):
            pos.extend(ps[j].tolist())
            nrm.extend(ns[j].tolist())
            uv.extend(uvs[j])
        b = k * 3
        idx.extend([b, b + 1, -(b + 2) - 1])
    f = lambda a: ",".join(f"{v:.6g}" for v in a)
    n_uv = len(uv) // 2
    return f'''	Geometry: {gid}, "Geometry::{name}", "Mesh" {{
		Vertices: *{len(pos)} {{ a: {f(pos)} }}
		PolygonVertexIndex: *{len(idx)} {{ a: {",".join(map(str, idx))} }}
		GeometryVersion: 124
		LayerElementNormal: 0 {{
			Version: 101
			Name: ""
			MappingInformationType: "ByPolygonVertex"
			ReferenceInformationType: "Direct"
			Normals: *{len(nrm)} {{ a: {f(nrm)} }}
		}}
		LayerElementUV: 0 {{
			Version: 101
			Name: "UVMap"
			MappingInformationType: "ByPolygonVertex"
			ReferenceInformationType: "IndexToDirect"
			UV: *{len(uv)} {{ a: {f(uv)} }}
			UVIndex: *{n_uv} {{ a: {",".join(map(str, range(n_uv)))} }}
		}}
		LayerElementMaterial: 0 {{
			Version: 101
			Name: ""
			MappingInformationType: "AllSame"
			ReferenceInformationType: "IndexToDirect"
			Materials: *1 {{ a: 0 }}
		}}
		Layer: 0 {{
			Version: 100
			LayerElement:  {{ Type: "LayerElementNormal" TypedIndex: 0 }}
			LayerElement:  {{ Type: "LayerElementUV" TypedIndex: 0 }}
			LayerElement:  {{ Type: "LayerElementMaterial" TypedIndex: 0 }}
		}}
	}}
'''


def model_block(mid, name, t):
    return f'''	Model: {mid}, "Model::{name}", "Mesh" {{
		Version: 232
		Properties70:  {{
			P: "Lcl Translation", "Lcl Translation", "", "A",{t[0]:.6g},{t[1]:.6g},{t[2]:.6g}
		}}
		Shading: T
		Culling: "CullingOff"
	}}
'''


def write_fbx(path, body, lid):
    hdr = '''; FBX 7.4.0 project file
FBXHeaderExtension:  {
	FBXHeaderVersion: 1003
	FBXVersion: 7400
	Creator: "make_treasure_chest.py"
}
GlobalSettings:  {
	Version: 1000
	Properties70:  {
		P: "UpAxis", "int", "Integer", "",1
		P: "UpAxisSign", "int", "Integer", "",1
		P: "FrontAxis", "int", "Integer", "",2
		P: "FrontAxisSign", "int", "Integer", "",1
		P: "CoordAxis", "int", "Integer", "",0
		P: "CoordAxisSign", "int", "Integer", "",1
		P: "UnitScaleFactor", "double", "Number", "",100
	}
}
Objects:  {
'''
    mat = '''	Material: 300, "Material::treasure_chest", "" {
		Version: 102
		ShadingModel: "phong"
		Properties70:  {
			P: "DiffuseColor", "Color", "", "A",1,1,1
		}
	}
	Texture: 400, "Texture::treasure_chest", "" {
		Type: "TextureVideoClip"
		Version: 202
		TextureName: "Texture::treasure_chest"
		FileName: "treasure_chest.png"
		RelativeFilename: "TreasureChest/treasure_chest.png"
	}
	Video: 500, "Video::treasure_chest", "Clip" {
		Type: "Clip"
		FileName: "treasure_chest.png"
		RelativeFilename: "TreasureChest/treasure_chest.png"
	}
'''
    objs = (geom_block(100, "Body", body) + geom_block(101, "Lid", lid)
            + model_block(200, "Body", (0, 0, 0)) + model_block(201, "Lid", HINGE) + mat)
    conns = '''}
Connections:  {
	C: "OO",200,0
	C: "OO",201,200
	C: "OO",100,200
	C: "OO",101,201
	C: "OO",300,200
	C: "OO",300,201
	C: "OP",400,300, "DiffuseColor"
	C: "OO",500,400
}
'''
    with open(path, "w", newline="\n", encoding="utf-8") as fp:
        fp.write(hdr + objs + conns)


# ---- プレビュー (簡易ソフトウェアラスタライザ) ----
def render_preview(path, body, lid, tex_path, open_deg=0.0, size=512):
    tex = np.asarray(Image.open(tex_path)).astype(np.float32) / 255
    a = math.radians(-open_deg)
    rot = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    tris = list(body)
    for ps, ns, uvs in lid:
        tris.append((tuple(rot @ p + HINGE for p in ps), tuple(rot @ n for n in ns), uvs))
    yaw, pitch = math.radians(35), math.radians(25)
    ry = np.array([[math.cos(yaw), 0, math.sin(yaw)], [0, 1, 0], [-math.sin(yaw), 0, math.cos(yaw)]])
    rx = np.array([[1, 0, 0], [0, math.cos(pitch), -math.sin(pitch)], [0, math.sin(pitch), math.cos(pitch)]])
    V = rx @ ry
    light = np.array((0.4, 0.8, 0.5)); light /= np.linalg.norm(light)
    img = np.full((size, size, 3), (0.18, 0.2, 0.24), np.float32)
    zb = np.full((size, size), -1e9)
    sc, off = size * 0.62, np.array((size / 2, size * 0.42))
    for ps, ns, uvs in tris:
        P = np.array([V @ (p - (0, 0.42, 0)) for p in ps])
        N = np.array([V @ n for n in ns])
        if np.cross(P[1] - P[0], P[2] - P[0])[2] <= 0:
            continue
        S = P[:, :2] * (sc, -sc) + off
        x0, y0 = np.floor(S.min(0)).astype(int).clip(0, size - 1)
        x1, y1 = np.ceil(S.max(0)).astype(int).clip(0, size - 1)
        if x1 < x0 or y1 < y0:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (S[1, 0] - S[0, 0]) * (S[2, 1] - S[0, 1]) - (S[2, 0] - S[0, 0]) * (S[1, 1] - S[0, 1])
        if abs(d) < 1e-9:
            continue
        w1 = ((gx - S[0, 0]) * (S[2, 1] - S[0, 1]) - (S[2, 0] - S[0, 0]) * (gy - S[0, 1])) / d
        w2 = ((S[1, 0] - S[0, 0]) * (gy - S[0, 1]) - (gx - S[0, 0]) * (S[1, 1] - S[0, 1])) / d
        w0 = 1 - w1 - w2
        m = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
        z = w0 * P[0, 2] + w1 * P[1, 2] + w2 * P[2, 2]
        sub = zb[y0:y1 + 1, x0:x1 + 1]
        m &= z > sub
        if not m.any():
            continue
        U = np.array(uvs)
        u = w0 * U[0, 0] + w1 * U[1, 0] + w2 * U[2, 0]
        v = w0 * U[0, 1] + w1 * U[1, 1] + w2 * U[2, 1]
        col = tex[((1 - v) * (TEX - 1)).astype(int).clip(0, TEX - 1), (u * (TEX - 1)).astype(int).clip(0, TEX - 1)]
        nn = w0[..., None] * N[0] + w1[..., None] * N[1] + w2[..., None] * N[2]
        nn /= np.linalg.norm(nn, axis=-1, keepdims=True) + 1e-9
        lit = 0.35 + 0.75 * np.clip(nn @ (V @ light), 0, 1)
        sub[m] = z[m]
        img[y0:y1 + 1, x0:x1 + 1][m] = (col * lit[..., None])[m]
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(path)


def main():
    os.makedirs(OUT, exist_ok=True)
    body, lid = build_body().flat(), build_lid().flat()
    tex = os.path.join(OUT, "treasure_chest.png")
    make_texture(tex)
    write_fbx(os.path.join(OUT, "treasure_chest.fbx"), body, lid)
    prev_dir = sys.argv[1] if len(sys.argv) > 1 else OUT
    render_preview(os.path.join(prev_dir, "preview_closed.png"), body, lid, tex, 0)
    render_preview(os.path.join(prev_dir, "preview_open.png"), body, lid, tex, 100)
    print("tris:", len(body) + len(lid))


if __name__ == "__main__":
    main()
