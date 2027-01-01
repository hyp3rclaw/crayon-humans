"""Puts the movement of any human skeleton on a Crayon Rig character: finds which bone is which by name, then hands over how far each bone has turned from its rest."""
import math, os, re
import bpy
from mathutils import Matrix, Quaternion, Vector

FINGERS = {"thumb": "thumb", "index": "index|point|pointer|fore", "middle": "middle|mid", "ring": "ring", "pinky": "pinky|little|small"}
BODY = {
    "pelvis": r"hips?|pelvis|hip|root.?hips?|jbipchips",
    "neck_01": r"neck0?1?|neck", "head": r"head",
    "clavicle": r"clavicle|shoulder|collar|collarbone|lcollar",
    "upperarm": r"upperarm|arm|uparm|shldr|armupper|armstretch",
    "lowerarm": r"lowerarm|forearm|loarm|elbow|armlower|forearmstretch",
    "hand": r"hand|wrist",
    "thigh": r"thigh|upleg|upperleg|legupper|hip|thighstretch",
    "calf": r"calf|leg|lowerleg|lowleg|shin|knee|leglower|legstretch",
    "foot": r"foot|ankle", "ball": r"ball|toebase|toes?|toe0|toe1",
}


def tidy(n):
    n = re.sub(r"^.*[:|]", "", n)
    n = re.sub(r"^(mixamorig\d*[ _.\-]*|bip\d*[ _.\-]+|(def|org|j_bip|valvebiped|cc_base|character\d*|rig)[ _.\-]+)", "", n, flags=re.I)
    return n


def side(n):
    """l, r or nothing, and the name without it"""
    n = tidy(n)
    m = re.match(r"^(left|right)(.+)$", n, re.I) or re.match(r"^([lrLR])[ _.\-](.+)$", n) or re.match(r"^([lr])([A-Z].+)$", n)
    if m:
        return m[1][0].lower(), m[2]
    m = re.match(r"^(.+?)[ _.\-]?(left|right)$", n, re.I) or re.match(r"^(.+)[ _.\-]([lrLR])$", n) or re.match(r"^(.+)[ _.\-]([lrLR])[ _.\-](.+)$", n)
    if m:
        return m[2][0].lower(), m[1] + (m[3] if m.lastindex > 2 else "")
    return "", n


def guess(bones):
    """{our bone: their bone}. bones: a list of (name, name of the parent)"""
    out, spine = {}, []
    up = dict(bones)
    for name, _ in bones:
        s, n = side(name)
        n = re.sub(r"[ _.\-]", "", n).lower()
        if re.search(r"twist|roll|ik|pole|end$|nub|site|helper|socket|ctrl", n):
            continue
        f = next((k for k, v in FINGERS.items() if re.match(rf"^(hand|f|finger)?({v})(finger)?(proximal|intermediate|distal|metacarpal|\d+|[abc])?$", n)), None)
        if f and s:
            if "metacarpal" in n and f != "thumb":
                continue
            d = re.search(r"\d+$", n)
            k = int(d[0]) if d else {"metacarpal": 1, "proximal": 2 if f == "thumb" and any("humb" in b and "etacarpal" in b for b, _ in bones) else 1, "intermediate": 2, "distal": 3}.get(re.sub(r"^.*?(metacarpal|proximal|intermediate|distal)$", r"\1", n), 0)
            if 1 <= k <= 3:
                out.setdefault(f"{f}_0{k}_{s}", name)
            continue
        if not s and re.match(r"^(spine|chest|upperchest|abdomen|torso|lowerback|waist|spineupper|spinelower)\d*$", n):
            spine.append(name)
            continue
        for ours, theirs in BODY.items():
            mid = ours in ("pelvis", "neck_01", "head")
            if mid == (not s) and re.fullmatch(theirs, n):
                key = ours if mid else f"{ours}_{s}"
                if key not in out:
                    out[key] = name
                    break
    for s in "lr":
        if f"upperarm_{s}" not in out and f"clavicle_{s}" in out:
            out[f"upperarm_{s}"] = out.pop(f"clavicle_{s}")
        if f"calf_{s}" in out and f"thigh_{s}" not in out:
            out.pop(f"calf_{s}")
    spine.sort(key=lambda n: depth(n, up))
    for ours, k in {1: [("spine_03", 0)], 2: [("spine_01", 0), ("spine_04", 1)], 3: [("spine_01", 0), ("spine_03", 1), ("spine_05", 2)]}.get(len(spine), [("spine_01", 0), ("spine_02", 1), ("spine_03", 2), ("spine_04", 3), ("spine_05", 4)][: len(spine)]):
        out[ours] = spine[k]
    return out


def depth(n, up):
    d = 0
    while up.get(n):
        n, d = up[n], d + 1
    return d


NEXT = {"upperarm": "lowerarm", "lowerarm": "hand", "hand": "middle_01", "thigh": "calf", "calf": "foot", "clavicle": "upperarm"}


def next_of(k):
    m = re.match(r"^(\w+)_([lr])$", k)
    if not m:
        return None
    if m[1] in NEXT:
        return f"{NEXT[m[1]]}_{m[2]}"
    f = re.match(r"^(\w+)_0([12])$", m[1])
    return f"{f[1]}_0{int(f[2]) + 1}_{m[2]}" if f else None


def heads(arm, names):
    return {n: arm.matrix_world @ arm.data.bones[n].head_local for n in names}


def facing(p, l, r, low, high):
    """The way a skeleton looks, from its hips and its height"""
    x, up = p[l] - p[r], p[high] - p[low]
    if up.normalized().z > .7:
        up = Vector((0, 0, 1))
    y = up.normalized().cross(x.normalized()).normalized()
    x = y.cross(up.normalized()).normalized()
    return Matrix((x, y, up.normalized())).transposed().to_quaternion()


def play(arm, action):
    data = arm.animation_data or arm.animation_data_create()
    data.action = action
    if hasattr(data, "action_slot") and action.slots and not data.action_slot:
        data.action_slot = next((s for s in action.slots if s.target_id_type in ("OBJECT", "UNSPECIFIED")), None)
    s = bpy.context.scene
    s.frame_start, s.frame_end = max(0, math.floor(action.frame_range[0])), math.ceil(action.frame_range[1])
    s.frame_set(s.frame_start)


def apply(path, arm):
    ext, before, acts = os.path.splitext(path)[1].lower(), set(bpy.data.objects), set(bpy.data.actions)
    scene, now = bpy.context.scene, bpy.context.view_layer.objects.active
    fps = scene.render.fps / scene.render.fps_base
    if ext == ".bvh":
        bpy.ops.import_anim.bvh(filepath=path, use_fps_scale=True, rotate_mode="QUATERNION")
    elif ext == ".fbx":
        if hasattr(bpy.ops.wm, "fbx_import"):
            bpy.ops.wm.fbx_import(filepath=path)
        else:
            bpy.ops.import_scene.fbx(filepath=path)
    elif ext in (".glb", ".gltf"):
        bpy.ops.import_scene.gltf(filepath=path)
    else:
        raise ValueError("Pick a .bvh, .fbx, .glb or .gltf file")
    new = [o for o in bpy.data.objects if o not in before]
    try:
        src = max((o for o in new if o.type == "ARMATURE"), key=lambda o: len(o.data.bones), default=None)
        clips = [a for a in bpy.data.actions if a not in acts]
        if not src or not clips:
            raise ValueError("There is no moving skeleton in this file")
        file_fps = fps if ext != ".fbx" else scene.render.fps / scene.render.fps_base
        scale = 1.0
        if abs(file_fps - fps) > .01:
            scale = fps / file_fps
            scene.render.fps, scene.render.fps_base = round(fps), round(fps) / fps
        many = [a for a in clips if usable(a)]
        for a in many:
            a.name = "crayon source " + a.name
        return [move(src, a, arm, os.path.splitext(os.path.basename(path))[0], len(many) > 1, scale) for a in many]
    finally:
        for o in new:
            data = o.data
            bpy.data.objects.remove(o)
            if data and not data.users:
                bpy.data.batch_remove([data])
        for a in [a for a in bpy.data.actions if a not in acts and "crayon" not in a]:
            bpy.data.actions.remove(a)
        bpy.context.view_layer.objects.active = now or arm
        arm.select_set(True)


def usable(a):
    return a.frame_range[1] - a.frame_range[0] > 0


def move(src, clip, arm, title, many, scale):
    found = guess([(b.name, b.parent.name if b.parent else "") for b in src.data.bones])
    pairs = {o: t for o, t in found.items() if o in arm.data.bones}
    need = ["pelvis", "head", "thigh_l", "thigh_r", "calf_l", "upperarm_l", "upperarm_r"]
    if any(n not in pairs for n in need):
        raise ValueError("The bones of this skeleton were not recognised: " + ", ".join(n for n in need if n not in pairs))
    scene = bpy.context.scene
    play(src, clip)
    src_rest, our_rest = heads(src, pairs.values()), heads(arm, pairs)
    theirs = {o: src_rest[t] for o, t in pairs.items()}
    turn = facing(our_rest, "thigh_l", "thigh_r", "pelvis", "head") @ facing(theirs, "thigh_l", "thigh_r", "pelvis", "head").inverted()
    foot = "foot_l" in our_rest and "foot_l" in theirs
    leg = lambda p: (p["thigh_l"] - p["calf_l"]).length + ((p["calf_l"] - p["foot_l"]).length if foot else (p["pelvis"] - p["head"]).length)
    size = leg(our_rest) / leg(theirs)
    rot = lambda a, n: (a.matrix_world @ a.data.bones[n].matrix_local).to_quaternion()
    rest_s, rest_o, fix = {t: rot(src, t) for t in pairs.values()}, {o: rot(arm, o) for o in pairs}, {}
    for o in pairs:
        k = next_of(o)
        fix[o] = (our_rest[k] - our_rest[o]).rotation_difference(turn @ (theirs[k] - theirs[o])) if k in pairs and not o.startswith("clavicle") else None
    for o in pairs:
        a, b = ("pelvis", "neck_01") if o.startswith("spine") else ("neck_01", "head") if o == "neck_01" else (None, None)
        if a and b in pairs:
            fix[o] = (our_rest[b] - our_rest[a]).rotation_difference(turn @ (theirs[b] - theirs[a]))
    for o in list(pairs):
        if fix[o] is None:
            m = re.match(r"^(\w+)_03_([lr])$", o)
            fix[o] = fix.get(f"{m[1]}_02_{m[2]}") if m else None
    order = [b for b in arm.data.bones if b.name in pairs or any(c.name in pairs for c in b.children_recursive)]
    start, end = clip.frame_range
    n = max(1, round((end - start) * scale))
    name = title if not many else f"{title} {clip.name.replace('crayon source ', '').split('|')[-1]}"
    action = bpy.data.actions.new(name)
    action.use_fake_user = True
    action["crayon"] = __import__("json").loads(arm["crayon"]).get("name", arm.name)
    data = arm.animation_data or arm.animation_data_create()
    data.action = action
    world, inv = arm.matrix_world.to_quaternion(), arm.matrix_world.inverted()
    keys, last, places, hips, ground = {o: [] for o in pairs}, {}, [], [], math.inf
    for f in range(n + 1):
        x = start + f / scale
        scene.frame_set(math.floor(x), subframe=x - math.floor(x))
        pose = {}
        for b in order:
            up = pose[b.parent.name] if b.parent and b.parent.name in pose else (world @ b.parent.matrix_local.to_quaternion() if b.parent else world)
            local = (b.parent.matrix_local.to_quaternion().inverted() if b.parent else Quaternion()) @ b.matrix_local.to_quaternion()
            if b.name not in pairs:
                pose[b.name] = up @ local
                continue
            t = pairs[b.name]
            q = (src.matrix_world @ src.pose.bones[t].matrix).to_quaternion()
            d = turn @ q @ rest_s[t].inverted() @ turn.inverted()
            q = d @ fix[b.name] @ rest_o[b.name] if fix[b.name] else d @ rest_o[b.name]
            pose[b.name] = q
            k = (up @ local).inverted() @ q
            if b.name in last and k.dot(last[b.name]) < 0:
                k.negate()
            last[b.name] = k
            keys[b.name].append(k)
        hips.append(src.matrix_world @ src.pose.bones[pairs["pelvis"]].head)
        ground = min([ground] + [(src.matrix_world @ src.pose.bones[pairs[k]].head).z for k in ("foot_l", "foot_r") if k in pairs])
    deep = min((src.matrix_world @ b.head_local).z for b in src.data.bones)
    sole = theirs["foot_l"].z - (deep if abs(deep) * size > .25 else 0) if "foot_l" in theirs else 0
    off = ground - sole if ground < math.inf and abs(ground - sole) * size > .25 else 0
    ankle = max(-.06, min(.06, our_rest["foot_l"].z - arm.matrix_world.translation.z - sole * size)) if "foot_l" in our_rest else 0
    if "foot_l" in our_rest and "foot_l" in theirs:
        ankle += max(-.12, min(.12, our_rest["pelvis"].z - our_rest["foot_l"].z - (theirs["pelvis"].z - theirs["foot_l"].z) * size))
    for h in hips:
        at = turn @ Vector((h.x - hips[0].x, h.y - hips[0].y, h.z - off)) * size
        at = Vector((at.x + our_rest["pelvis"].x, at.y + our_rest["pelvis"].y, at.z + ankle + arm.matrix_world.translation.z))
        places.append(arm.data.bones["pelvis"].matrix_local.inverted() @ (inv @ at))
    write(action, arm, keys, places)
    play(arm, action)
    return action


def write(action, arm, keys, places):
    if hasattr(action, "slots"):
        slot = action.slots.new(id_type="OBJECT", name=arm.name)
        strip = action.layers.new("Layer").strips.new(type="KEYFRAME")
        curves = strip.channelbag(slot, ensure=True).fcurves
        arm.animation_data.action_slot = slot
    else:
        curves = action.fcurves
    for bone, rows, prop in [(b, r, "rotation_quaternion") for b, r in keys.items()] + [("pelvis", places, "location")]:
        arm.pose.bones[bone].rotation_mode = "QUATERNION"
        for i in range(len(rows[0])):
            c = curves.new(f'pose.bones["{bone}"].{prop}', index=i)
            c.keyframe_points.add(len(rows))
            c.keyframe_points.foreach_set("co", [v for f, r in enumerate(rows) for v in (f, r[i])])
            c.keyframe_points.foreach_set("interpolation", [1] * len(rows))
            c.update()
