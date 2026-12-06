# Zombie Survival Cusco — Arquitectura

Supervivencia 3D en tercera persona ambientada en Cusco, Perú, con cooperativo local en pantalla dividida.

## Entorno verificado

| Herramienta | Versión | Ubicación |
|---|---|---|
| Unreal Engine | 5.8.4 (Epic Games Launcher) | `D:\Epic Games\UE_5.8` |
| Visual Studio Community 2022 | 17.14.45 (MSVC 14.44, cl 19.44.35230) | `C:\Program Files\Microsoft Visual Studio\2022\Community` |
| Windows SDK | 10.0.22621 / 10.0.26100 | — |
| Git | 2.56.1 | `C:\Program Files\Git` |
| Blender | 5.3 | `C:\Program Files\Blender Foundation\Blender 5.3` |

Equipo de desarrollo: Intel i5-10210U, 16 GB RAM, **GPU integrada Intel UHD**. Por eso el proyecto arranca con un perfil gráfico ligero (ver abajo).

## Estructura del proyecto

```
ZombieSurvivalCusco/
├─ ZombieSurvivalCusco.uproject      Proyecto (motor 5.8, plugins)
├─ Config/
│  ├─ DefaultEngine.ini              Mapas, GameMode, pantalla dividida, render
│  ├─ DefaultGame.ini                Nombre y versión del proyecto
│  ├─ DefaultInput.ini               Enhanced Input, zonas muertas de mandos
│  └─ DefaultGameUserSettings.ini    1920x1080, calidad media por defecto
├─ Source/
│  ├─ ZombieSurvivalCusco.Target.cs        Objetivo: juego
│  ├─ ZombieSurvivalCuscoEditor.Target.cs  Objetivo: editor
│  └─ ZombieSurvivalCusco/
│     ├─ ZombieSurvivalCusco.Build.cs      Dependencias del módulo
│     ├─ ZombieSurvivalCusco.h/.cpp        Módulo, log LogZSC, constantes
│     ├─ Core/          GameInstance, GameMode
│     ├─ Controllers/   PlayerController
│     ├─ Characters/    Personaje humano en tercera persona (Fase 2)
│     ├─ Cameras/       Gestor de cámara por jugador (Fase 2)
│     ├─ Multiplayer/   Jugadores locales y reparto de mandos (Fase 3)
│     ├─ Animation/     Instancia de animación con grafo en C++ (Fase 4)
│     ├─ Interaction/   Interfaz de objetos interactuables (Fase 4)
│     └─ Tests/         Pruebas automatizadas de los sistemas (Fase 11)
├─ Content/
│  ├─ ZombieSurvivalCusco/
│  │  ├─ Maps/L_Prototipo.umap       Mapa de prueba (suelo, luz dinámica, 4 PlayerStart)
│  │  ├─ Maps/L_Cusco_Centro.umap    Sector 1 del Cusco: centro histórico (mapa por defecto desde la Fase 8)
│  │  ├─ Materials/M_ZSC_Ciudad      Material de la ciudad (parámetros Color y Rugosidad, variación por instancia)
│  │  └─ Input/                      IA_Sprint, IA_Crouch, IA_Aim, IA_Fire, IA_Reload, IA_Interact,
│  │                                  IMC_ZSC_Movement, IMC_ZSC_Combat
│  ├─ Characters/Mannequins/         Maniquí 3D de Epic (Manny/Quinn) + animaciones
│  │  └─ Anims/Crouch/               Animaciones de agachado (de MoverExamples, incluido con UE 5.8)
│  └─ Input/                         Acciones base de Epic (IA_Move, IA_Look, IA_MouseLook, IA_Jump)
├─ Tools/                           EjecutarPruebas.bat, PruebaRendimiento.bat (Fase 11), Empaquetar.bat (Fase 12)
└─ Docs/                            ARQUITECTURA.md, LEEME.txt (se copia junto al ejecutable)
```

Las carpetas de los demás subsistemas se crean en la fase que les corresponde (no se dejan carpetas ni clases vacías):

| Carpeta en `Source/ZombieSurvivalCusco/` | Contenido | Fase |
|---|---|---|
| `Zombies/`, `AI/` | Tipos de zombi, controlador IA, State Tree, percepción | 5 |
| `Weapons/` | Pistola, escopeta, rifle; munición y recarga | 6 |
| `Survival/` | Salud, resistencia, hambre, sed, inventario y objetos (el inventario vive aquí, no en una carpeta aparte) | 7 |
| `World/` | Generador del mapa del Cusco (`ZSCCuscoBuilder`) | 8 |
| `Missions/` | Misiones cooperativas | 9 |
| `UI/`, `Audio/` | Menús, HUD por jugador, sonido | 10 |
| `Save/` | Guardado de partida | 9–10 |

En `Content/ZombieSurvivalCusco/` se sigue la misma división (`Characters`, `Zombies`, `Weapons`, `Maps`, `UI`, `Audio`, `Materials`, `Input`...).

### Convenciones de nombres

- Prefijo de clases C++: `ZSC` (`AZSCGameMode`, `UZSCGameInstance`, `AZSCPlayerController`).
- Log: `UE_LOG(LogZSC, ...)`.
- Recursos: prefijos estándar de UE (`L_` mapas, `BP_` blueprints, `SM_` mallas estáticas, `SK_` esqueléticas, `M_`/`MI_` materiales, `T_` texturas, `IA_` acciones de entrada, `IMC_` contextos, `WBP_` widgets, `ABP_` animation blueprints, `S_`/`SC_` sonidos).

## Clases de la Fase 1

| Clase | Archivo | Función |
|---|---|---|
| `UZSCGameInstance` | `Core/ZSCGameInstance` | Vive toda la ejecución; aquí irán jugadores locales, selección de personaje y guardado. |
| `AZSCGameMode` | `Core/ZSCGameMode` | Reglas de la partida; asigna `AZSCPlayerController`; registra en el log cada jugador local que entra. En Fase 1 usa el peón por defecto (vuelo libre). |
| `AZSCPlayerController` | `Controllers/ZSCPlayerController` | Uno por jugador local; registra sus contextos de Enhanced Input en su propio LocalPlayer. |

## Clases de la Fase 2

| Clase | Archivo | Función |
|---|---|---|
| `AZSCCharacter` | `Characters/ZSCCharacter` | Personaje 3D (maniquí Manny + `ABP_Unarmed`). Cámara en tercera persona sobre el hombro (SpringArm 350 cm, con retraso suave y colisión). Caminar 350, correr 600, agachado 175 cm/s. Salto, pendientes hasta 50°, escalones de 45 cm. |
| `AZSCPlayerCameraManager` | `Cameras/ZSCPlayerCameraManager` | Límites verticales de cámara (−70° a 45°) por jugador. |

### Controles de la Fase 2

| Acción | Teclado y ratón | Mando |
|---|---|---|
| Moverse | WASD / flechas | Joystick izquierdo |
| Cámara | Ratón | Joystick derecho |
| Saltar | Espacio | A / Cruz |
| Correr (mantener) | Shift izquierdo | Pulsar joystick izquierdo |
| Agacharse (alternar) | Ctrl izquierdo | B / Círculo |

Los recursos del maniquí (`/Game/Characters`, `/Game/Input`) vienen del paquete de plantillas de Unreal Engine 5.8 y se pueden usar en proyectos hechos con UE.

## Multijugador local (Fase 3)

| Pieza | Función |
|---|---|
| `UZSCLocalPlayersSubsystem` (`Multiplayer/`) | Crea/elimina jugadores locales (1–4) y aplica el modo de control. Funciones `BlueprintCallable` para el futuro menú. |
| `AZSCGameMode` | Al empezar la partida pide al subsistema N jugadores; elige el PlayerStart con etiqueta `JugadorN` para cada uno. |
| `L_Prototipo` | 4 PlayerStart etiquetados `Jugador1`…`Jugador4`. |

Cada jugador local tiene su propio `ULocalPlayer` → `AZSCPlayerController` → `AZSCCharacter` (cámara, salud, inventario y munición futuros van en el personaje o en su controlador, nunca compartidos). Un controlador solo posee un personaje, así que dos jugadores no pueden controlar el mismo.

**Modos de control** (`EZSCInputMode`):

| Modo | Jugador 1 | Jugador 2 | Jugadores 3–4 |
|---|---|---|---|
| `KeyboardAndGamepads` (por defecto) | Teclado y ratón | Mando 1 | Mandos 2–3 |
| `GamepadsOnly` | Mando 1 (y teclado) | Mando 2 | Mandos 3–4 |

El enrutado de mandos lo hace el motor: el subsistema activa o desactiva *Skip Assigning Gamepad to Player 1* (`bOffsetPlayerGamepadIds`).

**Cómo elegir jugadores y modo:**

- Por defecto: `Config/DefaultGame.ini` → `[/Script/ZombieSurvivalCusco.ZSCGameMode]` `NumLocalPlayers=2`, `InputMode=KeyboardAndGamepads`.
- Al abrir un mapa: opciones `?Jugadores=1..4` y `?Control=teclado|mandos`.

**Pantalla dividida** (`DefaultEngine.ini`): `bUseSplitscreen=True`, 2 jugadores lado a lado (`Vertical`), 3 jugadores con el primero arriba, 4 jugadores en cuadrantes.

**Rendimiento medido** (Intel UHD, ventana 1280×720, 2 jugadores, mapa de prueba): ~24–26 FPS. La optimización para 1080p en pantalla dividida se trabaja en la Fase 11.

## Plugins activados

| Plugin | Uso |
|---|---|
| Enhanced Input (activo por defecto en UE 5.8) | Controles por jugador, teclado y mando |
| StateTree + GameplayStateTree | Comportamiento de los zombis (Fase 5) |
| ModelingToolsEditorMode (solo editor) | Bloqueo rápido de calles y edificios de Cusco (Fase 8) |
| PythonScriptPlugin + EditorScriptingUtilities (solo editor) | Automatización del editor (creación de mapas, importaciones) |

Fab y Quixel Bridge vienen instalados con el motor para obtener recursos 3D con licencia compatible.

## Perfil de rendimiento inicial

Pensado para GPU integrada y para que la pantalla dividida (que dibuja la escena dos veces) sea viable:

| Ajuste | Valor | Motivo |
|---|---|---|
| Iluminación global dinámica | Ninguna (Lumen desactivado) | Lumen es lo más costoso; inviable en GPU integrada con 2 vistas |
| Reflejos | Screen Space Reflections | Alternativa barata a Lumen |
| Sombras | Shadow Maps clásicos | Virtual Shadow Maps requieren GPU dedicada |
| Mesh Distance Fields | Desactivados | Solo los usaba Lumen |
| Antialiasing | TAA | Más barato que TSR |
| Iluminación estática | Permitida | Interiores con luz precalculada en fases posteriores |
| RHI | DirectX 12 (SM6) con respaldo DirectX 11 (SM5) | Compatibilidad con GPU integradas y drivers antiguos |
| Resolución / calidad del juego | 1920×1080, escalabilidad Media, 60 FPS máx. | Requisito del proyecto |

Estos valores se pueden subir más adelante en un equipo con GPU dedicada.

## Animaciones y controles (Fase 4)

### Grafo de animación en C++

`UZSCAnimInstance` (`Animation/ZSCAnimInstance`) sustituye al Animation Blueprint `ABP_Unarmed`. El grafo se construye en C++ (`FZSCAnimInstanceProxy`) con nodos "standalone" del motor, que también funcionan en el juego empaquetado, así que no hay nodos que editar a mano:

```
DefaultSlot (montajes de cuerpo entero en fases futuras)
 └─ Reacción a golpe: capa aditiva local (no es montaje, así no corta la recarga)
     └─ Mezcla por huesos desde spine_01 (rotación en espacio de malla)
         ├─ Piernas/cuerpo: mezcla de estados (0,15–0,2 s)
         │    de pie: BS_Idle_Walk_Run (dirección, velocidad)
         │    agachado: BS_MM_CrouchStrafe (se acelera por encima de 100 cm/s)
         │    inicio de salto: MM_Jump · caída: MM_Fall_Loop
         │    muerte: MM_Death_Front_01 / MM_Death_Back_01 (se queda en el último fotograma)
         └─ Torso (peso = arma levantada o animación de torso sonando)
              UpperBody slot: disparo (MM_Rifle_Fire, aditiva) y recarga (MM_Rifle_Reload)
               └─ pose MF_Rifle_Idle_ADS + aim offset vertical AO_Rifle (sigue la cámara)
```

Las reacciones a golpes no se reproducen como montaje porque en `SK_Mannequin` todos los slots están en `DefaultGroup` (dos montajes del mismo grupo se cancelan). Por eso un golpe no interrumpe la recarga.

Todos los recursos son propiedades `EditDefaultsOnly` de `UZSCAnimInstance`: un Blueprint hijo puede cambiarlos sin tocar C++. En la Fase 6 la pose de apuntar y las animaciones de disparo/recarga dependerán del arma equipada.

### Estados del personaje (`AZSCCharacter`)

| Estado | Efecto |
|---|---|
| Apuntar (mantener) | Strafe mirando a la cámara, 250 cm/s, cámara a 200 cm y FOV 70; no se puede correr |
| Disparar (mantener) | Un disparo cada 0,25 s; levanta el arma 1 s (strafe). **Sin arma, munición ni impacto todavía (Fase 6)** |
| Recargar | Animación de 2,2 s; no se dispara mientras dura |
| Interactuar | Rayo desde la cámara (hasta 250 cm del personaje); llama a `IZSCInteractable::Interact` si el actor implementa la interfaz. Aún no hay objetos interactuables (Fases 7–9) |
| Golpe | `TakeDamage` resta salud y reproduce la reacción de frente o de espaldas |
| Muerte | Salud 0: animación de muerte según la dirección del golpe, sin movimiento ni entrada |

La salud (100) es provisional y pasa al sistema de supervivencia en la Fase 7.

### Controles de la Fase 4

| Acción | Teclado y ratón | Mando |
|---|---|---|
| Apuntar (mantener) | Clic derecho | LT / L2 |
| Disparar | Clic izquierdo | RT / R2 |
| Recargar | R | X / Cuadrado |
| Interactuar | E | Y / Triángulo |

Contexto `IMC_ZSC_Combat`, registrado por `AZSCPlayerController` en cada jugador local.

### Comandos de prueba (consola, tecla `|` / `º` según el teclado)

| Comando | Efecto |
|---|---|
| `ZSCDanio <cantidad> <jugador> <espalda>` | Daño al jugador 1–4; `espalda` = 1 simula un golpe por detrás. Ej.: `ZSCDanio 30 2 1` |
| `ZSCReaparecer <jugador>` | Reaparece al jugador con salud completa |

### Limitaciones conocidas

- ~~Las animaciones de muerte terminan de pie y desplazadas~~ → resuelto en la Fase 5: a los 0,55 s el cuerpo pasa a ragdoll (`PA_Mannequin`) y cae al suelo.
- No hay animación de aterrizaje separada; la transición caída → suelo es una mezcla de 0,2 s.


## Zombis e IA (Fase 5)

### Clases

| Clase | Carpeta | Función |
|---|---|---|
| `EZSCZombieType`, `FZSCZombieStats` | `Zombies/ZSCZombieTypes.h` | Tipos y estadísticas por tipo |
| `AZSCZombie` | `Zombies/` | Personaje zombi: salud, ataques, grito, daño, muerte |
| `AZSCZombieAIController` | `AI/` | Percepción (vista + oído) y máquina de estados |
| `AZSCZombieSpawner` | `Zombies/` | Generador colocable en el mapa (cantidad inicial, máximo vivos, reaparición, pesos por tipo) |
| `IZSCAnimatedPawn` | `Animation/` | Interfaz que lee `UZSCAnimInstance`; la comparten jugador y zombi |
| `ZSC::StartRagdoll` | `Animation/ZSCRagdoll.h` | Paso a física al morir (jugadores y zombis) |

### Tipos

| Tipo | Salud | Patrulla / persecución (cm/s) | Daño | Alcance | Visión | Pierde de vista tras | Rasgo |
|---|---|---|---|---|---|---|---|
| Caminante | 100 | 90 / 160 | 15 | 80 | 1500 | 10 s | Lento y persistente |
| Corredor | 70 | 150 / 520 | 10 | 70 | 1800 | 4 s | Muy rápido, ataca más seguido |
| Tanque | 400 | 80 / 210 | 35 | 100 | 1300 | 6 s | Escala 1,3, gira despacio |
| Gritón (especial) | 80 | 100 / 300 | 10 | 80 | 2000 | 5 s | Al ver a un jugador grita y alerta a los zombis a 30 m (cada 20 s) |

Visual provisional: maniquíes Quinn/Manny teñidos (verde, rojo, oscuro, morado). Los modelos definitivos llegarán con el arte del juego.

### Comportamiento (`AZSCZombieAIController`, decide cada 0,2 s)

```
Patrulla ──oye disparo/pasos──▶ Investiga ──ve jugador──▶ Persigue ──cerca y de frente──▶ Ataca
   ▲                              │  ▲                       │   ▲                         │
   └──── espera 4 s sin nada ─────┘  └─ pierde de vista ─────┘   └──── se aleja ────────────┘
Cualquier estado ──salud 0──▶ Muerto (animación + ragdoll, desaparece a los 12 s)
```

- **Percepción:** vista (cono 70°, radio según tipo) y oído (30 m). Los disparos hacen ruido a 30 m y correr a 9 m.
- **Objetivo con 2–4 jugadores:** el jugador visible más cercano; el objetivo actual cuenta como un 30 % más cerca para no cambiar sin motivo. Un jugador muerto o sin controlador deja de ser objetivo y el zombi pasa a otro o vuelve a patrullar.
- **Daño recibido:** el zombi se gira hacia quien le disparó y lo persigue.
- **Navegación:** NavMesh con generación en tiempo de ejecución (`RuntimeGeneration=Dynamic` en `DefaultEngine.ini`) y evasión RVO entre zombis.

### Prueba en `L_Prototipo`

Se añadieron al mapa: `Navegacion_Zona` (NavMeshBoundsVolume), `Muro_Prueba` (obstáculo) y `Generador_Zombis` (5 iniciales, 6 máximo).

| Comando | Efecto |
|---|---|
| `ZSCZombi <tipo> <distancia>` | Crea un zombi delante del jugador 1 (0 Caminante, 1 Corredor, 2 Tanque, 3 Gritón). Ej.: `ZSCZombi 1 1500` |
| `ZSCDanioZombis <cantidad> <radio>` | Daña a los zombis cerca del jugador 1. Ej.: `ZSCDanioZombis 50 600` |

### Limitaciones conocidas

- ~~Todavía no hay armas reales~~ → resuelto en la Fase 6 (armas con daño real; `ZSCDanioZombis` sigue disponible para pruebas).
- Los ataques son golpes cuerpo a cuerpo sin arma; el daño se aplica a mitad de la animación si el jugador sigue delante.
- Probado con teclado/ratón y 2 jugadores; el mando y el modo de dos mandos no se han probado con zombis.
- El mapa de prueba es plano; las calles de Cusco (Fase 8) necesitarán su propio volumen de navegación y generadores.

## Armas y combate (Fase 6)

### Clases

| Archivo | Clase | Función |
|---|---|---|
| `Weapons/ZSCWeaponTypes.h` | `EZSCWeaponType`, `FZSCWeaponStats` | Tipos (Pistola, Escopeta, Rifle) y estadísticas por defecto (`FZSCWeaponStats::ForType`). Canal de disparo `ZSC::ShotChannel`. |
| `Weapons/ZSCWeapon` | `AZSCWeapon` | Modelo del arma (formas básicas), fogonazo + luz, sonido, trazado del disparo, daño, ruido para la IA, enganche a mano/funda. |
| `Weapons/ZSCWeaponComponent` | `UZSCWeaponComponent` | Uno por personaje: armas que posee, munición en reserva, cadencia, recarga, cambio de arma, dispersión y retroceso (con recuperación). |
| `Weapons/ZSCShotFX` | `AZSCShotFX` | Trazador e impacto (chispa / sangre) temporales. |
| `Interaction/ZSCPickup` | `AZSCPickup` | Recogible de arma o caja de munición (interactuar con **E** / **Y**); reaparece tras `RespawnTime`. |
| `UI/ZSCHUD` | `AZSCHUD` | HUD provisional por pantalla dividida: mira dinámica, arma, cargador/reserva, salud, avisos. |

Cada jugador tiene su propio `UZSCWeaponComponent`: armas y munición son independientes. Empiezan con pistola.

### Estadísticas

| | Pistola | Escopeta | Rifle |
|---|---|---|---|
| Daño | 25 | 14 × 8 perdigones | 20 |
| Cabeza | ×2,5 | ×1,5 | ×2,5 |
| Modo | semiautomática | semiautomática | automática |
| Intervalo (s) | 0,18 | 0,85 | 0,10 |
| Cargador | 12 | 6 | 30 |
| Reserva máx. / inicial | 96 / 36 | 36 / 12 | 180 / 60 |
| Caja de munición | 24 | 8 | 30 |
| Alcance (cm) | 5000 | 2000 | 8000 |
| Ruido (cm) | 2500 | 4000 | 3500 |

### Disparo

1. Trazado desde la cámara del jugador para hallar el punto apuntado; 2. trazado desde el personaje hasta ese punto (evita disparar a través de paredes cercanas).
- Canal de colisión **"Disparo"** (`ECC_GameTraceChannel1`, en `Config/DefaultEngine.ini`): las cápsulas lo ignoran y las mallas lo bloquean, así el impacto conoce el hueso (`head` = disparo a la cabeza).
- No hay fuego amigo. El daño de varios perdigones se suma y se aplica una vez por zombi.
- Cada disparo genera un evento de ruido que atrae a los zombis.
- Dispersión: mayor en movimiento y en el aire, menor apuntando y agachado; crece al disparar seguido.

### Controles

| Acción | Teclado/ratón | Mando |
|---|---|---|
| Disparar / apuntar | Clic izq. / clic der. | RT / LT |
| Recargar | R | X (Cuadrado) |
| Arma siguiente / anterior | Rueda arriba / abajo | RB / LB |
| Elegir arma | 1, 2, 3 | — |
| Recoger | E | Y (Triángulo) |

Con el cargador vacío, disparar suena en seco y recarga automáticamente.

### Recursos (propios)

- Materiales `Materials/M_ZSC_Arma` (parámetro `Color`) y `M_ZSC_Destello` (aditivo).
- Sonidos sintetizados `Audio/Armas/` (pistola, escopeta, rifle, vacío, recarga) + atenuación `ATT_ZSC_Disparo`.
- Animaciones del paquete de maniquí (MM_Pistol_*, MM_Rifle_*, AO_*), por capa superior.

### Prueba en `L_Prototipo`

Junto al punto de inicio: `Recogible_Escopeta`, `Recogible_Rifle`, `Municion_Pistola`, `Municion_Escopeta`, `Municion_Rifle`.

| Comando | Efecto |
|---|---|
| `ZSCArma <tipo> <jugador>` | Da y equipa un arma (0 Pistola, 1 Escopeta, 2 Rifle) |
| `ZSCMunicion <cantidad> <jugador>` | Añade munición al arma actual |
| `ZSCApuntar <0/1> <jugador>` | Fuerza apuntar |
| `ZSCCamara <yaw> <pitch> <jugador>` | Orienta la cámara |
| `ZSCAjustarArma <hueso> x y z pitch yaw roll <jugador>` | Ajusta el enganche del arma en la mano |
| `ZSCDios <0/1> <jugador>` | Invulnerable (pruebas) |

**Importante:** no guardar un actor `RecastNavMesh-Default` dentro de los mapas desde scripts; rompe la navegación de los generadores (se regenera en ejecución).

### Verificado en juego

Disparo a la cabeza con pistola (50 de daño), escopeta (6–7 perdigones, 84–98 de daño, mata a un Caminante), rifle automático gastando munición, recarga manual (3/12 → 6/9), recarga automática al vaciar (0/36 → 12/24), cambio de arma con teclas, recoger arma, HUD por jugador, armas en funda (espalda/muslo).

### Limitaciones conocidas

- Modelos de arma hechos con formas básicas; sonidos sintetizados; efectos sin Niagara (Fase 10 para pulir).
- HUD provisional (Canvas); la interfaz definitiva va en la Fase 10.
- El maniquí no tiene hueso `weapon_r`: el arma se engancha a `hand_r` con un desfase ajustado solo visto desde atrás.
- No probado aún: mando, cajas de munición, recuperación del retroceso del rifle a la vista, sonidos (no se pudieron escuchar en la prueba automatizada).

## Supervivencia e inventario (Fase 7)

### Clases

| Archivo | Clase | Función |
|---|---|---|
| `Survival/ZSCItemTypes.h` | `EZSCItemType`, `FZSCItemInfo`, `FZSCInventorySlot` | Tipos de objeto y sus datos (`ZSC::GetItemInfo`). |
| `Survival/ZSCSurvivalComponent` | `UZSCSurvivalComponent` | Salud, resistencia física, hambre y sed. Evento `OnHealthDepleted` cuando la salud llega a 0. |
| `Survival/ZSCInventoryComponent` | `UZSCInventoryComponent` | 6 casillas con pilas; objeto seleccionado; uso con tiempo; dar objetos; avisos para el HUD. |
| `Interaction/ZSCPickup` | `AZSCPickup` (ampliado) | Nuevo tipo `Item` (objeto de supervivencia, cantidad). Si el inventario no tiene sitio para todo, lo que sobra se queda en el suelo. |
| `UI/ZSCHUD` | `AZSCHUD` (ampliado) | Barras de salud, resistencia, comida y agua; fila de inventario; barra de uso; avisos. |

Cada personaje tiene sus propios componentes: salud, necesidades e inventario son independientes por jugador. La salud pasó del personaje a `UZSCSurvivalComponent` (`AZSCCharacter::GetHealth()` sigue existiendo).

### Reglas

| Valor | Comportamiento |
|---|---|
| Resistencia (100) | Correr gasta 12/s (unos 8 s seguidos); saltar cuesta 10. Se recupera 20/s tras 1,2 s sin gastar. Si se agota (“Agotado”), no se puede correr hasta 30. |
| Hambre (100) | Baja de 100 a 0 en 20 min de juego. |
| Sed (100) | Baja de 100 a 0 en 14 min; al correr, el doble de rápido. |
| Hambre o sed < 25 | Aviso parpadeante; la resistencia se recupera a la mitad. |
| Hambre o sed = 0 | Se pierde 0,5 de salud/s por cada una (se puede morir de hambre o sed). |

Todos los valores son propiedades editables del componente (un Blueprint hijo puede cambiarlos).

### Objetos

| Objeto | Pila | Efecto | Tiempo de uso |
|---|---|---|---|
| Botiquín | 3 | +60 salud | 2 s |
| Venda | 5 | +20 salud | 1 s |
| Comida enlatada | 5 | +45 comida, +5 salud | 1,5 s |
| Botella de agua | 5 | +50 agua, +20 resistencia | 1 s |
| Chatarra, Tela, Combustible | 20 / 10 / 2 | Recursos (misiones, Fase 9); no se usan | — |

- Cada jugador empieza con 1 venda y 1 botella de agua.
- Mientras se usa un objeto: se camina despacio (150 cm/s), no se dispara, ni se corre, ni se recarga. **Un golpe interrumpe el uso** (el objeto no se gasta).
- No se gasta un objeto que no tendría efecto (“Salud completa”, “No tienes hambre”...).
- La munición no ocupa el inventario: va a la reserva de cada arma (Fase 6).
- **Compartir:** dar el objeto seleccionado al compañero vivo más cercano (a menos de 3 m).

### Controles

| Acción | Teclado/ratón | Mando |
|---|---|---|
| Usar objeto seleccionado | F | Cruceta arriba |
| Objeto siguiente / anterior | Q / Z | Cruceta derecha / izquierda |
| Dar objeto al compañero | G | Cruceta abajo |
| Recoger | E | Y (Triángulo) |

**Interactuar mejorado:** primero una esfera de 20 cm desde la cámara; si no encuentra nada, se elige el objeto interactuable más cercano a menos de 2,5 m delante del personaje (útil para objetos pequeños del suelo y con mando).

### Prueba en `L_Prototipo`

Junto al punto de inicio: `Objeto_Botiquin`, `Objeto_Vendas` (2), `Objeto_Comida` (2), `Objeto_Agua` (2), `Objeto_Chatarra` (5), `Objeto_Combustible` (reaparecen a los 30 s).

| Comando | Efecto |
|---|---|
| `ZSCObjeto <tipo> <cantidad> <jugador>` | Da objetos (0 botiquín, 1 venda, 2 comida, 3 agua, 4 chatarra, 5 tela, 6 combustible) |
| `ZSCEstado <salud> <resistencia> <hambre> <sed> <jugador>` | Fija valores (-1 = no cambiar). Ej.: `ZSCEstado -1 -1 10 5 1` |
| `ZSCNecesidades <escala>` | Acelera hambre y sed de todos (1 = normal) |
| `ZSCUsar <tipo> <jugador>` | Usa un objeto si lo tiene |
| `ZSCDar <jugador>` | Da el objeto seleccionado al compañero más cercano |
| `ZSCDanio <cantidad> <jugador> <espalda> <retraso>` | Ahora admite un retraso en segundos |

### Verificado en juego

Botiquín con barra de uso (salud 50 → 100), comida (hambre 30 → 75), recoger agua (+2) y comida (+2) con E, dar una venda al jugador 2 (avisos en ambas pantallas), agotamiento tras ~8 s corriendo, muerte de hambre/sed, interrupción del botiquín por el golpe de un zombi, barras y avisos parpadeantes de hambre/sed en cada pantalla.

### Limitaciones conocidas

- Sin animaciones de uso (comer, beber, vendarse): el personaje solo camina despacio con el arma guardada.
- HUD provisional (Canvas); el inventario completo y la interfaz definitiva van en la Fase 10.
- Al reaparecer (`ZSCReaparecer`), el inventario vuelve al inicial; todavía no se sueltan objetos al morir.
- Los recursos (chatarra, tela, combustible) se guardan pero aún no tienen uso: se usarán en las misiones (Fase 9).
- No probado con mando (cruceta) ni la acción de dar objetos con G (se probó con `ZSCDar`).

## Mapa: centro histórico del Cusco (Fase 8, sector 1)

Mapa nuevo `L_Cusco_Centro` (ahora `GameDefaultMap` y `EditorStartupMap`; copia de seguridad del ini anterior fuera del proyecto). `L_Prototipo` se conserva para pruebas.

### Cómo está hecho

- `World/ZSCCuscoBuilder` (actor `Cusco_Centro`): genera todo el sector desde C++ con **mallas instanciadas** (cubo, cilindro, esfera y cono básicos de Unreal) y el material propio `M_ZSC_Ciudad`. Una malla instanciada por tipo de pieza (35 tipos: calles, losas, muros blanco/crema/ocre, piedra inca, piedra de iglesia, tejas, madera azul de balcones, coches, follaje…). ~3700 piezas en ~35 grupos de dibujo.
- La distribución sigue la del centro real (sin usar imágenes ni datos de Google Maps), a escala ~75 %. Ejes del actor: +X noreste (Catedral), +Y sureste (Compañía).
- `AZSCCuscoBuilder::GroundZ(X, Y)` da la altura del suelo en las calles en pendiente; se usa para colocar casas, faroles, coches y en `ZSCIr`.
- Botón **Rebuild** en el panel de detalles del actor (o cambiar `Seed`) para regenerar. Los letreros (`TextRender`) se crean al empezar la partida.
- Escaleras: peldaños visibles sin colisión + rampa invisible (los zombis y jugadores las suben con suavidad).
- `PostProceso_Cusco`: limita la autoexposición (EV100 0,6–2,6) para que los interiores se vean oscuros y no "quemados", con algo más de contraste y saturación.

### Zonas del sector 1

| Zona | Qué hay |
|---|---|
| Plaza de Armas | Losas, 4 jardines con setos, árboles y bancas, pileta con estatua dorada, faroles |
| Catedral | Atrio con escalinata, dos torres, capillas del Triunfo y Jesús María con cúpulas; **nave explorable** con pilares, bancas y altar dorado |
| Compañía de Jesús | Atrio, dos torres, retablo, cúpula y capillas laterales |
| Portal de Comercio / Panes | Portales con columnas (soportales) y puertas de tiendas |
| Calle Triunfo / Hatun Rumiyoq | Calle en pendiente (sube 7 m) con **muro inca** en la planta baja; letrero "Piedra de los Doce Ángulos" |
| Calle Loreto | Callejón entre muros incas de 4 m (Amarucancha y Acllawasi) |
| Av. El Sol, Mantas, Espaderos, Plateros, Procuradores, San Agustín | Calles con casas coloniales (2–3 plantas, tejados a dos aguas, balcones azules) |
| Cuesta del Almirante | Calle en pendiente (sube 6 m) |
| Calle Suecia | **Escaleras** de 8 m hasta el mirador |
| Mirador de San Cristóbal | Terraza a 8 m con muro inca, barandilla, iglesia y torre |
| Ladera | Prado inclinado con casas y eucaliptos hasta la explanada |
| Sacsayhuamán | Explanada a 24 m y **tres terrazas con muros en zigzag** de grandes piedras, escalinata central |
| Alrededores | Cerros sin colisión que rodean el valle; límites invisibles del sector |

**Interiores explorables:** Catedral, Botica / Posta de Salud (Av. El Sol, mostrador y estantes), Mercado (puestos con toldos), Almacén abandonado (Espaderos, cajas y barriles), Tienda del Portal de Comercio.

**Otros:** 13 vehículos abandonados (2 volcados, 2 combis), barricadas de cajas y barriles, faroles en todas las calles, 21 letreros.

### Zombis y objetos

- 9 generadores (`Zombis_<zona>`, 2 iniciales, máx. 3): El Sol, Mantas, Loreto, Triunfo, Cuesta, Plateros, Espaderos, Mirador, Sacsayhuamán.
- Malla de navegación generada al empezar (`Navegacion_Cusco`, 280 × 390 m × 46 m): los generadores esperan unos 8–10 s a que esté lista (mensaje "sin punto de aparición válido" mientras tanto).
- 16 objetos (reaparecen a los 60 s): botiquín y vendas en la Botica, comida/agua/tela en el Mercado, **rifle**, chatarra y combustible en el Almacén, **escopeta** en la Tienda, munición y vendas en la Catedral, agua en la plaza, agua y munición en el Mirador, munición y botiquín en Sacsayhuamán.

### Comando de prueba

| Comando | Efecto |
|---|---|
| `ZSCIr <lugar> <jugador>` | Teletransporta: 0 plaza, 1 catedral, 2 Hatun Rumiyoq, 3 calle Suecia, 4 mirador, 5 Sacsayhuamán, 6 mercado, 7 almacén, 8 botica, 9 Loreto |

### Verificado en juego (pantalla dividida, 2 jugadores)

Carga del mapa con 3685 piezas y 21 letreros; entrar a la nave de la Catedral y recoger munición; subir Hatun Rumiyoq (pendiente y muro inca); subir las escaleras de Suecia hasta el mirador; subir las terrazas de Sacsayhuamán; entrar al Mercado (zombis dentro, persiguen y atacan); los 9 generadores crean zombis. **Rendimiento: ~21–25 FPS** en pantalla dividida con la gráfica integrada Intel UHD de este equipo (calidad media, 1280×720 en ventana).

### Limitaciones conocidas

- Geometría de bloques básicos (sin modelos detallados ni texturas): es el prototipo de la distribución; los modelos en Blender se pueden sustituir pieza por pieza más adelante.
- Interiores solo en 5 edificios; el resto son volúmenes macizos.
- La ladera y Sacsayhuamán son prados planos inclinados (sin terreno esculpido).
- Los faroles no dan luz (solo pieza de color claro) para no bajar el rendimiento; no hay ciclo día/noche.
- No incluidos todavía (próximos sectores): San Sebastián, zona de la Universidad Andina, hospital, avenidas y salidas de la ciudad.
- La malla de navegación tarda unos segundos al empezar; para la versión final conviene generarla en el editor (estática).

## Misiones y exploración cooperativa (Fase 9)

Carpeta `Source/ZombieSurvivalCusco/Missions/` (ruta añadida en `ZombieSurvivalCusco.Build.cs`).

### Clases

| Archivo | Qué es |
|---|---|
| `ZSCMissionTypes.h` | `EZSCObjectiveType` (Reach, Interact, Deliver, Escort, Defend, Kill), `FZSCObjective`, `FZSCMission` |
| `ZSCMissionMarker.h/.cpp` | Lugar de misión (`AActor` + `IZSCInteractable`): id, grupo, radio, objeto visible, columna de luz cuando es el objetivo activo, texto de historia (pistas) y generador de oleadas opcional |
| `ZSCSurvivor.h/.cpp` | Sobreviviente rescatable (`ACharacter`, maniquí teñido de azul). Al hablarle (Interactuar) sigue al jugador vivo más cercano por la malla de navegación |
| `ZSCMissionDirector.h/.cpp` | Uno por mapa. Lleva la campaña, el progreso del equipo, las oleadas de defensa, la reaparición cooperativa y el reinicio si cae todo el equipo. El HUD lee su estado |

Otros cambios: `AZSCZombie::OnAnyZombieDied` (delegado estático para contar bajas), `AZSCHUD::DrawMission` / `DrawBanner` (panel de misión, indicador con distancia que se pega al borde si el objetivo está fuera de pantalla, avisos grandes), y `AZSCCharacter::Interact` registra en el log los objetos cercanos rechazados por ángulo.

### Campaña del sector 1 (centro histórico)

| # | Misión | Objetivos | Recompensa (cada jugador) |
|---|---|---|---|
| 1 | Medicinas para el refugio | Llegar a la Botica/Posta de Salud · recoger 2 cajas de medicinas · volver todos al refugio de la Catedral | Botiquín |
| 2 | Provisiones del mercado | Entregar 3 comida y 2 agua en la despensa del refugio (cuenta lo que lleva todo el equipo) | 2 vendas |
| 3 | Combustible para el generador | Llegar al almacén de Espaderos · eliminar 5 zombis · entregar 2 combustible en el generador | Comida |
| 4 | Sobreviviente en Hatun Rumiyoq | Encontrar a Rosa, hablarle y escoltarla al refugio | Botiquín |
| 5 | Defender el refugio | Mantener el atrio 90 s (el tiempo solo corre con alguien dentro) contra oleadas | 2 vendas |
| 6 | El origen de la epidemia | Investigar 3 pistas: cuaderno (mercado), radio (mirador), cajas del laboratorio (Sacsayhuamán) | Botiquín |
| 7 | Evacuación en Sacsayhuamán | Subir todos a la terraza superior · resistir 75 s | Fin del sector |

Reglas cooperativas: un jugador caído reaparece a los 15 s en el punto de control de la misión si el compañero sigue vivo; si caen todos, "MISIÓN FALLIDA" y la misión se reinicia a los 4 s con todos en el punto de control. Las historias de las pistas son ficticias.

### Colocación en el mapa

`L_Cusco_Centro` contiene `Director_Misiones`, 14 marcadores `Mision_<id>`, `Sobreviviente_Rosa`, los generadores de oleadas `Zombis_Atrio` y `Zombis_Evacuacion` (0 zombis propios; solo los usa el director) y 3 objetos extra (comida en el mercado, combustible en el almacén y en la cuesta). Se colocan con el script del editor `Docs/setup_phase9_map.py` (se puede repetir: borra antes lo que creó).

### Comandos de prueba

| Comando | Efecto |
|---|---|
| `ZSCMision <n>` | Empieza la misión n (1–7) |
| `ZSCCumplir` | Da por cumplido el objetivo actual |

### Verificado en juego (pantalla dividida, 2 jugadores)

Todos los tipos de objetivo: llegar (incluido "todos los jugadores"), buscar objetos, entregar (quita los objetos del inventario y suma lo de ambos), escoltar (Rosa sigue y la misión se cumple al llegar al refugio), defender (oleadas y cuenta atrás en el atrio y en Sacsayhuamán), eliminar zombis y las 3 pistas. También: recompensas en ambos inventarios, avisos en las dos pantallas, indicador con distancia, reaparición del jugador 2 a los 15 s, misión fallida y reinicio, y el aviso final "¡EVACUACIÓN COMPLETADA!".

### Limitaciones conocidas

- Los zombis ignoran al sobreviviente (persiguen solo a los jugadores).
- El "hospital" de este sector es la Botica/Posta de Salud; el hospital real queda para otro sector.
- No hay guardado de partida: la campaña empieza desde la misión 1 al cargar el mapa.
- El aviso de la última pista queda tapado enseguida por el de "Misión completada".
- Algunas pistas están detrás de esquinas: el indicador marca la línea recta, no el camino.
- Con mando (jugador 2) no se probaron las misiones específicamente; usan la misma acción Interactuar de la Fase 7.

## Interfaz, sonido y ambientación (Fase 10)

### Archivos nuevos

| Archivo | Qué es |
|---|---|
| `Sound/ZSCAudioSubsystem` | Carga todos los sonidos una vez y los reproduce con el volumen de su categoría (efectos, música, ambiente, interfaz) |
| `Core/ZSCSettingsSave` | Opciones guardadas en `Saved/SaveGames/ZSC_Opciones.sav` |
| `Core/ZSCGameInstance` (ampliado) | Carga/aplica/guarda opciones; `StartGame(n)` y `ReturnToMainMenu()` |
| `Core/ZSCMenuGameMode`, `Controllers/ZSCMenuPlayerController`, `UI/ZSCMenuHUD`, `UI/ZSCMenuFigure` | Menú principal: Nueva partida, Multijugador local, Selección de personajes, Configuración, Controles, Salir (teclado, ratón y mando) |
| `UI/ZSCUIStyle` | Dibujo común (paneles, listas, tabla de controles) |
| `Characters/ZSCCharacterProfiles` | 4 supervivientes ficticios (Mateo Quispe, Killa Mamani, Andrés Huamán, Lucía Condori) |
| `World/ZSCEnvironment` | Día/noche (sol, luna, cielo, niebla, exposición), lluvia con truenos, viento y música por capas (exploración / tensión) |

Cambios en clases existentes: linterna automática de noche, pasos y golpes con sonido, aspecto según el personaje elegido, sensibilidad e inversión de cámara (`ZSCCharacter`); voces de zombi (`ZSCZombie`); sonido al recoger (`ZSCPickup`); volumen de armas según opciones (`ZSCWeapon`); avisos sonoros de misión (`ZSCMissionDirector`); menú de pausa con Esc/Start y comandos `ZSCHora`, `ZSCLluvia` (`ZSCPlayerController`); estado del equipo, marcas sobre compañeros y aviso de daño (`ZSCHUD`).

### Recursos

- `Content/ZombieSurvivalCusco/Audio/{Ambiente,Musica,Zombis,Jugador,Interfaz}`: 24 sonidos sintetizados con `Docs/Scripts/gen_sounds_p10.py` (sin muestras de terceros).
- `Materials/M_ZSC_Lluvia` (gotas que caen en la GPU) y materiales `MI_Menu_*`.
- Mapa `Maps/L_MenuPrincipal` (calle colonial de noche, creado con `Docs/Scripts/setup_phase10_menu.py`). Es ahora el mapa de inicio del juego (`GameDefaultMap`); el editor sigue abriendo `L_Cusco_Centro`.

### Opciones (Configuración)

Volumen general, música y efectos; calidad gráfica (Baja/Media/Alta/Épica, escalabilidad de Unreal; recomendada Media); pantalla completa o ventana; sensibilidad de cámara; invertir eje vertical; ciclo de día y noche; lluvia y tormentas. Se guardan al volver al menú principal.

### Ambientación

| Elemento | Comportamiento |
|---|---|
| Día y noche | Un día dura 24 min reales (1 h de juego por minuto); la partida empieza a las 16:30. El sol recorre el cielo, de noche se encienden la luna (sin sombras) y las linternas de los personajes |
| Luz del cielo | Captura única al cargar el mapa; de noche solo baja su intensidad (ver "GPU integrada") |
| Clima | Cada 90–240 s se decide seco o lluvia (45 %). Con lluvia: más niebla, menos sol, gotas alrededor de cada cámara (se ocultan bajo techo), truenos con relámpago |
| Música | Menú; exploración; tensión cuando un zombi persigue a alguien a menos de 25 m (fundido entre capas) |
| Linterna | Foco sin sombras y con caída suave (no deja en blanco a un compañero que esté delante) |

### GPU integrada (Intel UHD de este equipo)

Con la captura del cielo en tiempo real y el sol en movimiento, la gráfica dejaba de responder (`DXGI_ERROR_DEVICE_HUNG`) al poco de empezar, sobre todo al pasar del menú a la partida. Solución: `AZSCEnvironment` desactiva la captura en tiempo real y no recaptura durante la partida; el menú tampoco la usa. Tras el cambio, 5 sesiones seguidas sin cuelgues (incluido menú → partida → menú → partida de 2 jugadores). El controlador instalado (26.20.100.7985, de 2020) está en la lista de controladores con problemas de Unreal: actualizarlo es recomendable.

### Comandos de prueba

| Comando | Efecto |
|---|---|
| `ZSCHora <h>` | Cambia la hora (0–24) |
| `ZSCLluvia <0/1>` | Para o empieza la lluvia |
| `ZSCMenu <pantalla>` | (en el menú) abre una pantalla: 0 principal, 1 multijugador, 2 personajes, 3 configuración, 4 controles |

### Verificado en juego

Menú principal y todas sus pantallas (multijugador, personajes con cambio de figura, configuración, controles), texto legible a 1280×720; nueva partida con 1 jugador y multijugador con 2 (cada uno con su personaje, color y HUD propio, panel de equipo y marca sobre el compañero); menú de pausa (la otra pantalla muestra "PAUSA (menú del Jugador 1)", controles, volver al menú principal con 1 jugador); noche con luna y linternas; lluvia en las dos pantallas. **Rendimiento:** menú ~23–24 FPS, partida de 2 jugadores ~21–23 FPS con lluvia (Intel UHD, calidad media, ventana 1280×720), igual que en la Fase 9.

### Limitaciones conocidas

- Los sonidos no se pudieron escuchar en la prueba automatizada (el registro confirma "24 sonidos cargados, 0 no encontrados"); falta oír la mezcla con altavoces.
- No probado con mando físico (navegación del menú y pausa con mando están programadas).
- Las figuras del menú se ven algo oscuras y el color de cada personaje es solo un tinte sobre el maniquí de Unreal (Manny/Quinn).
- El menú se dibuja con Canvas (no UMG): sin animaciones de transición.
- Los faroles de la ciudad siguen sin luz propia (rendimiento).

## Optimización y pruebas (Fase 11)

Equipo de prueba: Intel i5-10210U, gráfica integrada Intel UHD, 16 GB de RAM, pantalla 1366×768 (la ventana del juego se limita a 1280×720). La gráfica funciona con DirectX 11 porque Unreal tiene su controlador en la lista de controladores con problemas.

### Herramienta de medición (`Core/ZSCPerformanceSubsystem`)

Subsistema de mundo que solo existe en partidas (`AZSCGameMode`). Cada fotograma mide los FPS, el tiempo del hilo de juego, el del hilo de render y el de la GPU, y resume los FPS medios, el 1 % más lento, el peor fotograma, los fotogramas de más de 50 ms, los zombis y la memoria usada.

| Uso | Efecto |
|---|---|
| `-ZSCRendimiento` (línea de comandos) o `ZSCRendimiento 1/0` (consola) | Resumen cada 10 s en el registro (`LogZSC`) |
| `-ZSCBench` | Prueba automática, unos 2,5 min. Escenas: calentamiento 20 s, día 30 s, noche 30 s, noche con lluvia 30 s y combate 40 s (+12 zombis), con la cámara girando y los jugadores invulnerables. Escribe `Saved/Benchmarks/ZSC_Bench_<N>J_<fecha>.csv` y cierra el juego |
| `-ZSCBenchNoQuit` | No cierra al terminar (para pruebas largas) |
| `-ZSCBenchCmd="cmd1,cmd2"` | Comandos de consola al empezar la primera escena medida (p. ej. `r.ScreenPercentage 97.5`, `ProfileGPU`) |
| `Tools/PruebaRendimiento.bat [jugadores] [ancho] [alto]` | Lanza la prueba automática |

### Dónde se iba el tiempo (2 jugadores, perfil inicial)

- GPU 42–51 ms. La lluvia subía 7 ms de datos por fotograma, porque se movía la caja de gotas en cada fotograma. Después venían SSAO (5,4 ms), TAA (3,5), desenfoque de movimiento (3,8) y reflejos (3,3).
- Hilo de juego 17 ms. El movimiento de los zombis tomaba 5,9 ms, de ellos 2,2 de huesos cinemáticos.
- Hilo de render unos 28–35 ms: llamadas de dibujo en DirectX 11 con dos vistas.

### Optimizaciones

| Cambio | Archivo |
|---|---|
| La caja de gotas de cada cámara solo se mueve al cambiar de celda (rejilla de 2 m) y solo se cambia su visibilidad cuando hace falta | `World/ZSCEnvironment.cpp` |
| Pantalla dividida: el posprocesado y los reflejos bajan un nivel (en Media pasan a Baja: sin SSAO ni desenfoque de movimiento caros). La resolución interna es la del nivel de calidad (Media = 71 %, valor de Unreal) con un tope según el tamaño de la ventana: 80 % (2 jugadores) o 70 % (3–4) a 1280×720. En ventanas más grandes baja para no dibujar más píxeles, con un mínimo de 65 % (2 jugadores) o 60 % (3–4): 1080p con 2 jugadores queda en 65 %. Se calcula cuando la ventana ya tiene tamaño y otra vez si cambia de tamaño. Solo dura esa partida; al volver al menú se restaura la calidad elegida | `Core/ZSCGameInstance.cpp` (`ApplySplitScreenTuning`, `ComputeSplitScreenPercent`) |
| Opción del menú "Optimizar pantalla dividida" (Sí por defecto) | `Controllers/ZSCMenuPlayerController.cpp`, `Core/ZSCSettingsSave.h` |
| Zombis: las animaciones no se actualizan si no se ven (salvo montajes) y se reduce su frecuencia de actualización con la distancia | `Zombies/ZSCZombie.cpp` (constructor) |
| Zombis tranquilos (sin perseguir ni atacar) lejos de todos los jugadores actualizan el movimiento y la malla cada 0,1 s (a más de 30 m) o cada 0,25 s (a más de 60 m). Al perseguir o morir vuelven al ritmo normal. El hilo de juego bajó de 17 a 11 ms | `Zombies/ZSCZombie.cpp` (`UpdateTickRate`) |

Probado y descartado: subir a 2 las cascadas de sombra (Media ya usa 1) empeoró el rendimiento.

### Resultados (FPS medios; calidad Media, ventana 1280×720)

| Prueba | Día | Noche | Noche + lluvia | Combate |
|---|---|---|---|---|
| 1 jugador, antes | 27,5 | — | — | 24,5 |
| 2 jugadores, antes | 23,7 | 24,2 | 22,8 | 19,7 |
| 1 jugador, después | 37,4 | 40,3 | 37,8 | 32,2 |
| 2 jugadores, después (resolución 80 %) | 35,4 | 37,8 | 36,0 | 29,4 |
| 2 jugadores, equivalente a 1080p (80 %) | 25,5 | 28,0 | 27,5 | 24,1 |
| 2 jugadores, equivalente a 1080p (65 %, valor final) | 30,8 | 32,7 | 32,1 | 28,6 |

- **1080p:** esta pantalla no permite una ventana de 1920×1080. Se simuló dibujando el mismo número de píxeles con `r.ScreenPercentage` (120 = 1080p al 80 %; 97,5 = 1080p al 65 %). No cuenta el coste de mostrar la imagen en una pantalla 1080p real, que es pequeño.
- **Calor:** los resultados varían hasta un 15 % según lo caliente que esté el portátil. Tras varias horas de pruebas, 2 jugadores daban unos 31 FPS de día tanto al 71 % como al 80 % (30,9 frente a 30,0, medidos uno detrás de otro). Por eso las comparaciones se hacen seguidas.
- **Memoria:** unos 2,3–2,6 GB, sin problema con 16 GB.

### Prueba larga

15 minutos con 2 jugadores (`-ZSCBench -ZSCBenchNoQuit -ZSCRendimiento`): la prueba de escenas y después partida con 28–39 zombis. Sin errores, cuelgues de la GPU ni avisos en el registro. La memoria subió de 2,29 a 2,36 GB durante los primeros minutos (zombis nuevos) y se quedó estable el resto del tiempo (2359–2360 MB en los últimos 8 minutos). Los FPS se mantuvieron: 34–37 sin combate y 25–29 con 39 zombis.

### Pruebas automatizadas (`Tests/ZSCSystemsTests.cpp`)

Diez pruebas de Unreal (Automation), grupo `ZSC`. Se ejecutan sin abrir el mapa, en un mundo vacío temporal:

| Prueba | Qué comprueba |
|---|---|
| `ZSC.Datos.Objetos` | Nombres, pilas, recursos sin efecto, consumibles con efecto y tiempo de uso, índice fuera de rango |
| `ZSC.Datos.Armas` | Daño, cargador, reserva, dispersión, retroceso; solo el rifle es automático |
| `ZSC.Datos.Zombis` | Valores válidos; corredor más rápido y frágil; tanque más fuerte |
| `ZSC.Datos.Personajes` | Al menos 4, nombres únicos, índices ajustados, colores de jugador distintos |
| `ZSC.Datos.Campana` | Cada misión con título, presentación, objetivos, marcador, reaparición; datos propios de cada tipo de objetivo |
| `ZSC.Rendimiento.ResolucionPantallaDividida` | Porcentajes de 1 a 4 jugadores en 720p, 1366×768 y 1080p, y el tope del nivel de calidad |
| `ZSC.Inventario.Apilar` | Apilar, casillas, inventario lleno, quitar |
| `ZSC.Inventario.Usar` | No gastar botiquín con salud llena; recursos no usables; tiempo de uso y curación; cancelar sin gastar |
| `ZSC.Inventario.Dar` | Dar al compañero, inventario lleno del otro |
| `ZSC.Supervivencia.Valores` | Daño y curación, resistencia y agotamiento, hambre y sed con el tiempo, pérdida de salud a 0, muerte |

Ejecutarlas: `Tools/EjecutarPruebas.bat`. El registro queda en `Saved/Logs/Pruebas_ZSC.log`. También se pueden lanzar desde el editor en Herramientas > Session Frontend > Automation, con el filtro "ZSC". Resultado: 10 de 10 correctas.

### Otros cambios

- Menú de Configuración y Controles: cabecera más compacta. Con la opción nueva, la lista se salía de la pantalla a 720p.
- Versión del menú: `v0.11 · Fase 11`.

### Limitaciones

- No hay pantalla ni GPU 1080p para medir; los datos de 1080p son por número de píxeles (ver arriba).
- La GPU integrada sigue siendo el límite: con 2 jugadores en combate se queda en unos 28 FPS a 1080p y en unos 29 FPS a 720p. Con una GPU dedicada básica debería superar 60 FPS, pero no se ha medido.
- El hilo de render (llamadas de dibujo, unos 28 ms) es el siguiente límite. Bajarlo exige unir mallas de la ciudad o usar instancias, lo que supone tocar el generador del mapa.
- No probado con 3 o 4 jugadores reales (no hay mandos).

## Versión ejecutable para Windows (Fase 12)

### Resultado

| Elemento | Ruta |
|---|---|
| Juego listo para copiar | `C:\JUEGO88\Ejecutable\Windows\ZombieSurvivalCusco.exe` (carpeta completa, 457 MB) |
| Archivo para compartir | `C:\JUEGO88\Ejecutable\ZombieSurvivalCusco_v1.0_Windows.zip` (320 MB) |
| Instrucciones para jugadores | `LEEME.txt` en la carpeta del juego (copia de `Docs/LEEME.txt`) |

Configuración Shipping (sin consola ni registro, optimizada), contenido en `.pak` + IoStore comprimido, sin archivos de depuración. Incluye `Engine/Extras/Redist/en-us/vc_redist.x64.exe` por si el equipo no tiene Visual C++. Las opciones del jugador se guardan en `%LOCALAPPDATA%\ZombieSurvivalCusco\Saved\SaveGames\ZSC_Opciones.sav`.

### Cómo volver a crearlo

`Tools/Empaquetar.bat` (Shipping) o `Tools/Empaquetar.bat Development`. La versión Development sale en `C:\JUEGO88\Ejecutable_Development`, guarda registro y permite la prueba de rendimiento (`-ZSCBench`). Usa `RunUAT BuildCookRun` del motor instalado en `D:\Epic Games\UE_5.8`. Tarda unos 4 minutos con la caché de shaders ya hecha. Hay que cerrar el editor antes.

### Configuración del empaquetado (`Config/DefaultGame.ini`)

- `ProjectVersion=1.0.0`. El menú muestra "v1.0".
- Solo se cocinan `L_MenuPrincipal` y `L_Cusco_Centro`, no el mapa de prueba `L_Prototipo`.
- Varias carpetas se cocinan siempre, porque el código carga recursos por ruta y ningún mapa los referencia: `ZombieSurvivalCusco/Audio`, `Materials`, `Input`, `Characters/Mannequins`, `/Game/Input` y `/Engine/BasicShapes`. Si no se incluyeran, en el ejecutable faltarían animaciones, sonidos y formas.
- Idiomas: español (por defecto) e inglés.

### Cambio de código

`World/ZSCEnvironment.cpp` usaba `ADirectionalLight::GetComponent()`, que solo existe con el editor. La compilación Shipping fallaba; ahora usa `GetLightComponent()`.

### Verificado

- Compilación Shipping y empaquetado sin errores. El cocinado deja 57 avisos: textos de los marcadores del mapa guardados desde cadenas, inofensivos, y una búsqueda de red sin conexión.
- **Shipping**, a mano:
  - Arranca en el menú principal ("v1.0") sin el aviso del controlador gráfico.
  - Multijugador local con 2 jugadores: carga el Cusco con HUD, misiones e inventario de cada jugador. El Jugador 1 camina, corre, dispara (12 → 10) y recarga (12/34).
  - Pausa → menú principal, Configuración (guarda `ZSC_Opciones.sav`) y Salir → "Sí, salir del juego" cierra el proceso.
- **ZIP:** descomprimido en otra carpeta, el juego arranca y abre su ventana.
- **Development** empaquetada, prueba automática con 2 jugadores:
  - Carga, completa las 4 escenas, guarda el CSV y se cierra.
  - No falta ningún recurso.
  - Memoria: unos 780 MB, frente a ~2,4 GB dentro del editor.
  - FPS: día 32,1, noche 22,8, noche con lluvia 25,5, combate 22,5. Con el equipo ya caliente, en esa misma sesión, dentro del editor daba unos 31 de día.

### Limitaciones

- En Shipping el juego no acepta un mapa en la línea de comandos: siempre empieza en el menú. Por eso la prueba automática de rendimiento solo funciona en el editor o en la versión Development.
- Los primeros minutos tienen tirones (hasta 300–400 ms en la versión empaquetada) mientras el controlador compila los shaders la primera vez. No se generó una caché de PSO (requiere una sesión de grabación de PSO).
- El ejecutable no está firmado digitalmente: Windows SmartScreen puede avisar la primera vez ("Más información" → "Ejecutar de todas formas").
- Solo probado en este equipo (Intel UHD, DirectX 11). No probado en otro PC ni con mandos.
