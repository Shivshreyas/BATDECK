(() => {
  const screens = [
    {id:'dashboard', title:'Command Center', alt:'Native dashboard with media, telemetry, app launch and volume', desc:'Media, PC telemetry, quick launch and volume. Your everyday actions on one compact dashboard.', hint:'Try tapping the media buttons, Mixer, or Shortcuts.', controls:[
      ['Previous track',3.5,60.5,16,16,'Previous track · preview action'],['Play or pause',20.5,60.5,16,16,'Play / pause · preview action'],['Next track',38,60.5,16,16,'Next track · preview action'],
      ['Open Helium',57,25,41,18,'Quick launch: Helium · preview action'],['Open Discord',57,44,41,18,'Quick launch: Discord · preview action'],['Open Steam',57,62,41,18,'Quick launch: Steam · preview action'],
      ['Audio mixer',2,82,49,16,'mixer'],['Screenshot',52,82,13,16,'Screenshot · preview action'],['Lock PC',66,82,14,16,'Lock PC · preview action'],['Show shortcuts',80,82,18,16,'shortcuts']]},
    {id:'shortcuts',title:'Precision Grid',alt:'Native 12-button shortcut page with unified lime icons',desc:'Twelve configurable, touch-friendly buttons per page. Launch apps and macros, and swipe between surfaces.',hint:'Tap any shortcut to preview its action.',controls:['Screenshot','Clipboard','Emoji','Color picker','OCR text','Always on top','Calculator','Notepad','Task Manager','Settings','PowerToys Run','Plain paste'].map((label,i)=>[label,1.8+(i%4)*24.1,2.7+Math.floor(i/4)*29,24.1,29,label+' · preview action'])},
    {id:'mixer',title:'Audio Mixer',alt:'Native mixer with master output and per-app volume',desc:'Adjust your master output and supported Windows audio sessions independently. Mute controls are always in reach.',hint:'Tap a row to explore the mixer controls.',controls:[['Master output',2,3,24,94,'Master output · preview control'],['Microphone',27,3,71,22,'Microphone · individual volume and mute'],['Browser',27,27,71,22,'Browser · individual volume and mute'],['Discord',27,51,71,22,'Discord · individual volume and mute'],['OBS',27,75,71,22,'OBS · individual volume and mute']]},
    {id:'boot',title:'BATDECK startup',alt:'BATDECK native startup screen',desc:'The matching startup and companion branding finish the experience. Built for your desk, not a generic dev kit.',hint:'Swipe or select Command Center to continue.',controls:[]}
  ];
  let index=0;
  const tabs=[...document.querySelectorAll('[role=tab]')], img=document.getElementById('screen-image'), panel=document.getElementById('panel-screen'), overlay=document.getElementById('hotspots'), feedback=document.getElementById('demo-feedback');
  const select=(i,{focus=false}={})=>{
    index=(i+screens.length)%screens.length;
    const s=screens[index];
    tabs.forEach((t,j)=>{t.setAttribute('aria-selected',j===index?'true':'false');t.tabIndex=j===index?0:-1});
    if(focus)tabs[index].focus();
    panel.setAttribute('aria-labelledby','tab-'+s.id);
    img.src='assets/'+s.id+'.png'; img.alt=s.alt;
    document.getElementById('demo-title').textContent=s.title;
    document.getElementById('demo-desc').textContent=s.desc;
    feedback.textContent=s.hint;
    document.getElementById('counter').textContent=String(index+1).padStart(2,'0')+' / 04';
    overlay.replaceChildren(...s.controls.map(([label,x,y,w,h,action])=>{
      const b=document.createElement('button');b.type='button';b.setAttribute('aria-label',label);b.title=label;
      Object.assign(b.style,{left:x+'%',top:y+'%',width:w+'%',height:h+'%'});
      b.addEventListener('click',()=>{const j=screens.findIndex(v=>v.id===action);if(j!==-1){select(j);tabs[j].focus()}else{feedback.textContent=action+' (no PC command sent).'}});
      return b;
    }));
  };
  tabs.forEach((tab,i)=>{tab.addEventListener('click',()=>select(i));tab.addEventListener('keydown',e=>{if(['ArrowLeft','ArrowRight','Home','End'].includes(e.key)){e.preventDefault();select(e.key==='Home'?0:e.key==='End'?screens.length-1:i+(e.key==='ArrowLeft'?-1:1),{focus:true})}})});
  document.getElementById('prev').addEventListener('click',()=>select(index-1));document.getElementById('next').addEventListener('click',()=>select(index+1));
  let start=null;
  panel.addEventListener('touchstart',e=>{const t=e.changedTouches[0];start={x:t.clientX,y:t.clientY}},{passive:true});
  panel.addEventListener('touchend',e=>{if(!start)return;const t=e.changedTouches[0],dx=t.clientX-start.x,dy=t.clientY-start.y;start=null;if(Math.abs(dx)>55&&Math.abs(dx)>Math.abs(dy)*1.5)select(index+(dx<0?1:-1))},{passive:true});
  select(0);
  const pageProgress=()=>document.documentElement.style.setProperty('--page-progress',String(window.scrollY/Math.max(1,document.documentElement.scrollHeight-window.innerHeight)));window.addEventListener('scroll',pageProgress,{passive:true});pageProgress();
  if('IntersectionObserver' in window&&!matchMedia('(prefers-reduced-motion: reduce)').matches){document.documentElement.classList.add('motion');const o=new IntersectionObserver(es=>es.forEach(e=>{if(e.isIntersecting){e.target.classList.add('visible');o.unobserve(e.target)}}),{threshold:.1});document.querySelectorAll('.reveal').forEach(el=>o.observe(el))}
})();
