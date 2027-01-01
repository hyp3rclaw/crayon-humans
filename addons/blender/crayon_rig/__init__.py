"""Crayon Rig for Blender. Press Blender on the export page: this add-on finds the file in the Downloads folder and asks if it may bring the character in.

By script, or for an agent:
    import bl_ext.user_default.crayon_rig as crayon
    crayon.bring("/path/crayon_mia_blender.zip")
    crayon.apply_animation("/path/jump.fbx")          # onto the active, or the only, character
"""
import json, os, re, shutil, tempfile, time, zipfile
import bpy
from bpy.props import BoolProperty, StringProperty
from bpy_extras.io_utils import ImportHelper
from . import follow, motion

TARGET = "blender"
HOME = os.path.join(os.path.expanduser("~"), ".crayon", "done")
started = time.time()
seen = {}
asking = False


def downloads():
    prefs = bpy.context.preferences.addons.get(__package__)
    folder = prefs.preferences.folder if prefs else ""
    return bpy.path.abspath(folder) if folder else os.path.join(os.path.expanduser("~"), "Downloads")


def closed(f):
    """True for a .glb that holds everything itself and points at no other file."""
    head = f.read(20)
    if len(head) < 20 or head[:4] != b"glTF":
        return False
    size = int.from_bytes(head[12:16], "little")
    j = json.loads(f.read(size)) if size < 5e8 else None
    return isinstance(j, dict) and all(str(x.get("uri", "data:")).startswith("data:") for k in ("buffers", "images") for x in j.get(k, []))


def note(path):
    """What the zip says about itself, or None if it is not one of ours."""
    try:
        with zipfile.ZipFile(path) as z:
            if any(i.compress_type for i in z.infolist()):
                return None
            j = json.loads(z.read("crayon.json"))
            files = j.get("files") if isinstance(j, dict) else None
            good = isinstance(files, list) and files and all(isinstance(f, str) and re.fullmatch(r"[^/\\:]+\.glb", f, re.I) for f in files)
            if not good or not j.get("crayon"):
                return None
            for f in files:
                with z.open(f) as model:
                    if not closed(model):
                        return None
            return j
    except (OSError, KeyError, ValueError, AttributeError, TypeError, zipfile.BadZipFile):
        return None


def claim(key):
    """True for the first program that asks, so that two open windows do not both bring it in."""
    try:
        os.makedirs(HOME, exist_ok=True)
        os.close(os.open(os.path.join(HOME, re.sub(r"\W", "_", key)), os.O_CREAT | os.O_EXCL))
        return True
    except FileExistsError:
        return False
    except OSError:
        return key not in seen


def unpack(path):
    """Only the files a character is made of leave the zip, and only into a new folder."""
    out = tempfile.mkdtemp(prefix="crayon_")
    with zipfile.ZipFile(path) as z:
        for i in z.infolist():
            to = os.path.realpath(os.path.join(out, i.filename))
            if to.startswith(os.path.realpath(out) + os.sep) and os.path.splitext(to)[1].lower() in {".glb", ".json", ".jpg", ".png"}:
                z.extract(i, out)
    return out


def bring(path):
    """Imports a character: a crayon zip or a bare .glb. Returns its armature."""
    path, info = os.path.abspath(path), {}
    if path.lower().endswith(".zip"):
        info = note(path)
        if not info:
            raise ValueError("This zip was not made by Crayon Humans")
        folder = unpack(path)
        try:
            return _bring(path, info, [os.path.join(folder, f) for f in info["files"]])
        finally:
            shutil.rmtree(folder, ignore_errors=True)
    return _bring(path, info, [path])


def _bring(path, info, files):
    name, scene = info.get("name") or os.path.splitext(os.path.basename(path))[0], bpy.context.scene
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    if not bpy.data.actions:
        scene.render.fps, scene.render.fps_base = max([c.get("fps", 30) for c in info.get("clips", [])] or [30]), 1
    main, home = None, bpy.data.collections.new(name)
    scene.collection.children.link(home)
    for level, file in enumerate(files):
        before, acts = set(bpy.data.objects), set(bpy.data.actions)
        plain = {"disable_bone_shape": True} if "disable_bone_shape" in bpy.ops.import_scene.gltf.get_rna_type().properties else {}
        bpy.ops.import_scene.gltf(filepath=file, **plain)
        new = [o for o in bpy.data.objects if o not in before]
        arm = next(o for o in new if o.type == "ARMATURE")
        place = home if not level else bpy.data.collections.new(f"{name} LOD {level}")
        if level:
            home.children.link(place)
        for o in new:
            for c in list(o.users_collection):
                c.objects.unlink(o)
            if o.type == "EMPTY" or (o.type == "MESH" and not o.vertex_groups):
                bpy.data.objects.remove(o)
                continue
            if level and o is arm:
                continue
            place.objects.link(o)
        if level:
            for o in place.objects:
                world = o.matrix_world.copy()
                o.parent, o.matrix_world = main, world
                for m in o.modifiers:
                    if m.type == "ARMATURE":
                        m.object = main
            bpy.data.objects.remove(arm)
            for c in bpy.context.view_layer.layer_collection.children[home.name].children:
                if c.name == place.name:
                    c.hide_viewport = True
            place.hide_render = True
            continue
        main = arm
        main.name = main.data.name = name
        main.show_in_front, main["crayon"] = True, json.dumps(info) if info else "{}"
        main.data.display_type = "STICK"
        clips = {c["name"]: c for c in info.get("clips", [])}
        for a in [a for a in bpy.data.actions if a not in acts]:
            a.use_fake_user = True
            a.use_cyclic = a.name.split(".")[0].endswith("_loop")
            a["crayon"] = name
            speed = clips.get(a.name.split(".")[0], {}).get("metresPerSecond")
            if speed:
                a["metresPerSecond"] = speed
    follow.apply(main)
    for o in bpy.context.selected_objects:
        o.select_set(False)
    main.select_set(True)
    bpy.context.view_layer.objects.active = main
    first = next((a for a in bpy.data.actions if a.get("crayon") == name), None)
    if first:
        motion.play(main, first)
    return main


def character(context=None):
    o = (context or bpy.context).object
    while o:
        if o.type == "ARMATURE" and "crayon" in o:
            return o
        o = o.parent
    all_ = [o for o in bpy.data.objects if o.type == "ARMATURE" and "crayon" in o]
    return all_[0] if len(all_) == 1 else None


def apply_animation(path, arm=None):
    """Puts the animations of a .bvh, .fbx, .glb or .gltf file on the character. Returns the new actions."""
    arm = arm or character()
    if not arm:
        raise ValueError("Pick a character first")
    return motion.apply(path, arm)


def look():
    """Runs every second and a half. Asks about finished files that say they are for Blender."""
    try:
        prefs = bpy.context.preferences.addons.get(__package__)
        if prefs and prefs.preferences.watch and not asking and bpy.context.mode == "OBJECT":
            folder = downloads()
            for f in os.listdir(folder) if os.path.isdir(folder) else []:
                if not re.match(r"crayon_.*\.zip$", f, re.I):
                    continue
                path = os.path.join(folder, f)
                try:
                    s = os.stat(path)
                except OSError:
                    continue
                key = (path, s.st_size, s.st_mtime)
                if s.st_mtime < started - 3600 or seen.get(path) == key or time.time() - s.st_mtime < .7:
                    continue
                seen[path] = key
                info = note(path)
                if info and info.get("for") == TARGET and claim(f"{info.get('id')}_{TARGET}"):
                    ask(path, info)
                    break
    except Exception as e:
        print("Crayon Rig:", e)
    return 1.5


def ask(path, info):
    """Nothing comes in from the Downloads folder without a yes."""
    global asking
    name = re.sub(r"[\x00-\x1f\x7f-\x9f\u2028-\u202e]+", " ", str(info.get("name") or "Character"))[:60]
    try:
        asking = not bpy.app.background and "RUNNING_MODAL" in with_window(bpy.ops.crayon.ask, "INVOKE_DEFAULT", path=path, name=name)
    except RuntimeError as e:
        print("Crayon Rig:", e)
    if not asking:
        print(f"Crayon Rig: {name} is in {path}. Bring it in with Open a Character")


def show(path):
    main = with_window(bring, path)
    for w in bpy.context.window_manager.windows:
        for area in w.screen.areas:
            if area.type == "VIEW_3D":
                region = next(r for r in area.regions if r.type == "WINDOW")
                with bpy.context.temp_override(window=w, area=area, region=region):
                    area.spaces.active.shading.type = "MATERIAL"
                    bpy.ops.view3d.view_selected()
                    return main
    return main


def with_window(f, *a, **k):
    """The importers and the question want a 3D view around them, which a timer does not have."""
    for w in bpy.context.window_manager.windows:
        for area in w.screen.areas:
            if area.type == "VIEW_3D":
                region = next(r for r in area.regions if r.type == "WINDOW")
                with bpy.context.temp_override(window=w, area=area, region=region):
                    return f(*a, **k)
    return f(*a, **k)


class Prefs(bpy.types.AddonPreferences):
    bl_idname = __package__
    watch: BoolProperty(name="Look for characters in the Downloads folder, and ask", default=True)
    folder: StringProperty(name="Downloads folder", subtype="DIR_PATH", description="Leave empty for the usual one")

    def draw(self, context):
        self.layout.prop(self, "watch")
        self.layout.prop(self, "folder")


class Ask(bpy.types.Operator):
    """Bring in the character that was just downloaded"""
    bl_idname, bl_label, bl_options = "crayon.ask", "Bring in this character?", {"INTERNAL", "UNDO"}
    path: StringProperty(options={"HIDDEN", "SKIP_SAVE"})
    name: StringProperty(options={"HIDDEN", "SKIP_SAVE"})

    def invoke(self, context, event):
        return context.window_manager.invoke_props_dialog(self, width=420)

    def draw(self, context):
        c = self.layout.column()
        c.label(text=f"{self.name} is in your Downloads folder.", icon="ARMATURE_DATA")
        c.label(text="Say yes only if you just sent it from Crayon Humans.")

    def cancel(self, context):
        global asking
        asking = False

    def execute(self, context):
        global asking
        asking = False
        try:
            show(self.path)
        except (ValueError, KeyError, StopIteration, RuntimeError, OSError) as e:
            self.report({"ERROR"}, str(e))
            return {"CANCELLED"}
        return {"FINISHED"}


class Open(bpy.types.Operator, ImportHelper):
    """Bring in a character from Crayon Humans"""
    bl_idname, bl_label, bl_options = "crayon.open", "Open a Character", {"REGISTER", "UNDO"}
    filter_glob: StringProperty(default="*.zip;*.glb", options={"HIDDEN"})

    def execute(self, context):
        try:
            bring(self.filepath)
        except (ValueError, KeyError, StopIteration, RuntimeError) as e:
            self.report({"ERROR"}, str(e))
            return {"CANCELLED"}
        return {"FINISHED"}


class Animate(bpy.types.Operator, ImportHelper):
    """Put an animation from any human skeleton on this character"""
    bl_idname, bl_label, bl_options = "crayon.animate", "Add an Animation", {"REGISTER", "UNDO"}
    filter_glob: StringProperty(default="*.bvh;*.fbx;*.glb;*.gltf", options={"HIDDEN"})
    files: bpy.props.CollectionProperty(type=bpy.types.OperatorFileListElement)
    directory: StringProperty(subtype="DIR_PATH")

    @classmethod
    def poll(cls, context):
        return character(context) is not None

    def execute(self, context):
        arm, n = character(context), 0
        for f in [x.name for x in self.files if x.name] or [self.filepath]:
            try:
                n += len(apply_animation(os.path.join(self.directory, f), arm))
            except (ValueError, RuntimeError) as e:
                self.report({"ERROR"}, f"{os.path.basename(f)}: {e}")
        return {"FINISHED"} if n else {"CANCELLED"}


class Play(bpy.types.Operator):
    """Play this animation"""
    bl_idname, bl_label, bl_options = "crayon.play", "Play", {"REGISTER", "UNDO"}
    name: StringProperty()

    def execute(self, context):
        motion.play(character(context), bpy.data.actions[self.name])
        return {"FINISHED"}


class Panel(bpy.types.Panel):
    bl_idname, bl_label, bl_space_type, bl_region_type, bl_category = "VIEW3D_PT_crayon", "Crayon Rig", "VIEW_3D", "UI", "Crayon"

    def draw(self, context):
        c, arm = self.layout.column(), character(context)
        c.operator("crayon.open", icon="IMPORT")
        if not arm:
            return
        c.operator("crayon.animate", icon="ARMATURE_DATA")
        now = arm.animation_data and arm.animation_data.action
        for a in bpy.data.actions:
            if a.get("crayon") == arm.get("crayon_name", json.loads(arm["crayon"]).get("name", arm.name)):
                c.operator("crayon.play", text=a.name.replace("_loop", "").replace("_", " "), icon="PAUSE" if a == now else "PLAY", depress=a == now).name = a.name


CLASSES = (Prefs, Ask, Open, Animate, Play, Panel)


def register():
    for c in CLASSES:
        bpy.utils.register_class(c)
    if not bpy.app.background:
        bpy.app.timers.register(look, first_interval=1, persistent=True)


def unregister():
    if bpy.app.timers.is_registered(look):
        bpy.app.timers.unregister(look)
    for c in reversed(CLASSES):
        bpy.utils.unregister_class(c)
