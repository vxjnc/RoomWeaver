@tool
extends GraphEdit
## Draws the flow graph and turns user input into signals.
## It makes no decisions and never touches the model.

signal add_node_requested(role: int, position: Vector2)
signal connect_requested(a: int, b: int)
signal disconnect_requested(a: int, b: int)
signal delete_requested(ids: Array[int])
signal move_finished(positions: Dictionary[int, Vector2])
signal role_change_requested(node_id: int, role: int)

const FlowRoles := preload("flow_roles.gd")
const NodeData := preload("node_data.gd")
const NodeView := preload("flow_node_view.gd")
const Style := preload("flow_editor_style.gd")

var _menu := PopupMenu.new()
## Where the context menu was opened, in graph coordinates.
var _menu_graph_position := Vector2.ZERO


func _init() -> void:
    size_flags_vertical = Control.SIZE_EXPAND_FILL
    right_disconnects = true
    connection_request.connect(_on_connection_request)
    disconnection_request.connect(_on_disconnection_request)
    delete_nodes_request.connect(_on_delete_nodes_request)
    end_node_move.connect(_on_end_node_move)
    popup_request.connect(_on_popup_request)

    var roles: Dictionary[int, String] = FlowRoles.roles()
    for role in roles:
        _menu.add_item("Add %s node" % roles[role], role)
    _menu.id_pressed.connect(_on_menu_id_pressed)
    add_child(_menu)


## The middle of the visible area, in graph coordinates.
func center_position() -> Vector2:
    return (scroll_offset + size / 2.0) / zoom


## Replaces everything that is drawn.
func show_flow(
    nodes: Array[NodeData],
    edges: Array[Vector2i],
    bad_nodes: Dictionary[int, bool],
) -> void:
    clear_flow()

    for data in nodes:
        var view := NodeView.new()
        view.setup(data, bad_nodes.has(data.node.id))
        view.role_selected.connect(_on_role_selected)
        add_child(view)
    for edge in edges:
        connect_node(Style.node_name(edge.x), 0, Style.node_name(edge.y), 0)


func clear_flow() -> void:
    clear_connections()
    for child in get_children():
        if child is NodeView:
            remove_child(child)
            child.queue_free()


func _on_role_selected(node_id: int, role: int) -> void:
    role_change_requested.emit(node_id, role)


func _on_connection_request(
    from_node: StringName,
    _from_port: int,
    to_node: StringName,
    _to_port: int,
) -> void:
    connect_requested.emit(Style.id_of(from_node), Style.id_of(to_node))


func _on_disconnection_request(
    from_node: StringName,
    _from_port: int,
    to_node: StringName,
    _to_port: int,
) -> void:
    disconnect_requested.emit(Style.id_of(from_node), Style.id_of(to_node))


func _on_delete_nodes_request(node_names: Array[StringName]) -> void:
    var ids: Array[int] = []
    for node_name in node_names:
        ids.append(Style.id_of(node_name))
    delete_requested.emit(ids)


func _on_end_node_move() -> void:
    var positions: Dictionary[int, Vector2] = { }
    for child in get_children():
        var view := child as NodeView
        if view:
            positions[Style.id_of(view.name)] = view.position_offset
    move_finished.emit(positions)


func _on_popup_request(at_position: Vector2) -> void:
    _menu_graph_position = (scroll_offset + at_position) / zoom
    _menu.popup(Rect2i(Vector2i(get_screen_position() + at_position), Vector2i.ZERO))


func _on_menu_id_pressed(role: int) -> void:
    add_node_requested.emit(role, _menu_graph_position)
