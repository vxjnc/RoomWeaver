@tool
extends VBoxContainer
## Bottom panel of the Flow editor. Wires the graph view, the model and undo/redo together;
## every change is written to the RWFlow right away.

const FlowHistory := preload("flow_history.gd")
const FlowModel := preload("flow_model.gd")
const FlowSnapshot := preload("flow_snapshot.gd")
const GraphView := preload("flow_graph_view.gd")
const Style := preload("flow_editor_style.gd")

## Set by the plugin.
var undo_redo: EditorUndoRedoManager:
    set(value):
        _history.undo_redo = value

var _flow: RWFlow
var _model := FlowModel.new()
var _history := FlowHistory.new()
## True while we write the model into the RWFlow, so its "changed" signal does not reload the model.
var _saving := false

var _add_button: Button
var _status: Label
var _validation: Label
var _notes: Label
var _graph: GraphView


func _init() -> void:
    custom_minimum_size.y = 300
    _history.model = _model
    _history.apply = _apply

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
    _notes.add_theme_color_override("font_color", Style.NOTE_COLOR)
    add_child(_notes)

    _graph = GraphView.new()
    _graph.add_node_requested.connect(_on_add_node_requested)
    _graph.connect_requested.connect(_on_connect_requested)
    _graph.disconnect_requested.connect(_on_disconnect_requested)
    _graph.delete_requested.connect(_on_delete_requested)
    _graph.move_finished.connect(_on_move_finished)
    _graph.role_change_requested.connect(_on_role_change_requested)
    add_child(_graph)

    _refresh()


func edit(flow: RWFlow) -> void:
    if _flow and _flow.changed.is_connected(_on_flow_changed):
        _flow.changed.disconnect(_on_flow_changed)

    _flow = flow
    _history.context = flow
    if _flow:
        _model.load_from(_flow)
        _flow.changed.connect(_on_flow_changed)
    _refresh()


## The do/undo step: makes the snapshot current, writes it to the RWFlow and redraws.
func _apply(snapshot: FlowSnapshot) -> void:
    if not _flow:
        return

    _model.restore(snapshot)

    _saving = true
    _model.save_to(_flow)
    _saving = false

    _refresh()


func _commit(action_name: String, change: Callable) -> void:
    if _flow:
        _history.commit(action_name, change)


func _on_flow_changed() -> void:
    if _saving:
        return
    # Changed from outside (for example in the inspector).
    _model.load_from(_flow)
    _refresh()


func _on_add_node_pressed() -> void:
    _on_add_node_requested(RWFlowNode.NORMAL, _graph.center_position())


func _on_add_node_requested(role: int, position: Vector2) -> void:
    _commit("Add flow node", _add_node.bind(role, position))


func _add_node(role: int, position: Vector2) -> bool:
    _model.add_node(role, position)
    return true


func _on_connect_requested(a: int, b: int) -> void:
    _commit(
        "Connect flow nodes",
        func() -> bool:
            return _model.add_edge(a, b),
    )


func _on_disconnect_requested(a: int, b: int) -> void:
    _commit(
        "Disconnect flow nodes",
        func() -> bool:
            return _model.remove_edge(a, b),
    )


func _on_delete_requested(ids: Array[int]) -> void:
    _commit(
        "Delete flow nodes",
        func() -> bool:
            return _model.remove_nodes(ids),
    )


func _on_move_finished(positions: Dictionary[int, Vector2]) -> void:
    _commit(
        "Move flow nodes",
        func() -> bool:
            return _model.set_positions(positions),
    )


func _on_role_change_requested(node_id: int, role: int) -> void:
    _commit(
        "Change flow node role",
        func() -> bool:
            return _model.set_role(node_id, role),
    )


func _refresh() -> void:
    _add_button.disabled = _flow == null
    if not _flow:
        _graph.clear_flow()
        _status.text = "No flow selected."
        _validation.text = ""
        _notes.text = ""
        return

    var path := _flow.resource_path if not _flow.resource_path.is_empty() else "(unsaved flow)"
    _status.text = "Editing: " + path

    var validation := _model.validate()
    _graph.show_flow(_model.nodes, _model.edges, validation.bad_nodes)

    if validation.is_valid():
        _validation.text = "Flow is valid."
        _validation.add_theme_color_override("font_color", Style.VALID_COLOR)
    else:
        _validation.text = "\n".join(PackedStringArray(validation.messages))
        _validation.add_theme_color_override("font_color", Style.INVALID_COLOR)

    _notes.text = "\n".join(PackedStringArray(_model.load_notes))
