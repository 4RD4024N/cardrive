# Araç BP'leri (CARS listesi), BP_CarDriveGameMode, malzemeler ve L_TestTrack'i oluşturur/günceller.
# Tekrar çalıştırılabilir: BP'ler ve malzeme parametreleri güncellenir; harita yoksa kurulur,
# varsa yerleşimine dokunulmaz, sadece görsel ayarları (malzeme, ışık, post-process) yeniden uygulanır.
# Çalıştırma: Scripts/SetupTestTrack.ps1 (editör kapalıyken)
import unreal

SPORTS = "/Game/Vehicles/SportsCar"
OFFROAD = "/Game/Vehicles/OffroadCar"


def wheel_parts(wheel):
    return {name: wheel for name in ("wheel_mesh_fl", "wheel_mesh_fr", "wheel_mesh_bl", "wheel_mesh_br")}


def sports_car(name, parent, paint=None):
    """SportsCar gövdeli araç. paint: (r, g, b, metaliklik) → MI_SportsCarBody_<ad> (gövde slot 1)."""
    return {
        "name": name, "parent": parent,
        "skeletal": f"{SPORTS}/SKM_SportsCar", "anim": f"{SPORTS}/ABP_SportsCar",
        "parts": {"body_mesh": f"{SPORTS}/SM_SportsCar", "glass_mesh": f"{SPORTS}/SM_SportsCar_Glass",
                  **wheel_parts(f"{SPORTS}/SM_SportsCar_Wheel")},
        "paint": paint,
    }


# Araçlar (menü sırası; kayıtlı seçim indeksleri bozulmasın diye yeni araçlar sona). Fizik/motor/ses C++ sınıflarında.
CARS = [
    sports_car("BP_Car", "CarDrivePawn"),
    {
        "name": "BP_Car_Offroad", "parent": "CarDriveOffroadPawn",
        "skeletal": f"{OFFROAD}/SKM_Offroad", "anim": f"{OFFROAD}/Offroad_AnimBP",
        "parts": {"body_mesh": f"{OFFROAD}/SM_Offroad_Body", "glass_mesh": None,
                  **wheel_parts(f"{OFFROAD}/SM_Offroad_Tire")},
        "paint": None,
    },
    sports_car("BP_Car_Rally", "CarDriveRallyPawn", (0.01, 0.12, 0.75, 0.7)),     # metalik mavi
    sports_car("BP_Car_V12", "CarDriveV12Pawn", (0.25, 0.75, 0.02, 0.5)),         # Lamborghini yeşili
    sports_car("BP_Car_Supra", "CarDriveSupraPawn", (0.80, 0.80, 0.82, 0.3)),     # beyaz
    sports_car("BP_Car_Sedan", "CarDriveSedanPawn", (0.02, 0.02, 0.025, 0.8)),    # metalik siyah
    sports_car("BP_Car_GT", "CarDriveGTPawn", (0.55, 0.56, 0.58, 0.9)),           # gümüş
    sports_car("BP_Car_Classic", "CarDriveClassicPawn", (0.60, 0.02, 0.02, 0.0)), # yarış kırmızısı
    sports_car("BP_Car_Boxer", "CarDriveBoxerPawn", (0.90, 0.60, 0.00, 0.3)),     # sarı
    sports_car("BP_Car_Tuner", "CarDriveTunerPawn", (0.30, 0.05, 0.60, 0.6)),     # mor
    sports_car("BP_Car_Muscle", "CarDriveMusclePawn", (0.02, 0.04, 0.20, 0.6)),   # lacivert
]

BP_DIR = "/Game/CarDrive/Blueprints"
MAT_DIR = "/Game/CarDrive/Materials"
MAP_PATH = "/Game/CarDrive/Maps/L_TestTrack"

asset_lib = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mat_lib = unreal.MaterialEditingLibrary

# Malzeme örnekleri: (renk, varyasyon rengi, min pürüzlülük, max pürüzlülük)
SURFACES = {
    "MI_Asphalt": ((0.022, 0.023, 0.025), (0.045, 0.044, 0.043), 0.65, 0.90),
    "MI_Concrete": ((0.20, 0.20, 0.19), (0.28, 0.27, 0.26), 0.78, 0.95),
    "MI_ConeOrange": ((0.85, 0.20, 0.01), (0.70, 0.13, 0.01), 0.40, 0.55),
    "MI_LineWhite": ((0.70, 0.70, 0.68), (0.55, 0.55, 0.53), 0.55, 0.75),
}


# M_Precipitation opaklığı. Desen, kamerayı izleyen silindirin yüzeyinde açıya göre kurulur:
# P: dünya konumu (cm), O: silindir merkezi (kamera), T: zaman (sn), Nz: normal Z (kapakları maskeler),
# Rain/Snow: MPC_Weather (0-1). Katman yarıçapı tohuma girer; yakın/uzak katman farklı desen üretir.
PRECIPITATION_HLSL = """
float3 d = P - O;
float r = max(length(d.xy), 1.0);
float a = atan2(d.y, d.x) / 6.28318 + 0.5;
float seed = floor(r / 500.0);
float rain = 0;
{
    const float N = 1100.0;
    float u = a * N;
    float cell = floor(u);
    float f = frac(u) - 0.5;
    float h = frac(sin(cell * 12.9898 + seed * 78.233) * 43758.5453);
    float z = P.z + T * 900.0 * (0.85 + 0.3 * h) + h * 997.0;
    float seg = frac(z / 300.0);
    float streak = smoothstep(0.0, 0.03, seg) * (1.0 - smoothstep(0.07, 0.11, seg));
    float w = 1.0 - smoothstep(0.05, 0.22, abs(f));
    rain = streak * w * step(0.5, frac(h * 7.31 + 0.17));
}
float snow = 0;
{
    const float N = 260.0;
    float cellH = 6.28318 * r / N;
    float2 uv = float2(a * N + sin(T * 0.8 + P.z * 0.004) * 0.35, (P.z + T * 120.0) / cellH);
    float2 cell = floor(uv);
    float2 f = frac(uv) - 0.5;
    float h = frac(sin(dot(cell, float2(12.9898, 78.233)) + seed * 37.719) * 43758.5453);
    float2 jitter = float2(frac(h * 3.1), frac(h * 5.7)) - 0.5;
    float dd = length(f - jitter * 0.6);
    snow = (1.0 - smoothstep(0.05, 0.1, dd)) * step(0.72, frac(h * 13.7)) * (0.6 + 0.4 * frac(h * 21.3));
}
float side = 1.0 - saturate(abs(Nz) * 4.0);
return saturate(rain * Rain * 0.45 + snow * Snow * 0.9) * side;
"""


def log(msg):
    unreal.log(f"[CarDriveSetup] {msg}")


def set_props(obj, props):
    """Özellikleri tek tek ayarlar; motor sürümünde olmayan bir özellik scripti durdurmaz."""
    for name, value in props.items():
        try:
            obj.set_editor_property(name, value)
        except Exception as e:
            unreal.log_warning(f"[CarDriveSetup] {type(obj).__name__}.{name} ayarlanamadı: {e}")


def get_or_create_blueprint(name, parent_class):
    path = f"{BP_DIR}/{name}"
    if asset_lib.does_asset_exist(path):
        log(f"{path} mevcut, güncelleniyor")
        return asset_lib.load_asset(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    log(f"{path} oluşturuluyor")
    return asset_tools.create_asset(name, BP_DIR, unreal.Blueprint, factory)


def setup_paint(car):
    """Spor gövde boyasının (MI_SportsCarBody) araca özel türevi: Paint Tint + MetalPaintMetallic."""
    suffix = car["name"].replace("BP_Car_", "")
    name = f"MI_SportsCarBody_{suffix}"
    path = f"{MAT_DIR}/{name}"
    if asset_lib.does_asset_exist(path):
        mi = asset_lib.load_asset(path)
    else:
        mi = asset_tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant,
                                      unreal.MaterialInstanceConstantFactoryNew())
    r, g, b, metallic = car["paint"]
    mat_lib.set_material_instance_parent(mi, unreal.load_asset(f"{SPORTS}/Materials/MI_SportsCarBody"))
    mat_lib.set_material_instance_vector_parameter_value(mi, "Paint Tint", unreal.LinearColor(r, g, b, 1.0))
    mat_lib.set_material_instance_scalar_parameter_value(mi, "MetalPaintMetallic", metallic)
    mat_lib.update_material_instance(mi)
    asset_lib.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def setup_car(car):
    bp = get_or_create_blueprint(car["name"], getattr(unreal, car["parent"]))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)

    cdo = unreal.get_default_object(bp.generated_class())
    mesh_comp = cdo.get_editor_property("mesh")
    mesh_comp.set_editor_property("skeletal_mesh_asset", unreal.load_asset(car["skeletal"]))
    mesh_comp.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_BLUEPRINT)
    mesh_comp.set_editor_property("anim_class", asset_lib.load_blueprint_class(car["anim"]))

    # Görünen parçalar statik mesh (ACarDrivePawn bileşenleri); SportsCar iskeletinin kendi geometrisi yok
    for prop, mesh_path in car["parts"].items():
        cdo.get_editor_property(prop).set_editor_property("static_mesh", unreal.load_asset(mesh_path) if mesh_path else None)

    # SM_SportsCar: slot 0 şasi, slot 1 boya (MI_SportsCarBody)
    body = cdo.get_editor_property("body_mesh")
    body.set_editor_property("override_materials", [None, setup_paint(car)] if car["paint"] else [])

    asset_lib.save_loaded_asset(bp, only_if_is_dirty=False)
    log(f"{car['name']}: {cdo.get_editor_property('display_name')} mesh={car['skeletal'].rsplit('/', 1)[-1]} "
        f"anim={mesh_comp.get_editor_property('anim_class').get_name()}")
    return bp


def setup_game_mode(car_bps):
    bp = get_or_create_blueprint("BP_CarDriveGameMode", unreal.CarDriveGameMode)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)

    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("default_pawn_class", car_bps[0].generated_class())
    cdo.set_editor_property("available_cars", [car.generated_class() for car in car_bps])

    asset_lib.save_loaded_asset(bp, only_if_is_dirty=False)
    log(f"BP_CarDriveGameMode: araçlar={[c.get_name() for c in cdo.get_editor_property('available_cars')]}")
    return bp


def spawn_mesh(actors, mesh_path, name, location, scale, rotation=unreal.Rotator(0, 0, 0), material=None):
    actor = actors.spawn_actor_from_object(unreal.load_asset(mesh_path), location, rotation)
    actor.set_actor_label(name)
    actor.set_actor_scale3d(scale)
    if material:
        actor.static_mesh_component.set_material(0, unreal.load_asset(material))
    return actor


def setup_map(game_mode_bp):
    if asset_lib.does_asset_exist(MAP_PATH):
        log(f"{MAP_PATH} mevcut, atlanıyor")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor.new_level(MAP_PATH, False)

    cube = "/Engine/BasicShapes/Cube"
    cylinder = "/Engine/BasicShapes/Cylinder"
    grid = "/Engine/EngineMaterials/WorldGridMaterial"

    # 400 m x 400 m zemin, üst yüzeyi z=0
    spawn_mesh(actors, cube, "Floor", unreal.Vector(0, 0, -50), unreal.Vector(4000, 4000, 1), material=grid)

    # Kenar duvarları
    for label, loc, scale in (
        ("Wall_N", unreal.Vector(200000, 0, 150), unreal.Vector(10, 4000, 4)),
        ("Wall_S", unreal.Vector(-200000, 0, 150), unreal.Vector(10, 4000, 4)),
        ("Wall_E", unreal.Vector(0, 200000, 150), unreal.Vector(4000, 10, 4)),
        ("Wall_W", unreal.Vector(0, -200000, 150), unreal.Vector(4000, 10, 4)),
    ):
        spawn_mesh(actors, cube, label, loc, scale)

    # Rampa ve slalom dubaları
    spawn_mesh(actors, cube, "Ramp", unreal.Vector(6000, 0, 80), unreal.Vector(12, 8, 0.5), unreal.Rotator(0, 12, 0))
    for i in range(8):
        y = 400 if i % 2 == 0 else -400
        spawn_mesh(actors, cylinder, f"Cone_{i}", unreal.Vector(-3000 - i * 1500, y, 50), unreal.Vector(0.6, 0.6, 1.0))

    # Işıklandırma (Lumen, bake gerekmez)
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, -40, -30))
    sun.set_actor_label("Sun")
    sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_comp.set_editor_property("atmosphere_sun_light", True)
    sun_comp.set_intensity(10.0)

    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky.set_actor_label("SkyLight")
    sky_comp = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_comp.set_editor_property("real_time_capture", True)
    actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0)).set_actor_label("HeightFog")
    actors.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0)).set_actor_label("Clouds")

    actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100)).set_actor_label("PlayerStart")

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", game_mode_bp.generated_class())

    level_editor.save_current_level()
    log(f"{MAP_PATH} oluşturuldu")


def create_master_material(weather_mpc):
    """Dünya koordinatlı iki katmanlı gürültüyle renk ve pürüzlülük varyasyonu; UV/tiling gerektirmez.
    Grafik her çalıştırmada sıfırdan kurulur (MI'lar ve referanslar korunur)."""
    path = f"{MAT_DIR}/M_Surface"
    if asset_lib.does_asset_exist(path):
        mat = asset_lib.load_asset(path)
        mat_lib.delete_all_material_expressions(mat)
    else:
        mat = asset_tools.create_asset("M_Surface", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

    def node(cls, x, y, **props):
        expression = mat_lib.create_material_expression(mat, cls, x, y)
        set_props(expression, props)
        return expression

    color = node(unreal.MaterialExpressionVectorParameter, -1000, -300,
                 parameter_name="BaseColor", default_value=unreal.LinearColor(0.03, 0.03, 0.03, 1))
    variation = node(unreal.MaterialExpressionVectorParameter, -1000, -100,
                     parameter_name="VariationColor", default_value=unreal.LinearColor(0.07, 0.07, 0.07, 1))
    rough_min = node(unreal.MaterialExpressionScalarParameter, -1000, 200, parameter_name="RoughnessMin", default_value=0.6)
    rough_max = node(unreal.MaterialExpressionScalarParameter, -1000, 300, parameter_name="RoughnessMax", default_value=0.9)

    # Büyük yamalar (~12 m) + ince agrega (~8 cm)
    large = node(unreal.MaterialExpressionNoise, -1000, 500, scale=0.0008, levels=4, output_min=0.0, output_max=1.0)
    fine = node(unreal.MaterialExpressionNoise, -1000, 700, scale=0.12, levels=2, output_min=0.0, output_max=1.0)

    large_weight = node(unreal.MaterialExpressionMultiply, -700, 500, const_b=0.6)
    fine_weight = node(unreal.MaterialExpressionMultiply, -700, 700, const_b=0.4)
    blend = node(unreal.MaterialExpressionAdd, -500, 600)
    color_lerp = node(unreal.MaterialExpressionLinearInterpolate, -300, -200)
    rough_lerp = node(unreal.MaterialExpressionLinearInterpolate, -300, 250)

    mat_lib.connect_material_expressions(large, "", large_weight, "A")
    mat_lib.connect_material_expressions(fine, "", fine_weight, "A")
    mat_lib.connect_material_expressions(large_weight, "", blend, "A")
    mat_lib.connect_material_expressions(fine_weight, "", blend, "B")
    mat_lib.connect_material_expressions(color, "", color_lerp, "A")
    mat_lib.connect_material_expressions(variation, "", color_lerp, "B")
    mat_lib.connect_material_expressions(blend, "", color_lerp, "Alpha")
    mat_lib.connect_material_expressions(rough_min, "", rough_lerp, "A")
    mat_lib.connect_material_expressions(rough_max, "", rough_lerp, "B")
    mat_lib.connect_material_expressions(fine, "", rough_lerp, "Alpha")

    # --- Hava: MPC_Weather (ACarDriveWeatherController sürer)
    wetness = node(unreal.MaterialExpressionCollectionParameter, -1000, 1000, collection=weather_mpc, parameter_name="Wetness")
    snow = node(unreal.MaterialExpressionCollectionParameter, -1000, 1300, collection=weather_mpc, parameter_name="Snow")

    # Islak yüzey koyulaşır ve pürüzsüzleşir
    darken = node(unreal.MaterialExpressionLinearInterpolate, -100, -300, const_a=1.0, const_b=0.5)
    mat_lib.connect_material_expressions(wetness, "", darken, "Alpha")
    wet_color = node(unreal.MaterialExpressionMultiply, 100, -250)
    mat_lib.connect_material_expressions(color_lerp, "", wet_color, "A")
    mat_lib.connect_material_expressions(darken, "", wet_color, "B")

    wet_rough = node(unreal.MaterialExpressionLinearInterpolate, -100, 250, const_b=0.22)
    mat_lib.connect_material_expressions(rough_lerp, "", wet_rough, "A")
    mat_lib.connect_material_expressions(wetness, "", wet_rough, "Alpha")

    # Su birikintileri (~8 m ölçekli lekeler), ayna gibi; ıslaklık arttıkça büyür
    puddle_noise = node(unreal.MaterialExpressionNoise, -1000, 850, scale=0.0012, levels=3, output_min=0.0, output_max=1.0)
    puddle_shift = node(unreal.MaterialExpressionSubtract, -800, 850, const_b=0.58)
    puddle_sharp = node(unreal.MaterialExpressionMultiply, -650, 850, const_b=7.0)
    puddle_sat = node(unreal.MaterialExpressionSaturate, -500, 850)
    puddle = node(unreal.MaterialExpressionMultiply, -350, 900)
    mat_lib.connect_material_expressions(puddle_noise, "", puddle_shift, "A")
    mat_lib.connect_material_expressions(puddle_shift, "", puddle_sharp, "A")
    mat_lib.connect_material_expressions(puddle_sharp, "", puddle_sat, "")
    mat_lib.connect_material_expressions(puddle_sat, "", puddle, "A")
    mat_lib.connect_material_expressions(wetness, "", puddle, "B")

    puddle_rough = node(unreal.MaterialExpressionLinearInterpolate, 100, 300, const_b=0.03)
    mat_lib.connect_material_expressions(wet_rough, "", puddle_rough, "A")
    mat_lib.connect_material_expressions(puddle, "", puddle_rough, "Alpha")

    # Kar: sadece yukarı bakan yüzeylerde, ince gürültüyle kırılmış kenarlar
    normal = node(unreal.MaterialExpressionVertexNormalWS, -1000, 1450)
    up = node(unreal.MaterialExpressionComponentMask, -800, 1450, r=False, g=False, b=True, a=False)
    mat_lib.connect_material_expressions(normal, "", up, "")
    snow_up = node(unreal.MaterialExpressionMultiply, -600, 1350)
    mat_lib.connect_material_expressions(snow, "", snow_up, "A")
    mat_lib.connect_material_expressions(up, "", snow_up, "B")
    snow_break = node(unreal.MaterialExpressionMultiply, -600, 1500, const_b=0.35)
    mat_lib.connect_material_expressions(fine, "", snow_break, "A")
    snow_shift = node(unreal.MaterialExpressionSubtract, -400, 1400)
    mat_lib.connect_material_expressions(snow_up, "", snow_shift, "A")
    mat_lib.connect_material_expressions(snow_break, "", snow_shift, "B")
    snow_gain = node(unreal.MaterialExpressionMultiply, -250, 1400, const_b=2.0)
    mat_lib.connect_material_expressions(snow_shift, "", snow_gain, "A")
    snow_mask = node(unreal.MaterialExpressionSaturate, -100, 1400)
    mat_lib.connect_material_expressions(snow_gain, "", snow_mask, "")

    snow_color = node(unreal.MaterialExpressionConstant3Vector, 100, -50, constant=unreal.LinearColor(0.82, 0.84, 0.88, 1.0))
    final_color = node(unreal.MaterialExpressionLinearInterpolate, 300, -200)
    mat_lib.connect_material_expressions(wet_color, "", final_color, "A")
    mat_lib.connect_material_expressions(snow_color, "", final_color, "B")
    mat_lib.connect_material_expressions(snow_mask, "", final_color, "Alpha")

    final_rough = node(unreal.MaterialExpressionLinearInterpolate, 300, 300, const_b=0.6)
    mat_lib.connect_material_expressions(puddle_rough, "", final_rough, "A")
    mat_lib.connect_material_expressions(snow_mask, "", final_rough, "Alpha")

    mat_lib.connect_material_property(final_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mat_lib.connect_material_property(final_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mat_lib.recompile_material(mat)
    asset_lib.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"{path} kuruldu")
    return mat


def setup_weather_parameters():
    """MPC_Weather: Wetness, Rain, Snow (0-1). Değerleri oyunda ACarDriveWeatherController yazar."""
    path = f"{MAT_DIR}/MPC_Weather"
    if asset_lib.does_asset_exist(path):
        mpc = asset_lib.load_asset(path)
    else:
        mpc = asset_tools.create_asset("MPC_Weather", MAT_DIR, unreal.MaterialParameterCollection,
                                       unreal.MaterialParameterCollectionFactoryNew())

    params = list(mpc.get_editor_property("scalar_parameters"))
    existing = {str(p.get_editor_property("parameter_name")) for p in params}
    for name in ("Wetness", "Rain", "Snow"):
        if name not in existing:
            param = unreal.CollectionScalarParameter()
            param.set_editor_property("parameter_name", name)
            param.set_editor_property("default_value", 0.0)
            params.append(param)
    mpc.set_editor_property("scalar_parameters", params)
    asset_lib.save_loaded_asset(mpc, only_if_is_dirty=False)
    log(f"{path}: {', '.join(str(p.get_editor_property('parameter_name')) for p in params)}")
    return mpc


def create_precipitation_material(weather_mpc):
    """Kamerayı izleyen silindirlere uygulanan yağmur/kar. Desen dünya koordinatlı: araç ilerledikçe
    yağış yerinde kalır, katmanlar arası paralaks oluşur. Işık alır (bulutlu/gece sahneye uyar)."""
    path = f"{MAT_DIR}/M_Precipitation"
    if asset_lib.does_asset_exist(path):
        mat = asset_lib.load_asset(path)
        mat_lib.delete_all_material_expressions(mat)
    else:
        mat = asset_tools.create_asset("M_Precipitation", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

    # Hacimsel translucency ışığı taneleri koyu gösteriyor; piksel başı yüzey ışığı + yukarı bakan
    # dünya normali ile yağış, gökyüzü ışığını yukarı bakan bir yüzey gibi alır (arka plandan açık görünür).
    set_props(mat, {
        "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT,
        "two_sided": True,
        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
        "tangent_space_normal": False,
    })

    def node(cls, x, y, **props):
        expression = mat_lib.create_material_expression(mat, cls, x, y)
        set_props(expression, props)
        return expression

    world_pos = node(unreal.MaterialExpressionWorldPosition, -1400, 0)
    time = node(unreal.MaterialExpressionTime, -1400, 300)
    rain_amount = node(unreal.MaterialExpressionCollectionParameter, -600, 600, collection=weather_mpc, parameter_name="Rain")
    snow_amount = node(unreal.MaterialExpressionCollectionParameter, -600, 900, collection=weather_mpc, parameter_name="Snow")

    # Desen Custom HLSL ile: Noise düğümü anizotropik ölçekte (ince/uzun çizgi) güvenilir değil ve
    # piksel altı detayı filtreleyip yağmuru noktalara çeviriyor.
    precipitation = node(unreal.MaterialExpressionCustom, -400, 300,
                         code=PRECIPITATION_HLSL, description="Precipitation",
                         output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    inputs = []
    for input_name in ("P", "O", "T", "Nz", "Rain", "Snow"):
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", input_name)
        inputs.append(custom_input)
    precipitation.set_editor_property("inputs", inputs)
    object_pos = node(unreal.MaterialExpressionObjectPositionWS, -1400, 150)
    normal = node(unreal.MaterialExpressionVertexNormalWS, -1400, 450)
    normal_z = node(unreal.MaterialExpressionComponentMask, -1200, 450, r=False, g=False, b=True, a=False)
    mat_lib.connect_material_expressions(normal, "", normal_z, "")
    mat_lib.connect_material_expressions(world_pos, "", precipitation, "P")
    mat_lib.connect_material_expressions(object_pos, "", precipitation, "O")
    mat_lib.connect_material_expressions(time, "", precipitation, "T")
    mat_lib.connect_material_expressions(normal_z, "", precipitation, "Nz")
    mat_lib.connect_material_expressions(rain_amount, "", precipitation, "Rain")
    mat_lib.connect_material_expressions(snow_amount, "", precipitation, "Snow")
    opacity = precipitation

    # Zemine/araca değdiği yerde sert kesik yerine yumuşak geçiş
    fade = node(unreal.MaterialExpressionDepthFade, 400, 300, fade_distance_default=80.0)
    mat_lib.connect_material_expressions(opacity, "", fade, "Opacity")

    color = node(unreal.MaterialExpressionConstant3Vector, 400, 0, constant=unreal.LinearColor(0.8, 0.84, 0.9, 1.0))
    mat_lib.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    up = node(unreal.MaterialExpressionConstant3Vector, 400, 150, constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    mat_lib.connect_material_property(up, "", unreal.MaterialProperty.MP_NORMAL)
    rough = node(unreal.MaterialExpressionConstant, 400, 200, r=0.6)
    mat_lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mat_lib.connect_material_property(fade, "", unreal.MaterialProperty.MP_OPACITY)

    mat_lib.recompile_material(mat)
    asset_lib.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"{path} kuruldu")
    return mat


def setup_materials():
    weather_mpc = setup_weather_parameters()
    create_precipitation_material(weather_mpc)
    master = create_master_material(weather_mpc)
    instances = {}
    for name, (base, variation, rough_min, rough_max) in SURFACES.items():
        path = f"{MAT_DIR}/{name}"
        if asset_lib.does_asset_exist(path):
            mi = asset_lib.load_asset(path)
        else:
            mi = asset_tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant,
                                          unreal.MaterialInstanceConstantFactoryNew())
        mat_lib.set_material_instance_parent(mi, master)
        mat_lib.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(*base, 1.0))
        mat_lib.set_material_instance_vector_parameter_value(mi, "VariationColor", unreal.LinearColor(*variation, 1.0))
        mat_lib.set_material_instance_scalar_parameter_value(mi, "RoughnessMin", rough_min)
        mat_lib.set_material_instance_scalar_parameter_value(mi, "RoughnessMax", rough_max)
        mat_lib.update_material_instance(mi)
        asset_lib.save_loaded_asset(mi, only_if_is_dirty=False)
        instances[name] = mi
    log(f"Malzemeler hazır: {', '.join(instances)}")
    return instances


def set_mesh_material(actor, material):
    comp = actor.get_component_by_class(unreal.StaticMeshComponent)
    if comp:
        comp.set_material(0, material)


def upgrade_map_visuals(materials):
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor.load_level(MAP_PATH)

    by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}

    # Yol çizgileri: ortada kesikli, iki yanda sürekli (300 m)
    if not any(label.startswith("Line_") for label in by_label):
        cube = unreal.load_asset("/Engine/BasicShapes/Cube")
        for i in range(-15, 16):
            line = actors.spawn_actor_from_object(cube, unreal.Vector(i * 1000, 0, 0.5))
            line.set_actor_label(f"Line_Center_{i + 15}")
            line.set_actor_scale3d(unreal.Vector(3.0, 0.15, 0.01))
        for side, y in (("L", -800), ("R", 800)):
            line = actors.spawn_actor_from_object(cube, unreal.Vector(0, y, 0.5))
            line.set_actor_label(f"Line_Edge_{side}")
            line.set_actor_scale3d(unreal.Vector(300.0, 0.2, 0.01))
        by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}

    for label, actor in by_label.items():
        if label == "Floor":
            set_mesh_material(actor, materials["MI_Asphalt"])
        elif label.startswith("Wall_") or label == "Ramp":
            set_mesh_material(actor, materials["MI_Concrete"])
        elif label.startswith("Cone_"):
            set_mesh_material(actor, materials["MI_ConeOrange"])
        elif label.startswith("Line_"):
            set_mesh_material(actor, materials["MI_LineWhite"])
            comp = actor.get_component_by_class(unreal.StaticMeshComponent)
            set_props(comp, {"cast_shadow": False})

    # Alçak, sıcak güneş: uzun gölgeler ve belirgin atmosfer
    sun = by_label.get("Sun")
    if sun:
        sun.set_actor_rotation(unreal.Rotator(0, -22, 35), False)
        # Fiziksel değerler: güneş ~75.000 lux, pozlama aşağıda EV100 13.5-15'e sabitlenir
        set_props(sun.get_component_by_class(unreal.DirectionalLightComponent), {
            "intensity": 75000.0,
            "light_source_angle": 1.0,
            "use_temperature": True,
            "temperature": 6200.0,
            "cast_cloud_shadows": True,
            "enable_light_shaft_bloom": True,
            "bloom_scale": 0.15,
        })

    # Pistin (400 m) ötesinde SkyAtmosphere'in gezegen zemini görünür; varsayılan albedo (0.4) asfalttan
    # çok parlak olduğu için ufukta parlak bir şerit oluşturuyordu.
    atmosphere = by_label.get("SkyAtmosphere")
    if atmosphere:
        set_props(atmosphere.get_component_by_class(unreal.SkyAtmosphereComponent),
                  {"ground_albedo": unreal.Color(r=10, g=10, b=11, a=255)})

    fog = by_label.get("HeightFog")
    if fog:
        set_props(fog.get_component_by_class(unreal.ExponentialHeightFogComponent), {
            "fog_density": 0.02,
            "fog_height_falloff": 0.2,
            "enable_volumetric_fog": True,
            "volumetric_fog_extinction_scale": 0.6,
        })

    ppv = by_label.get("PostProcess")
    if not ppv:
        ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
        ppv.set_actor_label("PostProcess")
    set_props(ppv, {"unbound": True})

    settings = ppv.get_editor_property("settings")
    set_props(settings, {
        "override_auto_exposure_min_brightness": True, "auto_exposure_min_brightness": 13.5,
        "override_auto_exposure_max_brightness": True, "auto_exposure_max_brightness": 15.0,
        "override_bloom_intensity": True, "bloom_intensity": 0.5,
        "override_lens_flare_intensity": True, "lens_flare_intensity": 0.15,
        "override_motion_blur_amount": True, "motion_blur_amount": 0.35,
        "override_motion_blur_max": True, "motion_blur_max": 4.0,
        "override_vignette_intensity": True, "vignette_intensity": 0.3,
        "override_film_grain_intensity": True, "film_grain_intensity": 0.0,
        "override_color_saturation": True, "color_saturation": unreal.Vector4(1.06, 1.06, 1.06, 1.0),
        "override_color_contrast": True, "color_contrast": unreal.Vector4(1.04, 1.04, 1.04, 1.0),
        "override_local_exposure_highlight_contrast_scale": True, "local_exposure_highlight_contrast_scale": 0.8,
        "override_local_exposure_shadow_contrast_scale": True, "local_exposure_shadow_contrast_scale": 0.8,
        "override_lumen_scene_lighting_quality": True, "lumen_scene_lighting_quality": 2.0,
        "override_lumen_scene_detail": True, "lumen_scene_detail": 2.0,
        "override_lumen_final_gather_quality": True, "lumen_final_gather_quality": 2.0,
        "override_lumen_reflection_quality": True, "lumen_reflection_quality": 2.0,
    })
    ppv.set_editor_property("settings", settings)

    level_editor.save_current_level()
    log("Harita görselleri güncellendi")


def main():
    try:
        car_bps = [setup_car(car) for car in CARS]
        game_mode_bp = setup_game_mode(car_bps)
        materials = setup_materials()
        setup_map(game_mode_bp)
        upgrade_map_visuals(materials)
        log("TAMAM")
    except Exception as e:
        unreal.log_error(f"[CarDriveSetup] HATA: {e}")
        raise
    finally:
        unreal.SystemLibrary.quit_editor()


main()
