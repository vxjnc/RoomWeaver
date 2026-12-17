class_name LayoutRenderer
extends Node2D

@export var camera_path: NodePath = NodePath("../Camera2D")
@export var draw_debug_geometry: bool = true

var _camera: Camera2D
var _current_layout: Node2D


func _ready() -> void:
    _camera = get_node_or_null(camera_path) as Camera2D


func display_layout(layout: RWLayout, prefabs_by_id: Dictionary[int, RWRoomPrefab]) -> bool:
    if layout == null:
        push_error("LayoutRenderer: Layout is null.")
        return false

    var staging := Node2D.new()
    staging.name = "CurrentLayout"

    if draw_debug_geometry:
        _draw_corridors(layout, staging)

    if not _instantiate_rooms(layout, prefabs_by_id, staging):
        staging.free()
        return false

    if draw_debug_geometry:
        _draw_room_outlines(layout, staging)

    if is_instance_valid(_current_layout):
        remove_child(_current_layout)
        _current_layout.free()

    _current_layout = staging
    add_child(_current_layout)

    _center_camera(layout)

    return true


func _instantiate_rooms(
    layout: RWLayout,
    prefabs_by_id: Dictionary[int, RWRoomPrefab],
    parent: Node2D,
) -> bool:
    for placed_room in layout.rooms:
        var prefab: RWRoomPrefab = prefabs_by_id.get(placed_room.prefab_id)

        if prefab == null:
            push_error("LayoutRenderer: Unknown prefab ID: %d" % placed_room.prefab_id)
            return false

        if prefab.scene == null:
            push_error("LayoutRenderer: Prefab %d has no scene." % prefab.id)
            return false

        var instance: Node = prefab.scene.instantiate()

        if instance == null:
            push_error("LayoutRenderer: Failed to instantiate prefab %d." % prefab.id)
            return false

        var transform := placed_room.get_node_transform()

        if instance is Node2D:
            var room_node := instance as Node2D
            room_node.transform = transform
            parent.add_child(room_node)
        else:
            var wrapper := Node2D.new()
            wrapper.transform = transform
            parent.add_child(wrapper)
            wrapper.add_child(instance)

    return true


func _draw_corridors(layout: RWLayout, parent: Node2D) -> void:
    for connection in layout.connections:
        var points := _scaled_points(connection.outline, layout.cell_size)

        if points.size() < 3:
            continue

        var polygon := Polygon2D.new()
        polygon.polygon = points
        polygon.color = Color(0.25, 0.25, 0.25, 1.0)
        polygon.z_index = -10

        parent.add_child(polygon)


func _draw_room_outlines(layout: RWLayout, parent: Node2D) -> void:
    for room in layout.rooms:
        var points := _scaled_points(room.world_outline, layout.cell_size)

        if points.size() < 3:
            continue

        points.append(points[0])

        var line := Line2D.new()
        line.points = points
        line.width = 2.0
        line.default_color = Color(0.1, 0.9, 0.3, 1.0)
        line.z_index = 100

        parent.add_child(line)


func _scaled_points(points: PackedVector2Array, cell_size: float) -> PackedVector2Array:
    var result := PackedVector2Array()
    for point in points:
        result.append(point * cell_size)
    return result


func _center_camera(layout: RWLayout) -> void:
    if _camera == null:
        return

    var bounds: Rect2i = layout.bounds
    var center := (Vector2(bounds.position) + Vector2(bounds.size) * 0.5) * layout.cell_size

    _camera.global_position = to_global(center)
