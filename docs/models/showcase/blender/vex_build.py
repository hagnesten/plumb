import bpy, sys, os, math, time
import numpy as np
import openvdb as vdb

OUT = sys.argv[-1]
H = 0.1
O = np.array([-13.0, -27.5, -1.0])
N = np.array([260, 550, 830])
t0 = time.time()

def log(*a):
    print("VEX %.1fs" % (time.time() - t0), *a, flush=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "phoenix.glb"))
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
for o in list(bpy.data.objects):
    if o.type != 'ARMATURE':
        bpy.data.objects.remove(o)
J = {b.name: np.array(arm.matrix_world @ b.head_local) for b in arm.data.bones}

def v(*a):
    return np.array(a, dtype=float)

def nrm(a):
    return a / np.linalg.norm(a)

def rotx(d):
    a = math.radians(d); c, s = math.cos(a), math.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])

def roty(d):
    a = math.radians(d); c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])

def rotz(d):
    a = math.radians(d); c, s = math.cos(a), math.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])

def frame(a, b, fwd=None):
    u = nrm(b - a)
    f = v(1, 0, 0) if fwd is None else fwd
    f = nrm(f - (f @ u) * u)
    s = np.cross(f, u)
    return u, f, s

MAT = {
    'suit': ((0x6c, 0x0a, 0x10), 0.78, 0.0, 1.0),
    'panel': ((0x17, 0x17, 0x19), 0.82, 0.0, 1.0),
    'belt': ((0x3b, 0x2a, 0x1e), 0.45, 0.0, 0.3),
    'metal': ((0x8a, 0x8d, 0x91), 0.3, 1.0, 0.0),
    'lens': ((0xe6, 0xe8, 0xea), 0.22, 0.0, 0.0),
    'leather': ((0x12, 0x12, 0x13), 0.5, 0.0, 0.3),
    'nylon': ((0x1d, 0x1d, 0x1e), 0.88, 0.0, 0.6),
    'enamel': ((0x8c, 0x10, 0x16), 0.28, 0.0, 0.0),
    'wrap': ((0x1c, 0x1c, 0x1e), 0.8, 0.0, 0.9),
    'gun': ((0x2c, 0x2e, 0x31), 0.35, 1.0, 0.0),
}

shapes = []

def add(kind, p, k, mat='suit', bones=(), tag='', op='add', mirror=True):
    s = dict(kind=kind, p=p, k=k, mat=mat, bones=list(bones), tag=tag, op=op)
    shapes.append(s)
    if mirror:
        shapes.append(mirrored(s))
    return s

def swap(name):
    if name.endswith('_L'):
        return name[:-2] + '_R'
    if name.endswith('_R'):
        return name[:-2] + '_L'
    return name

def mirrored(s):
    M = np.diag([1.0, -1.0, 1.0])
    p = dict(s['p'])
    for key in ('a', 'b', 'c'):
        if key in p:
            p[key] = p[key] * v(1, -1, 1)
    if 'R' in p:
        p['R'] = M @ p['R']
    t = dict(s)
    t['p'] = p
    t['bones'] = [swap(b) for b in s['bones']]
    t['tag'] = s['tag']
    return t

def cap(a, b, ra, rb=None, k=0.8, **kw):
    return add('cap', dict(a=v(*a) if not isinstance(a, np.ndarray) else a, b=v(*b) if not isinstance(b, np.ndarray) else b, ra=ra, rb=ra if rb is None else rb), k, **kw)

def ell(c, r, R=None, k=0.8, **kw):
    return add('ell', dict(c=v(*c) if not isinstance(c, np.ndarray) else c, r=v(*r), R=np.eye(3) if R is None else R), k, **kw)

def sph(c, r, k=0.8, **kw):
    return ell(c, (r, r, r), None, k, **kw)

def box(c, h, R=None, rr=0.1, k=0.1, **kw):
    return add('box', dict(c=v(*c) if not isinstance(c, np.ndarray) else c, h=v(*h), R=np.eye(3) if R is None else R, rr=rr), k, **kw)

def cyl(c, R, r, hh, rr=0.05, k=0.05, **kw):
    return add('cyl', dict(c=c, R=R, r=r, hh=hh, rr=rr), k, **kw)

def ell_on(a, b, t, off, ra, rf, rs, k=0.8, fwd=None, **kw):
    u, f, s = frame(a, b, fwd)
    c = a + t * (b - a) + off[0] * f + off[1] * s
    return ell(c, (ra, rf, rs), np.stack([u, f, s], 1), k, **kw)

def sdf(s, P):
    p = s['p']; kind = s['kind']
    if kind == 'cap':
        a, b = p['a'], p['b']; ba = b - a; pa = P - a
        t = np.clip(pa @ ba / (ba @ ba), 0.0, 1.0)
        q = pa - t[:, None] * ba
        return np.linalg.norm(q, axis=1) - (p['ra'] + (p['rb'] - p['ra']) * t)
    if kind == 'ell':
        q = (P - p['c']) @ p['R']
        r = p['r']
        k0 = np.linalg.norm(q / r, axis=1)
        k1 = np.linalg.norm(q / (r * r), axis=1)
        return k0 * (k0 - 1.0) / np.maximum(k1, 1e-9)
    if kind == 'box':
        q = np.abs((P - p['c']) @ p['R']) - (p['h'] - p['rr'])
        return np.linalg.norm(np.maximum(q, 0.0), axis=1) + np.minimum(q.max(axis=1), 0.0) - p['rr']
    if kind == 'cyl':
        q = (P - p['c']) @ p['R']
        dx = np.linalg.norm(q[:, :2], axis=1) - (p['r'] - p['rr'])
        dz = np.abs(q[:, 2]) - (p['hh'] - p['rr'])
        return np.minimum(np.maximum(dx, dz), 0.0) + np.sqrt(np.maximum(dx, 0) ** 2 + np.maximum(dz, 0) ** 2) - p['rr']
    raise ValueError(kind)

def bbox(s):
    p = s['p']; kind = s['kind']
    if kind == 'cap':
        r = max(p['ra'], p['rb'])
        return np.minimum(p['a'], p['b']) - r, np.maximum(p['a'], p['b']) + r
    if kind == 'ell':
        e = np.abs(p['R']) @ p['r']
        return p['c'] - e, p['c'] + e
    if kind == 'box':
        e = np.abs(p['R']) @ p['h']
        return p['c'] - e, p['c'] + e
    if kind == 'cyl':
        e = np.abs(p['R']) @ v(p['r'], p['r'], p['hh'])
        return p['c'] - e, p['c'] + e

def smin(a, b, k):
    if k < 1e-4:
        return np.minimum(a, b)
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0.0, 1.0)
    return b + (a - b) * h - k * h * (1.0 - h)

D = np.full(tuple(N), 6.0, dtype=np.float32)

def apply(s):
    lo, hi = bbox(s)
    pad = s['k'] + 0.4
    i0 = np.maximum(np.floor((lo - pad - O) / H).astype(int), 0)
    i1 = np.minimum(np.ceil((hi + pad - O) / H).astype(int) + 1, N)
    if np.any(i1 <= i0):
        return
    axes = [O[k] + H * np.arange(i0[k], i1[k]) for k in range(3)]
    G = np.stack(np.meshgrid(*axes, indexing='ij'), -1)
    shape = G.shape[:3]
    d = sdf(s, G.reshape(-1, 3)).reshape(shape).astype(np.float32)
    sub = D[i0[0]:i1[0], i0[1]:i1[1], i0[2]:i1[2]]
    if s['op'] == 'add':
        sub[...] = smin(sub, d, s['k'])
    else:
        sub[...] = -smin(-sub, d, s['k'])

def sampleD(P):
    g = (P - O) / H
    i = np.clip(np.floor(g).astype(int), 0, N - 2)
    f = np.clip(g - i, 0, 1)
    out = np.zeros(len(P))
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out += w * D[i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz]
    return out

def surf(origin, direction, reach=20.0):
    d = nrm(direction)
    ts = np.arange(0, reach, 0.03)
    P = origin[None, :] + ts[:, None] * d[None, :]
    vals = sampleD(P)
    idx = np.nonzero(vals > 0)[0]
    if len(idx) == 0:
        return origin
    return P[idx[0]]

def gradD(P):
    e = 0.15
    g = np.stack([sampleD(P + v(e, 0, 0)) - sampleD(P - v(e, 0, 0)), sampleD(P + v(0, e, 0)) - sampleD(P - v(0, e, 0)), sampleD(P + v(0, 0, e)) - sampleD(P - v(0, 0, e))], 1)
    return g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9)

T = ['pelvis', 'spine_0', 'spine_1', 'spine_2', 'spine_3']
ell((-2.6, 0, 56.8), (5.7, 7.6, 6.8), k=1.5, bones=T, tag='torso', mirror=False)
ell((-2.2, 0, 49.2), (4.9, 6.5, 5.6), k=2.0, bones=T, tag='torso', mirror=False)
ell((-2.8, 0, 42.4), (5.0, 7.5, 4.6), k=2.0, bones=T, tag='torso', mirror=False)
ell((-3.0, 0, 61.6), (4.4, 8.6, 3.0), k=1.5, bones=T, tag='torso', mirror=False)
ell((1.3, 3.7, 59.3), (2.05, 4.5, 2.45), rotx(-14), k=0.6, bones=T, tag='torso')
ell((0.4, 6.5, 60.6), (1.7, 2.3, 2.1), rotx(-40), k=0.8, bones=T + ['clavicle_L'], tag='torso')
for z in (53.0, 50.6, 48.2):
    ell((2.05, 1.3, z), (0.7, 1.25, 1.15), k=0.55, bones=T, tag='torso')
ell((2.0, 0, 45.4), (0.75, 2.4, 1.8), k=0.8, bones=T, tag='torso', mirror=False)
ell((0.0, 5.4, 45.8), (3.0, 1.7, 3.6), rotx(-15), k=1.0, bones=T, tag='torso')
ell((-5.0, 6.2, 55.0), (2.6, 2.6, 6.6), rotx(-14), k=1.2, bones=T, tag='torso')
ell((-4.8, 0, 62.6), (2.3, 4.4, 4.4), k=1.2, bones=T + ['neck_0'], tag='torso', mirror=False)
cap((-3.2, 1.8, 68.6), (-3.6, 6.6, 63.6), 2.1, 1.4, k=1.2, bones=['spine_3', 'neck_0', 'clavicle_L'], tag='torso')
cap((-6.4, 1.3, 43.5), (-6.9, 1.4, 57.0), 1.3, 1.1, k=0.8, bones=T, tag='torso')
ell((-6.0, 3.5, 38.6), (3.0, 3.8, 4.2), k=1.0, bones=['pelvis', 'leg_upper_L'], tag='torso')
cap((-3.5, 0, 61.5), (-2.3, 0, 69.0), 3.2, 2.7, k=1.3, bones=['spine_3', 'neck_0', 'head_0'], tag='neck', mirror=False)
cap((-2.8, 2.4, 70.2), (0.2, 0.9, 63.8), 0.65, 0.5, k=0.7, bones=['neck_0', 'head_0'], tag='neck')

HB = ['head_0']
ell((-1.4, 0, 74.4), (4.7, 4.0, 4.6), k=0.8, bones=HB, tag='head', mirror=False)
ell((0.5, 0, 71.6), (2.7, 2.95, 3.1), k=1.2, bones=HB, tag='head', mirror=False)
cap((-1.4, 2.6, 70.6), (1.6, 1.2, 68.6), 1.0, 0.85, k=1.0, bones=HB, tag='head')
sph((1.95, 0, 68.7), 1.1, k=0.9, bones=HB, tag='head', mirror=False)
sph((2.0, 2.35, 72.2), 1.0, k=1.0, bones=HB, tag='head')
ell((2.4, 0, 74.6), (0.9, 2.6, 0.8), k=0.9, bones=HB, tag='head', mirror=False)
cap((3.15, 0, 73.4), (3.45, 0, 72.0), 0.35, 0.5, k=0.6, bones=HB, tag='head', mirror=False)
ell((-1.3, 3.4, 72.6), (0.8, 0.3, 1.2), k=0.6, bones=HB, tag='head')

S, E, W = J['arm_upper_L'], J['arm_lower_L'], J['hand_L']
UA = ['clavicle_L', 'arm_upper_L', 'arm_lower_L']
FA = ['arm_upper_L', 'arm_lower_L', 'hand_L']
cap((0.3, 1.2, 62.6), (-2.6, 6.8, 62.6), 0.9, 0.9, k=1.0, bones=['spine_3', 'clavicle_L'], tag='torso')
ell_on(S, E, 0.08, (-0.2, 1.3), 3.4, 2.6, 2.3, k=1.0, bones=UA, tag='delt')
ell_on(S, E, 0.1, (1.7, 0.4), 3.1, 1.8, 1.9, k=0.9, bones=UA, tag='delt')
ell_on(S, E, 0.1, (-1.8, 0.5), 3.1, 1.8, 1.9, k=0.9, bones=UA, tag='delt')
cap(S, E, 2.4, 1.85, k=1.0, bones=UA, tag='arm')
ell_on(S, E, 0.55, (1.25, -0.1), 3.7, 1.9, 1.75, k=0.8, bones=UA, tag='arm')
ell_on(S, E, 0.7, (0.4, 0.9), 2.4, 1.3, 1.3, k=0.7, bones=UA, tag='arm')
ell_on(S, E, 0.45, (-1.45, -0.5), 4.0, 1.9, 1.6, k=0.8, bones=UA, tag='arm')
ell_on(S, E, 0.35, (-1.0, 0.9), 3.2, 1.6, 1.4, k=0.8, bones=UA, tag='arm')
sph(E, 1.55, k=0.9, bones=FA, tag='arm')
cap(E, W, 2.0, 1.15, k=1.0, bones=FA, tag='arm')
ell_on(E, W, 0.22, (0.9, 0.9), 3.4, 1.5, 1.5, k=0.8, bones=FA, tag='arm')
ell_on(E, W, 0.28, (-0.4, -1.1), 3.6, 1.5, 1.5, k=0.8, bones=FA, tag='arm')
ell_on(E, W, 0.3, (-0.9, 0.6), 3.3, 1.3, 1.3, k=0.8, bones=FA, tag='arm')
cap(E + 0.66 * (W - E), E + 0.76 * (W - E), 1.62, 1.5, k=0.12, mat='leather', bones=FA, tag='glove')
cap(E + 0.74 * (W - E), W, 1.48, 1.2, k=0.3, mat='leather', bones=FA, tag='glove')

m0 = J['finger_middle_0_L']
u = nrm(m0 - W)
acr = J['finger_index_0_L'] - J['finger_pinky_0_L']
acr = nrm(acr - (acr @ u) * u)
th = np.cross(u, acr)
ell(W + 0.55 * (m0 - W), (np.linalg.norm(m0 - W) * 0.58, 1.7, 0.78), np.stack([u, acr, th], 1), k=0.5, mat='leather', bones=['hand_L'], tag='hand')
for name, r in (('index', 0.47), ('middle', 0.5), ('ring', 0.46), ('pinky', 0.39)):
    j0, j1, j2 = J['finger_%s_0_L' % name], J['finger_%s_1_L' % name], J['finger_%s_2_L' % name]
    tip = j2 + (j2 - j1) * 0.85
    meta = J['finger_%s_meta_L' % name]
    cap(meta, j0, r * 1.1, r * 1.05, k=0.35, mat='leather', bones=['hand_L', 'finger_%s_meta_L' % name, 'finger_%s_0_L' % name], tag='hand')
    cap(j0, j1, r, r * 0.95, k=0.15, mat='leather', bones=['finger_%s_0_L' % name], tag='hand')
    cap(j1, j2, r * 0.95, r * 0.9, k=0.15, mat='leather', bones=['finger_%s_1_L' % name], tag='hand')
    cap(j2, tip, r * 0.9, r * 0.8, k=0.15, mat='leather', bones=['finger_%s_2_L' % name], tag='hand')
t0j, t1j, t2j = J['finger_thumb_0_L'], J['finger_thumb_1_L'], J['finger_thumb_2_L']
cap(W + 0.2 * (m0 - W), t0j, 0.75, 0.62, k=0.4, mat='leather', bones=['hand_L', 'finger_thumb_0_L'], tag='hand')
cap(t0j, t1j, 0.6, 0.55, k=0.15, mat='leather', bones=['finger_thumb_0_L'], tag='hand')
cap(t1j, t2j, 0.55, 0.5, k=0.15, mat='leather', bones=['finger_thumb_1_L'], tag='hand')
cap(t2j, t2j + (t2j - t1j) * 0.8, 0.5, 0.44, k=0.15, mat='leather', bones=['finger_thumb_2_L'], tag='hand')

Hp, K, A, B = J['leg_upper_L'], J['leg_lower_L'], J['ankle_L'], J['ball_L']
UL = ['pelvis', 'leg_upper_L', 'leg_lower_L']
LL = ['leg_upper_L', 'leg_lower_L', 'ankle_L']
cap(Hp + v(0, 0.5, 0), K, 4.3, 2.5, k=1.3, bones=UL, tag='leg')
ell_on(Hp, K, 0.45, (2.2, 0.0), 7.0, 2.1, 2.3, k=0.9, bones=UL, tag='leg')
ell_on(Hp, K, 0.5, (0.5, 2.2), 7.2, 2.3, 2.0, k=0.9, bones=UL, tag='leg')
ell_on(Hp, K, 0.8, (1.2, -1.7), 3.3, 1.9, 1.8, k=0.8, bones=UL, tag='leg')
ell_on(Hp, K, 0.42, (-2.3, 0.3), 7.2, 2.3, 2.2, k=0.9, bones=UL, tag='leg')
ell_on(Hp, K, 0.25, (-0.2, -2.0), 5.6, 2.2, 1.8, k=1.0, bones=UL, tag='leg')
sph(K + v(0.7, 0, 0), 1.95, k=0.9, bones=LL, tag='leg')
ell(K + v(2.4, 0, 0.3), (0.5, 0.95, 1.05), k=0.4, bones=LL, tag='leg')
cap(K, A, 2.3, 1.25, k=1.0, bones=LL, tag='leg')
ell_on(K, A, 0.27, (-1.8, -0.8), 4.3, 1.9, 1.6, k=0.8, bones=LL, tag='leg')
ell_on(K, A, 0.25, (-1.7, 0.9), 4.0, 1.7, 1.5, k=0.8, bones=LL, tag='leg')
ell_on(K, A, 0.35, (1.0, 0.6), 5.2, 1.0, 0.9, k=0.7, bones=LL, tag='leg')
BT = ['leg_lower_L', 'ankle_L']
top = A + 0.42 * (K - A)
cap(A + v(-0.3, 0, -0.6), top, 1.85, 2.05, k=0.35, mat='leather', bones=BT, tag='boot')
cap(top, top + 0.045 * (K - A), 2.3, 2.25, k=0.1, mat='leather', bones=BT, tag='boot')
cap(A + v(-1.4, 0, -2.2), B + v(0.8, 0, 0.2), 2.05, 1.6, k=0.8, mat='leather', bones=['ankle_L', 'ball_L'], tag='boot')
ell(B + v(2.1, 0.1, -0.1), (1.9, 1.65, 1.3), k=0.8, mat='leather', bones=['ball_L'], tag='boot')
heel_x, toe_x = A[0] - 2.5, B[0] + 3.9
box(v((heel_x + toe_x) / 2, A[1] + 0.35, 0.5), ((toe_x - heel_x) / 2, 1.75, 0.55), rr=0.45, k=0.25, mat='leather', bones=['ankle_L', 'ball_L'], tag='sole')

body_count = len(shapes)
log("body shapes", body_count)
for s in shapes:
    apply(s)
log("body applied")

grooves = []

def groove(points, r, k=0.3):
    for a, b in zip(points[:-1], points[1:]):
        s = dict(kind='cap', p=dict(a=a, b=b, ra=r, rb=r), k=k, mat='suit', bones=[], tag='groove', op='cut')
        grooves.append(s)

def front_path(yz, inset=0.08, side=1.0):
    pts = []
    for y, z in yz:
        p = surf(v(-2.5, y, z), v(side, 0, 0))
        pts.append(p - v(side, 0, 0) * inset)
    return pts

groove(front_path([(0, 44.2), (0, 47), (0, 50), (0, 53), (0, 55.4)]), 0.2, 0.3)
for z in (51.7, 49.2, 46.7):
    groove(front_path([(-2.5, z + 0.25), (-1.2, z), (0, z - 0.1), (1.2, z), (2.5, z + 0.25)]), 0.17, 0.25)
groove(front_path([(0, 56.2), (0, 58), (0, 60), (0, 61.6)]), 0.22, 0.35)
for sg in (1, -1):
    groove(front_path([(0.6 * sg, 56.0), (2.0 * sg, 55.5), (3.6 * sg, 55.6), (5.2 * sg, 56.5), (6.2 * sg, 57.8)]), 0.25, 0.4)
    groove(front_path([(2.9 * sg, 44.3), (3.3 * sg, 47), (3.4 * sg, 50), (3.3 * sg, 53.5)], 0.05), 0.2, 0.35)
groove(front_path([(0, 44), (0, 48), (0, 52), (0, 56), (0, 60)], 0.05, -1.0), 0.28, 0.5)
for s in grooves:
    apply(s)
log("grooves applied", len(grooves))

rng = np.random.default_rng(7)

def folds(center, axis, length, reach, amp, wave, bias=None, bias_pow=1.0, seed=0):
    axis = nrm(axis)
    f = v(1, 0, 0) if abs(axis[0]) < 0.9 else v(0, 1, 0)
    f = nrm(f - (f @ axis) * axis)
    s = np.cross(axis, f)
    e = np.abs(axis) * length + reach
    lo, hi = center - e, center + e
    i0 = np.maximum(np.floor((lo - O) / H).astype(int), 0)
    i1 = np.minimum(np.ceil((hi - O) / H).astype(int) + 1, N)
    if np.any(i1 <= i0):
        return
    axes = [O[k] + H * np.arange(i0[k], i1[k]) for k in range(3)]
    G = np.stack(np.meshgrid(*axes, indexing='ij'), -1)
    sh = G.shape[:3]
    P = G.reshape(-1, 3)
    q = P - center
    t = q @ axis
    rad = q - t[:, None] * axis
    rl = np.linalg.norm(rad, axis=1)
    ang = np.arctan2(rad @ s, rad @ f)
    ks = rng.normal(size=(3, 3)) * 0.9
    ph = rng.uniform(0, 6.28, 3)
    warp = sum(np.sin(P @ ks[j] + ph[j]) for j in range(3)) / 3.0
    pat = np.sin(2 * np.pi * t / wave + 1.1 * np.sin(2 * ang + seed) + 1.6 * warp)
    pat = np.sign(pat) * np.abs(pat) ** 0.7
    fall = np.exp(-(t / length) ** 2) * np.clip(1.0 - (rl / reach) ** 4, 0, 1)
    if bias is not None:
        bd = rad / np.maximum(rl[:, None], 1e-6)
        fall = fall * np.clip(0.25 + 0.75 * (bd @ nrm(bias)), 0, 1) ** bias_pow
    sub = D[i0[0]:i1[0], i0[1]:i1[1], i0[2]:i1[2]]
    sub -= (amp * fall * pat).reshape(sh).astype(np.float32)

for side, sg in (('L', 1), ('R', -1)):
    S_, E_, W_ = J['arm_upper_' + side], J['arm_lower_' + side], J['hand_' + side]
    folds(E_, E_ - S_, 1.8, 3.2, 0.07, 0.75, bias=v(1, -0.3 * sg, 0.2), bias_pow=1.5, seed=1)
    folds(S_ + v(0.5, -1.2 * sg, -1.6), v(0.3, 0.6 * sg, -1), 1.4, 2.6, 0.05, 0.6, bias=v(0, -sg, -0.6), seed=2)
    Hs, Ks, As = J['leg_upper_' + side], J['leg_lower_' + side], J['ankle_' + side]
    folds(Ks, Ks - Hs, 2.0, 3.6, 0.07, 0.85, bias=v(-1, 0, 0), bias_pow=1.2, seed=3)
    folds(Ks + v(0.8, 0, 0.6), Ks - Hs, 1.5, 3.4, 0.04, 0.9, bias=v(1, 0, 0), bias_pow=2.0, seed=4)
    folds(Hs + v(2.2, -0.5 * sg, -0.8), v(0.3, 0.9 * sg, -0.6), 1.3, 3.0, 0.05, 0.7, bias=v(1, 0, 0), seed=5)
    folds(As + v(0.6, 0, 1.6), v(0, 0, 1), 1.2, 3.0, 0.06, 0.55, bias=v(1, 0, 0), bias_pow=1.5, seed=6)
    folds(v(-2.2, 6.2 * sg, 48.0), v(0, 0, 1), 2.6, 3.5, 0.05, 0.9, bias=v(0, sg, 0), bias_pow=1.5, seed=7)
folds(v(1.6, 0, 46.0), v(0, 0, 1), 1.0, 6.0, 0.03, 0.8, bias=v(1, 0, 0), bias_pow=2.0, seed=8)
log("folds applied")

gear = []

def gadd(kind, p, k, mat, bones, tag='gear'):
    s = dict(kind=kind, p=p, k=k, mat=mat, bones=list(bones), tag=tag, op='add')
    gear.append(s)
    return s

def strap(pts, normals, width, thick, mat, bones, k=0.05, lift=0.0):
    for i in range(len(pts) - 1):
        a, b = pts[i], pts[i + 1]
        n = nrm(normals[i] + normals[i + 1])
        t = b - a
        L = np.linalg.norm(t)
        if L < 1e-4:
            continue
        t = t / L
        n = nrm(n - (n @ t) * t)
        w = np.cross(t, n)
        c = (a + b) / 2 + n * (thick + lift)
        gadd('box', dict(c=c, h=v(L / 2 + 0.06, thick, width / 2), R=np.stack([t, n, w], 1), rr=min(thick, width / 2) * 0.6), k, mat, bones)

def ring_path(center, axis_u, axis_f, axis_s, angles, reach=15.0):
    pts, ns = [], []
    for ang in angles:
        a = math.radians(ang)
        d = math.cos(a) * axis_f + math.sin(a) * axis_s
        p = surf(center, d, reach)
        pts.append(p)
        ns.append(d)
    return pts, ns

belt_c = lambda ang: v(-2.6, 0, 42.6 - 0.5 * math.cos(math.radians(ang)))
bp, bn = [], []
angs = list(range(0, 361, 5))
for ang in angs:
    a = math.radians(ang)
    d = v(math.cos(a), math.sin(a), 0)
    p = surf(belt_c(ang), d, 14)
    bp.append(p); bn.append(d)
strap(bp, bn, 1.9, 0.3, 'belt', ['pelvis', 'spine_0'], k=0.05)
front = bp[0] + v(0.62, 0, 0)
Rb = np.stack([v(0, 1, 0), v(0, 0, 1), v(1, 0, 0)], 1)
gadd('cyl', dict(c=front + v(0.2, 0, 0), R=Rb, r=1.85, hh=0.28, rr=0.12), 0.05, 'metal', ['pelvis'])
gadd('cyl', dict(c=front + v(0.42, 0, 0), R=Rb, r=1.32, hh=0.12, rr=0.06), 0.03, 'enamel', ['pelvis'])
Rs = np.stack([nrm(v(0, 1, 1)), nrm(v(0, -1, 1)), v(1, 0, 0)], 1)
gadd('box', dict(c=front + v(0.52, 0, 0), h=v(1.25, 0.2, 0.1), R=Rs, rr=0.06), 0.03, 'metal', ['pelvis'])

for ang in (60, 100, -60, -100, 160, 200):
    a = math.radians(ang)
    d = v(math.cos(a), math.sin(a), 0)
    i = angs.index(ang % 360)
    p = bp[i]
    tng = nrm(np.cross(v(0, 0, 1), d))
    R = np.stack([tng, d, v(0, 0, 1)], 1)
    c = p + d * 1.15 + v(0, 0, -0.5)
    gadd('box', dict(c=c, h=v(1.15, 0.75, 1.25), R=R, rr=0.28), 0.06, 'nylon', ['pelvis'])
    gadd('box', dict(c=c + d * 0.62 + v(0, 0, 0.55), h=v(1.2, 0.18, 0.75), R=R, rr=0.12), 0.04, 'nylon', ['pelvis'])
    gadd('ell', dict(c=c + d * 0.82 + v(0, 0, 0.2), r=v(0.22, 0.22, 0.22), R=np.eye(3)), 0.02, 'metal', ['pelvis'])

for sg, side in ((1, 'L'), (-1, 'R')):
    Hs, Ks = J['leg_upper_' + side], J['leg_lower_' + side]
    u, f, s = frame(Hs, Ks)
    s = s * sg
    LB = ['leg_upper_' + side]
    for t in (0.36, 0.6):
        c = Hs + t * (Ks - Hs)
        pts, ns = ring_path(c, u, f, s, [a for a in range(-110, 111, 8)])
        strap(pts, ns, 0.95, 0.18, 'nylon', LB, k=0.04)
    c = Hs + 0.4 * (Ks - Hs)
    p = surf(c, s)
    R = np.stack([u, f, s], 1)
    hc = p + s * 1.05 + u * 0.4
    gadd('box', dict(c=hc, h=v(3.6, 1.7, 0.85), R=R, rr=0.4), 0.08, 'nylon', LB)
    gadd('box', dict(c=hc + s * 0.6 - u * 2.2, h=v(1.3, 1.5, 0.45), R=R, rr=0.2), 0.04, 'nylon', LB)
    gu = nrm(-u * 0.95 - f * 0.3)
    gf = nrm(f - (f @ gu) * gu)
    Rg = np.stack([gu, gf, np.cross(gu, gf)], 1)
    gadd('box', dict(c=hc - u * 4.6 - f * 0.4 + s * 0.15, h=v(1.6, 0.95, 0.55), R=Rg, rr=0.25), 0.05, 'gun', LB)
    gadd('box', dict(c=hc - u * 3.4 + f * 0.6 + s * 0.15, h=v(0.5, 0.8, 0.5), R=R, rr=0.15), 0.04, 'gun', LB)
    top_belt = bp[angs.index((75 if sg > 0 else 285))]
    top_h = hc - u * 3.4
    strap([top_belt + s * 0.2, (top_belt + top_h) / 2 + s * 0.6, top_h], [s, s, s], 0.9, 0.16, 'nylon', ['pelvis', 'leg_upper_' + side], k=0.04)

def surf_path(yz, side, lift):
    pts, ns = [], []
    for y, z in yz:
        p = surf(v(-2.6, y, z), v(side, 0, 0))
        pts.append(p)
    G = gradD(np.array(pts))
    return pts, [g for g in G]

for sg in (1, -1):
    fy = [(5.4 * sg, 63.6), (4.4 * sg, 61.6), (3.0 * sg, 59.3), (1.4 * sg, 57.0), (0, 55.3), (-1.5 * sg, 52.6), (-3.1 * sg, 49.2), (-4.4 * sg, 45.6), (-5.0 * sg, 43.6)]
    pts, ns = surf_path(fy, 1, 0)
    strap(pts, ns, 1.25, 0.2, 'nylon', T, k=0.05)
    pts, ns = surf_path(fy, -1, 0)
    strap(pts, ns, 1.25, 0.2, 'nylon', T, k=0.05)
    over = []
    for x in (2.8, 1.6, 0.2, -1.4, -3.0, -4.6, -6.2, -7.6):
        over.append(surf(v(x, 5.5 * sg, 58.0), v(0, 0, 1)))
    G = gradD(np.array(over))
    strap(over, list(G), 1.25, 0.2, 'nylon', ['spine_3', 'clavicle_' + ('L' if sg > 0 else 'R')], k=0.05)
pc = surf(v(-2.6, 0, 55.3), v(1, 0, 0))
gadd('cyl', dict(c=pc + v(0.35, 0, 0), R=Rb, r=1.0, hh=0.2, rr=0.08), 0.04, 'metal', T)
gadd('cyl', dict(c=pc + v(0.5, 0, 0), R=Rb, r=0.55, hh=0.12, rr=0.05), 0.03, 'enamel', T)
pb = surf(v(-2.6, 0, 55.3), v(-1, 0, 0))
gadd('cyl', dict(c=pb - v(0.4, 0, 0), R=Rb, r=1.1, hh=0.25, rr=0.1), 0.04, 'metal', T)

for sg in (1, -1):
    ya, za, yb, zb = 4.6 * sg, 64.0, -5.2 * sg, 43.5
    xs = [surf(v(-2.6, ya + (yb - ya) * q, za + (zb - za) * q), v(-1, 0, 0))[0] for q in np.linspace(0, 1, 24)]
    xb = min(xs) - 1.05 - (0.0 if sg > 0 else 1.0)
    p1 = v(xb, ya, za)
    p2 = v(xb, yb, zb)
    ax = nrm(p1 - p2)
    side = nrm(np.cross(ax, v(1, 0, 0)))
    nx = np.cross(side, ax)
    R = np.stack([ax, nx, side], 1)
    L = np.linalg.norm(p1 - p2)
    sb = ['spine_2', 'spine_3']
    gadd('box', dict(c=(p1 + p2) / 2, h=v(L / 2, 0.42, 0.85), R=R, rr=0.38), 0.05, 'nylon', sb)
    gadd('box', dict(c=p1 - ax * 0.9, h=v(0.9, 0.5, 0.95), R=R, rr=0.3), 0.04, 'metal', sb)
    gadd('box', dict(c=p2 + ax * 0.6, h=v(0.6, 0.46, 0.9), R=R, rr=0.3), 0.04, 'metal', sb)
    Rg = np.stack([v(0, 0, 1), v(0, 1, 0), v(1, 0, 0)], 1)
    Rd = np.stack([nx, side, ax], 1)
    gadd('cyl', dict(c=p1 + ax * 0.25, R=Rd, r=1.15, hh=0.16, rr=0.07), 0.03, 'metal', sb)
    gadd('box', dict(c=p1 + ax * 3.0, h=v(2.6, 0.48, 0.42), R=R, rr=0.38), 0.04, 'wrap', sb)
    gadd('ell', dict(c=p1 + ax * 5.85, r=v(0.6, 0.55, 0.55), R=R), 0.04, 'metal', sb)

log("gear shapes", len(gear))
for s in gear:
    apply(s)
log("gear applied")

kids = {}
for bb in arm.data.bones:
    if bb.parent and 'TWIST' not in bb.name and bb.name not in ('eye_target', 'eyeball_l', 'eyeball_r', 'jiggle_primary', 'scap_AIMUP', 'scap_R_AIMAT', 'scap_L_AIMAT', 'scapula_L', 'scapula_R', 'head_0_TWIST'):
        kids.setdefault(bb.parent.name, []).append(bb.name)

def bone_end(n):
    c = kids.get(n, [])
    if c:
        return np.mean([J[k] for k in c], axis=0)
    return J[n] + v(0, 0, 3.0) if n == 'head_0' else J[n]

def seg_gap(n, point):
    a, b = J[n], bone_end(n)
    ab = b - a
    t = 0.0 if ab @ ab < 1e-9 else float(np.clip((point - a) @ ab / (ab @ ab), 0, 1))
    return float(np.linalg.norm(point - (a + t * ab)))

skip_bones = ('root_motion', 'wpn', 'wpnPivot', 'eye_target', 'jiggle_primary', 'eyeball_l', 'eyeball_r', 'scap_AIMUP', 'scap_R_AIMAT', 'scap_L_AIMAT', 'scapula_L', 'scapula_R')

def anchor(s, point):
    names = [b for b in s['bones'] if b in J]
    if not names:
        names = [n for n in J if 'TWIST' not in n and n not in skip_bones]
    return min(names, key=lambda n: seg_gap(n, point))

def rel(name, point):
    d = point - J[name]
    return "%s %.4f %.4f %.4f" % (name, d[0], d[1], d[2])

def emit(s):
    p = s['p']; kind = s['kind']
    head = "cut " if s['op'] == 'cut' else ""
    if kind == 'cap':
        b0 = anchor(s, p['a'])
        b1 = anchor(s, p['b'])
        return "%scapsule %s %s %.4f %.4f %.4f" % (head, rel(b0, p['a']), rel(b1, p['b']), p['ra'], p['rb'], s['k'])
    if kind in ('ell', 'box', 'cyl'):
        R = p['R']
        if kind == 'cyl':
            r = (p['r'], p['r'], p['hh'])
            word, rr = 'ellipsoid', 0.0
        elif kind == 'ell':
            r = tuple(p['r'])
            word, rr = 'ellipsoid', 0.0
        else:
            r = tuple(p['h'])
            word, rr = 'box', p['rr']
        b0 = anchor(s, p['c'])
        x, y = R[:, 0], R[:, 1]
        return "%s%s %s %.4f %.4f %.4f %.4f %.4f frame %.5f %.5f %.5f %.5f %.5f %.5f" % (head, word, rel(b0, p['c']), r[0], r[1], r[2], rr, s['k'], x[0], x[1], x[2], y[0], y[1], y[2])
    raise ValueError(kind)

spec = ["cell %s" % os.environ.get("VEX_CELL", "0.18"), "blend 0.8", "falloff 1.2", "smooth 1"]
spec += [emit(s) for s in shapes]
spec += [emit(s) for s in gear]
def gear_gap(point):
    return min(float(sdf(g, point[None, :])[0]) for g in gear)

kept = [s for s in grooves if gear_gap((s['p']['a'] + s['p']['b']) / 2) > 0.9 and gear_gap(s['p']['a']) > 0.6 and gear_gap(s['p']['b']) > 0.6]
spec += [emit(s) for s in kept]
with open(os.path.join(OUT, "vex_body.txt"), "w", newline="\n") as fh:
    fh.write("\n".join(spec))
log("spec written", len(spec), "grooves kept", len(kept), "of", len(grooves))

def hx(name):
    return "%02x%02x%02x" % MAT[name][0]

def pt(p):
    return "model %.4f %.4f %.4f" % (p[0], p[1], p[2])

paint = ["fill %s" % hx('suit'), "mask bone pelvis spine_0 spine_1 spine_2 spine_3", "mask and band z 40.6 60.6 0.25"]
for sg in (1, -1):
    paint.append("plane %s model 0 %.3f 45 0 %.4f -0.0665 0.12" % (hx('panel'), 4.8 * sg, 0.9978 * sg))
for side, sg in (('L', 1), ('R', -1)):
    S_, E_, W_ = J['arm_upper_' + side], J['arm_lower_' + side], J['hand_' + side]
    up = nrm(v(0, 0.45 * sg, 1))
    paint += ["mask bone clavicle_%s arm_upper_%s" % (side, side), "plane %s %s %.4f %.4f %.4f 0.12" % (hx('panel'), pt(S_ + v(0, 0, -0.9)), up[0], up[1], up[2])]
    for names, a2, b2, off in (('arm_upper_%s arm_lower_%s' % (side, side), S_, W_, 0.95), ('leg_upper_%s leg_lower_%s' % (side, side), J['leg_upper_' + side], J['ankle_' + side], 1.9)):
        u_, f_, s_ = frame(a2, b2)
        s_ = s_ * sg
        mid = (a2 + b2) / 2 + s_ * off
        paint += ["mask bone %s" % names, "plane %s %s %.4f %.4f %.4f 0.1" % (hx('panel'), pt(mid), s_[0], s_[1], s_[2])]
    paint += ["mask none", "capsule %s %s %s 3.0 0.06" % (hx('leather'), pt(E_ + 0.66 * (W_ - E_)), pt(W_ + (W_ - E_) * 0.2))]
    Kx, Ax = J['leg_lower_' + side], J['ankle_' + side]
    paint += ["capsule %s %s %s 3.3 0.06" % (hx('leather'), pt(Ax + v(0, 0, -6)), pt(Ax + 0.43 * (Kx - Ax)))]
paint += ["mask none", "bone %s hand_L+ hand_R+ ankle_L+ ankle_R+" % hx('leather'), "mask bone ankle_L+ ankle_R+", "band 0b0b0c z -2 0.95 0.05", "mask none"]

def gear_paint(g):
    p = g['p']; col = hx(g['mat'])
    if g['kind'] == 'cap':
        return "capsule %s %s %s %.3f 0.05" % (col, pt(p['a']), pt(p['b']), max(p['ra'], p['rb']) + 0.12)
    R = p['R']
    h = np.array(p['r'] if g['kind'] == 'ell' else (p['h'] if g['kind'] == 'box' else (p['r'], p['r'], p['hh'])), dtype=float)
    i = int(np.argmax(h))
    rest = max(h[j] for j in range(3) if j != i)
    along = max(h[i] - rest, 0.0)
    a = p['c'] - R[:, i] * along
    b = p['c'] + R[:, i] * along
    return "capsule %s %s %s %.3f 0.05" % (col, pt(a), pt(b), rest + 0.12)

def volume(g):
    p = g['p']
    if g['kind'] == 'cap':
        return np.linalg.norm(p['a'] - p['b']) * max(p['ra'], p['rb']) ** 2
    h = p['r'] if g['kind'] == 'ell' else (p['h'] if g['kind'] == 'box' else (p['r'], p['r'], p['hh']))
    return float(np.prod(h))

for g in sorted(gear, key=volume, reverse=True):
    paint.append(gear_paint(g))
paint.append("project x")
for sg in (1, -1):
    for c, major, minor, ang, col in ((v(3.1, 1.45 * sg, 73.25), 1.75, 1.25, -28, hx('panel')), (v(3.1, 1.6 * sg, 73.35), 1.08, 0.6, -22, hx('lens'))):
        a = math.radians(ang * sg)
        d = v(0, math.cos(a), math.sin(a))
        paint.append("capsule %s %s %s %.3f 0.04" % (col, pt(c - d * (major - minor)), pt(c + d * (major - minor)), minor))
paint += ["project off", "mask bone pelvis spine_0 spine_1 spine_2 spine_3 neck_0 clavicle_L clavicle_R arm_upper_L arm_upper_R arm_lower_L arm_lower_R leg_upper_L leg_upper_R leg_lower_L leg_lower_R head_0", "relief pattern hex 0.32 0.08 0.012", "relief noise 0.15 0.006", "mask none", "grime 2a0608 0.35 2.5", "occlusion 0.7 24 6", "save build/showcase/vex-suit.png"]
with open(os.path.join(OUT, "vex_paint.txt"), "w", newline="\n") as fh:
    fh.write("\n".join(paint))
log("paint written", len(paint))

dens = np.clip(0.5 - D / 0.6, 0.0, 1.0).astype(np.float32)
grid = vdb.FloatGrid()
grid.background = 0.0
grid.copyFromArray(dens, ijk=(0, 0, 0), tolerance=1e-4)
grid.name = 'density'
grid.gridClass = vdb.GridClass.FOG_VOLUME if hasattr(vdb, 'GridClass') else grid.gridClass
grid.transform = vdb.createLinearTransform([[H, 0, 0, 0], [0, H, 0, 0], [0, 0, H, 0], [O[0], O[1], O[2], 1]])
path = os.path.join(OUT, "vex.vdb")
vdb.write(path, grids=[grid])
del dens
log("vdb written")

vol = bpy.data.volumes.new("vexvol")
vol.filepath = path
vob = bpy.data.objects.new("vexvol", vol)
bpy.context.scene.collection.objects.link(vob)
me = bpy.data.meshes.new("vexbase")
mob = bpy.data.objects.new("Vex", me)
bpy.context.scene.collection.objects.link(mob)
mod = mob.modifiers.new("v2m", 'VOLUME_TO_MESH')
mod.object = vob
mod.grid_name = 'density'
mod.threshold = 0.5
mod.resolution_mode = 'GRID'
mod.adaptivity = 0.0
mod.use_smooth_shade = True
bpy.context.view_layer.objects.active = mob
mob.select_set(True)
bpy.ops.object.modifier_apply(modifier="v2m")
log("meshed", len(mob.data.vertices), len(mob.data.polygons))
bpy.data.objects.remove(vob)

target = 460000
tris = sum(len(p.vertices) - 2 for p in mob.data.polygons)
vg = mob.vertex_groups.new(name="dec")
coarse = [vv.index for vv in mob.data.vertices if not (vv.co.z > 66.0 and vv.co.x > -1.0)]
vg.add(coarse, 1.0, 'REPLACE')
dec = mob.modifiers.new("dec", 'DECIMATE')
dec.ratio = min(1.0, target / tris)
dec.vertex_group = "dec"
dec.vertex_group_factor = 1.0
bpy.ops.object.modifier_apply(modifier="dec")
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.quads_convert_to_tris()
bpy.ops.object.mode_set(mode='OBJECT')
bpy.ops.object.shade_smooth()
log("decimated", len(mob.data.vertices), len(mob.data.polygons))

me = mob.data
nv = len(me.vertices)
V = np.zeros(nv * 3); me.vertices.foreach_get('co', V); V = V.reshape(-1, 3)
Nn = np.zeros(nv * 3); me.vertices.foreach_get('normal', Nn); Nn = Nn.reshape(-1, 3)

allshapes = [s for s in shapes] + gear
best = np.full(nv, 1e9)
owner = np.full(nv, -1)
dist = []
for i, s in enumerate(allshapes):
    lo, hi = bbox(s)
    m = np.all((V > lo - 1.5) & (V < hi + 1.5), axis=1)
    idx = np.nonzero(m)[0]
    d = np.full(nv, 1e9)
    if len(idx):
        d[idx] = sdf(s, V[idx])
    dist.append(idx)
    better = d < best
    best[better] = d[better]
    owner[better] = i
    s['_d'] = (idx, d[idx])
log("owners")

bone_names = [b.name for b in arm.data.bones]
seg = {}
def setseg(name, a, b):
    seg[name] = (a, b)
for side in ('L', 'R'):
    setseg('clavicle_' + side, J['clavicle_' + side], J['arm_upper_' + side])
    setseg('arm_upper_' + side, J['arm_upper_' + side], J['arm_lower_' + side])
    setseg('arm_lower_' + side, J['arm_lower_' + side], J['hand_' + side])
    setseg('hand_' + side, J['hand_' + side], J['finger_middle_0_' + side])
    for f in ('index', 'middle', 'ring', 'pinky'):
        ch = [J['finger_%s_meta_%s' % (f, side)], J['finger_%s_0_%s' % (f, side)], J['finger_%s_1_%s' % (f, side)], J['finger_%s_2_%s' % (f, side)]]
        ch.append(ch[3] + (ch[3] - ch[2]) * 0.85)
        for k, nm in enumerate(('meta', '0', '1', '2')):
            setseg('finger_%s_%s_%s' % (f, nm, side), ch[k], ch[k + 1])
    ch = [J['finger_thumb_0_' + side], J['finger_thumb_1_' + side], J['finger_thumb_2_' + side]]
    ch.append(ch[2] + (ch[2] - ch[1]) * 0.8)
    for k in range(3):
        setseg('finger_thumb_%d_%s' % (k, side), ch[k], ch[k + 1])
    setseg('leg_upper_' + side, J['leg_upper_' + side], J['leg_lower_' + side])
    setseg('leg_lower_' + side, J['leg_lower_' + side], J['ankle_' + side])
    setseg('ankle_' + side, J['ankle_' + side], J['ball_' + side])
    setseg('ball_' + side, J['ball_' + side], J['ball_' + side] + v(3.0, 0, 0))
setseg('pelvis', J['pelvis'] - v(0, 0, 3), J['spine_0'])
setseg('spine_0', J['spine_0'], J['spine_1'])
setseg('spine_1', J['spine_1'], J['spine_2'])
setseg('spine_2', J['spine_2'], J['spine_3'])
setseg('spine_3', J['spine_3'], J['neck_0'])
setseg('neck_0', J['neck_0'], J['head_0'])
setseg('head_0', J['head_0'], J['head_0'] + v(0, 0, 7))

def segdist(P, a, b):
    ba = b - a; pa = P - a
    t = np.clip(pa @ ba / (ba @ ba), 0, 1)
    return np.linalg.norm(pa - t[:, None] * ba, axis=1)

W8 = {}
cand = {}
near = 0.9
for i, s in enumerate(allshapes):
    idx, d = s['_d']
    if len(idx) == 0 or not s['bones']:
        continue
    sel = d < best[idx] + near
    for b in s['bones']:
        cand.setdefault(b, set()).update(idx[sel].tolist())
for b, ids in cand.items():
    if b not in seg:
        continue
    ids = np.array(sorted(ids))
    a, c = seg[b]
    dd = segdist(V[ids], a, c)
    W8[b] = (ids, 1.0 / np.maximum(dd, 0.3) ** 4)
tot = np.zeros(nv)
for b, (ids, w) in W8.items():
    tot[ids] += w
for o in list(mob.vertex_groups):
    mob.vertex_groups.remove(o)
for b, (ids, w) in W8.items():
    wn = w / np.maximum(tot[ids], 1e-12)
    keep = wn > 0.02
    g = mob.vertex_groups.new(name=b)
    for vid, ww in zip(ids[keep].tolist(), wn[keep].tolist()):
        g.add([vid], ww, 'REPLACE')
log("weights", len(W8))

mats = list(MAT.keys())
mid = np.array([mats.index(allshapes[o]['mat']) if o >= 0 else 0 for o in owner])
tags = np.array([allshapes[o]['tag'] if o >= 0 else '' for o in owner])

def sstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)

suit = mid == mats.index('suit')
panel = np.zeros(nv)
yabs = np.abs(V[:, 1]); ny = Nn[:, 1] * np.sign(V[:, 1] + 1e-9)
torso = (tags == 'torso') | (tags == 'neck')
zb = np.floor(V[:, 2] * 2).astype(int)
hw = np.zeros(nv)
for zz in np.unique(zb[torso]):
    m = torso & (zb == zz)
    hw[zb == zz] = np.abs(V[m, 1]).max()
rel = yabs / np.maximum(hw, 1e-3)
panel = np.maximum(panel, torso * sstep(0.74, 0.77, rel) * (V[:, 0] > -4.5 - 0.0 * rel) * sstep(40.5, 41.5, V[:, 2]) * (1 - sstep(60.0, 61.0, V[:, 2])))
def radial(P, a, b):
    u = nrm(b - a)
    q = P - a
    q = q - (q @ u)[:, None] * u
    return q / np.maximum(np.linalg.norm(q, axis=1, keepdims=True), 1e-9)

for side, sg in (('L', 1), ('R', -1)):
    a, b = J['arm_upper_' + side], J['arm_lower_' + side]
    u, f, s = frame(a, b)
    s = s * sg
    m = (tags == 'delt') & (np.sign(V[:, 1]) == sg)
    rd = V - (a + v(0, 0, -1.0))
    rd = rd / np.maximum(np.linalg.norm(rd, axis=1, keepdims=True), 1e-9)
    panel = np.maximum(panel, m * sstep(0.35, 0.42, rd @ nrm(v(0, 0.45 * sg, 1))))
    for a2, b2 in ((J['arm_upper_' + side], J['arm_lower_' + side]), (J['arm_lower_' + side], J['hand_' + side])):
        u, f, s = frame(a2, b2)
        m = ((tags == 'arm') | (tags == 'delt')) & (np.sign(V[:, 1]) == sg)
        t = np.clip((V - a2) @ (b2 - a2) / ((b2 - a2) @ (b2 - a2)), -0.2, 1.2)
        m = m & (t >= 0) & (t <= 1)
        panel = np.maximum(panel, m * sstep(0.5, 0.56, radial(V, a2, b2) @ (s * sg)))
    for a2, b2 in ((J['leg_upper_' + side], J['leg_lower_' + side]), (J['leg_lower_' + side], J['ankle_' + side])):
        u, f, s = frame(a2, b2)
        m = (tags == 'leg') & (np.sign(V[:, 1]) == sg)
        t = np.clip((V - a2) @ (b2 - a2) / ((b2 - a2) @ (b2 - a2)), -0.2, 1.2)
        m = m & (t >= -0.05) & (t <= 1.05)
        panel = np.maximum(panel, m * sstep(0.6, 0.66, radial(V, a2, b2) @ (s * sg)))
head = (tags == 'head')
lens = np.zeros(nv)
for sg in (1, -1):
    c = v(3.1, 1.45 * sg, 73.25)
    q = V[:, 1:] - c[1:]
    a = math.radians(-28 * sg)
    q1 = q[:, 0] * math.cos(a) - q[:, 1] * math.sin(a)
    q2 = q[:, 0] * math.sin(a) + q[:, 1] * math.cos(a)
    rr = (q1 / 1.75) ** 2 + (q2 / (1.25 + 0.25 * (q2 < 0))) ** 2
    panel = np.maximum(panel, head * (V[:, 0] > 0.8) * (1 - sstep(0.9, 0.97, rr)))
    c2 = v(3.1, 1.6 * sg, 73.35)
    q = V[:, 1:] - c2[1:]
    a = math.radians(-22 * sg)
    q1 = q[:, 0] * math.cos(a) - q[:, 1] * math.sin(a)
    q2 = q[:, 0] * math.sin(a) + q[:, 1] * math.cos(a)
    lr = (q1 / 1.08) ** 2 + (q2 / (0.62 + 0.18 * (q2 < 0) - 0.12 * (q1 * sg < 0))) ** 2
    lens = np.maximum(lens, head * (V[:, 0] > 1.2) * (1 - sstep(0.92, 0.98, lr)))
panel = panel * suit
seam = np.clip(1 - np.abs(panel - 0.5) * 2.4, 0, 1) * suit
seam = np.maximum(seam, (tags == 'head') * np.clip(1 - np.abs(V[:, 1]) / 0.09, 0, 1) * (V[:, 2] > 69.0) * suit * 0.8)
seam = np.maximum(seam, (tags == 'torso') * np.clip(1 - np.abs(V[:, 1]) / 0.08, 0, 1) * (V[:, 0] < -5.0) * suit * 0.6)

cols = np.zeros((nv, 4)); rough = np.zeros(nv); metal = np.zeros(nv); fab = np.zeros(nv)
for i, name in enumerate(mats):
    (r, g, b), ro, me_, fa = MAT[name]
    lin = np.array([((c / 255.0 + 0.055) / 1.055) ** 2.4 if c / 255.0 > 0.04045 else c / 255.0 / 12.92 for c in (r, g, b)])
    m = mid == i
    cols[m, :3] = lin; cols[m, 3] = 1; rough[m] = ro; metal[m] = me_; fab[m] = fa
pc_ = MAT['panel'][0]
plin = np.array([((c / 255.0 + 0.055) / 1.055) ** 2.4 for c in pc_])
cols[:, :3] = cols[:, :3] * (1 - panel[:, None]) + plin[None, :] * panel[:, None]
rough = rough * (1 - panel) + 0.82 * panel
llin = np.array([((c / 255.0 + 0.055) / 1.055) ** 2.4 for c in MAT['lens'][0]])
cols[:, :3] = cols[:, :3] * (1 - lens[:, None]) + llin[None, :] * lens[:, None]
rough = rough * (1 - lens) + 0.18 * lens
fab = fab * (1 - lens)
seam = np.maximum(seam, np.clip(1 - np.abs(lens - 0.5) * 2.4, 0, 1) * 0.0)

def attr(name, typ, dom, data, field):
    a = me.attributes.new(name=name, type=typ, domain=dom)
    a.data.foreach_set(field, data.ravel().astype(np.float32))

me.color_attributes.new(name="col", type='FLOAT_COLOR', domain='POINT')
me.color_attributes["col"].data.foreach_set('color', cols.ravel().astype(np.float32))
attr('rough', 'FLOAT', 'POINT', rough, 'value')
attr('metal', 'FLOAT', 'POINT', metal, 'value')
attr('fab', 'FLOAT', 'POINT', fab, 'value')
attr('seam', 'FLOAT', 'POINT', seam, 'value')
attr('panel', 'FLOAT', 'POINT', panel, 'value')
attr('kind', 'FLOAT', 'POINT', mid.astype(float), 'value')
log("attributes")

mob.parent = arm
am = mob.modifiers.new("arm", 'ARMATURE')
am.object = arm
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "vex_mesh.blend"))
log("saved")