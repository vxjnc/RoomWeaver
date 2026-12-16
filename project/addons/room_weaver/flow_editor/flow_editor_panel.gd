@tool
extends VBoxContainer

var _flow: RWFlow

var _status: Label
var _graph: GraphEdit


func _init() -> void:
    custom_minimum_size.y = 300

    var toolbar := HBoxContainer.new()
    add_child(toolbar)

    _status = Label.new()
    _status.size_flags_horizontal = Control.SIZE_EXPAND_FILL
    toolbar.add_child(_status)

    _graph = GraphEdit.new()
    _graph.size_flags_vertical = Control.SIZE_EXPAND_FILL
    add_child(_graph)

    _update_status()


func edit(flow: RWFlow) -> void:
    _flow = flow
    _update_status()


func _update_status() -> void:
    if not _flow:
        _status.text = "No flow selected."
    elif _flow.resource_path.is_empty():
        _status.text = "Editing: (unsaved flow)"
    else:
        _status.text = "Editing: " + _flow.resource_path
