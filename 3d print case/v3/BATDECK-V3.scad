// BATDECK V3: rear-load bezel, rigid rear stand with M2x10 CSK screws in PLA.
// All panel coordinates refer to glass center; front is t=0, rear is positive t.
part="frame";
$fn=48;
w=124.4; h=76.8; r=4.8; lip=1.6; glass_w=114.4; glass_h=66.8;
pocket_w=115.4; pocket_h=67.8; aperture_w=112; aperture_h=64.4;
frame_back=14.9; plate_back=19.1; pad_front=12.99;
ang=40;c=cos(ang);s=sin(ang); y0=6+h*c/2; z0=18+h*s/2;
posts=[[-43.75,-25],[48.25,-25],[-43.75,25],[48.25,25]];
fasteners=[[-59.7,-25],[59.7,-25],[-59.7,25],[59.7,25]];
ports=[-8.6,8.6]; port_t=1.6+8.32;
eps=.05;
module flat(W,H,R,t,d){translate([0,0,t])linear_extrude(d)hull()
 for(i=[-1,1],j=[-1,1])translate([i*(W/2-R),j*(H/2-R)])circle(R);}
module range(x1,x2,v1,v2,t1,t2){translate([x1,v1,t1])cube([x2-x1,v2-v1,t2-t1]);}
module pose(){multmatrix([[1,0,0,0],[0,c,s,y0],[0,s,-c,z0],[0,0,0,1]])children();}
module xyz(x,v,t){translate([x,y0+c*v+s*t,z0+s*v-c*t])children();}
module yz(x,width){multmatrix([[0,0,1,x],[1,0,0,0],[0,1,0,0],[0,0,0,1]])linear_extrude(width,center=true)children();}
module portcuts(){
 for(v=ports){
  range(54.1,90,v-7.35,v+7.35,port_t-4.3,30);
  range(57.18,90,v-7.65,v+7.65,port_t-4.95,30);
 }
}
module frame(gauge=false){
 difference(){
  union(){
   hull(){flat(w-4,h-4,r-2,0,.05);flat(w,h,r,1.95,.05);}
   flat(w,h,r,1.95,(gauge?4.3:frame_back)-1.95);
  }
  flat(aperture_w,aperture_h,2.2,-1,lip+1.05);
  // Rear insertion pocket has half a millimeter nominal clearance per edge.
  flat(pocket_w,pocket_h,.8,lip,gauge?5:frame_back+2);
  if(!gauge){
   portcuts();
   for(k=fasteners)translate([k[0],k[1],7.6])cylinder(d=1.68,h=frame_back-7.6+eps);
  }
 }
}
module fastener_cuts(){
 for(k=fasteners)translate([k[0],k[1],0]){
  translate([0,0,frame_back-eps])cylinder(d=2.35,h=20);
  translate([0,0,plate_back-1.04])cylinder(d1=2.35,d2=4.43,h=1.04+eps);
 }
}
module rear_plate(){
 difference(){
  union(){
   // Crossbar and perimeter ring are behind the electronics.
   difference(){
    flat(w,h,r,frame_back,plate_back-frame_back);
    flat(113.8,66.2,3.5,frame_back-1,plate_back-frame_back+2);
   }
   for(v=[-25,25]) range(-60.1,60.1,v-4.4,v+4.4,frame_back,plate_back);
   // Metal standoff faces only, no fasteners touching the board.
   for(k=posts)translate([k[0],k[1],pad_front])cylinder(d=5.5,h=frame_back-pad_front+.2);
  }
  portcuts();
  // continuous rear cable relief avoids an isolated web between USB sockets
  range(56.8,90,-17,17,frame_back-.1,plate_back+1);
  fastener_cuts();
 }
}
module stand(){
 // Narrower base leaves direct rear screwdriver access outside both sides.
 union(){
  pose()rear_plate();
  translate([0,46,0])flat(110,86,5,0,5);
  // Two thick side gussets stay behind rear plate and outside central vent space.
  for(x=[-46,46]) hull(){
   xyz(x,27,plate_back-.8) sphere(d=6);
   xyz(x,-25,plate_back+.6) sphere(d=6);
   translate([x,85,4])cylinder(d=9,h=1);
  }
 }
}
module device_envelope(){
 // Conservative panel envelopes derived from earlier vendor drawing/model checks.
 // Glass envelope is offset to rest behind lip, and rear items have 0.17mm delta.
 range(-57.2,57.2,-33.4,33.4,lip+.01,7.14);
 range(-49.6,55.35,-31.38,31.38,7.05,12.91);
 range(-31.35,21,-29.58,29.58,12.81,14.44);
 range(27.95,34.65,-29.4,29.4,12.81,13.49);
}
module plug_probe(){
 for(v=ports){
  range(54.97,75,v-4.9,v+4.9,port_t-2.3,port_t+2.3);
  range(57.26,85,v-7.1,v+7.1,port_t-4.15,port_t+4.15);
 }
}
module screw_probe(){
 for(k=fasteners)translate([k[0],k[1],plate_back-10])cylinder(d=2,h=10);
}
module driver_probe(){
 for(k=fasteners)translate([k[0],k[1],plate_back+.03])cylinder(d=5,h=80);
}
module testblock(){
 difference(){
  cube([22,12,12],center=false);
  for(i=[0:2])translate([4+7*i,6,0]){
   translate([0,0,1])cylinder(d=1.6+.1*i,h=8);
   translate([0,0,7.8])cylinder(d=2.35,h=5);
   translate([0,0,10.96])cylinder(d1=2.35,d2=4.43,h=1.1);
  }
 }
}
if(part=="frame")frame();
if(part=="stand")stand();
if(part=="fit")frame(true);
if(part=="screw_test")testblock();
if(part=="device_frame")intersection(){frame();device_envelope();}
if(part=="device_stand")intersection(){stand();pose()device_envelope();}
if(part=="plug_check")intersection(){union(){pose()frame();stand();}pose()plug_probe();}
if(part=="mating_check")intersection(){pose()frame();stand();}
if(part=="screw_board")intersection(){device_envelope();screw_probe();}
if(part=="driver_check")intersection(){stand();pose()driver_probe();}
if(part=="assembled"){color("#efebdf")pose()frame();color("#6c7882")stand();color("#282d34")pose()device_envelope();}
