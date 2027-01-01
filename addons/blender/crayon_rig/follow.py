"""Keeps knees, elbows, hips, shoulders and wrists full: the small helper bones follow the main ones, whoever moves them. A hand, an inverse kinematics chain, or an animation from anywhere.
The same rules as follow() in rig/crayon-rig.js, written as drivers. Blender runs these expressions without asking, because they only calculate."""
from mathutils import Quaternion


def put(arm, bone, index, expression, *sources):
    """One number of a helper bone. sources: (letters, bone): its turn from rest, as w, x, y, z"""
    path = f'pose.bones["{bone}"].rotation_quaternion'
    arm.driver_remove(path, index)
    d = arm.driver_add(path, index).driver
    drive(arm, d, expression, sources)


def drive(arm, d, expression, sources):
    d.type = "SCRIPTED"
    for letters, source in sources:
        for letter, kind in zip(letters, ("ROT_W", "ROT_X", "ROT_Y", "ROT_Z")):
            if letter == "_":
                continue
            v = d.variables.new()
            v.name, v.type = letter, "TRANSFORMS"
            t = v.targets[0]
            t.id, t.bone_target, t.transform_type, t.rotation_mode, t.transform_space = arm, source, kind, "QUATERNION", "LOCAL_SPACE"
    d.expression = expression


def half(arm, bone, source):
    for i, e in enumerate(("1+fabs(w)", "x if w>=0 else -x", "y if w>=0 else -y", "z if w>=0 else -z")):
        put(arm, bone, i, e, ("wxyz", source))


def half_swing(arm, bone, source):
    """half of the turn, without the part about the bone itself"""
    n = "sqrt(w*w+y*y+.000000001)"
    for i, e in enumerate((f"1+{n}", f"(x*w+z*y)/{n}", "0", f"(z*w-x*y)/{n}")):
        put(arm, bone, i, e, ("wxyz", source))


def share(arm, bone, source, k, turn="y"):
    """a share of the turn about the bone itself"""
    a = f"{k}*atan2(({turn})*(1 if w>=0 else -1),fabs(w))"
    for i, e in enumerate((f"cos({a})", "0", f"sin({a})", "0")):
        put(arm, bone, i, e, ("wxyz" if turn != "y" else "w_y_", source))


def apply(arm):
    """Puts the drivers on a character. Returns how many helper bones follow now"""
    has, count = arm.pose.bones, 0
    rest = lambda n: (has[n].bone.parent.matrix_local.to_quaternion().inverted() @ has[n].bone.matrix_local.to_quaternion())
    for s in ("_l", "_r"):
        todo = [(half, "elbow_mid", "lowerarm"), (half, "knee_mid", "calf"), (half_swing, "shoulder_mid", "upperarm"), (half_swing, "hip_mid", "thigh"),
                (share, "upperarm_twist_01", "upperarm", -.8), (share, "upperarm_twist_02", "upperarm", -.4), (share, "thigh_twist_01", "thigh", -.75), (share, "thigh_twist_02", "thigh", -.38),
                (share, "lowerarm_twist_01", "hand", .72), (share, "lowerarm_twist_02", "hand", .35)]
        for f, bone, source, *more in todo:
            if bone + s in has and source + s in has:
                has[bone + s].rotation_mode = "QUATERNION"
                f(arm, bone + s, source + s, *more)
                count += 1
        if "calf_twist_01" + s in has and "foot" + s in has:
            m = rest("foot" + s).to_matrix()
            has["calf_twist_01" + s].rotation_mode = "QUATERNION"
            share(arm, "calf_twist_01" + s, "foot" + s, .5, f"{m[1][0]:.5f}*x+{m[1][1]:.5f}*y+{m[1][2]:.5f}*z")
            count += 1
        count += wrist(arm, s, rest)
    return count


def wrist(arm, s, rest):
    """The middle of the wrist goes half way between the end of the rolled forearm and the hand. Two more bones push the skin out where it folds"""
    has, mid, roll, hand = arm.pose.bones, "wrist_mid" + s, "lowerarm_twist_01" + s, "hand" + s
    if mid not in has or roll not in has or hand not in has:
        return 0
    v = rest(hand).inverted().to_matrix() @ __import__("mathutils").Vector((0, 1, 0))
    a, b, c = (f"{e:.5f}" for e in v)
    has[mid].rotation_mode = "QUATERNION"
    turn = (f"(p*w+q*({a}*x+{b}*y+{c}*z))", f"(p*x-q*({a}*w+{b}*z-{c}*y))", f"(p*y-q*({b}*w+{c}*x-{a}*z))", f"(p*z-q*({c}*w+{a}*y-{b}*x))")
    for i, e in enumerate(turn):
        put(arm, mid, i, f"1+fabs({e})" if not i else f"{e}*(1 if w>=0 else -1)", ("wxyz", hand), ("p_q_", roll))
    done = 1
    front = "wrist_mid_front" + s
    if front not in has:
        return done
    place = lambda n: has[n].bone.parent.matrix_local.inverted() @ has[n].bone.matrix_local.translation
    g = 1 if place(front).x > 0 else -1
    has[mid]["bend"] = 0.0
    path = f'pose.bones["{mid}"]["bend"]'
    arm.driver_remove(path)
    w, x, y, z = "(2*w*w-1)", "(2*w*x)", "(2*w*y)", "(2*w*z)"
    drive(arm, arm.driver_add(path).driver, f"max(-1.9,min(1.9,{2 * g}*atan2({z}*{w}-{x}*{y},{w}*{w}+{y}*{y}+.000000001)))", [("wxyz", mid)])
    for bone, side in ((front, -1), ("wrist_mid_back" + s, 1)):
        if bone not in has:
            continue
        p = place(bone)
        k, more = abs(p.x / p.y), "fabs(a)*fabs(a)/(fabs(a)+.3)*.34"
        rounds = "(1/cos(a/2)-1)*(.75 if a>0 else .5)"
        e = f"{g * side}*.5*asin(min(.7,{k:.5f}*({more} if a*{side}>0 else {rounds})))"
        has[bone].rotation_mode = "QUATERNION"
        for i, t in enumerate((f"cos({e})", "0", "0", f"sin({e})")):
            q = f'pose.bones["{bone}"].rotation_quaternion'
            arm.driver_remove(q, i)
            d = arm.driver_add(q, i).driver
            d.type = "SCRIPTED"
            if "a" in t:
                n = d.variables.new()
                n.name = "a"
                n.targets[0].id, n.targets[0].data_path = arm, path
            d.expression = t
        done += 1
    return done
