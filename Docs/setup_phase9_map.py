# Fase 9: director de misiones, marcadores, sobreviviente y generadores de oleadas en L_Cusco_Centro.
import unreal
W = unreal.log_warning
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not les.load_level("/Game/ZombieSurvivalCusco/Maps/L_Cusco_Centro"):
    raise RuntimeError("ZSC: no se pudo abrir el mapa")

# Repetible: borra lo creado por este script antes.
PREFIXES = ("Mision_", "Sobreviviente_", "Director_Misiones", "Zombis_Atrio", "Zombis_Evacuacion",
            "Objeto_Mercado_Comida2", "Objeto_Almacen_Combustible2", "Objeto_Cuesta_Combustible")
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(PREFIXES):
        eas.destroy_actor(a)

def C(r, g, b):
    return unreal.LinearColor(r, g, b, 1)

S = unreal.load_class(None, "/Script/ZombieSurvivalCusco.ZSCZombieSpawner")
def wave_spawner(label, loc, radius):
    sp = eas.spawn_actor_from_class(S, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
    sp.set_actor_label(label)
    sp.set_editor_property("initial_count", 0)
    sp.set_editor_property("max_alive", 0)
    sp.set_editor_property("respawn_interval", 0.0)
    sp.set_editor_property("spawn_radius", radius)
    sp.set_editor_property("min_distance_to_players", 1500.0)
    return sp

atrio_sp = wave_spawner("Zombis_Atrio", (500, 0, 60), 3000.0)
evac_sp = wave_spawner("Zombis_Evacuacion", (0, -20500, 2460), 2500.0)

M = unreal.load_class(None, "/Script/ZombieSurvivalCusco.ZSCMissionMarker")
GOLD = C(1, 0.75, 0.2)
markers = [
    # id, group, (x,y,z), yaw, radius, action, story, prop, prop color, beam, spawner
    ("Plaza", "", (-2000, 0, 0), 0, 500, "", "", None, None, GOLD, None),
    ("Botica", "", (5300, 9900, 0), 0, 700, "", "", None, None, GOLD, None),
    ("Medicinas_1", "Medicinas", (6300, 9300, 0), 180, 300, "Buscar medicinas", "", (50, 80, 120), C(0.85, 0.85, 0.8), GOLD, None),
    ("Medicinas_2", "Medicinas", (5000, 8800, 0), 90, 300, "Buscar medicinas", "", (80, 50, 100), C(0.85, 0.85, 0.8), GOLD, None),
    ("Refugio", "", (8500, 0, 120), 180, 1600, "", "", None, None, GOLD, None),
    ("Despensa", "", (10300, -1600, 120), 180, 300, "Entregar provisiones", "", (120, 80, 90), C(0.4, 0.25, 0.12), GOLD, None),
    ("Generador", "", (10300, 1600, 120), 180, 300, "Cargar combustible", "", (140, 90, 110), C(0.15, 0.25, 0.15), GOLD, None),
    ("Almacen", "", (-11000, -2800, 0), 0, 1500, "", "", None, None, GOLD, None),
    ("Atrio", "", (6000, 0, 120), 180, 1500, "", "", None, None, C(1, 0.3, 0.2), atrio_sp),
    ("Pista_Mercado", "Pista", (-11500, 9400, 85), -90, 300, "Leer cuaderno",
     "Cuaderno de una vendedora: \"Los primeros enfermos bajaron de Sacsayhuamán. Decían que unos investigadores tenían un laboratorio en la explanada.\"",
     (45, 35, 8), C(0.9, 0.88, 0.75), C(0.4, 0.8, 1), None),
    ("Pista_Radio", "Pista", (9000, -12300, 800), 90, 300, "Escuchar la radio",
     "Radio: \"...puesto de evacuación... el laboratorio móvil de Sacsayhuamán no responde desde hace tres días... no os acerquéis a los mordidos...\"",
     (60, 40, 45), C(0.15, 0.2, 0.12), C(0.4, 0.8, 1), None),
    ("Pista_Laboratorio", "Pista", (-6000, -19800, 2400), 90, 300, "Examinar cajas",
     "Cajas de un laboratorio móvil: muestras rotas y un informe: \"Cepa desconocida. Contagio por mordedura en menos de una hora.\"",
     (140, 100, 90), C(0.35, 0.4, 0.2), C(0.4, 0.8, 1), None),
    ("Evacuacion", "", (0, -24300, 3700), 90, 1300, "", "", None, None, C(0.3, 1, 0.4), evac_sp),
    ("Explanada", "", (0, -18800, 2400), -90, 600, "", "", None, None, GOLD, None),
]
for mid, group, loc, yaw, radius, action, story, prop, pcol, beam, sp in markers:
    a = eas.spawn_actor_from_class(M, unreal.Vector(*loc), unreal.Rotator(0, 0, yaw))
    a.set_actor_label("Mision_" + mid)
    a.set_editor_property("marker_id", mid)
    if group:
        a.set_editor_property("group", group)
    a.set_editor_property("radius", float(radius))
    a.set_editor_property("action_text", action)
    a.set_editor_property("story_text", story)
    if prop:
        a.set_editor_property("prop_size", unreal.Vector(*prop))
        a.set_editor_property("prop_color", pcol)
    a.set_editor_property("beam_color", beam)
    if sp:
        a.set_editor_property("wave_spawner", sp)

SV = unreal.load_class(None, "/Script/ZombieSurvivalCusco.ZSCSurvivor")
rosa = eas.spawn_actor_from_class(SV, unreal.Vector(12000, 5700, 541 + 100), unreal.Rotator(0, 180, 0))
rosa.set_actor_label("Sobreviviente_Rosa")
rosa.set_editor_property("survivor_id", "Rosa")
rosa.set_editor_property("display_name", "Rosa")

D = unreal.load_class(None, "/Script/ZombieSurvivalCusco.ZSCMissionDirector")
d = eas.spawn_actor_from_class(D, unreal.Vector(0, 0, 500), unreal.Rotator(0, 0, 0))
d.set_actor_label("Director_Misiones")

P = unreal.load_class(None, "/Script/ZombieSurvivalCusco.ZSCPickup")
IT = unreal.ZSCItemType
for name, x, y, z, t, count in [("Mercado_Comida2", -8500, 9000, 0, IT.FOOD, 2),
                                ("Almacen_Combustible2", -9800, -2700, 0, IT.FUEL, 1),
                                ("Cuesta_Combustible", 9000, -5000, 0, IT.FUEL, 1)]:
    if name == "Cuesta_Combustible":
        z = 600 * (9000 - 5200) / 8800
    a = eas.spawn_actor_from_class(P, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    a.set_actor_label("Objeto_" + name)
    a.set_editor_property("kind", unreal.ZSCPickupKind.ITEM)
    a.set_editor_property("item_type", t)
    a.set_editor_property("item_count", count)
    a.set_editor_property("respawn_time", 60.0)

for a in eas.get_all_level_actors():
    if a.get_class().get_name() == "RecastNavMesh":
        eas.destroy_actor(a)
if not les.save_current_level():
    raise RuntimeError("ZSC: no se pudo guardar")
n = len([a for a in eas.get_all_level_actors() if a.get_actor_label().startswith(("Mision_", "Sobreviviente_", "Director_"))])
W("ZSC: fase 9 colocada (%d actores de misión)" % n)
