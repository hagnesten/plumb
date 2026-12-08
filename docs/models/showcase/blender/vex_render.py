import bpy, sys, os, math
import bmesh
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
OUT = args[0]
blend = args[1]
views = args[2].split(",")
res = args[3].split("x")
samples = int(args[4])
theme = args[5] if len(args) > 5 else "dark"
pose = args[6] if len(args) > 6 else ""

bpy.ops.wm.open_mainfile(filepath=os.path.join(OUT, blend))
sc = bpy.context.scene
vex = bpy.data.objects["Vex"]
arm = vex.parent
if arm.animation_data:
    arm.animation_data.action = None
for pbn in arm.pose.bones:
    pbn.location = (0, 0, 0)
    pbn.rotation_quaternion = (1, 0, 0, 0)
    pbn.rotation_euler = (0, 0, 0)
    pbn.scale = (1, 1, 1)
arm.data.pose_position = 'REST'

def node(nt, kind, loc, **kw):
    n = nt.nodes.new(kind)
    n.location = loc
    for k, v in kw.items():
        setattr(n, k, v)
    return n

def suit_material():
    m = bpy.data.materials.new("VexSuit")
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = node(nt, 'ShaderNodeOutputMaterial', (900, 0))
    bsdf = node(nt, 'ShaderNodeBsdfPrincipled', (600, 0))
    nt.links.new(bsdf.outputs[0], out.inputs[0])
    col = node(nt, 'ShaderNodeAttribute', (-600, 300), attribute_name="col")
    ro = node(nt, 'ShaderNodeAttribute', (-600, 100), attribute_name="rough")
    me = node(nt, 'ShaderNodeAttribute', (-600, -50), attribute_name="metal")
    fa = node(nt, 'ShaderNodeAttribute', (-600, -200), attribute_name="fab")
    se = node(nt, 'ShaderNodeAttribute', (-600, -350), attribute_name="seam")
    pa = node(nt, 'ShaderNodeAttribute', (-600, -500), attribute_name="panel")
    tc = node(nt, 'ShaderNodeTexCoord', (-1000, -600))
    vor = node(nt, 'ShaderNodeTexVoronoi', (-700, -700), feature='F1')
    vor.inputs['Scale'].default_value = 7.0
    vor.inputs['Randomness'].default_value = 0.85
    nt.links.new(tc.outputs['Object'], vor.inputs['Vector'])
    quilt = node(nt, 'ShaderNodeMapRange', (-450, -700))
    quilt.inputs['From Min'].default_value = 0.0
    quilt.inputs['From Max'].default_value = 0.6
    quilt.inputs['To Min'].default_value = 1.0
    quilt.inputs['To Max'].default_value = 0.0
    quilt.interpolation_type = 'SMOOTHSTEP'
    nt.links.new(vor.outputs['Distance'], quilt.inputs['Value'])
    weave = node(nt, 'ShaderNodeTexNoise', (-700, -950))
    weave.inputs['Scale'].default_value = 90.0
    weave.inputs['Detail'].default_value = 4.0
    nt.links.new(tc.outputs['Object'], weave.inputs['Vector'])
    big = node(nt, 'ShaderNodeTexNoise', (-700, -1150))
    big.inputs['Scale'].default_value = 0.6
    nt.links.new(tc.outputs['Object'], big.inputs['Vector'])
    h1 = node(nt, 'ShaderNodeMath', (-250, -700), operation='MULTIPLY')
    nt.links.new(quilt.outputs[0], h1.inputs[0])
    nt.links.new(fa.outputs['Fac'], h1.inputs[1])
    h2 = node(nt, 'ShaderNodeMath', (-250, -900), operation='MULTIPLY_ADD')
    nt.links.new(weave.outputs['Fac'], h2.inputs[0])
    h2.inputs[1].default_value = 0.35
    nt.links.new(h1.outputs[0], h2.inputs[2])
    sm = node(nt, 'ShaderNodeMath', (-250, -1050), operation='MULTIPLY')
    nt.links.new(se.outputs['Fac'], sm.inputs[0])
    sm.inputs[1].default_value = -0.5
    h3 = node(nt, 'ShaderNodeMath', (-50, -900), operation='ADD')
    nt.links.new(h2.outputs[0], h3.inputs[0])
    nt.links.new(sm.outputs[0], h3.inputs[1])
    bump = node(nt, 'ShaderNodeBump', (300, -500))
    bump.inputs['Strength'].default_value = 0.22
    bump.inputs['Distance'].default_value = 0.04
    nt.links.new(h3.outputs[0], bump.inputs['Height'])
    nt.links.new(bump.outputs[0], bsdf.inputs['Normal'])
    dark = node(nt, 'ShaderNodeMix', (100, 300), data_type='RGBA', blend_type='MULTIPLY')
    dark.inputs['Factor'].default_value = 1.0
    nt.links.new(col.outputs['Color'], dark.inputs[6])
    shade = node(nt, 'ShaderNodeMapRange', (-150, 450))
    shade.inputs['From Min'].default_value = 0.0
    shade.inputs['From Max'].default_value = 1.0
    shade.inputs['To Min'].default_value = 0.9
    shade.inputs['To Max'].default_value = 1.04
    nt.links.new(big.outputs['Fac'], shade.inputs['Value'])
    shq = node(nt, 'ShaderNodeMapRange', (-150, 250))
    shq.inputs['From Min'].default_value = 0.0
    shq.inputs['From Max'].default_value = 1.0
    shq.inputs['To Min'].default_value = 0.94
    shq.inputs['To Max'].default_value = 1.0
    nt.links.new(quilt.outputs[0], shq.inputs['Value'])
    mul = node(nt, 'ShaderNodeMath', (0, 450), operation='MULTIPLY')
    nt.links.new(shade.outputs[0], mul.inputs[0])
    nt.links.new(shq.outputs[0], mul.inputs[1])
    cmb = node(nt, 'ShaderNodeCombineColor', (50, 600))
    for i in range(3):
        nt.links.new(mul.outputs[0], cmb.inputs[i])
    nt.links.new(cmb.outputs[0], dark.inputs[7])
    nt.links.new(dark.outputs[2], bsdf.inputs['Base Color'])
    nt.links.new(ro.outputs['Fac'], bsdf.inputs['Roughness'])
    nt.links.new(me.outputs['Fac'], bsdf.inputs['Metallic'])
    sw = node(nt, 'ShaderNodeMath', (300, -200), operation='MULTIPLY')
    nt.links.new(fa.outputs['Fac'], sw.inputs[0])
    sw.inputs[1].default_value = 0.22
    nt.links.new(sw.outputs[0], bsdf.inputs['Sheen Weight'])
    bsdf.inputs['Sheen Roughness'].default_value = 0.6
    return m

vex.data.materials.clear()
vex.data.materials.append(suit_material())

light = theme == "light"
bg = (0.62, 0.62, 0.64) if light else (0.055, 0.055, 0.06)
w = sc.world or bpy.data.worlds.new("w")
sc.world = w
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (*bg, 1)
w.node_tree.nodes["Background"].inputs[1].default_value = 0.35 if light else 0.25

def cyclorama():
    bm = bmesh.new()
    prof = []
    for d in range(-600, 81, 40):
        prof.append((d, 0.0))
    for i in range(1, 17):
        a = -math.pi / 2 + i * (math.pi / 2) / 16
        prof.append((80 + 160 * math.cos(a), 160 + 160 * math.sin(a)))
    prof.append((240, 700))
    rows = []
    for yy in (-700, 700):
        rows.append([bm.verts.new((d, yy, z)) for d, z in prof])
    for i in range(len(prof) - 1):
        bm.faces.new((rows[0][i], rows[0][i + 1], rows[1][i + 1], rows[1][i]))
    me = bpy.data.meshes.new("cyc")
    bm.to_mesh(me)
    ob = bpy.data.objects.new("cyc", me)
    sc.collection.objects.link(ob)
    for p in me.polygons:
        p.use_smooth = True
    m = bpy.data.materials.new("cyc")
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    c = (0.5, 0.5, 0.52) if light else (0.035, 0.035, 0.038)
    b.inputs['Base Color'].default_value = (*c, 1)
    b.inputs['Roughness'].default_value = 0.5
    me.materials.append(m)
    return ob

cyc = cyclorama()

def area(name, loc, size, power, color=(1, 1, 1)):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.shape = 'RECTANGLE'
    ld.size = size[0]
    ld.size_y = size[1]
    ld.energy = power
    ld.color = color
    ob = bpy.data.objects.new(name, ld)
    sc.collection.objects.link(ob)
    ob.location = loc
    d = Vector((0, 0, 42)) - Vector(loc)
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    return ob

key = area("key", (150, 110, 150), (170, 200), 6.5e5, (1.0, 0.96, 0.9))
fill = area("fill", (130, -170, 70), (200, 200), 3.0e5, (0.88, 0.93, 1.0))
rim = area("rim", (-160, -60, 140), (40, 140), 7.0e5, (1.0, 1.0, 1.0))
rim2 = area("rim2", (-140, 120, 110), (40, 120), 3.5e5, (1.0, 0.95, 0.92))

cam_data = bpy.data.cameras.new("cam")
cam = bpy.data.objects.new("cam", cam_data)
sc.collection.objects.link(cam)
sc.camera = cam
cam_data.sensor_fit = 'VERTICAL'
cam_data.sensor_height = 24

sc.render.engine = 'CYCLES'
sc.cycles.samples = samples
sc.cycles.use_denoising = True
try:
    prefs = bpy.context.preferences.addons['cycles'].preferences
    prefs.compute_device_type = 'OPTIX'
    prefs.get_devices()
    for d in prefs.devices:
        d.use = d.type in ('OPTIX', 'CPU')
    sc.cycles.device = 'GPU'
except Exception as e:
    print("VEXR gpu", e)
sc.render.resolution_x = int(res[0])
sc.render.resolution_y = int(res[1])
sc.render.resolution_percentage = 100
sc.view_settings.view_transform = 'Khronos PBR Neutral'
try:
    sc.view_settings.look = 'AgX - Medium High Contrast'
except Exception:
    pass
sc.render.image_settings.file_format = 'PNG'

from mathutils import Matrix

def upd():
    bpy.context.view_layer.update()

def rotw(name, axis, deg):
    upd()
    pb = arm.pose.bones[name]
    h = pb.head.copy()
    ax = Vector(axis).normalized()
    pb.matrix = Matrix.Translation(h) @ Matrix.Rotation(math.radians(deg), 4, ax) @ Matrix.Translation(-h) @ pb.matrix
    upd()

def head_of(name):
    return arm.matrix_world @ arm.pose.bones[name].head

def place_knife():
    bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "karambit.glb"))
    kn = [o for o in bpy.context.selected_objects if o.type == 'MESH' and o.name.startswith("Mesh")][0]
    mw = kn.matrix_world.copy()
    kn.parent = None
    kn.matrix_world = mw
    for o in list(bpy.data.objects):
        if o not in (kn, vex, arm, cyc, cam) and o.type in ('ARMATURE', 'MESH') and o.name not in ("cyc",):
            bpy.data.objects.remove(o)
    for m in kn.modifiers:
        kn.modifiers.remove(m)
    bpy.context.view_layer.objects.active = kn
    kn.select_set(True)
    me = kn.data
    me.transform(mw)
    kn.matrix_world = Matrix.Identity(4)
    ring = [v.co for v in me.vertices if v.co.z < -3.2]
    rc = sum(ring, Vector()) / max(len(ring), 1)
    mat = bpy.data.materials.new("Redline")
    mat.use_nodes = True
    nt = mat.node_tree
    b = nt.nodes["Principled BSDF"]
    tex = nt.nodes.new('ShaderNodeTexImage')
    tex.image = bpy.data.images.load(os.path.join(OUT, "redline-texture.png"))
    nt.links.new(tex.outputs['Color'], b.inputs['Base Color'])
    b.inputs['Roughness'].default_value = 0.28
    b.inputs['Metallic'].default_value = 0.85
    me.materials.clear()
    me.materials.append(mat)
    i0, p0, m0 = head_of("finger_index_0_R"), head_of("finger_pinky_0_R"), head_of("finger_middle_0_R")
    w = head_of("hand_R")
    zc = (p0 - i0).normalized()
    fw = (m0 - w).normalized()
    xc = (fw - zc * fw.dot(zc)).normalized()
    yc = zc.cross(xc)
    R = Matrix((xc, yc, zc)).transposed().to_4x4()
    grip = i0 + (m0 - w).normalized() * -0.9 + xc * -0.2
    kn.matrix_world = Matrix.Translation(grip) @ R @ Matrix.Translation(-rc) @ Matrix.Rotation(math.radians(KNIFE_ROLL), 4, 'Z')
    return kn

KNIFE_ROLL = float(os.environ.get("KNIFE_ROLL", "0"))

if pose == "walk":
    arm.data.pose_position = 'POSE'
    X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
    rotw("pelvis", Z, -6)
    rotw("spine_1", Z, 4)
    rotw("spine_2", Z, 4)
    rotw("spine_3", Y, 4)
    rotw("spine_0", Y, 3)
    rotw("head_0", Z, -10)
    rotw("head_0", Y, 5)
    rotw("leg_upper_R", Y, -24)
    rotw("leg_lower_R", Y, 6)
    rotw("ankle_R", Y, 4)
    rotw("leg_upper_L", Y, 16)
    rotw("leg_lower_L", Y, 26)
    rotw("ankle_L", Y, -14)
    rotw("ball_L", Y, -22)
    rotw("arm_upper_L", X, -21)
    rotw("arm_upper_L", Y, -22)
    rotw("arm_lower_L", Y, -24)
    rotw("arm_upper_R", X, 27)
    rotw("arm_upper_R", Y, 8)
    rotw("arm_lower_R", Y, -12)
    for f in ("index", "middle", "ring", "pinky"):
        for seg, deg in (("0", 55), ("1", 65), ("2", 45)):
            nm = "finger_%s_%s_R" % (f, seg)
            pb = arm.pose.bones[nm]
            upd()
            ax = (arm.matrix_world @ (head_of("finger_index_0_R") - head_of("finger_pinky_0_R"))).normalized()
            rotw(nm, ax, deg)
        for seg, deg in (("0", 14), ("1", 18), ("2", 12)):
            nm = "finger_%s_%s_L" % (f, seg)
            ax = (head_of("finger_index_0_L") - head_of("finger_pinky_0_L")).normalized()
            rotw(nm, ax, -deg)
    upd()
    dg = bpy.context.evaluated_depsgraph_get()
    em = vex.evaluated_get(dg).to_mesh()
    mz = min((vex.matrix_world @ v.co).z for v in em.vertices)
    vex.evaluated_get(dg).to_mesh_clear()
    arm.location.z -= mz
    upd()
    if os.path.exists(os.path.join(OUT, "karambit.glb")):
        place_knife()

def do_bake(size=4096):
    arm.data.pose_position = 'REST'
    upd()
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = vex
    vex.select_set(True)
    me = vex.data
    if not me.uv_layers:
        me.uv_layers.new(name="UVMap")
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.002, area_weight=0.0, scale_to_bounds=False)
    bpy.ops.uv.pack_islands(margin=0.002, rotate=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    print("VEXB unwrapped", flush=True)
    mat = vex.data.materials[0]
    nt = mat.node_tree
    imgs = {}
    for name, cs in (("color", 'sRGB'), ("normal", 'Non-Color')):
        im = bpy.data.images.new("vex_" + name, size, size, alpha=False, float_buffer=False)
        im.colorspace_settings.name = cs
        imgs[name] = im
    tn = nt.nodes.new('ShaderNodeTexImage')
    nt.nodes.active = tn
    sc.cycles.samples = 16
    sc.render.bake.margin = 8
    tn.image = imgs["color"]
    sc.render.bake.use_pass_direct = False
    sc.render.bake.use_pass_indirect = False
    sc.render.bake.use_pass_color = True
    bpy.ops.object.bake(type='DIFFUSE')
    print("VEXB color", flush=True)
    tn.image = imgs["normal"]
    sc.render.bake.normal_space = 'TANGENT'
    sc.render.bake.normal_g = os.environ.get("VEX_NORMAL_G", "POS_Y")
    bpy.ops.object.bake(type='NORMAL')
    print("VEXB normal", flush=True)
    for name, im in imgs.items():
        im.filepath_raw = os.path.join(OUT, "vex-" + name + ".png")
        im.file_format = 'PNG'
        im.save()
    nt.nodes.remove(tn)
    keep = {vex, arm}
    for o in list(bpy.data.objects):
        if o not in keep:
            bpy.data.objects.remove(o)
    out_mat = bpy.data.materials.new("vex_suit")
    out_mat.use_nodes = True
    pb = out_mat.node_tree.nodes["Principled BSDF"]
    t = out_mat.node_tree.nodes.new('ShaderNodeTexImage')
    t.image = imgs["color"]
    out_mat.node_tree.links.new(t.outputs['Color'], pb.inputs['Base Color'])
    vex.data.materials.clear()
    vex.data.materials.append(out_mat)
    for a in list(me.attributes):
        if a.name in ('rough', 'metal', 'fab', 'seam', 'panel', 'kind'):
            me.attributes.remove(a)
    if me.color_attributes.get("col"):
        me.color_attributes.remove(me.color_attributes["col"])
    bpy.ops.object.select_all(action='DESELECT')
    vex.select_set(True)
    arm.select_set(True)
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "vex.glb"), use_selection=True, export_skins=True, export_animations=False, export_morph=False, export_yup=True, export_image_format='NONE', export_materials='EXPORT')
    print("VEXB exported", flush=True)

lights = [key, fill, rim, rim2]
light_base = [l.location.copy() for l in lights]

def aim_lights(yaw):
    r = Matrix.Rotation(math.radians(yaw - 32), 4, 'Z')
    for l, p in zip(lights, light_base):
        l.location = r @ p
        d = Vector((0, 0, 42)) - l.location
        l.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()

def shoot(name, yaw, pitch, dist, focus_z, focal, frame_h=None):
    aim_lights(yaw)
    cam_data.lens = focal
    a = math.radians(yaw)
    e = math.radians(pitch)
    tgt = Vector((0, 0, focus_z))
    loc = tgt + Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))) * dist
    cam.location = loc
    cam.rotation_euler = (tgt - loc).to_track_quat('-Z', 'Y').to_euler()
    cyc.rotation_euler = (0, 0, a + math.pi)
    sc.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)
    print("VEXR wrote", sc.render.filepath, flush=True)

for vw in views:
    if vw == "front":
        shoot("bl_front_" + theme, 0, 4, 300, 39.5, 70)
    elif vw == "three":
        shoot("bl_three_" + theme, 32, 6, 300, 39.5, 70)
    elif vw == "side":
        shoot("bl_side_" + theme, 90, 4, 300, 39.5, 70)
    elif vw == "back":
        shoot("bl_back_" + theme, 200, 6, 300, 39.5, 70)
    elif vw == "face":
        shoot("bl_face_" + theme, 25, 3, 150, 66.0, 85)
    elif vw == "profile":
        shoot("bl_profile_" + theme, 90, 0, 130, 70.0, 85)
    elif vw == "headfront":
        shoot("bl_headfront_" + theme, 0, 0, 130, 70.0, 85)
    elif vw == "bake":
        do_bake()
    elif vw == "hero":
        shoot("vex-blender-" + theme, -36, 5, 330, 40.0, 75)
    elif vw == "herowide":
        shoot("vex-blender-wide-" + theme, 30, 4, 300, 40.0, 60)
    elif vw == "hand":
        hp = head_of("hand_R")
        cam_data.lens = 85
        loc = hp + Vector((40, -25, 4))
        cam.location = loc
        cam.rotation_euler = (hp + Vector((0, 0, -2)) - loc).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(OUT, "bl_hand_" + theme + ".png")
        bpy.ops.render.render(write_still=True)
    elif vw == "torso":
        shoot("bl_torso_" + theme, 20, 3, 190, 54.0, 70)