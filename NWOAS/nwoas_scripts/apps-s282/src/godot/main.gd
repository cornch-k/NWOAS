extends Node3D
# NWOAS Godot bench: 400 lit, shadowed, animated meshes; prints the renderer, average fps over 12 s, saves a frame, quits.
var t := 0.0
var frames := 0
var boxes: Array = []
var saved := false
func _ready() -> void:
    print("NWGD driver=", RenderingServer.get_current_rendering_driver_name(), " method=", RenderingServer.get_current_rendering_method(),
        " adapter=", RenderingServer.get_video_adapter_name(), " vendor=", RenderingServer.get_video_adapter_vendor(), " api=", RenderingServer.get_video_adapter_api_version())
    var cam := Camera3D.new(); cam.position = Vector3(0, 14, 26); add_child(cam); cam.look_at(Vector3.ZERO)
    var sun := DirectionalLight3D.new(); sun.rotation_degrees = Vector3(-50, 30, 0); sun.shadow_enabled = true; add_child(sun)
    var env := WorldEnvironment.new(); var e := Environment.new(); e.background_mode = Environment.BG_COLOR; e.background_color = Color(0.2, 0.3, 0.45)
    e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR; e.ambient_light_color = Color(0.4, 0.4, 0.45); env.environment = e; add_child(env)
    var ground := MeshInstance3D.new(); var pm := PlaneMesh.new(); pm.size = Vector2(60, 60); ground.mesh = pm
    var gm := StandardMaterial3D.new(); gm.albedo_color = Color(0.5, 0.5, 0.52); ground.material_override = gm; add_child(ground)
    var meshes := [SphereMesh.new(), BoxMesh.new(), TorusMesh.new(), CapsuleMesh.new()]
    for i in 400:
        var m := MeshInstance3D.new(); m.mesh = meshes[i % 4]
        var mat := StandardMaterial3D.new(); mat.albedo_color = Color.from_hsv(float(i % 20) / 20.0, 0.7, 0.9); mat.metallic = 0.6 if i % 3 == 0 else 0.0; mat.roughness = 0.3
        m.material_override = mat; m.position = Vector3((i % 20 - 9.5) * 2.4, 1.0, (i / 20 - 9.5) * 2.4); add_child(m); boxes.append(m)
    for i in 6:
        var l := OmniLight3D.new(); l.position = Vector3(cos(i) * 12.0, 4.0, sin(i) * 12.0); l.light_color = Color.from_hsv(i / 6.0, 0.8, 1.0); l.omni_range = 14.0; l.shadow_enabled = true; add_child(l)
func _process(delta: float) -> void:
    t += delta; frames += 1
    for i in boxes.size():
        boxes[i].rotation.y = t + i * 0.1; boxes[i].position.y = 1.0 + 0.5 * sin(t * 2.0 + i)
    if t > 6.0 and not saved:
        saved = true
        var img := get_viewport().get_texture().get_image()
        var p := OS.get_environment("NWGD_SHOT")
        if p != "": print("NWGD shot ", p, " err=", img.save_png(p), " size=", img.get_size())
    if t > 12.0:
        print("NWGD frames=", frames, " seconds=", snapped(t, 0.01), " fps=", snapped(frames / t, 0.1))
        get_tree().quit()
