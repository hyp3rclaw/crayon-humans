import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';

import { Rig, label } from './rig/crayon-rig.js';

const plain = s => s.replace(/_loop$/, ''), V = (x = 0, y = 0, z = 0) => new THREE.Vector3(x, y, z), Q = () => new THREE.Quaternion();

export async function loadCharacter(url, { distances = [4, 9, 22], loader = new GLTFLoader() } = {}) {
  let info = { files: [url.split('/').pop()], clips: [] }, base = url.slice(0, url.lastIndexOf('/') + 1);
  if (!/\.(glb|gltf)$/i.test(url)) { base = url.endsWith('/') ? url : url + '/'; info = await (await fetch(base + 'crayon.json')).json(); if (!Array.isArray(info.files) || !info.files.length || !info.files.every(f => typeof f === 'string' && /^[^/\\:]+\.(glb|gltf)$/i.test(f))) throw new Error('crayon.json does not name the files of a character'); }
  const files = await Promise.all(info.files.map(f => loader.loadAsync(base + f)));
  return new Character(files, info, distances);
}

export class Character {
  constructor(files, info, distances) {
    this.info = info; this.object = files[0].scene; this.object.name = info.name || 'Character'; this.distances = distances; this.clips = {}; this.now = null; this.bones = {}; this.levels = [];
    this.object.traverse(o => { if (o.isBone) this.bones[o.name] = o; });
    files.forEach((g, i) => { const list = []; g.scene.traverse(o => { if (o.isSkinnedMesh) list.push(o); });
      if (i) for (const m of list) { m.updateMatrixWorld(true); const s = new THREE.Skeleton(m.skeleton.bones.map(b => this.bones[b.name] || this.bones.root), m.skeleton.boneInverses); this.object.add(m); m.bind(s, m.bindMatrix); m.visible = false; }
      for (const m of list) { m.castShadow = m.receiveShadow = true; m.frustumCulled = false; } this.levels.push(list); });
    this.mixer = new THREE.AnimationMixer(this.object); this.mixer.addEventListener('finished', e => { if (this.then && e.action === this.now) this.play(this.then); });
    for (const c of files[0].animations) this.clips[plain(c.name)] = c; this.speeds = Object.fromEntries((info.clips || []).map(c => [plain(c.name), c.metresPerSecond || 0]));
    this.faces = {}; for (const m of this.levels.flat()) for (const [n, k] of Object.entries(m.morphTargetDictionary || {})) (this.faces[n] ??= []).push([m, k]);
    this.rest = rest(this.object); try { this.rig = new Rig(Rig.joints(this.object)); } catch { this.rig = null; }
  }
  get names() { return Object.keys(this.clips); }
  speed(name) { return this.speeds[plain(name)] || 0; }
  play(name, { fade = .25, loop, speed = 1, then = null } = {}) {
    const c = this.clips[plain(name)]; if (!c) throw new Error(`No animation called ${name}. There are: ${this.names.join(', ')}`);
    const a = this.mixer.clipAction(c), old = this.now; a.reset().setEffectiveTimeScale(speed).setEffectiveWeight(1); const once = loop === false || then !== null; a.setLoop(once ? THREE.LoopOnce : THREE.LoopRepeat, Infinity); a.clampWhenFinished = once; a.play(); if (old && old !== a && fade) a.crossFadeFrom(old, fade, false); else if (old && old !== a) old.stop(); this.now = a; this.then = then; return a;
  }
  stop() { this.mixer.stopAllAction(); this.now = null; }
  face(name, value) { for (const [m, k] of this.faces[name] || []) m.morphTargetInfluences[k] = value; }
  dressed(action) { const c = action.getClip(); return (this.has ??= new Map()).get(c) ?? (this.has.set(c, c.tracks.some(t => /^cloth_/.test(t.name))), this.has.get(c)); }
  update(dt, camera) {
    this.mixer.update(dt); if (this.rig && this.now) this.rig.take(this.object, true, !this.dressed(this.now)); if (!camera || this.levels.length < 2) return; const d = camera.getWorldPosition(V()).distanceTo(this.object.getWorldPosition(V())); let l = 0; while (l < this.levels.length - 1 && d > this.distances[l]) l++; if (l !== this.level) { this.level = l; this.levels.forEach((L, i) => L.forEach(m => { m.visible = i === l; })); }
  }
  async addAnimations(source, name) {
    const file = typeof source === 'string' ? source : source.name, ext = file.split('?')[0].split('.').pop().toLowerCase(), data = typeof source === 'string' ? await (await fetch(source)).arrayBuffer() : await source.arrayBuffer(); name ??= file.split('?')[0].split('/').pop().replace(/\.\w+$/, ''); let root, clips;
    if (ext === 'bvh') { const { BVHLoader } = await import('three/addons/loaders/BVHLoader.js'), r = new BVHLoader().parse(new TextDecoder().decode(data)); root = new THREE.Group(); root.add(r.skeleton.bones[0]); clips = [r.clip]; }
    else if (ext === 'fbx') { const { FBXLoader } = await import('three/addons/loaders/FBXLoader.js'); root = new FBXLoader().parse(data, ''); clips = root.animations; }
    else if (ext === 'glb' || ext === 'gltf') { const g = await new GLTFLoader().parseAsync(data, ''); root = g.scene; clips = g.animations; } else throw new Error('Pick a .bvh, .fbx, .glb or .gltf file');
    clips = clips.filter(c => c.duration > .05); if (!clips.length) throw new Error('There is no animation in this file'); const made = [];
    for (const c of clips) { const n = clips.length > 1 ? `${name} ${c.name.split('|').pop()}` : name; this.clips[n] = retarget(root, c, this.rest, n); made.push(n); } return made;
  }
}

const FINGER = { thumb: 'thumb', index: 'index|point|pointer|fore', middle: 'middle|mid', ring: 'ring', pinky: 'pinky|little|small' };
const BODY = { pelvis: 'hips?|pelvis|jbipchips', neck_01: 'neck0?1?', head: 'head', clavicle: 'clavicle|shoulder|collar|collarbone', upperarm: 'upperarm|arm|uparm|shldr|armstretch', lowerarm: 'lowerarm|forearm|loarm|elbow|forearmstretch', hand: 'hand|wrist', thigh: 'thigh|upleg|upperleg|hip|thighstretch', calf: 'calf|leg|lowerleg|lowleg|shin|knee|legstretch', foot: 'foot|ankle', ball: 'ball|toebase|toes?|toe0|toe1' };
export function guessBones(bones) {
  const out = {}, spine = [], up = Object.fromEntries(bones), deep = n => { let d = 0; while (up[n] && d < 99) { n = up[n]; d++; } return d; }, meta = bones.some(([n]) => /thumb.*metacarpal/i.test(n));
  for (const [name] of bones) { let n = name.replace(/^.*[:|]/, '').replace(/^(mixamorig\d*[ _.-]*|bip\d*[ _.-]+|(def|org|j_bip|valvebiped|cc_base|character\d*|rig)[ _.-]+)/i, ''), s = '', m = n.match(/^(left|right)(.+)$/i) || n.match(/^([lr])[ _.-](.+)$/i) || n.match(/^([lr])([A-Z].+)$/);
    if (m) [, s, n] = m; else if ((m = n.match(/^(.+?)[ _.-]?(left|right)$/i) || n.match(/^(.+)[ _.-]([lr])$/i))) [, n, s] = m; else if ((m = n.match(/^(.+)[ _.-]([lr])[ _.-](.+)$/i))) { n = m[1] + m[3]; s = m[2]; } s = s[0]?.toLowerCase() || ''; n = n.replace(/[ _.-]/g, '').toLowerCase();
    if (/twist|roll|ik|pole|end$|nub|site|helper|socket|ctrl/.test(n)) continue; const f = s && Object.keys(FINGER).find(k => new RegExp(`^(hand|f|finger)?(${FINGER[k]})(finger)?(proximal|intermediate|distal|metacarpal|\\d+)?$`).test(n));
    if (f) { if (n.includes('metacarpal') && f !== 'thumb') continue; const d = n.match(/\d+$/), k = d ? +d[0] : { metacarpal: 1, proximal: f === 'thumb' && meta ? 2 : 1, intermediate: 2, distal: 3 }[(n.match(/(metacarpal|proximal|intermediate|distal)$/) || [])[0]]; if (k >= 1 && k <= 3) out[`${f}_0${k}_${s}`] ??= name; continue; }
    if (!s && /^(spine|chest|upperchest|abdomen|torso|lowerback|waist|spineupper|spinelower)\d*$/.test(n)) { spine.push(name); continue; }
    for (const k in BODY) { const mid = /pelvis|neck|head/.test(k); if (mid === !s && new RegExp(`^(${BODY[k]})$`).test(n)) { const key = mid ? k : `${k}_${s}`; if (!out[key]) { out[key] = name; break; } } } }
  for (const s of 'lr') { if (!out['upperarm_' + s] && out['clavicle_' + s]) { out['upperarm_' + s] = out['clavicle_' + s]; delete out['clavicle_' + s]; } if (out['calf_' + s] && !out['thigh_' + s]) delete out['calf_' + s]; }
  spine.sort((a, b) => deep(a) - deep(b)); (({ 1: ['spine_03'], 2: ['spine_01', 'spine_04'], 3: ['spine_01', 'spine_03', 'spine_05'] })[spine.length] || ['spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05']).forEach((k, i) => { if (spine[i]) out[k] = spine[i]; }); return out;
}

function rest(root) {
  root.updateMatrixWorld(true); const R = {}; root.traverse(o => { if (o.isBone) { const p = V(), q = Q(); o.matrixWorld.decompose(p, q, V()); R[o.name] = { p, q, up: o.parent?.isBone ? o.parent.name : '', local: o.quaternion.clone(), bone: o }; } });
  const bind = {}; root.traverse(o => { if (o.isSkinnedMesh) o.skeleton.bones.forEach((b, i) => { if (!R[b.name] || bind[b.name]) return; const p = V(), q = Q(); o.skeleton.boneInverses[i].clone().invert().decompose(p, q, V()); bind[b.name] = { p, q }; }); });
  const map = guessBones(Object.entries(R).map(([n, b]) => [n, b.up])), need = ['pelvis', 'head', 'thigh_l', 'thigh_r', 'calf_l'], P = X => Object.fromEntries(need.map(k => [k, X[map[k]].p])); if (R.pelvis && R.thigh_twist_01_l || !need.every(k => bind[map[k]])) return R;
  const A = P(R), B = P(bind), e = new THREE.Matrix4().makeRotationFromQuaternion(facing(A, false).multiply(facing(B, false).invert())).elements, x = V(e[0], e[1], e[2]), y = V(e[4], e[5], e[6]), snap = (v, not) => { const L = v.toArray().map((c, i) => i === not ? 0 : Math.abs(c)), i = L.indexOf(Math.max(...L)), r = V(); r.setComponent(i, Math.sign(v.getComponent(i))); return [r, i]; }, [sx, ix] = snap(x), [sy] = snap(y, ix), T = Q().setFromRotationMatrix(new THREE.Matrix4().makeBasis(sx, sy, sx.clone().cross(sy))), k = long(A) / long(B);
  for (const n in bind) { R[n].p = bind[n].p.applyQuaternion(T).multiplyScalar(k); R[n].q = T.clone().multiply(bind[n].q); } return R;
}
const long = P => P.thigh_l.distanceTo(P.calf_l) + (P.foot_l ? P.calf_l.distanceTo(P.foot_l) : P.pelvis.distanceTo(P.head));
const NEXT = { upperarm: 'lowerarm', lowerarm: 'hand', hand: 'middle_01', thigh: 'calf', calf: 'foot' }, next = k => { const m = k.match(/^(\w+)_([lr])$/); if (!m) return null; if (NEXT[m[1]]) return `${NEXT[m[1]]}_${m[2]}`; const f = m[1].match(/^(\w+)_0([12])$/); return f ? `${f[1]}_0${+f[2] + 1}_${m[2]}` : null; };
const facing = (p, stand = true) => { const x = p.thigh_l.clone().sub(p.thigh_r), up = p.head.clone().sub(p.pelvis).normalize(); if (stand && up.y > .7) up.set(0, 1, 0); const z = x.normalize().cross(up).normalize(); return Q().setFromRotationMatrix(new THREE.Matrix4().makeBasis(up.clone().cross(z).normalize(), up, z)); };
export function retarget(root, clip, ours, name = clip.name, fps = 30) {
  const theirs = rest(root), found = guessBones(Object.entries(theirs).map(([n, b]) => [n, b.up])), pairs = Object.fromEntries(Object.entries(found).filter(([k]) => ours[k])), need = ['pelvis', 'head', 'thigh_l', 'thigh_r', 'calf_l', 'upperarm_l', 'upperarm_r'].filter(k => !pairs[k]); if (need.length) throw new Error('The bones of this skeleton were not recognised: ' + need.join(', '));
  const A = {}, B = {}; for (const k in pairs) { A[k] = ours[k].p; B[k] = theirs[pairs[k]].p; } const turn = facing(A).multiply(facing(B).invert()), back = turn.clone().invert(), dir = (P, a, b) => P[b].clone().sub(P[a]).normalize(), size = long(A) / long(B), fix = {};
  for (const k in pairs) { let a = k, b = next(k); if (k.startsWith('spine')) [a, b] = ['pelvis', 'neck_01']; if (k === 'neck_01') b = 'head'; if (b && pairs[b] && pairs[a]) fix[k] = Q().setFromUnitVectors(dir(A, a, b), dir(B, a, b).applyQuaternion(turn)); } for (const k in pairs) { const m = k.match(/^(\w+)_03_([lr])$/); if (m && fix[`${m[1]}_02_${m[2]}`]) fix[k] = fix[`${m[1]}_02_${m[2]}`]; }
  const order = [], walk = n => { order.push(n); for (const k in ours) if (ours[k].up === n) walk(k); }; walk(Object.keys(ours).find(k => !ours[k].up)); const local = {}; for (const k of order) local[k] = ours[k].up ? ours[ours[k].up].q.clone().invert().multiply(ours[k].q) : ours[k].q.clone();
  const mixer = new THREE.AnimationMixer(root), n = Math.max(1, Math.round(clip.duration * fps)), times = Float32Array.from({ length: n + 1 }, (_, i) => i / n * clip.duration), rot = Object.fromEntries(Object.keys(pairs).map(k => [k, []])), hips = [], last = {}, low = R => Math.min(...['foot_l', 'foot_r'].filter(k => R[k]).map(k => R[k].p.y)), ankle = low(ours), deep = Math.min(...Object.values(theirs).map(b => b.p.y)), sole = pairs.foot_l ? theirs[pairs.foot_l].p.y - (Math.abs(deep) * size > .25 ? deep : 0) : 0; let ground = Infinity; const way = [], p = V(), s = V(), q = Q(), hip = ours[ours.pelvis.up]; mixer.clipAction(clip).setLoop(THREE.LoopOnce).play().clampWhenFinished = true;
  for (let f = 0; f <= n; f++) { mixer.setTime(Math.min(times[f], clip.duration - 1e-5)); root.updateMatrixWorld(true); const W = {}; for (const k of order) { const u = ours[k].up ? W[ours[k].up] : Q(); if (!pairs[k]) { W[k] = u.clone().multiply(local[k]); continue; } const t = theirs[pairs[k]]; t.bone.matrixWorld.decompose(p, q, s); const g = turn.clone().multiply(q).multiply(t.q.clone().invert()).multiply(back); if (fix[k]) g.multiply(fix[k]); W[k] = g.multiply(ours[k].q); const l = u.clone().invert().multiply(W[k]).normalize(); if (last[k] && l.dot(last[k]) < 0) l.set(-l.x, -l.y, -l.z, -l.w); last[k] = l; rot[k].push(l.x, l.y, l.z, l.w); if (k === 'pelvis') hips.push(p.clone()); if (k === 'foot_l' || k === 'foot_r') ground = Math.min(ground, p.y); } }
  const off = Math.abs(ground - sole) * size > .25 && ground < Infinity ? ground - sole : 0; const high = A.foot_l && B.foot_l ? Math.max(-.12, Math.min(.12, A.pelvis.y - A.foot_l.y - (B.pelvis.y - B.foot_l.y) * size)) : 0; for (const h of hips) { const at = h.clone(); at.y -= off; at.x -= hips[0].x; at.z -= hips[0].z; at.applyQuaternion(turn).multiplyScalar(size); at.y += Math.max(-.06, Math.min(.06, ankle - sole * size)) + high; at.x += A.pelvis.x; at.z += A.pelvis.z; at.sub(hip.p).applyQuaternion(hip.q.clone().invert()); way.push(at.x, at.y, at.z); }
  mixer.stopAllAction(); return new THREE.AnimationClip(name, clip.duration, [...Object.entries(rot).map(([k, v]) => new THREE.QuaternionKeyframeTrack(k + '.quaternion', times, v)), new THREE.VectorKeyframeTrack('pelvis.position', times, way)]);
}
