@tool
extends RefCounted

const HOME := "res://characters"
const TOOLS := "res://addons/crayon_rig/rig"
const SETTINGS := {
	"retarget/bone_renamer/rename_bones": true, "retarget/bone_renamer/unique_node/make_unique": true, "retarget/bone_renamer/unique_node/skeleton_name": "GeneralSkeleton",
	"retarget/rest_fixer/apply_node_transforms": true, "retarget/rest_fixer/normalize_position_tracks": true, "retarget/rest_fixer/reset_all_bone_poses_after_import": true,
	"retarget/rest_fixer/overwrite_axis": true, "retarget/rest_fixer/retarget_method": 1, "retarget/rest_fixer/keep_global_rest_on_leftovers": true, "retarget/rest_fixer/fix_silhouette/enable": true,
	"retarget/rest_fixer/fix_silhouette/filter": [&"Hips", &"Spine", &"Chest", &"UpperChest", &"Neck", &"Head", &"LeftShoulder", &"RightShoulder", &"LeftUpperLeg", &"RightUpperLeg", &"LeftLowerLeg", &"RightLowerLeg", &"LeftFoot", &"RightFoot", &"LeftToes", &"RightToes"], "retarget/rest_fixer/fix_silhouette/threshold": 15.0, "retarget/rest_fixer/fix_silhouette/base_height_adjustment": 0.0}
const LOD := [0.0, 4.0, 9.0, 22.0]

static func note(path: String) -> Dictionary:
	if not _stored(path): return {}
	var z := ZIPReader.new()
	if z.open(path) != OK: return {}
	var j = JSON.parse_string(z.read_file("crayon.json").get_string_from_utf8()) if z.file_exists("crayon.json") else null
	z.close()
	if not j is Dictionary or not j.has("crayon") or not j.get("files") is Array or j.files.is_empty() or not j.files.all(_is_model): return {}
	if not j.get("name") is String or _clean(j.name) == "" or not j.get("human") is Dictionary: return {}
	return j

static func _clean(name: String) -> String:
	return RegEx.create_from_string("[\\x00-\\x1f\\x7f]").sub(name.validate_filename(), "", true).lstrip(".")

static func home(info: Dictionary) -> String:
	return HOME.path_join(_clean(info.name))

static func _closed(data: PackedByteArray) -> bool:
	if data.size() < 20 or data.decode_u32(0) != 0x46546c67: return false
	var size := data.decode_u32(12)
	if size > data.size() - 20: return false
	var j = JSON.parse_string(data.slice(20, 20 + size).get_string_from_utf8())
	if not j is Dictionary: return false
	for k in ["buffers", "images"]:
		var list = j.get(k, [])
		if not list is Array: return false
		for x in list:
			if x is Dictionary and not str(x.get("uri", "data:")).begins_with("data:"): return false
	return true

static func _stored(path: String) -> bool:
	var d := FileAccess.open(path, FileAccess.READ)
	if d == null or d.get_length() < 22: return false
	d.seek(d.get_length() - 22)
	if d.get_32() != 0x06054b50: return false
	d.seek(d.get_length() - 12)
	var count := d.get_16(); d.get_32(); var at := d.get_32()
	for i in count:
		if at + 46 > d.get_length(): return false
		d.seek(at)
		if d.get_32() != 0x02014b50: return false
		d.seek(at + 10)
		if d.get_16() != 0: return false
		d.seek(at + 20)
		if d.get_32() != d.get_32(): return false
		var more := 46 + d.get_16()
		more += d.get_16(); more += d.get_16()
		at += more
	return count > 0

static func _is_model(file) -> bool:
	return file is String and file.get_file() == file and not ":" in file and file.get_extension().to_lower() == "glb"

static func place(path: String) -> String:
	var info := note(path)
	if info.is_empty(): push_error("Crayon Rig: this zip was not made by Crayon Humans"); return ""
	var dir := home(info); var z := ZIPReader.new()
	if z.open(path) != OK: return ""
	for f in info.files:
		if not z.file_exists(f) or not _closed(z.read_file(f)): push_error("Crayon Rig: %s is missing, damaged or points at files outside the zip" % f); z.close(); return ""
	DirAccess.make_dir_recursive_absolute(dir.path_join("animations"))
	for f in z.get_files():
		if f in info.files or f == "crayon.json":
			var out := FileAccess.open(dir.path_join(f.get_file()), FileAccess.WRITE)
			out.store_buffer(z.read_file(f)); out.close()
		elif f == "rig/rig.json":
			DirAccess.make_dir_recursive_absolute(dir.path_join("rig")); var out := FileAccess.open(dir.path_join("rig").path_join(f.get_file()), FileAccess.WRITE)
			out.store_buffer(z.read_file(f)); out.close()
	z.close()
	if DirAccess.dir_exists_absolute(dir.path_join("rig")):
		for f in DirAccess.get_files_at(TOOLS): DirAccess.copy_absolute(TOOLS.path_join(f), dir.path_join("rig").path_join(f))
	for f in info.files:
		_options(dir.path_join(f), _our_map(info.human), {})
	return dir

static func place_animations(dir: String) -> bool:
	var fresh := false
	for f in DirAccess.get_files_at(dir.path_join("animations")):
		var path := dir.path_join("animations").path_join(f)
		if f.get_extension().to_lower() in ["glb", "gltf", "fbx"]:
			var old := ConfigFile.new()
			if old.load(path + ".import") == OK and str(old.get_value("params", "_subresources", {})).contains("bone_map"): continue
			var bones := _bones(path)
			var map := guess(bones)
			if not map.has("Hips") or not map.has("LeftUpperLeg") or not map.has("LeftUpperArm"): push_warning("Crayon Rig: the bones in %s were not recognised" % f); continue
			_options(path, map, {"retarget/remove_tracks/unmapped_bones": 1, "retarget/remove_tracks/unimportant_positions": true})
			fresh = true
	return fresh

static func _load(path: String) -> Node:
	var doc: GLTFDocument = FBXDocument.new() if path.get_extension().to_lower() == "fbx" else GLTFDocument.new()
	var state: GLTFState = FBXState.new() if doc is FBXDocument else GLTFState.new()
	return doc.generate_scene(state) if doc.append_from_file(path, state) == OK else null

static func _bones(path: String) -> Array:
	var root := _load(path); var out := []
	if root:
		for s in root.find_children("*", "Skeleton3D", true, false):
			for i in s.get_bone_count(): out.append([s.get_bone_name(i), s.get_bone_name(s.get_bone_parent(i)) if s.get_bone_parent(i) >= 0 else ""])
			break
		root.free()
	return out

static func _options(path: String, map: Dictionary, more: Dictionary) -> void:
	var root := _load(path)
	if root == null: push_error("Crayon Rig: could not read " + path); return
	var skeleton: Node = root.find_children("*", "Skeleton3D", true, false)[0]
	var key := "PATH:" + str(root.get_path_to(skeleton)); root.free()
	var bones := BoneMap.new(); bones.profile = SkeletonProfileHumanoid.new()
	for k in map: bones.set_skeleton_bone_name(k, map[k])
	var set_ := SETTINGS.duplicate(); set_.merge(more, true); set_["retarget/bone_map"] = bones
	var c := ConfigFile.new(); c.load(path + ".import")
	c.set_value("remap", "importer", "scene"); c.set_value("remap", "importer_version", 1); c.set_value("remap", "type", "PackedScene")
	c.set_value("deps", "source_file", path)
	c.set_value("params", "animation/fps", 120); c.set_value("params", "_subresources", {"nodes": {key: set_, "PATH:AnimationPlayer": {"optimizer/enabled": false}}})
	if path.get_extension().to_lower() == "fbx": c.set_value("params", "fbx/importer", 0); c.set_value("params", "fbx/naming_version", 2)
	else: c.set_value("params", "gltf/naming_version", 2)
	c.save(path + ".import")

static func _our_map(human: Dictionary) -> Dictionary:
	var out := {"Root": "root"}
	for k: String in human: out[k.replace("ThumbProximal", "ThumbMetacarpal").replace("ThumbIntermediate", "ThumbProximal")] = human[k]
	return out

static func guess(bones: Array) -> Dictionary:
	var out := {}; var spine := []
	var pre := RegEx.create_from_string("(?i)^(mixamorig\\d*[ _.\\-]*|bip\\d*[ _.\\-]+|(def|org|j_bip|valvebiped|cc_base|character\\d*|rig)[ _.\\-]+)")
	var skip := RegEx.create_from_string("twist|roll|ik|pole|end$|nub|site|helper|socket|ctrl")
	var finger := RegEx.create_from_string("^(hand|finger)?(thumb|index|point|middle|mid|ring|pinky|little|small)(finger)?(proximal|intermediate|distal|metacarpal|\\d+)?$")
	var body := {"Hips": "hips?|pelvis", "Neck": "neck0?1?", "Head": "head", "Shoulder": "clavicle|shoulder|collar|collarbone", "UpperArm": "upperarm|arm|uparm|shldr", "LowerArm": "lowerarm|forearm|loarm|elbow", "Hand": "hand|wrist", "UpperLeg": "thigh|upleg|upperleg|hip", "LowerLeg": "calf|leg|lowerleg|lowleg|shin|knee", "Foot": "foot|ankle", "Toes": "ball|toebase|toes?|toe0"}
	for b in bones:
		var n: String = b[0].get_slice(":", b[0].get_slice_count(":") - 1); n = pre.sub(n, ""); var s := ""
		var m := RegEx.create_from_string("(?i)^(left|right)(.+)$").search(n)
		if m == null: m = RegEx.create_from_string("^([lrLR])[ _.\\-](.+)$").search(n)
		if m == null: m = RegEx.create_from_string("^([lr])([A-Z].+)$").search(n)
		if m: s = m.get_string(1); n = m.get_string(2)
		else:
			m = RegEx.create_from_string("(?i)^(.+?)[ _.\\-]?(left|right)$").search(n)
			if m == null: m = RegEx.create_from_string("^(.+)[ _.\\-]([lrLR])$").search(n)
			if m: s = m.get_string(2); n = m.get_string(1)
		n = n.replace(" ", "").replace("_", "").replace(".", "").replace("-", "").to_lower(); s = "" if s == "" else ("Left" if s.to_lower().begins_with("l") else "Right")
		if skip.search(n): continue
		var f := finger.search(n)
		if f and s != "":
			var w: String = {"thumb": "Thumb", "index": "Index", "point": "Index", "middle": "Middle", "mid": "Middle", "ring": "Ring"}.get(f.get_string(2), "Little"); var d := f.get_string(4)
			var k := int(d) if d.is_valid_int() else {"metacarpal": 1 if w == "Thumb" else 0, "proximal": 1, "intermediate": 2, "distal": 3}.get(d, 0) as int
			if k >= 1 and k <= 3: out[s + w + ((["Metacarpal", "Proximal", "Distal"] if w == "Thumb" else ["Proximal", "Intermediate", "Distal"])[k - 1])] = b[0]
			continue
		if s == "" and RegEx.create_from_string("^(spine|chest|upperchest|abdomen|torso|lowerback|waist)\\d*$").search(n): spine.append(b[0]); continue
		for k in body:
			var mid: bool = k in ["Hips", "Neck", "Head"]
			if mid == (s == "") and not out.has(s + k) and RegEx.create_from_string("^(" + body[k] + ")$").search(n): out[s + k] = b[0]; break
	for s in ["Left", "Right"]:
		if not out.has(s + "UpperArm") and out.has(s + "Shoulder"): out[s + "UpperArm"] = out[s + "Shoulder"]; out.erase(s + "Shoulder")
	if spine.size() > 0: out["Spine"] = spine[0]
	if spine.size() == 2: out["Chest"] = spine[1]
	elif spine.size() > 2: out["Chest"] = spine[spine.size() / 2]; out["UpperChest"] = spine[-1]
	return out

static func build(dir: String) -> String:
	var info = JSON.parse_string(FileAccess.get_file_as_string(dir.path_join("crayon.json")))
	if not info is Dictionary or not info.get("files") is Array or info.files.is_empty() or not info.files.all(_is_model): return ""
	var root := Node3D.new(); root.name = info.name
	var model: Node = load(dir.path_join(info.files[0])).instantiate(PackedScene.GEN_EDIT_STATE_INSTANCE); model.name = "Model"; root.add_child(model); model.owner = root; root.set_editable_instance(model, true)
	var skeleton: Skeleton3D = model.find_children("*", "Skeleton3D", true, false)[0]
	var many: bool = info.files.size() > 1
	if many:
		for m: MeshInstance3D in model.find_children("*", "MeshInstance3D", true, false): _range(m, 0, info.files.size())
		for l in range(1, info.files.size()):
			var other: Node = load(dir.path_join(info.files[l])).instantiate(PackedScene.GEN_EDIT_STATE_INSTANCE); other.name = "LOD%d" % l; root.add_child(other); other.owner = root; root.set_editable_instance(other, true)
			for m: MeshInstance3D in other.find_children("*", "MeshInstance3D", true, false): m.skeleton = m.get_path_to(skeleton); _range(m, l, info.files.size())
	var raw := _load(dir.path_join(info.files[0])); var skin: Skin = null
	for m: MeshInstance3D in model.find_children("*", "MeshInstance3D", true, false): if m.skin and (skin == null or m.skin.get_bind_count() > skin.get_bind_count()): skin = m.skin
	if raw and skin:
		var names := {}; var map := _our_map(info.human)
		for k in map: names[map[k]] = k
		var helper := preload("follow.gd").new(); helper.name = "HelperBones"; helper.frames = preload("follow.gd").know(raw.find_children("*", "Skeleton3D", true, false)[0], skeleton, skin, names); skeleton.add_child(helper); helper.owner = root
	if raw: raw.free()
	var player := AnimationPlayer.new(); player.name = "Animations"; root.add_child(player); player.owner = root; player.root_node = player.get_path_to(model)
	var first := ""
	for p: AnimationPlayer in model.find_children("*", "AnimationPlayer", true, false):
		for l in p.get_animation_library_list(): player.add_animation_library(l, p.get_animation_library(l))
		if p.get_animation_list().size() > 0: first = p.get_animation_list()[0]
	var own := AnimationLibrary.new()
	for f in DirAccess.get_files_at(dir.path_join("animations")):
		if f.get_extension().to_lower() in ["glb", "gltf", "fbx"]:
			var pack = load(dir.path_join("animations").path_join(f))
			if not pack is PackedScene: continue
			var s: Node = pack.instantiate()
			for p: AnimationPlayer in s.find_children("*", "AnimationPlayer", true, false):
				var moving := Array(p.get_animation_list()).filter(func(a): return a != "RESET" and _moves(p.get_animation(a)))
				for a: String in moving:
					var n := f.get_basename() if moving.size() == 1 else f.get_basename() + "_" + a.get_file()
					n = n.validate_node_name().replace("/", "_").replace(",", "_").replace("[", "_"); if not own.has_animation(n): own.add_animation(n, p.get_animation(a).duplicate(true))
			s.free()
	if own.get_animation_list().size() > 0: player.add_animation_library("own", own)
	if first != "" and first != "RESET": player.autoplay = first
	var scene := PackedScene.new(); scene.pack(root); var out := dir.path_join(_clean(str(info.name)) + ".tscn"); ResourceSaver.save(scene, out); root.free()
	return out

static func _moves(a: Animation) -> bool:
	for t in a.get_track_count():
		if a.track_get_type(t) == Animation.TYPE_ROTATION_3D:
			for k in range(1, a.track_get_key_count(t)):
				if absf((a.track_get_key_value(t, 0) as Quaternion).dot(a.track_get_key_value(t, k))) < 0.99999: return true
	return false

static func _range(m: MeshInstance3D, l: int, n: int) -> void:
	m.visibility_range_begin = LOD[l]; m.visibility_range_end = LOD[l + 1] if l + 1 < mini(n, LOD.size()) else 0.0

static func claim(key: String) -> bool:
	var home := (OS.get_environment("USERPROFILE") if OS.has_feature("windows") else OS.get_environment("HOME")).path_join(".crayon/done")
	DirAccess.make_dir_recursive_absolute(home); var f := home.path_join(key.validate_filename())
	if FileAccess.file_exists(f): return false
	var o := FileAccess.open(f, FileAccess.WRITE); if o: o.close()
	return true
