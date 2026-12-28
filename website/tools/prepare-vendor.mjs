import { cp, mkdir } from 'node:fs/promises';
const r = new URL('../', import.meta.url);
const files = ['build/three.module.js','build/three.core.js',
'examples/jsm/loaders/GLTFLoader.js','examples/jsm/controls/OrbitControls.js',
'examples/jsm/utils/BufferGeometryUtils.js','examples/jsm/utils/SkeletonUtils.js'];
await mkdir(new URL('dist/vendor/',r), { recursive:true });
for (const f of files) { const dest=f.replace(/^build\//,'').replace(/^examples\/jsm\//,'addons/');
const out=new URL('dist/vendor/'+dest,r);
await mkdir(new URL('./',out),{recursive:true});
await cp(new URL('node_modules/three/'+f,r),out);
}
console.log('Local Three.js modules ready.');
