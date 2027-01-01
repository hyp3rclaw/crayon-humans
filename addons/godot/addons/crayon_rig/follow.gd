@tool
extends SkeletonModifier3D

@export var frames: Dictionary = {}
var _id: Dictionary = {}

static func know(raw: Skeleton3D, here: Skeleton3D, skin: Skin, names: Dictionary) -> Dictionary:
	var bound := {}
	for i in skin.get_bind_count():
		var n := String(skin.get_bind_name(i)); if n == "": n = here.get_bone_name(skin.get_bind_bone(i))
		bound[n] = skin.get_bind_pose(i).affine_inverse().basis.get_rotation_quaternion()
	var f := {}
	for s in ["l", "r"]:
		for b in ["upperarm", "lowerarm", "hand", "thigh", "calf", "foot", "shoulder_mid", "elbow_mid", "hip_mid", "knee_mid", "upperarm_twist_01", "upperarm_twist_02", "lowerarm_twist_01", "lowerarm_twist_02", "thigh_twist_01", "thigh_twist_02", "calf_twist_01", "wrist_mid", "wrist_mid_front", "wrist_mid_back"]:
			var n: String = b + "_" + s; var r := raw.find_bone(n); if r < 0: continue
			var g: String = names.get(n, n); var h := here.find_bone(g); if h < 0 or here.get_bone_parent(h) < 0: continue
			var up := here.get_bone_name(here.get_bone_parent(h)); if not bound.has(g) or not bound.has(up): continue
			var own := raw.get_bone_global_rest(r).basis.get_rotation_quaternion()
			f[n] = [g, (bound[up] as Quaternion).inverse() * own, own.inverse() * bound[g], raw.get_bone_rest(r).basis.get_rotation_quaternion(), raw.get_bone_rest(r).origin]
	return f

static func _twist(q: Quaternion) -> float:
	return 2.0 * atan2(q.y * (1.0 if q.w >= 0.0 else -1.0), absf(q.w))

static func _y(a: float) -> Quaternion:
	return Quaternion(0, sin(a / 2.0), 0, cos(a / 2.0))

static func _half(q: Quaternion) -> Quaternion:
	return Quaternion.IDENTITY.slerp(q if q.w >= 0.0 else -q, 0.5)

func turned(k: Skeleton3D, n: String) -> Quaternion:
	var f: Array = frames[n]
	return (f[1] as Quaternion).inverse() * k.get_bone_pose_rotation(_id[n]) * (f[2] as Quaternion).inverse()

func _put(k: Skeleton3D, n: String, q: Quaternion) -> void:
	if frames.has(n): k.set_bone_pose_rotation(_id[n], ((frames[n][1] as Quaternion) * q * (frames[n][2] as Quaternion)).normalized())

func _process_modification() -> void:
	var k := get_skeleton()
	if k == null: return
	if _id.is_empty():
		for n in frames: _id[n] = k.find_bone(frames[n][0])
	for s in ["_l", "_r"]:
		if not frames.has("hand" + s) or not frames.has("foot" + s): continue
		var u := turned(k, "upperarm" + s); var t := turned(k, "thigh" + s); var h := turned(k, "hand" + s); var w := _twist(u); var v := _twist(t); var r := _twist(h)
		_put(k, "shoulder_mid" + s, _half(u * _y(-w))); _put(k, "elbow_mid" + s, _half(turned(k, "lowerarm" + s))); _put(k, "hip_mid" + s, _half(t * _y(-v))); _put(k, "knee_mid" + s, _half(turned(k, "calf" + s)))
		_put(k, "upperarm_twist_01" + s, _y(w * -0.8)); _put(k, "upperarm_twist_02" + s, _y(w * -0.4)); _put(k, "thigh_twist_01" + s, _y(v * -0.75)); _put(k, "thigh_twist_02" + s, _y(v * -0.38))
		var l: Quaternion = frames["foot" + s][3]; _put(k, "calf_twist_01" + s, _y(_twist(l * turned(k, "foot" + s) * l.inverse()) * 0.5))
		_put(k, "lowerarm_twist_01" + s, _y(r * 0.72)); _put(k, "lowerarm_twist_02" + s, _y(r * 0.35))
		if not frames.has("wrist_mid" + s) or not frames.has("lowerarm_twist_01" + s): continue
		var q: Quaternion = ((frames["lowerarm_twist_01" + s][3] as Quaternion) * _y(r * 0.72) * (frames["wrist_mid" + s][3] as Quaternion)).inverse() * (frames["hand" + s][3] as Quaternion) * h
		_put(k, "wrist_mid" + s, _half(q))
		if not frames.has("wrist_mid_front" + s): continue
		var b := q * _y(-_twist(q)); var g := signf((frames["wrist_mid_front" + s][4] as Vector3).x)
		var a := clampf(2.0 * atan2(b.z * (1.0 if b.w >= 0.0 else -1.0), absf(b.w)) * g, -1.9, 1.9); var c := absf(a); var fold := c * c / (c + 0.3) * 0.34; var round_ := (1.0 / cos(a / 2.0) - 1.0) * (0.75 if a > 0.0 else 0.5)
		for x in [["wrist_mid_front", -1.0], ["wrist_mid_back", 1.0]]:
			if not frames.has(x[0] + s): continue
			var p: Vector3 = frames[x[0] + s][4]; var e := g * float(x[1]) * asin(minf(0.7, absf(p.x / p.y) * (fold if a * float(x[1]) > 0.0 else round_)))
			_put(k, x[0] + s, Quaternion(0, 0, sin(e / 2.0), cos(e / 2.0)))
