extends SceneTree

const Crayon := preload("crayon.gd")

func _init() -> void:
	var a := OS.get_cmdline_user_args()
	if a.is_empty(): printerr("Give the crayon zip after --"); quit(1); return
	var dir := Crayon.place(a[0])
	if dir == "": quit(1); return
	for f in a.slice(1): DirAccess.copy_absolute(f, dir.path_join("animations").path_join(f.get_file()))
	Crayon.place_animations(dir)
	var out := []; var root := ProjectSettings.globalize_path("res://")
	OS.execute(OS.get_executable_path(), ["--headless", "--path", root, "--import"], out, true)
	out.clear(); var code := OS.execute(OS.get_executable_path(), ["--headless", "--path", root, "--script", "res://addons/crayon_rig/finish.gd", "--", dir], out, true)
	print("\n".join(out)); quit(code)
