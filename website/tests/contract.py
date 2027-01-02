import pathlib, struct, json
p=pathlib.Path(__file__).resolve().parents[1]
assert (p/'index.html').exists(), 'BATDECK landing not implemented'
h=(p/'index.html').read_text(encoding='utf-8')
assert 'BATDECK' in h and 'VX-1' not in h
for c in ('data-mode="0"','data-mode="1"','data-mode="2"','id="experience"','id="build"'):
    assert c in h,c
for finish in ('ivory','graphite'):
    b=(p/'public/models'/f'batdeck-{finish}.glb').read_bytes()
    n=struct.unpack_from('<I',b,12)[0]; g=json.loads(b[20:20+n])
    assert {'FRAME','STAND','SCREEN','GLASS','PCB','PORT_1','PORT_2'} <= {x['name'] for x in g['nodes']}
    assert g.get('images'), 'Native screen texture missing'
print('BATDECK product assets and UI contract OK')
