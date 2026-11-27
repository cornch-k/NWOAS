extends Node3D
# NWOAS Godot bench: 400 lit, shadowed, animated meshes; prints the renderer, average fps over 12 s, saves a frame, quits.
var t := 0.0
var frames := 0
var boxes: Array = []
var saved := false
func _ready() -> void:
    print("NWGD driver=", RenderingServer.get_current_rendering_driver_name(), " method=", RenderingServer.get_current_rendering_method(),
        " adapter=", RenderingServer.get_video_adapter_name(), " vendor=", RenderingServer.get_video_adapter_vendor(), " api=", RenderingServer.get_video_adapter_api_version())
    var lvl := int(OS.get_environment("NWGD_SCENE")) if OS.get_environment("NWGD_SCENE") != "" else 9
    print("NWGD scene=", lvl)
    var cam := Camera3D.new(); cam.position = Vector3(0, 14, 26); add_child(cam); cam.look_at(Vector3.ZERO)
    var env := WorldEnvironment.new(); var e := Environment.new(); e.background_mode = Environment.BG_COLOR; e.background_color = Color(0.2, 0.3, 0.45)
    e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR; e.ambient_light_color = Color(0.4, 0.4, 0.45); env.environment = e; add_child(env)
    if lvl == 0 or lvl == 1:
        var cl := CanvasLayer.new(); add_child(cl)
        var r := ColorRect.new(); r.color = Color(1, 0, 0); r.position = Vector2(100, 100); r.size = Vector2(400, 300); cl.add_child(r)
        var lb := Label.new(); lb.text = "NWOAS 2D"; lb.position = Vector2(600, 200); cl.add_child(lb)
    if lvl == 0:
        return
    if lvl >= 20 and lvl <= 29:
        var g2 := MeshInstance3D.new(); var p2 := PlaneMesh.new(); p2.size = Vector2(60, 60); g2.mesh = p2
        var gm2 := StandardMaterial3D.new(); gm2.albedo_color = Color(0.5, 0.5, 0.52); g2.material_override = gm2; add_child(g2)
        var b2 := MeshInstance3D.new(); var bb := BoxMesh.new(); bb.size = Vector3(4, 4, 4); b2.mesh = bb; b2.position = Vector3(0, 2, 0); add_child(b2)
        if lvl == 20 or lvl == 21:
            var o := OmniLight3D.new(); o.position = Vector3(6, 5, 4); o.light_color = Color(1, 0.2, 0.2); o.omni_range = 20.0; o.light_energy = 4.0; o.shadow_enabled = lvl == 21; add_child(o)
        if lvl == 22 or lvl == 23:
            var sp2 := SpotLight3D.new(); sp2.position = Vector3(6, 8, 6); sp2.light_color = Color(0.2, 1, 0.2); sp2.spot_range = 30.0; sp2.light_energy = 6.0; sp2.shadow_enabled = lvl == 23; add_child(sp2); sp2.look_at(Vector3(0, 0, 0))
        if lvl == 24:
            var d2 := DirectionalLight3D.new(); d2.rotation_degrees = Vector3(-50, 30, 0); d2.shadow_enabled = true; add_child(d2)
            var o2 := OmniLight3D.new(); o2.position = Vector3(6, 5, 4); o2.light_color = Color(1, 0.2, 0.2); o2.omni_range = 20.0; o2.light_energy = 4.0; add_child(o2)
        return
    if lvl == 17 or lvl == 18:
        var am := ArrayMesh.new(); var arr := []; arr.resize(Mesh.ARRAY_MAX)
        arr[Mesh.ARRAY_VERTEX] = PackedVector3Array([Vector3(-8, 0, 0), Vector3(8, 0, 0), Vector3(0, 10, 0), Vector3(-8, 0, 0), Vector3(0, 10, 0), Vector3(8, 0, 0)])
        if lvl == 18: arr[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 1, 2, 3, 4, 5])
        am.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
        var mi := MeshInstance3D.new(); mi.mesh = am
        var m7 := StandardMaterial3D.new(); m7.albedo_color = Color(1, 1, 0); m7.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m7.cull_mode = BaseMaterial3D.CULL_DISABLED
        mi.material_override = m7; add_child(mi)
        return
    if lvl >= 10 and lvl <= 19:
        var mx := MeshInstance3D.new(); var bx := BoxMesh.new(); bx.size = Vector3(8, 8, 8); mx.mesh = bx
        var mm := StandardMaterial3D.new(); mm.albedo_color = Color(0, 1, 0, 0.9); mm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
        if lvl == 10: mm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
        if lvl == 11: mm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; mm.no_depth_test = true
        if lvl == 12: mm.cull_mode = BaseMaterial3D.CULL_DISABLED; mm.no_depth_test = true
        if lvl == 13: mm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; mm.no_depth_test = true; mm.cull_mode = BaseMaterial3D.CULL_DISABLED; mm.depth_draw_mode = BaseMaterial3D.DEPTH_DRAW_DISABLED
        mx.material_override = mm; mx.position = Vector3(0, 4, 0)
        if lvl == 14:
            var q := QuadMesh.new(); q.size = Vector2(10, 10); mx.mesh = q; mx.look_at_from_position(Vector3(0, 4, 0), Vector3(0, 14, 26))
        if lvl == 15:
            cam.projection = Camera3D.PROJECTION_ORTHOGONAL; cam.size = 30.0
        add_child(mx)
        if lvl == 16:
            var sp := Sprite3D.new(); var im := Image.create(64, 64, false, Image.FORMAT_RGBA8); im.fill(Color(1, 0, 1)); sp.texture = ImageTexture.create_from_image(im); sp.pixel_size = 0.2; sp.position = Vector3(8, 6, 0); sp.billboard = BaseMaterial3D.BILLBOARD_ENABLED; add_child(sp)
        return
    if lvl <= 3:
        var m1 := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = Vector3(8, 8, 8); m1.mesh = bm
        var mt := StandardMaterial3D.new(); mt.albedo_color = Color(0, 1, 0)
        if lvl <= 2: mt.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
        m1.material_override = mt; m1.position = Vector3(0, 4, 0); add_child(m1)
        if lvl == 3:
            var s3 := DirectionalLight3D.new(); s3.rotation_degrees = Vector3(-50, 30, 0); add_child(s3)
        return
    var sun := DirectionalLight3D.new(); sun.rotation_degrees = Vector3(-50, 30, 0); sun.shadow_enabled = lvl >= 6; add_child(sun)
    var ground := MeshInstance3D.new(); var pm := PlaneMesh.new(); pm.size = Vector2(60, 60); ground.mesh = pm
    var gm := StandardMaterial3D.new(); gm.albedo_color = Color(0.5, 0.5, 0.52); ground.material_override = gm; add_child(ground)
    var meshes := [SphereMesh.new(), BoxMesh.new(), TorusMesh.new(), CapsuleMesh.new()]
    var count := 400 if lvl >= 5 else 8
    for i in count:
        var m := MeshInstance3D.new(); m.mesh = meshes[i % 4]
        var mat := StandardMaterial3D.new(); mat.albedo_color = Color.from_hsv(float(i % 20) / 20.0, 0.7, 0.9); mat.metallic = 0.6 if i % 3 == 0 else 0.0; mat.roughness = 0.3
        m.material_override = mat; m.position = Vector3((i % 20 - 9.5) * 2.4, 1.0, (i / 20 - 9.5) * 2.4); add_child(m); boxes.append(m)
    if lvl >= 7:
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
    if t > 8.0:
        print("NWGD frames=", frames, " seconds=", snapped(t, 0.01), " fps=", snapped(frames / t, 0.1))
        get_tree().quit()
