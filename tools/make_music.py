"""BGM generation with ACE-Step 1.5 (MIT) running locally. usage: python make_music.py [track ...]"""
import sys, os, time, shutil
R=os.path.abspath(os.path.join(os.path.dirname(__file__),'..')); A=os.path.join(R,'.toolchain','ace','repo'); sys.path.insert(0,A); os.chdir(A)
from acestep.handler import AceStepHandler
from acestep.llm_inference import LLMHandler
from acestep.inference import GenerationParams, GenerationConfig, generate_music
ED="""[Intro]

[Verse 1]
降り止まない 夜を抜けて
濡れた翼で 灯を運ぶ
名前もない この街角で
あなたの声を 聴いていた

[Chorus]
雨よ 上がれ 朝を連れて
雲の向こう 光る空へ
走れ 走れ 涙さえも
風に変えて 飛んでゆけ

[Bridge]

[Chorus]
雨よ 上がれ 朝を連れて
雲の向こう 光る空へ

[Outro]
"""
T={
'cruise1':("instrumental dark synthwave, cruising at night in the rain, deep analog bass arpeggio, lush neon pads, punchy gated drums, melancholic lead synth melody, cinematic, spacious, high fidelity",104,'A minor',150,''),
'cruise2':("instrumental cyberpunk future garage, rainy night city, shuffled beat, warm sub bass, koto plucks and shakuhachi textures, hazy vocal chops, atmospheric, emotive, high fidelity",130,'D minor',150,''),
'chase':("instrumental aggressive drum and bass, police chase, distorted reese bass, fast breakbeat, siren-like synth stabs, taiko hits, relentless energy, cinematic cyberpunk, high fidelity",174,'E minor',120,''),
'race':("instrumental high speed electro house, street race, driving four on the floor kick, acid bassline, soaring supersaw lead hook, euphoric, energetic, japanese arcade racing, high fidelity",148,'F minor',120,''),
'boss':("instrumental epic hybrid orchestral industrial metal, boss battle, huge taiko drums, distorted guitars, choir, dark synth bass, brass hits, intense, dramatic, high fidelity",150,'C minor',120,''),
'clouds':("instrumental ambient cinematic, above the clouds under the full moon, ethereal pads, solo piano, distant female wordless voice, strings swelling, awe and wonder, weightless, high fidelity",72,'D major',120,''),
'title':("instrumental cinematic cyberpunk ambient, rain, lonely electric piano, deep drones, slow synth brass like a 1982 science fiction film score, vast city at night, high fidelity",70,'C minor',90,''),
'ending':("emotional japanese synth pop rock ballad, female vocal, dawn after the long rain, piano intro, big uplifting chorus, strings, shimmering synths, hopeful, anime movie ending theme, high fidelity",92,'D major',130,ED),
'cruise1b':("instrumental synthwave outrun, night drive over a neon city, bright crisp hi-hats and shakers, sparkling arpeggiated synths, airy shimmering pads, punchy snare, catchy melodic lead, energetic but melancholic, wide stereo, modern crisp mastering",112,'A minor',150,''),
'titleb':("instrumental cinematic cyberpunk theme, shimmering bright synth bells, airy choir pad, glassy electric piano, vinyl rain texture, slow majestic synth brass melody, detailed high end, wide stereo, modern crisp mastering",80,'C minor',90,''),
'trailer':("instrumental epic cyberpunk game trailer music, quiet rain and lone synth intro, rising tension, massive drop with drum and bass and taiko, huge brass braams, heroic synth lead climax, final hit and reverb tail, high fidelity",140,'D minor',48,''),
}
d=AceStepHandler(); print(d.initialize_service(project_root=A,config_path='acestep-v15-turbo',device='xpu',offload_to_cpu=False),flush=True)
l=LLMHandler()
out=os.path.join(R,'art','music'); os.makedirs(out,exist_ok=True)
for n in (sys.argv[1:] or T):
    c,b,k,dur,ly=T[n]; t=time.time()
    p=GenerationParams(task_type='text2music',thinking=False,caption=c,lyrics=ly or '[Instrumental]',instrumental=not ly,vocal_language='ja' if ly else 'unknown',bpm=b,keyscale=k,timesignature='4',duration=dur,inference_steps=8,shift=3.0,seed=7)
    r=generate_music(d,l,p,GenerationConfig(batch_size=2,audio_format='flac',use_random_seed=True),save_dir=out)
    if not r.success: print('FAIL',n,r.error,flush=True); continue
    for i,a in enumerate(r.audios): shutil.move(a['path'],os.path.join(out,f'{n}_{i}.flac'))
    print('DONE',n,round(time.time()-t),'s',flush=True)
