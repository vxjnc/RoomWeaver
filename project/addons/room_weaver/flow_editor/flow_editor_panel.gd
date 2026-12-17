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

const BAD_NODE_TINT := Color(1.0, 0.55, 0.55)
const VALID_COLOR := Color(0.45, 0.85, 0.5)
const INVALID_COLOR := Color(0.95, 0.5, 0.45)
const NOTE_COLOR := Color(0.95, 0.8, 0.4)

var _flow: RWFlow
var _model := FlowModel.new()

var _status: Label
var _validation: Label
var _notes: Label
var _graph: GraphEdit


func _init() -> void:
    custom_minimum_size.y = 300

    _status = Label.new()
    add_child(_status)

    _validation = Label.new()
    add_child(_validation)

    _notes = Label.new()
    _notes.add_theme_color_override("font_color", NOTE_COLOR)
    add_child(_notes)

    _graph = GraphEdit.new()
    _graph.size_flags_vertical = Control.SIZE_EXPAND_FILL
    add_child(_graph)

    _refresh()


func edit(flow: RWFlow) -> void:
    _flow = flow
    if _flow:
        _model.load_from(_flow)
    _refresh()


func _refresh() -> void:
    _clear_graph()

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
    return StringName("node_%d" % id)
