# L_TestTrack'te araç + 2 kamera yerleştirip Saved/Screenshots/Preview/shot_*.png alır (görsel kontrol).
# Çalıştırma: Scripts/CapturePreview.ps1 — script editörü kendisi kapatır.
import unreal

OUT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()) + "Screenshots/Preview"

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les.load_level("/Game/CarDrive/Maps/L_TestTrack")

car_cls = unreal.EditorAssetLibrary.load_blueprint_class("/Game/CarDrive/Blueprints/BP_Car")
car_loc = unreal.Vector(-1200, 250, 14)  # tekerlek altları zemine değsin (r=39, kemik z=25)
car = eas.spawn_actor_from_class(car_cls, car_loc, unreal.Rotator(0, 0, 25))
car_mesh = car.get_component_by_class(unreal.SkeletalMeshComponent)
car_mesh.set_simulate_physics(False)


def car_info(tag):
    origin, extent = car.get_actor_bounds(False)
    sk = car_mesh.get_editor_property("skeletal_mesh_asset")
    unreal.log(f"[Capture] {tag}: loc={car.get_actor_location()} mesh={sk.get_name() if sk else None} "
               f"visible={car_mesh.is_visible()} hidden_game={car.is_hidden_ed()} bounds_origin={origin} extent={extent} "
               f"comp_loc={car_mesh.get_world_location()}")


car_info("spawn")


def make_camera(loc, target):
    cam = eas.spawn_actor_from_class(unreal.CineCameraActor, loc)
    cam.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(loc, target), False)
    comp = cam.get_cine_camera_component()
    comp.set_editor_property("current_focal_length", 35.0)
    fs = comp.get_editor_property("focus_settings")
    fs.set_editor_property("focus_method", unreal.CameraFocusMethod.DISABLE)
    comp.set_editor_property("focus_settings", fs)
    return cam


target = car_loc + unreal.Vector(0, 0, 60)
cams = [
    make_camera(unreal.Vector(-1050, -500, 110), target),
    make_camera(unreal.Vector(-3600, 1400, 380), unreal.Vector(4000, -200, 0)),
]

state = {"frame": 0}
SHOTS = {1500: 0, 1800: 1}


def tick(dt):
    state["frame"] += 1
    f = state["frame"]
    if f in SHOTS:
        i = SHOTS[f]
        car_info(f"frame {f}")
        unreal.AutomationLibrary.take_high_res_screenshot(1920, 1080, f"{OUT}/shot_{i}.png", camera=cams[i])
        unreal.log(f"[Capture] shot_{i} istendi (frame {f})")
    if f == 2100:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()


handle = unreal.register_slate_post_tick_callback(tick)
