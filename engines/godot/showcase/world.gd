## The 3D scene of the example. It has nothing of AppDimens in it: upscaling is a setting of the Viewport.
extends Node3D

var _towers: Array[MeshInstance3D] = []
var _time := 0.0
@onready var _camera := Camera3D.new()

func _ready() -> void:
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color(0.42, 0.62, 0.82)
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color.WHITE
	environment.ambient_light_energy = 0.4
	var world := WorldEnvironment.new()
	world.environment = environment
	add_child(world)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-50, 30, 0)
	add_child(sun)
	# Thin lines show what an upscaler does.
	for i in range(-15, 16):
		_box(Vector3(i, 0, 0), Vector3(0.03, 0.02, 30), Color(0.75, 0.8, 0.75))
		_box(Vector3(0, 0, i), Vector3(30, 0.02, 0.03), Color(0.75, 0.8, 0.75))
	_box(Vector3(0, -0.05, 0), Vector3(60, 0.1, 60), Color(0.27, 0.36, 0.29))
	for i in 49:
		_towers.append(_box(Vector3((i % 7 - 3) * 1.7, 0, (floori(i / 7.0) - 3) * 1.7), Vector3(0.9, 1, 0.9), Color.from_hsv(i / 49.0, 0.65, 0.9)))
	add_child(_camera)

func _box(at: Vector3, size: Vector3, color: Color) -> MeshInstance3D:
	var mesh := BoxMesh.new()
	mesh.size = size
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	mesh.material = material
	var node := MeshInstance3D.new()
	node.mesh = mesh
	node.position = at
	add_child(node)
	return node

func _process(delta: float) -> void:
	_time += delta
	for i in _towers.size():
		var h := 2.0 + 1.2 * sin(_time * 1.5 + i)
		_towers[i].scale.y = h
		_towers[i].position.y = h * 0.5
	_camera.look_at_from_position(Vector3(13 * cos(_time * 0.2), 6, 13 * sin(_time * 0.2)), Vector3(0, 1.2, 0))
	# 50 degrees of vertical field of view at 16:9; a tall window keeps the width instead, up to 100 degrees.
	AppDimensGames.apply_camera_fov(_camera, AppDimensGames.FovPolicy.HYBRID, 50.0, 16.0 / 9.0)
