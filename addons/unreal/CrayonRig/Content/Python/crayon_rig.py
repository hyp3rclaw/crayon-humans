"""Crayon Rig for Unreal. Press Unreal on the export page: this finds the file in the Downloads folder and asks if it may bring the character in.
Set CRAYON_WATCH=0 in the environment to stop it from looking there.

In the editor's Python console, or for an agent:
    import crayon_rig
    crayon_rig.bring("C:/path/crayon_mia_unreal.zip")
    crayon_rig.add_animations("Mia", ["C:/path/jump.fbx"])     # any humanoid FBX that has its mesh inside
Without the window:
    UnrealEditor-Cmd PROJECT.uproject -run=pythonscript -script="import crayon_rig; crayon_rig.bring('FILE.zip')"
"""
import json, os, re, shutil, tempfile, time, zipfile

import unreal

HOME = "/Game/Characters"
_since = time.time() - 3600
_seen = {}
_next = 0.0
_busy = False


def downloads():
    return os.environ.get("CRAYON_DOWNLOADS") or os.path.join(os.path.expanduser("~"), "Downloads")


def note(path):
    """What the zip says about itself, or None if it is not one of ours."""
    try:
        with zipfile.ZipFile(path) as z:
            if any(i.compress_type for i in z.infolist()):
                return None
            j = json.loads(z.read("crayon.json"))
            files = j.get("files") if isinstance(j, dict) else None
            good = isinstance(files, list) and files and all(isinstance(f, str) and re.fullmatch(r"[^/\\:]+\.fbx", f, re.I) for f in files)
            pics = [m.get(k) for m in j.get("materials", []) for k in ("base", "surface", "normal") if m.get(k)] if good else []
            good = good and all(isinstance(p, str) and re.fullmatch(r"textures/[^/\\:]+\.(jpg|png)", p, re.I) for p in pics)
            inside = set(z.namelist())
            good = good and all(f in inside for f in files + pics)
            return j if good and j.get("crayon") else None
    except (OSError, KeyError, ValueError, AttributeError, TypeError, zipfile.BadZipFile):
        return None


def _claim(key):
    """True for the first program that asks, so that two open projects do not both take it."""
    home = os.path.join(os.path.expanduser("~"), ".crayon", "done")
    try:
        os.makedirs(home, exist_ok=True)
        os.close(os.open(os.path.join(home, re.sub(r"\W", "_", key)), os.O_CREAT | os.O_EXCL))
        return True
    except FileExistsError:
        return False


def _files():
    d = downloads()
    return [os.path.join(d, f) for f in (os.listdir(d) if os.path.isdir(d) else []) if re.match(r"crayon_.*\.zip$", f, re.I)]


def _folder(info):
    name = re.sub(r"\W", "_", str(info.get("name") or "")) or "Character"
    return f"{HOME}/{name}"


def _asked(info):
    """Nothing comes in from the Downloads folder without a yes."""
    folder = _folder(info)
    text = f"{folder.split('/')[-1][:60]} is in your Downloads folder. Bring it in?\n\nSay yes only if you just sent it from Crayon Humans."
    if unreal.EditorAssetLibrary.does_directory_exist(folder):
        text += f"\n\nIt replaces the character in {folder}."
    return unreal.EditorDialog.show_message("Crayon Rig", text, unreal.AppMsgType.YES_NO, unreal.AppReturnType.NO) == unreal.AppReturnType.YES


def _tick(_delta):
    global _next, _busy
    if _busy or time.time() < _next:
        return
    _next, _busy = time.time() + 1.5, True
    try:
        for path in _files():
            try:
                at = os.path.getmtime(path)
            except OSError:
                continue
            if at < _since or _seen.get(path) == at or time.time() - at < 1:
                continue
            _seen[path] = at
            info = note(path)
            if info and info.get("for") == "unreal" and _claim(f"{info.get('id')}_unreal"):
                if _asked(info):
                    bring(path)
                else:
                    unreal.log(f"Crayon Rig: not brought in. This does it later: import crayon_rig; crayon_rig.bring({path!r})")
                break
    except Exception as e:
        unreal.log_error(f"Crayon Rig: {e}")
    finally:
        _busy = False


def bring_newest():
    found = sorted((p for p in _files() if (note(p) or {}).get("for") == "unreal"), key=os.path.getmtime)
    if not found:
        unreal.log_warning(f"Crayon Rig: there is no character for Unreal in {downloads()}")
        return None
    return bring(found[-1])


def start():
    if "-run=" in unreal.SystemLibrary.get_command_line().lower():
        return
    if os.environ.get("CRAYON_WATCH") != "0":
        unreal.register_slate_post_tick_callback(_tick)
    menu = unreal.ToolMenus.get().find_menu("LevelEditor.MainMenu.Tools")
    if menu:
        e = unreal.ToolMenuEntry(name="CrayonRigNewest", type=unreal.MultiBlockType.MENU_ENTRY)
        e.set_label("Crayon Rig: Bring In the Newest Character")
        e.set_string_command(unreal.ToolMenuStringCommandType.PYTHON, "", "import crayon_rig; crayon_rig.bring_newest()")
        menu.add_menu_entry("CrayonRig", e)
        unreal.ToolMenus.get().refresh_all_widgets()


class _ClassicFbx:
    """The old FBX reader takes the same settings in every version of Unreal 5, so it does the work here."""
    NAME = "Interchange.FeatureFlags.Import.FBX"

    def __enter__(self):
        self.was = unreal.SystemLibrary.get_console_variable_int_value(self.NAME)
        unreal.SystemLibrary.execute_console_command(None, self.NAME + " 0")

    def __exit__(self, *_):
        unreal.SystemLibrary.execute_console_command(None, f"{self.NAME} {self.was}")


def _import(file, folder, name, options=None, factory=None):
    t = unreal.AssetImportTask()
    for k, v in {"filename": file, "destination_path": folder, "destination_name": name, "automated": True, "replace_existing": True, "save": True}.items():
        t.set_editor_property(k, v)
    if options:
        t.set_editor_property("options", options)
        t.set_editor_property("factory", factory or unreal.FbxFactory())
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    return [str(p) for p in t.get_editor_property("imported_object_paths")]


def _options(skeleton=None, clips=True):
    o = unreal.FbxImportUI()
    for k, v in {"automated_import_should_detect_type": False, "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH, "import_as_skeletal": True, "import_mesh": True, "import_animations": clips, "import_materials": False, "import_textures": False, "create_physics_asset": True}.items():
        o.set_editor_property(k, v)
    if skeleton:
        o.set_editor_property("skeleton", skeleton)
    m = o.get_editor_property("skeletal_mesh_import_data")
    for k, v in {"import_morph_targets": True, "convert_scene": True, "convert_scene_unit": True, "force_front_x_axis": False, "use_t0_as_ref_pose": False, "normal_import_method": unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS}.items():
        m.set_editor_property(k, v)
    a = o.get_editor_property("anim_sequence_import_data")
    for k, v in {"import_bone_tracks": True, "animation_length": unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME, "convert_scene": True, "convert_scene_unit": True, "force_front_x_axis": False}.items():
        a.set_editor_property(k, v)
    return o


def bring(path):
    """Imports a character from a crayon zip. Returns its folder. The same name again updates it in place."""
    info = note(path)
    if not info:
        raise ValueError("This zip was not made by Crayon Humans")
    tmp = tempfile.mkdtemp(prefix="crayon_")
    try:
        return _bring(path, info, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _bring(path, info, tmp):
    folder = _folder(info)
    name = folder.split("/")[-1]
    with zipfile.ZipFile(path) as z:
        for i in z.infolist():
            to = os.path.realpath(os.path.join(tmp, i.filename))
            if to.startswith(os.path.realpath(tmp) + os.sep) and os.path.splitext(to)[1].lower() in {".fbx", ".json", ".jpg", ".png"}:
                z.extract(i, tmp)
    with unreal.ScopedSlowTask(4, f"Bringing in {name}") as job:
        job.make_dialog(False)
        job.enter_progress_frame(1, "Pictures and materials")
        looks = {m["name"]: _material(m, tmp, folder) for m in info["materials"]}
        job.enter_progress_frame(1, "Character and animations")
        with _ClassicFbx():
            made = _import(os.path.join(tmp, info["files"][0]), folder, f"SKM_{name}", _options(clips=bool(info["clips"])))
        mesh = _first(made, unreal.SkeletalMesh)
        if not mesh:
            raise RuntimeError("Unreal could not read the character. The Output Log says why")
        _dress(mesh, looks)
        job.enter_progress_frame(1, "Detail levels")
        sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
        for i, f in enumerate(info["files"][1:], 1):
            with _ClassicFbx():
                if sub.import_lod(mesh, i, os.path.join(tmp, f)) < 0:
                    unreal.log_warning(f"Crayon Rig: detail level {i} could not be added")
        _dress(mesh, looks)
        job.enter_progress_frame(1, "Animations")
        _clips(folder, info)
        try:
            _ik_rig(mesh, folder, f"IK_{name}")
        except Exception as e:
            unreal.log_warning(f"Crayon Rig: no IK Rig was made ({e})")
    unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=False)
    unreal.EditorAssetLibrary.sync_browser_to_objects([mesh.get_path_name()])
    unreal.log(f"Crayon Rig: {name} is ready in {folder}")
    return folder


def _first(paths, kind):
    return next((a for a in (unreal.load_asset(p) for p in paths) if isinstance(a, kind)), None)


def _in(folder, kind):
    return [a for a in (unreal.load_asset(p.split(".")[0]) for p in unreal.EditorAssetLibrary.list_assets(folder, recursive=True)) if isinstance(a, kind)]


def _dress(mesh, looks):
    slots = []
    for s in mesh.get_editor_property("materials"):
        look = looks.get(re.sub(r"_\d+$", "", str(s.get_editor_property("material_slot_name")))) or looks.get(str(s.get_editor_property("material_slot_name")))
        if look:
            s.set_editor_property("material_interface", look)
        slots.append(s)
    mesh.set_editor_property("materials", slots)


def _clips(folder, info):
    for a in _in(folder, unreal.AnimSequence):
        n = a.get_name()
        k = max((c for c in info["clips"] if n.endswith(c["name"]) or n.endswith(re.sub(r"\W", "_", c["name"]))), key=lambda c: len(c["name"]), default=None)
        if not k and len(info["clips"]) == 1:
            k = info["clips"][0]
        if not k:
            continue
        a.set_editor_property("loop", k["loop"])
        a.set_editor_property("enable_root_motion", k["movement"] == "root")
        to = f"{folder}/Animations/{re.sub(r'[^A-Za-z0-9_]', '_', k['name'])}"
        if a.get_path_name().split(".")[0] != to:
            if unreal.EditorAssetLibrary.does_asset_exist(to):
                unreal.EditorAssetLibrary.delete_asset(to)
            unreal.EditorAssetLibrary.rename_asset(a.get_path_name().split(".")[0], to)


def _texture(file, folder, kind):
    name = "T_" + re.sub(r"\W", "_", os.path.splitext(os.path.basename(file))[0])
    t = _first(_import(file, folder + "/Textures", name), unreal.Texture2D)
    if t and kind != "base":
        t.set_editor_property("srgb", False)
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if kind == "normal" else unreal.TextureCompressionSettings.TC_MASKS)
        if kind == "normal":
            t.set_editor_property("flip_green_channel", True)
    return t


def _material(m, tmp, folder):
    L, P, X = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType
    name = "M_" + re.sub(r"\W", "_", m["name"])
    path = f"{folder}/Materials/{name}"
    mat = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder + "/Materials", unreal.Material, unreal.MaterialFactoryNew())
    L.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided", m["twoSided"])
    mat.set_editor_property("blend_mode", {"BLEND": unreal.BlendMode.BLEND_TRANSLUCENT, "MASK": unreal.BlendMode.BLEND_MASKED}.get(m["alpha"], unreal.BlendMode.BLEND_OPAQUE))
    L.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    L.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)

    def picture(key, kind, sampler, y):
        t = m.get(key) and _texture(os.path.join(tmp, m[key]), folder, kind)
        if not t:
            return None
        e = L.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, y)
        e.set_editor_property("parameter_name", key.capitalize())
        e.set_editor_property("texture", t)
        e.set_editor_property("sampler_type", sampler)
        return e

    def number(label, value, prop, y):
        e = L.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, y)
        e.set_editor_property("parameter_name", label)
        e.set_editor_property("default_value", value)
        L.connect_material_property(e, "", prop)

    color = L.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, -200)
    color.set_editor_property("parameter_name", "Tint")
    color.set_editor_property("default_value", unreal.LinearColor(*m["color"]))
    base = picture("base", "base", X.SAMPLERTYPE_COLOR, 0)
    if base:
        mul = L.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, -100)
        L.connect_material_expressions(base, "RGB", mul, "A")
        L.connect_material_expressions(color, "", mul, "B")
        L.connect_material_property(mul, "", P.MP_BASE_COLOR)
        if m["alpha"] != "OPAQUE":
            L.connect_material_property(base, "A", P.MP_OPACITY if m["alpha"] == "BLEND" else P.MP_OPACITY_MASK)
    else:
        L.connect_material_property(color, "", P.MP_BASE_COLOR)
        if m["alpha"] == "BLEND":
            L.connect_material_property(color, "A", P.MP_OPACITY)
    surface = picture("surface", "surface", X.SAMPLERTYPE_MASKS, 300)
    if surface:
        L.connect_material_property(surface, "G", P.MP_ROUGHNESS)
        if m["metallic"]:
            L.connect_material_property(surface, "B", P.MP_METALLIC)
    else:
        number("Roughness", m["roughness"], P.MP_ROUGHNESS, 300)
        number("Metallic", m["metallic"], P.MP_METALLIC, 400)
    normal = picture("normal", "normal", X.SAMPLERTYPE_NORMAL, 600)
    if normal:
        L.connect_material_property(normal, "RGB", P.MP_NORMAL)
    L.recompile_material(mat)
    return mat


def _asset(name, folder, kind, factory):
    path = f"{folder}/{name}"
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, kind, factory)


def _ik_rig(mesh, folder, name):
    rig = _asset(name, folder + "/Retarget", unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    c = unreal.IKRigController.get_controller(rig)
    c.set_skeletal_mesh(mesh)
    if not c.apply_auto_generated_retarget_definition():
        raise RuntimeError("Unreal did not recognise the skeleton of " + mesh.get_name())
    c.apply_auto_fbik()
    return rig


def add_animations(name, files):
    """Puts the animations of humanoid FBX files on a character that is already in the project. Needs Unreal 5.4 or newer."""
    folder, made = f"{HOME}/{name}", []
    mesh = unreal.load_asset(f"{folder}/SKM_{name}")
    if not mesh:
        raise ValueError(f"There is no character called {name} in {HOME}")
    ours = _ik_rig(mesh, folder, f"IK_{name}")
    for f in files:
        title = re.sub(r"\W", "_", os.path.splitext(os.path.basename(f))[0])
        place = f"{folder}/Retarget/{title}"
        with _ClassicFbx():
            got = _import(os.path.abspath(f), place, title, _options())
        src = _first(got, unreal.SkeletalMesh)
        clips = _in(place, unreal.AnimSequence)
        if not src or not clips:
            unreal.log_error(f"Crayon Rig: {title} has no mesh or no animation in it. On Mixamo choose FBX with skin")
            continue
        theirs = _ik_rig(src, place, f"IK_{title}")
        r = _asset(f"RTG_{title}", place, unreal.IKRetargeter, unreal.IKRetargetFactory())
        c, W = unreal.IKRetargeterController.get_controller(r), unreal.RetargetSourceOrTarget
        for side, rig, m in ((W.SOURCE, theirs, src), (W.TARGET, ours, mesh)):
            c.set_ik_rig(side, rig)
            c.set_preview_mesh(side, m)
        if hasattr(c, "add_default_ops"):
            c.add_default_ops()
        c.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
        c.auto_align_all_bones(W.TARGET)
        data = [unreal.EditorAssetLibrary.find_asset_data(a.get_path_name()) for a in clips]
        made += unreal.IKRetargetBatchOperation.duplicate_and_retarget(data, src, mesh, r, prefix=f"{name}_")
    unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=False)
    return made
