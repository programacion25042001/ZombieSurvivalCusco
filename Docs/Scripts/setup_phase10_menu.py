# Fase 10: mapa del menú principal (calle colonial de noche con niebla). Se puede repetir.
import unreal
W = unreal.log_warning
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
MAP = "/Game/ZombieSurvivalCusco/Maps/L_MenuPrincipal"
MAT = "/Game/ZombieSurvivalCusco/Materials"

def make_mi(name, parent_path, vectors, scalars=()):
    path = MAT + "/" + name
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mi = tools.create_asset(name, MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", eal.load_asset(parent_path))
    for k, v in vectors:
        mel.set_material_instance_vector_parameter_value(mi, k, v)
    for k, v in scalars:
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    eal.save_loaded_asset(mi)
    return mi

CITY = MAT + "/M_ZSC_Ciudad"
stone = make_mi("MI_Menu_Piedra", CITY, [("Color", unreal.LinearColor(0.16, 0.15, 0.14, 1))], [("Rugosidad", 0.6)])
wall = make_mi("MI_Menu_Muro", CITY, [("Color", unreal.LinearColor(0.55, 0.52, 0.46, 1))])
roof = make_mi("MI_Menu_Teja", CITY, [("Color", unreal.LinearColor(0.36, 0.12, 0.07, 1))])
inca = make_mi("MI_Menu_Inca", CITY, [("Color", unreal.LinearColor(0.33, 0.31, 0.28, 1))])
lamp = make_mi("MI_Menu_Farol", MAT + "/M_ZSC_Destello", [("Color", unreal.LinearColor(1.0, 0.6, 0.3, 1))], [("Intensidad", 12.0)])

if eal.does_asset_exist(MAP):
    if not les.load_level(MAP):
        raise RuntimeError("ZSC: no se pudo abrir el menú")
    for a in eas.get_all_level_actors():
        if a.get_actor_label().startswith("Menu_"):
            eas.destroy_actor(a)
else:
    if not les.new_level(MAP):
        raise RuntimeError("ZSC: no se pudo crear el menú")

CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
CYL = eal.load_asset("/Engine/BasicShapes/Cylinder")
SPHERE = eal.load_asset("/Engine/BasicShapes/Sphere")
count = [0]

def box(label, mesh, mat, center, size, yaw=0.0):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*center), unreal.Rotator(0, 0, yaw))
    a.set_actor_label("Menu_" + label)
    c = a.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_material(0, mat)
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    count[0] += 1
    return a

# Suelo empedrado y calle.
box("Suelo", CUBE, stone, (1500, 0, -10), (6000, 3000, 20))
# Casas coloniales a ambos lados (muro encalado, zócalo inca y tejado rojo).
x = -300
i = 0
while x < 4200:
    w = 520 + (i % 3) * 90
    h = 620 + (i % 2) * 160
    for side in (-1, 1):
        y = side * 760
        box("Casa_%d_%d" % (i, side), CUBE, wall, (x + w / 2, y, h / 2), (w - 30, 420, h))
        box("Zocalo_%d_%d" % (i, side), CUBE, inca, (x + w / 2, y - side * 215, 90), (w - 30, 30, 180))
        box("Tejado_%d_%d" % (i, side), CUBE, roof, (x + w / 2, y - side * 40, h + 25), (w + 10, 520, 50))
        # Balcón de madera en algunas casas.
        if (i + (side > 0)) % 2 == 0:
            box("Balcon_%d_%d" % (i, side), CUBE, roof, (x + w / 2, y - side * 250, h * 0.62), (w * 0.5, 80, 25))
    x += w + 40
    i += 1
# Arco de piedra al fondo de la calle.
box("Arco_PilarI", CUBE, inca, (2600, -430, 260), (140, 140, 520))
box("Arco_PilarD", CUBE, inca, (2600, 430, 260), (140, 140, 520))
box("Arco_Dintel", CUBE, inca, (2600, 0, 580), (160, 1000, 140))
# Farol con luz cálida.
box("Farol_Poste", CYL, inca, (650, 470, 180), (14, 14, 360))
box("Farol_Luz", SPHERE, lamp, (650, 470, 375), (36, 36, 36))
pl = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(650, 440, 360), unreal.Rotator(0, 0, 0))
pl.set_actor_label("Menu_Farol_PuntoLuz")
lc = pl.point_light_component
lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
lc.set_editor_property("intensity", 90.0)
lc.set_editor_property("attenuation_radius", 1600.0)
lc.set_editor_property("light_color", unreal.Color(r=255, g=165, b=90, a=255))
lc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

# Luna, cielo, niebla y postproceso.
moon = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(0, -32, 145))
moon.set_actor_label("Menu_Luna")
mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
mc.set_editor_property("intensity", 1.2)
mc.set_editor_property("light_color", unreal.Color(r=150, g=170, b=255, a=255))
mc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
mc.set_editor_property("atmosphere_sun_light", True)
sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600), unreal.Rotator(0, 0, 0))
sky.set_actor_label("Menu_LuzCielo")
sc = sky.get_component_by_class(unreal.SkyLightComponent)
sc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
sc.set_editor_property("real_time_capture", False)
sc.set_editor_property("intensity", 0.6)
atm = eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
atm.set_actor_label("Menu_Atmosfera")
fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
fog.set_actor_label("Menu_Niebla")
fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fc.set_editor_property("fog_density", 0.08)
fc.set_editor_property("fog_height_falloff", 0.35)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.03, 0.04, 0.07, 1))
ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
ppv.set_actor_label("Menu_PostProceso")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
for k, v in [("auto_exposure_min_brightness", -1.5), ("auto_exposure_max_brightness", 0.5),
             ("auto_exposure_bias", 0.3), ("vignette_intensity", 0.7), ("film_grain_intensity", 0.25),
             ("color_saturation", unreal.Vector4(0.85, 0.85, 0.9, 1)), ("color_contrast", unreal.Vector4(1.1, 1.1, 1.1, 1))]:
    s.set_editor_property("override_" + k, True)
    s.set_editor_property(k, v)
ppv.set_editor_property("settings", s)

# Cámara del menú.
cam = eas.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(-700, 120, 175), unreal.Rotator(-3, 0, 0))
cam.set_actor_label("Menu_Camara")
cam.tags = ["MenuCamara"]
cam.camera_component.set_editor_property("field_of_view", 80.0)

# Personajes elegidos (vista previa) y zombis en la niebla.
def figure(label, loc, yaw, slot, tint=None, rate=1.0, scale=1.0, quinn=False):
    f = eas.spawn_actor_from_class(unreal.ZSCMenuFigure, unreal.Vector(*loc), unreal.Rotator(0, 0, yaw))
    f.set_actor_label("Menu_" + label)
    f.set_editor_property("preview_slot", slot)
    f.set_editor_property("anim_play_rate", rate)
    f.set_editor_property("quinn", quinn)
    if tint:
        f.set_editor_property("tint", unreal.LinearColor(*tint))
    f.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    return f

figure("Jugador1", (250, 90, 0), 195, 1)
figure("Jugador2", (340, 290, 0), 170, 2)
figure("Jugador3", (480, 470, 0), 160, 3)
figure("Jugador4", (450, -110, 0), 200, 4)
figure("Zombi1", (1700, -180, 0), 175, 0, (0.16, 0.22, 0.1, 1), 0.55)
figure("Zombi2", (2150, 260, 0), 190, 0, (0.25, 0.08, 0.06, 1), 0.5, 1.05, True)
figure("Zombi3", (2750, -60, 0), 180, 0, (0.12, 0.12, 0.1, 1), 0.45, 1.25)
figure("Zombi4", (3300, 380, 0), 170, 0, (0.2, 0.2, 0.12, 1), 0.6)

ws = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
ws.set_editor_property("default_game_mode", unreal.ZSCMenuGameMode.static_class())
if not les.save_current_level():
    raise RuntimeError("ZSC: no se pudo guardar el menú")
W("ZSC: menú creado con %d piezas" % count[0])
