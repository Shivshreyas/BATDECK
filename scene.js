import * as THREE from 'three';
import {GLTFLoader} from './vendor/addons/loaders/GLTFLoader.js';
import {OrbitControls} from './vendor/addons/controls/OrbitControls.js';
import {SoftwareCADRenderer} from './software-cad.js';
const clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
const stage=document.getElementById('cad-stage');
if(stage)boot(stage).catch(err=>{console.warn('3D preview unavailable:',err.message);stage.dataset.state='fallback';stage.dataset.error=String(err.message);const s=document.getElementById('cad-status');if(s)s.textContent='3D unavailable. Showing the actual CAD render instead.';});
async function boot(stage){
 const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
 const mobile=matchMedia('(max-width: 760px)').matches;
 let canvas=stage.querySelector('canvas');
 const camera=new THREE.PerspectiveCamera(33,1,.01,100);camera.position.set(1.32,.85,2.35);
 const scene=new THREE.Scene();
 let renderer;try{renderer=new THREE.WebGLRenderer({canvas,antialias:true,alpha:true,powerPreference:mobile?'low-power':'high-performance'});renderer.outputColorSpace=THREE.SRGBColorSpace;renderer.toneMapping=THREE.ACESFilmicToneMapping;renderer.toneMappingExposure=1.25;}catch(error){const replacement=canvas.cloneNode(false);canvas.replaceWith(replacement);canvas=replacement;renderer=new SoftwareCADRenderer(canvas);stage.dataset.renderMode='software';}renderer.setPixelRatio(Math.min(devicePixelRatio,mobile?1.4:1.75));renderer.setClearColor(0x000000,0);
 const amb=new THREE.HemisphereLight(0xffffff,0x465449,2.1);scene.add(amb);
 const addLight=(color,intensity,pos)=>{const l=new THREE.DirectionalLight(color,intensity);l.position.set(...pos);scene.add(l);};
 addLight(0xffffff,3.2,[-2.8,4,4]);addLight(0xc3ddff,1.35,[4,3,-2]);addLight(0xd3ee8d,.65,[-2,1,-4]);
 const gltf=await new GLTFLoader().loadAsync(renderer.software?'./assets/batdeck-v3-lite.glb':'./assets/batdeck-v3.glb');
 const model=gltf.scene;scene.add(model);
 const box=new THREE.Box3().setFromObject(model);const size=box.getSize(new THREE.Vector3());if(!Number.isFinite(size.x)||size.x<1)throw Error('Invalid CAD geometry');
 const parts={frame:model.getObjectByName('FRAME'),stand:model.getObjectByName('STAND'),screen:model.getObjectByName('SCREEN'),glass:model.getObjectByName('GLASS'),pcb:model.getObjectByName('PCB'),port1:model.getObjectByName('PORT_1'),port2:model.getObjectByName('PORT_2')};if(Object.values(parts).some(x=>!x))throw Error('CAD assembly parts missing');
 const pos=new Map(Object.values(parts).map(o=>[o,o.position.clone()]));
 const front=new THREE.Vector3(0,Math.cos(40*Math.PI/180),Math.sin(40*Math.PI/180));
 const offsets=new Map([[parts.frame,.60],[parts.screen,.32],[parts.glass,.32],[parts.pcb,.13],[parts.port1,.13],[parts.port2,.13],[parts.stand,-.28]]);
 const finishMeshes=[parts.frame,parts.stand].flatMap(o=>{const list=[];o.traverse(n=>{if(n.isMesh)list.push(n)});return list});
 const target=new THREE.Vector3(0,0,0), temp=new THREE.Vector3();
 const poses=[];
 const keyframes=[
  {p:[1.38,.85,2.45],t:[0,0,0],e:0},
  {p:[.08,1.02,1.98],t:[0,.08,.12],e:0},
  {p:[2.20,.86,-1.75],t:[0,0,0],e:0},
  {p:[2.7,1.1,2.5],t:[0,.13,0],e:1},
  {p:[-1.34,.75,2.5],t:[0,0,0],e:0}
 ];
 for(const k of keyframes)poses.push(new THREE.Spherical().setFromVector3(new THREE.Vector3(...k.p)));
 let inspect=false, explosion=0, forcedExplode=null, currentProgress=0, px=0, py=0, visible=true;
 const controls=new OrbitControls(camera,canvas);controls.enabled=false;controls.enableDamping=true;controls.dampingFactor=.08;controls.minDistance=1.1;controls.maxDistance=5.6;controls.enablePan=false;controls.target.copy(target);
 const status=document.getElementById('cad-status'), inspectBtn=document.getElementById('cad-inspect'), explodeBtn=document.getElementById('cad-explode'), resetBtn=document.getElementById('cad-reset'), finishBtn=document.getElementById('cad-finish'), zoomIn=document.getElementById('cad-zoom-in'),zoomOut=document.getElementById('cad-zoom-out');
 const chapters=[...document.querySelectorAll('[data-cad-chapter]')];
 const indexLabel=document.getElementById('cad-index'),progressBar=document.getElementById('cad-progress');
 const resize=()=>{const w=canvas.clientWidth,h=canvas.clientHeight;if(w&&h){renderer.setSize(w,h,false);camera.aspect=w/h;camera.fov=w/h<.9?43:33;camera.updateProjectionMatrix();}};
 new ResizeObserver(resize).observe(canvas);resize();
 const setStatus=s=>{if(status)status.textContent=s;};
 const restore=()=>{inspect=false;controls.enabled=false;stage.classList.remove('inspecting');inspectBtn?.setAttribute('aria-pressed','false');if(inspectBtn)inspectBtn.textContent='Inspect 360°';forcedExplode=null;explodeBtn?.setAttribute('aria-pressed','false');setStatus('Scroll to explore the assembly.');};
 inspectBtn?.addEventListener('click',()=>{if(inspect){restore();return}inspect=true;controls.enabled=true;controls.target.copy(target);controls.update();stage.classList.add('inspecting');inspectBtn.setAttribute('aria-pressed','true');inspectBtn.textContent='Return to scroll';setStatus('Drag to rotate. Use zoom controls or pinch.');});
 explodeBtn?.addEventListener('click',()=>{forcedExplode=forcedExplode===1?0:1;explodeBtn.setAttribute('aria-pressed',String(forcedExplode===1));setStatus(forcedExplode?'Exploded assembly: frame, display, board and stand.':'Assembly closed.');});
 resetBtn?.addEventListener('click',restore);
 let ivory=false;finishBtn?.addEventListener('click',()=>{ivory=!ivory;for(const mesh of finishMeshes){mesh.material.color.set(ivory?0xd3d8d9:0x535c60);mesh.material.needsUpdate=true;}finishBtn.textContent=ivory?'Graphite finish':'Ivory finish';setStatus(ivory?'Ivory finish preview.':'Graphite finish preview.');});
 const zoom=(scale)=>{if(!inspect)inspectBtn?.click();camera.position.sub(controls.target).multiplyScalar(scale).add(controls.target);controls.update();};
 zoomIn?.addEventListener('click',()=>zoom(.88));zoomOut?.addEventListener('click',()=>zoom(1.13));
 stage.addEventListener('pointermove',e=>{const r=stage.getBoundingClientRect();px=clamp((e.clientX-r.left)/r.width*2-1,-1,1);py=clamp((e.clientY-r.top)/r.height*2-1,-1,1);});
 stage.addEventListener('pointerleave',()=>{px=0;py=0;});
 new IntersectionObserver(es=>visible=es[0].isIntersecting,{threshold:0}).observe(stage);
 const progress=()=>{if(!chapters.length)return 0;const anchor=innerHeight*(mobile?.71:.50);let selected=0;for(let i=0;i<chapters.length-1;i++){const a=chapters[i].getBoundingClientRect(),b=chapters[i+1].getBoundingClientRect();const centerA=a.top+a.height*.5,centerB=b.top+b.height*.5;if(anchor>=centerB){selected=i+1;continue;}if(anchor>centerA){selected=i+clamp((anchor-centerA)/(centerB-centerA),0,1);}break;}return clamp(selected,0,keyframes.length-1);};
 let last=performance.now();let prevTick=0;function frame(now){
  requestAnimationFrame(frame);if(renderer.software&&now-prevTick<42)return;prevTick=now;if(!visible||document.hidden){last=now;return;}
  const dt=Math.min((now-last)/1000,.05);last=now;const k=reduced?1:1-Math.exp(-7*dt);
  const targetP=progress();currentProgress+=(targetP-currentProgress)*k;const i=Math.floor(currentProgress);const j=Math.min(i+1,keyframes.length-1),u=clamp(currentProgress-i,0,1),a=keyframes[i],b=keyframes[j];const sm=u*u*(3-2*u);
  const actualExplosion=forcedExplode??(a.e+(b.e-a.e)*sm);explosion+=(actualExplosion-explosion)*k;
  for(const [o,v] of offsets)o.position.copy(pos.get(o)).addScaledVector(front,v*explosion);
  if(!inspect){
    const pa=poses[i],pb=poses[j],dtheta=((pb.theta-pa.theta+Math.PI*3)%(Math.PI*2))-Math.PI;temp.setFromSphericalCoords(pa.radius+(pb.radius-pa.radius)*sm,pa.phi+(pb.phi-pa.phi)*sm,pa.theta+dtheta*sm);if(forcedExplode===1){temp.lerp(new THREE.Vector3(2.7,1.1,2.5),explosion);}
    temp.multiplyScalar(1+.20*explosion);if(!reduced){temp.x+=px*.12;temp.y-=py*.08;}
    if(mobile)temp.multiplyScalar(.94);camera.position.lerp(temp,k);
    target.fromArray(a.t).lerp(new THREE.Vector3(...b.t),sm);if(forcedExplode===1)target.lerp(new THREE.Vector3(0,.13,0),explosion);camera.lookAt(target);
  }else controls.update();
  stage.dataset.exploded=String(explosion>.75);if(progressBar)progressBar.value=currentProgress;if(indexLabel)indexLabel.textContent=String(Math.round(currentProgress)+1).padStart(2,'0')+' / 05';
  stage.style.setProperty('--parallax-x',reduced?'0px':(px*12)+'px');stage.style.setProperty('--parallax-y',reduced?'0px':(py*9)+'px');
  renderer.render(scene,camera);
 }
 canvas.addEventListener('webglcontextlost',event=>{event.preventDefault();stage.dataset.state='fallback';visible=false;setStatus('3D context lost. Showing the CAD render.');});
 stage.dataset.state='ready';if(!renderer.software)stage.dataset.renderMode='webgl';setStatus('Live 3D CAD · scroll to explore');requestAnimationFrame(frame);
}
