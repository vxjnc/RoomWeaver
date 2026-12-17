@tool
extends VBoxContainer

const FlowModel := preload("flow_model.gd")

## Keys are RWFlowNode.RoomRole values.
const ROLE_COLORS: Dictionary[int, Color] = {
    RWFlowNode.START: Color(0.35, 0.8, 0.45),
    RWFlowNode.NORMAL: Color(0.7, 0.7, 0.7),
    RWFlowNode.REWARD: Color(0.95, 0.8, 0.3),
    RWFlowNode.SHOP: Color(0.4, 0.65, 0.95),
    RWFlowNode.FINALE: Color(0.9, 0.4, 0.4),
}

const NODE_NAME_PREFIX := "node_"
const BAD_NODE_TINT := Color(1.0, 0.55, 0.55)
const VALID_COLOR := Color(0.45, 0.85, 0.5)
const INVALID_COLOR := Color(0.95, 0.5, 0.45)
const NOTE_COLOR := Color(0.95, 0.8, 0.4)

## Set by the plugin.
var undo_redo: EditorUndoRedoManager

var _flow: RWFlow
var _model := FlowModel.new()
## True while we write the model into the RWFlow, so its "changed" signal does not reload the model.
var _saving := false

var _add_button: Button
var _status: Label
var _validation: Label
var _notes: Label
var _graph: GraphEdit


func _init() -> void:
    custom_minimum_size.y = 300

    var toolbar := HBoxContainer.new()
    add_child(toolbar)

    _add_button = Button.new()
    _add_button.text = "Add node"
    _add_button.pressed.connect(_on_add_node_pressed)
    toolbar.add_child(_add_button)

    _status = Label.new()
    toolbar.add_child(_status)

    _validation = Label.new()
    add_child(_validation)

    _notes = Label.new()
    _notes.add_theme_color_override("font_color", NOTE_COLOR)
    add_child(_notes)

    _graph = GraphEdit.new()
    _graph.size_flags_vertical = Control.SIZE_EXPAND_FILL
    _graph.right_disconnects = true
    _graph.connection_request.connect(_on_connection_request)
    _graph.disconnection_request.connect(_on_disconnection_request)
    _graph.delete_nodes_request.connect(_on_delete_nodes_request)
    _graph.end_node_move.connect(_on_end_node_move)
    add_child(_graph)

    _refresh()


func edit(flow: RWFlow) -> void:
    if _flow and _flow.changed.is_connected(_on_flow_changed):
        _flow.changed.disconnect(_on_flow_changed)

    _flow = flow
    if _flow:
        _model.load_from(_flow)
        _flow.changed.connect(_on_flow_changed)
    _refresh()


## Runs `change` (which edits the model and returns whether anything changed) as one undoable action.
func _commit(action_name: String, change: Callable) -> void:
    if not _flow:
        return

    var before := _model.snapshot()
    var changed: bool = change.call()
    var after := _model.snapshot()
    _model.restore(before)
    if not changed:
        return

    undo_redo.create_action(action_name, UndoRedo.MERGE_DISABLE, _flow)
    undo_redo.add_do_method(self, &"_apply", after)
    undo_redo.add_undo_method(self, &"_apply", before)
    undo_redo.commit_action()


## The do/undo step: makes the snapshot current, writes it to the RWFlow and redraws.
func _apply(snapshot: FlowModel.Snapshot) -> void:
    if not _flow:
        return

    _model.restore(snapshot)

    _saving = true
    _model.save_to(_flow)
    _saving = false

    _refresh()


func _on_flow_changed() -> void:
    if _saving:
        return
    # Changed from outside (for example in the inspector).
    _model.load_from(_flow)
    _refresh()


func _on_add_node_pressed() -> void:
    var center := (_graph.scroll_offset + _graph.size / 2.0) / _graph.zoom
    _commit("Add flow node", _add_node_at.bind(center))


func _add_node_at(position: Vector2) -> bool:
    _model.add_node(RWFlowNode.NORMAL, position)
    return true


func _on_connection_request(
    from_node: StringName,
    _from_port: int,
    to_node: StringName,
    _to_port: int,
) -> void:
    var a := _id_of(from_node)
    var b := _id_of(to_node)
    _commit(
        "Connect flow nodes",
        func() -> bool:
            return _model.add_edge(a, b),
    )


func _on_disconnection_request(
    from_node: StringName,
    _from_port: int,
    to_node: StringName,
    _to_port: int,
) -> void:
    var a := _id_of(from_node)
    var b := _id_of(to_node)
    _commit(
        "Disconnect flow nodes",
        func() -> bool:
            return _model.remove_edge(a, b),
    )


func _on_delete_nodes_request(node_names: Array[StringName]) -> void:
    var ids: Array[int] = []
    for node_name in node_names:
        ids.append(_id_of(node_name))
    _commit(
        "Delete flow nodes",
        func() -> bool:
            return _model.remove_nodes(ids),
    )


func _on_end_node_move() -> void:
    var positions: Dictionary[int, Vector2] = { }
    for child in _graph.get_children():
        var graph_node := child as GraphNode
        if graph_node:
            positions[_id_of(graph_node.name)] = graph_node.position_offset
    _commit(
        "Move flow nodes",
        func() -> bool:
            return _model.set_positions(positions),
    )


func _refresh() -> void:
    _clear_graph()

    _add_button.disabled = _flow == null
    if not _flow:
        _status.text = "No flow selected."
        _validation.text = ""
        _notes.text = ""
        return

    _status.text = "Editing: " + (
        _flow.resource_path if not _flow.resource_path.is_empty() else "(unsaved flow)"
    )

    var validation := _model.validate()
    for data in _model.nodes:
        _graph.add_child(_make_graph_node(data, validation.bad_nodes.has(data.node.id)))
    for edge in _model.edges:
        _graph.connect_node(_node_name(edge.x), 0, _node_name(edge.y), 0)

    if validation.is_valid():
        _validation.text = "Flow is valid."
        _validation.add_theme_color_override("font_color", VALID_COLOR)
    else:
        _validation.text = "\n".join(PackedStringArray(validation.messages))
        _validation.add_theme_color_override("font_color", INVALID_COLOR)

    _notes.text = "\n".join(PackedStringArray(_model.load_notes))


func _clear_graph() -> void:
    _graph.clear_connections()
    for child in _graph.get_children():
        if child is GraphNode:
            _graph.remove_child(child)
            child.queue_free()


func _make_graph_node(data: FlowModel.NodeData, is_bad: bool) -> GraphNode:
    var node := GraphNode.new()
    node.name = _node_name(data.node.id)
    node.title = "Room %d" % data.node.id
    node.position_offset = data.position

    var label := Label.new()
    label.text = FlowModel.role_name(data.node.role)
    node.add_child(label)

    # One slot with a port on each side; any number of connections can attach to a port.
    var color: Color = ROLE_COLORS.get(data.node.role, Color.GRAY)
    node.set_slot(0, true, 0, color, true, 0, color)

    if is_bad:
        node.modulate = BAD_NODE_TINT
    return node


func _node_name(id: int) -> StringName:
    return StringName(NODE_NAME_PREFIX + str(id))


func _id_of(node_name: StringName) -> int:
    return String(node_name).trim_prefix(NODE_NAME_PREFIX).to_int()
