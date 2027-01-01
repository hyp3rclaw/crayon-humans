@tool
extends EditorPlugin

const Crayon := preload("crayon.gd")
const FOLDER := "crayon_rig/downloads_folder"
const WATCH := "crayon_rig/look_in_downloads_and_ask"
var clock := Timer.new()
var seen := {}
var since := Time.get_unix_time_from_system() - 3600.0
var busy := false

func _enter_tree() -> void:
	if not ProjectSettings.has_setting(FOLDER): ProjectSettings.set_setting(FOLDER, "")
	ProjectSettings.set_initial_value(FOLDER, ""); ProjectSettings.add_property_info({"name": FOLDER, "type": TYPE_STRING, "hint": PROPERTY_HINT_GLOBAL_DIR})
	if not ProjectSettings.has_setting(WATCH): ProjectSettings.set_setting(WATCH, true)
	ProjectSettings.set_initial_value(WATCH, true); ProjectSettings.add_property_info({"name": WATCH, "type": TYPE_BOOL})
	add_tool_menu_item("Crayon Rig: Open a Character...", _pick)
	add_tool_menu_item("Crayon Rig: Take In Own Animations", _own)
	clock.wait_time = 1.5; clock.autostart = true; clock.timeout.connect(_look); add_child(clock)

func _exit_tree() -> void:
	remove_tool_menu_item("Crayon Rig: Open a Character..."); remove_tool_menu_item("Crayon Rig: Take In Own Animations"); clock.queue_free()

func _downloads() -> String:
	var home := (OS.get_environment("USERPROFILE") if OS.has_feature("windows") else OS.get_environment("HOME")).simplify_path(); var dir := OS.get_system_dir(OS.SYSTEM_DIR_DOWNLOADS).simplify_path()
	return home.path_join("Downloads") if dir in ["", ".", home] or not DirAccess.dir_exists_absolute(dir) else dir

func _look() -> void:
	var files := EditorInterface.get_resource_filesystem()
	if busy or files.is_scanning() or not ProjectSettings.get_setting(WATCH, true): return
	var dir := str(ProjectSettings.get_setting(FOLDER, "")); if dir == "": dir = _downloads()
	for f in DirAccess.get_files_at(dir):
		if not (f.to_lower().begins_with("crayon_") and f.to_lower().ends_with(".zip")): continue
		var path := dir.path_join(f); var at := FileAccess.get_modified_time(path)
		if at < since or seen.get(path, 0) == at or Time.get_unix_time_from_system() - at < 1: continue
		var info := Crayon.note(path); seen[path] = at
		if info.get("for", "") == "godot" and Crayon.claim(str(info.id) + "_godot"): _ask(path, info); return

func _ask(path: String, info: Dictionary) -> void:
	busy = true
	var dir := Crayon.home(info); var d := ConfirmationDialog.new()
	d.title = "Crayon Rig"; d.ok_button_text = "Bring It In"; d.cancel_button_text = "Not Now"; d.exclusive = false
	d.dialog_text = "%s is in your Downloads folder. Bring it in?\n\nSay yes only if you just sent it from Crayon Humans." % dir.get_file().left(60)
	if DirAccess.dir_exists_absolute(dir): d.dialog_text += "\n\nIt replaces the character in %s." % dir
	d.confirmed.connect(func(): d.queue_free(); bring(path))
	d.canceled.connect(func(): d.queue_free(); busy = false; print("Crayon Rig: not brought in. Project, Tools, Crayon Rig: Open a Character takes it later: ", path))
	EditorInterface.get_base_control().add_child(d); d.popup_centered()

func bring(path: String) -> void:
	busy = true
	var dir := Crayon.place(path)
	if dir != "": await _finish(dir)
	busy = false

func _there(file: String) -> bool:
	if not file.ends_with(".glb"): return ResourceLoader.exists(file)
	var note := ConfigFile.new(); return note.load(file + ".import") == OK and FileAccess.file_exists(str(note.get_value("remap", "path", "")))

func _calm(files: Array) -> void:
	var fs := EditorInterface.get_resource_filesystem(); var state := {"at": Time.get_ticks_msec(), "on": false}; var end := Time.get_ticks_msec() + 900000
	var start := func(_f = null): state.on = true
	var stop := func(_f = null): state.on = false; state.at = Time.get_ticks_msec()
	fs.resources_reimporting.connect(start); fs.resources_reimported.connect(stop)
	while Time.get_ticks_msec() < end:
		await get_tree().process_frame
		if fs.is_scanning(): state.at = Time.get_ticks_msec()
		if not state.on and Time.get_ticks_msec() - state.at > 500 and files.all(_there): break
	fs.resources_reimporting.disconnect(start); fs.resources_reimported.disconnect(stop)

func _finish(dir: String) -> void:
	var fs := EditorInterface.get_resource_filesystem()
	Crayon.place_animations(dir)
	fs.scan()
	await _calm(Array(DirAccess.get_files_at(dir)).filter(func(f): return f.ends_with(".glb")).map(func(f): return dir.path_join(f)))
	var scene := Crayon.build(dir)
	if scene == "": return
	fs.update_file(scene); await _calm([scene])
	EditorInterface.open_scene_from_path(scene); EditorInterface.set_main_screen_editor("3D"); EditorInterface.select_file(scene)
	print("Crayon Rig: ", scene, " is ready")

func _pick() -> void:
	var d := EditorFileDialog.new(); d.access = EditorFileDialog.ACCESS_FILESYSTEM; d.file_mode = EditorFileDialog.FILE_MODE_OPEN_FILE; d.add_filter("*.zip", "Crayon Humans character")
	d.file_selected.connect(func(p): bring(p); d.queue_free()); d.canceled.connect(d.queue_free); EditorInterface.get_base_control().add_child(d); d.popup_file_dialog()

func _own() -> void:
	busy = true
	for d in DirAccess.get_directories_at(Crayon.HOME):
		if FileAccess.file_exists(Crayon.HOME.path_join(d).path_join("crayon.json")): await _finish(Crayon.HOME.path_join(d))
	busy = false
