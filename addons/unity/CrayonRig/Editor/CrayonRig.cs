using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using UnityEditor;
using UnityEditor.Animations;
using UnityEngine;
using UnityEngine.Rendering;

[InitializeOnLoad]
public static class CrayonRig
{
    const string Home = "Assets/Characters", FolderKey = "CrayonRig.Folder", WatchKey = "CrayonRig.Watch";
    static readonly Dictionary<string, DateTime> seen = new Dictionary<string, DateTime>();
    static readonly DateTime since = DateTime.UtcNow.AddHours(-1);
    static double next;

    [Serializable] public class Clip { public string name; public bool loop; public float seconds; public float fps; public string movement; public float metresPerSecond; }
    [Serializable] public class Look { public string name; public float[] color; public string @base; public string surface; public string normal; public float roughness; public float metallic; public string alpha; public float cutoff; public bool twoSided; }
    [Serializable] public class Info { public int crayon; public string @for; public string id; public string name; public string[] files; public float height; public Clip[] clips; public Look[] materials; [NonSerialized] public Dictionary<string, string> human; }

    static CrayonRig() { EditorApplication.update += Watch; }

    static string Downloads
    {
        get
        {
            var own = EditorPrefs.GetString(FolderKey, "");
            return own != "" ? own : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads");
        }
    }

    static void Watch()
    {
        if (EditorApplication.timeSinceStartup < next) return;
        next = EditorApplication.timeSinceStartup + 1.5;
        if (Application.isBatchMode || !EditorPrefs.GetBool(WatchKey, true) || EditorApplication.isPlayingOrWillChangePlaymode || EditorApplication.isCompiling || EditorApplication.isUpdating) return;
        try
        {
            if (!Directory.Exists(Downloads)) return;
            foreach (var path in Directory.GetFiles(Downloads, "crayon_*.zip"))
            {
                var at = File.GetLastWriteTimeUtc(path);
                if (at < since || (DateTime.UtcNow - at).TotalSeconds < 1 || (seen.TryGetValue(path, out var was) && was == at)) continue;
                seen[path] = at;
                Dictionary<string, byte[]> files; Info info;
                try { files = Unzip(path); info = Read(files); } catch (IOException) { continue; } catch (ArgumentException) { continue; }
                if (info == null || info.@for != "unity" || !Whole(info, files) || !Claim(info.id + "_unity")) continue;
                if (Asked(info)) Bring(path); else Debug.Log("Crayon Rig: not brought in. Tools, Crayon Rig, Open a Character takes it later: " + path);
                return;
            }
        }
        catch (IOException) { }
        catch (Exception e) { Debug.LogError("Crayon Rig: " + e.Message); }
    }

    static string Folder(Info info) { return Home + "/" + Regex.Replace(info.name, @"[^\w\-]", "_"); }

    static bool Asked(Info info)
    {
        var dir = Folder(info);
        return EditorUtility.DisplayDialog("Crayon Rig", Path.GetFileName(dir) + " is in your Downloads folder. Bring it in?\n\nSay yes only if you just sent it from Crayon Humans." + (Directory.Exists(dir) ? "\n\nIt replaces the character in " + dir + "." : ""), "Bring It In", "Not Now");
    }

    static bool Claim(string key)
    {
        var home = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), ".crayon", "done");
        Directory.CreateDirectory(home);
        try { using (new FileStream(Path.Combine(home, Regex.Replace(key, @"\W", "_")), FileMode.CreateNew)) return true; }
        catch (IOException) { return false; }
    }

    [MenuItem("Tools/Crayon Rig/Open a Character...")]
    static void Pick() { var p = EditorUtility.OpenFilePanel("A character from Crayon Humans", Downloads, "zip"); if (p != "") Bring(p); }
    [MenuItem("Tools/Crayon Rig/Downloads Folder...")]
    static void PickFolder() { var p = EditorUtility.OpenFolderPanel("Where downloads land", Downloads, ""); if (p != "") EditorPrefs.SetString(FolderKey, p); }
    [MenuItem("Tools/Crayon Rig/Look in Downloads and Ask")]
    static void Toggle() { EditorPrefs.SetBool(WatchKey, !EditorPrefs.GetBool(WatchKey, true)); }
    [MenuItem("Tools/Crayon Rig/Look in Downloads and Ask", true)]
    static bool ToggleCheck() { Menu.SetChecked("Tools/Crayon Rig/Look in Downloads and Ask", EditorPrefs.GetBool(WatchKey, true)); return true; }

    public static void BringFromCommandLine()
    {
        var a = Environment.GetCommandLineArgs(); var i = Array.IndexOf(a, "-crayon");
        if (i < 0 || i + 1 >= a.Length) throw new ArgumentException("Add -crayon FILE.zip");
        Debug.Log("Crayon Rig: " + Bring(a[i + 1]));
    }

    static Dictionary<string, byte[]> Unzip(string path)
    {
        var d = File.ReadAllBytes(path); var files = new Dictionary<string, byte[]>(); var at = 0;
        while (at + 30 <= d.Length && BitConverter.ToUInt32(d, at) == 0x04034b50)
        {
            int size = BitConverter.ToInt32(d, at + 18), n = BitConverter.ToUInt16(d, at + 26), x = BitConverter.ToUInt16(d, at + 28), from = at + 30 + n + x;
            if (BitConverter.ToUInt16(d, at + 8) != 0 || size < 0 || from > d.Length || size > d.Length - from) throw new IOException("This zip was not made by Crayon Humans, or it is not finished");
            var data = new byte[size]; Buffer.BlockCopy(d, from, data, 0, size); files[Encoding.UTF8.GetString(d, at + 30, n)] = data; at = from + size;
        }
        return files;
    }

    static Info Read(Dictionary<string, byte[]> z) { return z.TryGetValue("crayon.json", out var b) ? Parse(Encoding.UTF8.GetString(b)) : null; }

    static bool IsModel(string file) { return Path.GetFileName(file) == file && Path.GetExtension(file).ToLowerInvariant() == ".fbx"; }

    static bool IsPicture(string file) { return string.IsNullOrEmpty(file) || Regex.IsMatch(file, @"^textures/[^/\\:]+\.(jpg|png)\z", RegexOptions.IgnoreCase); }

    static bool Whole(Info info, Dictionary<string, byte[]> files)
    {
        return info.files.All(files.ContainsKey) && info.materials.All(m => new[] { m.@base, m.surface, m.normal }.All(p => string.IsNullOrEmpty(p) || files.ContainsKey(p)));
    }

    static Info Parse(string json)
    {
        var info = JsonUtility.FromJson<Info>(json);
        if (info == null || info.crayon == 0 || string.IsNullOrEmpty(info.name) || info.files == null || info.files.Length == 0 || !info.files.All(IsModel) || info.materials == null || info.materials.Any(m => string.IsNullOrEmpty(m.name) || Path.GetFileName(m.name) != m.name || m.color == null || m.color.Length < 4 || !IsPicture(m.@base) || !IsPicture(m.surface) || !IsPicture(m.normal))) return null;
        if (info.clips == null) info.clips = new Clip[0];
        info.human = new Dictionary<string, string>();
        var part = Regex.Match(json, "\"human\"\\s*:\\s*\\{([^}]*)\\}");
        foreach (Match m in Regex.Matches(part.Groups[1].Value, "\"(\\w+)\"\\s*:\\s*\"(\\w+)\"")) info.human[m.Groups[1].Value] = m.Groups[2].Value;
        return info;
    }

    public static string Bring(string zip)
    {
        var files = Unzip(zip); var info = Read(files);
        if (info == null || !Whole(info, files)) throw new IOException("This zip was not made by Crayon Humans, or it is not finished");
        var dir = Folder(info); var name = Path.GetFileName(dir);
        Directory.CreateDirectory(dir + "/textures"); Directory.CreateDirectory(dir + "/materials"); Directory.CreateDirectory(dir + "/animations");
        foreach (var f in files)
        {
            var plain = Path.GetFileName(f.Key); var ext = Path.GetExtension(plain).ToLowerInvariant();
            if (info.files.Contains(f.Key) || f.Key == "crayon.json") File.WriteAllBytes(dir + "/" + plain, f.Value);
            else if (f.Key == "textures/" + plain && (ext == ".jpg" || ext == ".png")) File.WriteAllBytes(dir + "/textures/" + plain, f.Value);
        }
        foreach (var m in info.materials) if (!string.IsNullOrEmpty(m.surface)) MaskMap(files[m.surface], dir + "/" + Mask(m), m);
        AssetDatabase.Refresh(ImportAssetOptions.ForceSynchronousImport);
        var looks = info.materials.ToDictionary(m => m.name, m => MakeMaterial(m, dir));
        AssetDatabase.SaveAssets();

        for (var i = 0; i < info.files.Length; i++)
        {
            var path = dir + "/" + info.files[i]; var im = (ModelImporter)AssetImporter.GetAtPath(path);
            foreach (var l in looks) im.AddRemap(new AssetImporter.SourceAssetIdentifier(typeof(Material), l.Key), l.Value);
            im.useFileScale = true; im.importBlendShapes = true; im.importCameras = im.importLights = false; im.importNormals = ModelImporterNormals.Import;
            im.maxBonesPerVertex = 4; im.optimizeGameObjects = false; im.materialImportMode = ModelImporterMaterialImportMode.ImportViaMaterialDescription;
            if (i > 0) { im.animationType = ModelImporterAnimationType.Generic; im.importAnimation = false; im.SaveAndReimport(); continue; }
            im.animationType = ModelImporterAnimationType.Human; im.avatarSetup = ModelImporterAvatarSetup.CreateFromThisModel; im.importAnimation = true;
            im.humanDescription = Describe(AssetDatabase.LoadAssetAtPath<GameObject>(path), info);
            im.clipAnimations = Clips(im, info); im.SaveAndReimport();
        }
        var avatar = AssetDatabase.LoadAllAssetsAtPath(dir + "/" + info.files[0]).OfType<Avatar>().FirstOrDefault();
        if (avatar == null || !avatar.isValid || !avatar.isHuman) Debug.LogWarning("Crayon Rig: Unity did not accept the humanoid setup of " + name + ". The model works, but clips made for other characters will not.");
        var prefab = MakePrefab(dir, name, info, avatar);
        if (!Application.isBatchMode) { Selection.activeObject = AssetDatabase.LoadAssetAtPath<GameObject>(prefab); EditorGUIUtility.PingObject(Selection.activeObject); }
        Debug.Log("Crayon Rig: " + name + " is ready, " + prefab);
        return prefab;
    }

    static string Clean(string s) { return s.Replace(" ", ""); }

    static HumanDescription Describe(GameObject model, Info info)
    {
        var g = UnityEngine.Object.Instantiate(model); g.name = model.name;
        try
        {
            var all = g.GetComponentsInChildren<Transform>(true); var by = new Dictionary<string, Transform>(); foreach (var t in all) by[t.name] = t;
            foreach (var s in new[] { "l", "r" })
                foreach (var p in new[] { new[] { "upperarm_", "lowerarm_" }, new[] { "lowerarm_", "hand_" }, new[] { "hand_", "middle_01_" } })
                    if (by.TryGetValue(p[0] + s, out var a) && by.TryGetValue(p[1] + s, out var b)) a.rotation = Quaternion.FromToRotation(b.position - a.position, a.position.x < 0 ? Vector3.left : Vector3.right) * a.rotation;
            var bones = new List<HumanBone>();
            foreach (var n in HumanTrait.BoneName)
                if (info.human.TryGetValue(Clean(n), out var b) && by.ContainsKey(b)) bones.Add(new HumanBone { humanName = n, boneName = b, limit = new HumanLimit { useDefaultValues = true } });
            return new HumanDescription
            {
                human = bones.ToArray(),
                skeleton = all.Where(t => t.GetComponent<Renderer>() == null).Select(t => new SkeletonBone { name = t.name, position = t.localPosition, rotation = t.localRotation, scale = t.localScale }).ToArray(),
                upperArmTwist = .5f, lowerArmTwist = .5f, upperLegTwist = .5f, lowerLegTwist = .5f, armStretch = .05f, legStretch = .05f, feetSpacing = 0, hasTranslationDoF = false
            };
        }
        finally { UnityEngine.Object.DestroyImmediate(g); }
    }

    static ModelImporterClipAnimation[] Clips(ModelImporter im, Info info)
    {
        var mask = new AvatarMask(); for (var i = 0; i < (int)AvatarMaskBodyPart.LastBodyPart; i++) mask.SetHumanoidBodyPartActive((AvatarMaskBodyPart)i, true);
        var paths = im.transformPaths; mask.transformCount = paths.Length; for (var i = 0; i < paths.Length; i++) { mask.SetTransformPath(i, paths[i]); mask.SetTransformActive(i, true); }
        var clips = im.defaultClipAnimations;
        foreach (var c in clips)
        {
            var plain = c.takeName.Split('|').Last(); var k = info.clips.FirstOrDefault(x => x.name == plain); c.name = plain; if (k == null) continue;
            c.loopTime = k.loop; c.lockRootRotation = c.lockRootHeightY = true; c.lockRootPositionXZ = k.movement != "root"; c.keepOriginalOrientation = c.keepOriginalPositionY = c.keepOriginalPositionXZ = true;
            c.ConfigureClipFromMask(mask);
        }
        UnityEngine.Object.DestroyImmediate(mask);
        return clips;
    }

    static string Mask(Look m) { return "textures/" + Path.GetFileNameWithoutExtension(m.surface) + "_unity.png"; }

    static void MaskMap(byte[] picture, string to, Look m)
    {
        var t = new Texture2D(2, 2, TextureFormat.RGBA32, false, true); t.LoadImage(picture); var p = t.GetPixels32();
        for (var i = 0; i < p.Length; i++) p[i] = new Color32((byte)(p[i].b * m.metallic), p[i].r, 0, (byte)(255 - Mathf.Min(255, p[i].g * m.roughness)));
        var o = new Texture2D(t.width, t.height, TextureFormat.RGBA32, false, true); o.SetPixels32(p); File.WriteAllBytes(to, o.EncodeToPNG());
        UnityEngine.Object.DestroyImmediate(t); UnityEngine.Object.DestroyImmediate(o);
    }

    static Material MakeMaterial(Look m, string dir)
    {
        var pipe = GraphicsSettings.currentRenderPipeline; var kind = pipe == null ? 0 : pipe.GetType().Name.Contains("Universal") ? 1 : 2;
        var shader = Shader.Find(new[] { "Standard", "Universal Render Pipeline/Lit", "HDRP/Lit" }[kind]); var path = dir + "/materials/" + m.name + ".mat";
        var o = AssetDatabase.LoadAssetAtPath<Material>(path); if (o == null) { o = new Material(shader); AssetDatabase.CreateAsset(o, path); } else o.shader = shader;
        Func<string, Texture2D> tex = f => string.IsNullOrEmpty(f) ? null : AssetDatabase.LoadAssetAtPath<Texture2D>(dir + "/" + f);
        var col = new Color(m.color[0], m.color[1], m.color[2], 1).gamma; col.a = m.color[3]; Texture2D map = tex(m.@base), normal = tex(m.normal), mask = string.IsNullOrEmpty(m.surface) ? null : tex(Mask(m));
        o.SetTexture(new[] { "_MainTex", "_BaseMap", "_BaseColorMap" }[kind], map); o.SetColor(kind == 0 ? "_Color" : "_BaseColor", col);
        if (normal != null) { o.SetTexture(kind == 2 ? "_NormalMap" : "_BumpMap", normal); o.EnableKeyword("_NORMALMAP"); if (kind == 2) o.EnableKeyword("_NORMALMAP_TANGENT_SPACE"); }
        o.SetFloat("_Metallic", mask != null ? 1 : m.metallic); o.SetFloat(kind == 0 ? "_Glossiness" : "_Smoothness", mask != null ? 1 : 1 - m.roughness);
        if (mask != null)
        {
            o.SetTexture(kind == 2 ? "_MaskMap" : "_MetallicGlossMap", mask);
            if (kind == 0) { o.SetFloat("_GlossMapScale", 1); o.EnableKeyword("_METALLICGLOSSMAP"); }
            if (kind == 1) o.EnableKeyword("_METALLICSPECGLOSSMAP");
            if (kind == 2) { o.SetFloat("_AORemapMin", .65f); o.EnableKeyword("_MASKMAP"); }
        }
        var clear = m.alpha == "BLEND"; var cut = m.alpha == "MASK";
        if (kind == 0 && clear) { o.SetFloat("_Mode", 3); o.SetOverrideTag("RenderType", "Transparent"); o.SetInt("_SrcBlend", (int)BlendMode.One); o.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha); o.SetInt("_ZWrite", 0); o.EnableKeyword("_ALPHAPREMULTIPLY_ON"); o.renderQueue = 3000; }
        if (kind == 0 && cut) { o.SetFloat("_Mode", 1); o.SetFloat("_Cutoff", m.cutoff); o.EnableKeyword("_ALPHATEST_ON"); o.renderQueue = 2450; }
        if (kind == 1) { o.SetFloat("_Cull", m.twoSided ? 0 : 2); if (cut) { o.SetFloat("_AlphaClip", 1); o.SetFloat("_Cutoff", m.cutoff); o.EnableKeyword("_ALPHATEST_ON"); o.renderQueue = 2450; } }
        if (kind == 1 && clear) { o.SetFloat("_Surface", 1); o.SetOverrideTag("RenderType", "Transparent"); o.SetInt("_SrcBlend", (int)BlendMode.SrcAlpha); o.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha); o.SetInt("_ZWrite", 0); o.EnableKeyword("_SURFACE_TYPE_TRANSPARENT"); o.renderQueue = 3000; }
        if (kind == 2)
        {
            if (m.twoSided) { o.SetFloat("_DoubleSidedEnable", 1); o.SetFloat("_CullMode", 0); o.EnableKeyword("_DOUBLESIDED_ON"); }
            if (clear) { o.SetFloat("_SurfaceType", 1); o.SetInt("_SrcBlend", (int)BlendMode.One); o.SetInt("_DstBlend", (int)BlendMode.OneMinusSrcAlpha); o.SetInt("_ZWrite", 0); o.EnableKeyword("_SURFACE_TYPE_TRANSPARENT"); o.renderQueue = 3000; }
            if (cut) { o.SetFloat("_AlphaCutoffEnable", 1); o.SetFloat("_AlphaCutoff", m.cutoff); o.EnableKeyword("_ALPHATEST_ON"); o.renderQueue = 2450; }
        }
        EditorUtility.SetDirty(o); return o;
    }

    static string MakePrefab(string dir, string name, Info info, Avatar avatar)
    {
        var g = (GameObject)PrefabUtility.InstantiatePrefab(AssetDatabase.LoadAssetAtPath<GameObject>(dir + "/" + info.files[0])); g.name = name;
        try
        {
            var bones = g.GetComponentsInChildren<Transform>(true).GroupBy(t => t.name).ToDictionary(t => t.Key, t => t.First()); var levels = new List<Renderer[]> { g.GetComponentsInChildren<Renderer>(true) };
            for (var i = 1; i < info.files.Length; i++)
            {
                var from = AssetDatabase.LoadAssetAtPath<GameObject>(dir + "/" + info.files[i]); var group = new GameObject("LOD" + i).transform; group.SetParent(g.transform, false); var made = new List<Renderer>();
                foreach (var r in from.GetComponentsInChildren<SkinnedMeshRenderer>(true))
                {
                    var c = new GameObject(r.name).AddComponent<SkinnedMeshRenderer>(); c.transform.SetParent(group, false); c.sharedMesh = r.sharedMesh; c.sharedMaterials = r.sharedMaterials;
                    c.bones = r.bones.Select(b => b != null && bones.TryGetValue(b.name, out var t) ? t : null).ToArray(); c.rootBone = r.rootBone != null && bones.TryGetValue(r.rootBone.name, out var root) ? root : null; c.localBounds = r.localBounds; made.Add(c);
                }
                levels.Add(made.ToArray());
            }
            if (levels.Count > 1) { var h = new[] { .45f, .2f, .08f, .01f }; var l = g.AddComponent<LODGroup>(); l.SetLODs(levels.Select((r, i) => new LOD(h[Mathf.Min(i, 3)], r)).ToArray()); l.RecalculateBounds(); }
            var an = g.GetComponent<Animator>(); if (an == null) an = g.AddComponent<Animator>(); an.avatar = avatar; an.applyRootMotion = info.clips.Any(c => c.movement == "root"); an.runtimeAnimatorController = Controller(dir, name, info);
            var to = dir + "/" + name + ".prefab"; PrefabUtility.SaveAsPrefabAsset(g, to); return to;
        }
        finally { UnityEngine.Object.DestroyImmediate(g); }
    }

    static AnimatorController Controller(string dir, string name, Info info)
    {
        var path = dir + "/" + name + ".controller"; var c = AssetDatabase.LoadAssetAtPath<AnimatorController>(path); if (c == null) c = AnimatorController.CreateAnimatorControllerAtPath(path);
        AddClips(c, dir + "/" + info.files[0]);
        foreach (var f in Directory.GetFiles(dir + "/animations", "*.fbx")) AddClips(c, f.Replace('\\', '/'));
        return c;
    }

    internal static void AddClips(AnimatorController c, string path)
    {
        var m = c.layers[0].stateMachine;
        foreach (var clip in AssetDatabase.LoadAllAssetsAtPath(path).OfType<AnimationClip>().Where(k => !k.name.StartsWith("__preview__")))
        {
            var n = clip.name == "mixamo.com" ? Path.GetFileNameWithoutExtension(path) : clip.name; var s = m.states.Select(x => x.state).FirstOrDefault(x => x.name == n); if (s == null) s = m.AddState(n); s.motion = clip;
        }
        EditorUtility.SetDirty(c);
    }

    class Settings : AssetPostprocessor
    {
        bool Ours(string sub) { return assetPath.StartsWith(Home + "/") && assetPath.Contains("/" + sub + "/") && File.Exists(assetPath.Substring(0, assetPath.LastIndexOf("/" + sub + "/", StringComparison.Ordinal)) + "/crayon.json"); }
        void OnPreprocessTexture()
        {
            if (!Ours("textures")) return;
            var t = (TextureImporter)assetImporter; var n = Path.GetFileNameWithoutExtension(assetPath); t.maxTextureSize = 4096;
            if (n.EndsWith("_normal")) t.textureType = TextureImporterType.NormalMap; else if (n.EndsWith("_orm") || n.EndsWith("_unity")) t.sRGBTexture = false;
        }
        void OnPreprocessModel()
        {
            if (!Ours("animations") || !assetImporter.importSettingsMissing) return;
            var m = (ModelImporter)assetImporter; m.animationType = ModelImporterAnimationType.Human; m.avatarSetup = ModelImporterAvatarSetup.CreateFromThisModel; m.materialImportMode = ModelImporterMaterialImportMode.None;
        }
        static void OnPostprocessAllAssets(string[] fresh, string[] gone, string[] moved, string[] from)
        {
            foreach (var f in fresh.Where(x => x.StartsWith(Home + "/") && x.Contains("/animations/") && x.ToLowerInvariant().EndsWith(".fbx")))
            {
                var dir = f.Substring(0, f.IndexOf("/animations/", StringComparison.Ordinal)); var c = AssetDatabase.LoadAssetAtPath<AnimatorController>(dir + "/" + Path.GetFileName(dir) + ".controller"); if (c != null) AddClips(c, f);
            }
        }
    }
}
