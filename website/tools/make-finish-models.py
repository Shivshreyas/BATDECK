from pathlib import Path
import json,struct
p=Path(__file__).resolve().parents[1]
source=p/'tools/source-cad.glb'
raw=source.read_bytes(); n=struct.unpack_from('<I',raw,12)[0]; orig=json.loads(raw[20:20+n]); binary=raw[20+n:]
for name,col in [('ivory',[.77,.79,.78,1]),('graphite',[.032,.041,.048,1])]:
    g=json.loads(json.dumps(orig))
    for m in g['materials']:
        q=m['pbrMetallicRoughness']
        if m['name']=='Graphite PLA':
            m['name']=name.title()+' / satin microtexture PLA'
            q['baseColorFactor']=col; q['roughnessFactor']=.44 if name=='ivory' else .52
        if m['name']=='Glass': q['roughnessFactor']=.16
        if m['name']=='Native LVGL dashboard':
            m['emissiveFactor']=[.38,.38,.38]; m['emissiveTexture']=q['baseColorTexture']
    g['asset']['generator']='BATDECK product studio | physical V3 CAD derivatives'
    data=json.dumps(g,separators=(',',':')).encode(); data+=b' '*((-len(data))%4)
    result=struct.pack('<III',0x46546c67,2,20+len(data)+len(binary))+struct.pack('<II',len(data),0x4e4f534a)+data+binary
    (p/'public/models'/f'batdeck-{name}.glb').write_bytes(result)
print('Generated ivory and graphite product models from the original CAD.')
