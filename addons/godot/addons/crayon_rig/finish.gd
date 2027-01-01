extends SceneTree

func _init() -> void:
	var scene: String = preload("crayon.gd").build(OS.get_cmdline_user_args()[0])
	print("ready: ", scene); quit(0 if scene != "" else 1)
