# Fase 10: importa los sonidos propios y crea el material de la lluvia. Se puede repetir.
import unreal, os
W = unreal.log_warning
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
WAV_DIR = r"C:\Users\user\AppData\Local\Temp\claude\s\732584847437\scratchpad\wav10"
AUD = "/Game/ZombieSurvivalCusco/Audio/"
LOOPS = {"S_Ambiente_Viento", "S_Lluvia_Bucle", "S_Musica_Menu", "S_Musica_Exploracion", "S_Musica_Tension"}

def folder(name):
    if name.startswith("S_Zombi_"): return "Zombis"
    if name.startswith("S_UI_"): return "Interfaz"
    if name.startswith("S_Musica_") or name.startswith("S_Mision_"): return "Musica"
    if name in ("S_Ambiente_Viento", "S_Lluvia_Bucle", "S_Trueno"): return "Ambiente"
    return "Jugador"

tasks = []
for f in sorted(os.listdir(WAV_DIR)):
    if not f.endswith(".wav"): continue
    name = f[:-4]
    dest = AUD + folder(name)
    if eal.does_asset_exist(dest + "/" + name):
        continue
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(WAV_DIR, f))
    t.set_editor_property("destination_path", dest)
    t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    t.set_editor_property("replace_existing", False)
    tasks.append(t)
if tasks:
    tools.import_asset_tasks(tasks)
    W("ZSC: importados %d sonidos" % len(tasks))

for f in os.listdir(WAV_DIR):
    name = f[:-4]
    path = AUD + folder(name) + "/" + name
    snd = eal.load_asset(path)
    if not snd:
        W("ZSC: FALTA " + path); continue
    want = name in LOOPS
    if snd.get_editor_property("looping") != want:
        snd.set_editor_property("looping", want)
        eal.save_loaded_asset(snd)
W("ZSC: sonidos revisados")

MAT = "/Game/ZombieSurvivalCusco/Materials"
path = MAT + "/M_ZSC_Lluvia"
if not eal.does_asset_exist(path):
    m = tools.create_asset("M_ZSC_Lluvia", MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    color = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, -200)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.75, 0.8, 0.9, 1))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    opa = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 0)
    opa.set_editor_property("parameter_name", "Opacidad")
    opa.set_editor_property("default_value", 0.3)
    mel.connect_material_property(opa, "", unreal.MaterialProperty.MP_OPACITY)
    # WPO = (0,0,-1) * frac(Tiempo * 1.1 + aleatorio por instancia) * 1800
    time = mel.create_material_expression(m, unreal.MaterialExpressionTime, -1300, 300)
    speed = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -1100, 300)
    speed.set_editor_property("const_b", 1.1)
    mel.connect_material_expressions(time, "", speed, "A")
    rnd = mel.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -1100, 450)
    add = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -900, 350)
    mel.connect_material_expressions(speed, "", add, "A")
    mel.connect_material_expressions(rnd, "", add, "B")
    frac = mel.create_material_expression(m, unreal.MaterialExpressionFrac, -750, 350)
    mel.connect_material_expressions(add, "", frac, "")
    height = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -600, 350)
    height.set_editor_property("const_b", 1800.0)
    mel.connect_material_expressions(frac, "", height, "A")
    down = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -600, 500)
    down.set_editor_property("constant", unreal.LinearColor(0, 0, -1, 0))
    wpo = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 400)
    mel.connect_material_expressions(down, "", wpo, "A")
    mel.connect_material_expressions(height, "", wpo, "B")
    mel.connect_material_property(wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    W("ZSC: creado " + path)
W("ZSC: FIN fase 10 recursos")
