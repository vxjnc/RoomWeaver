@tool
extends EditorPlugin

const FlowEditorPanel := preload("flow_editor/flow_editor_panel.gd")

var _panel: FlowEditorPanel
var _button: Button


func _enter_tree() -> void:
    _panel = FlowEditorPanel.new()
    _panel.undo_redo = get_undo_redo()
    _button = add_control_to_bottom_panel(_panel, "Flow")
    _button.hide()


func _exit_tree() -> void:
    if _panel:
        remove_control_from_bottom_panel(_panel)
        _panel.queue_free()
        _panel = null
    _button = null


func _handles(object: Object) -> bool:
    return object is RWFlow


func _edit(object: Object) -> void:
    _panel.edit(object as RWFlow)


func _make_visible(visible: bool) -> void:
    if not _button:
        return

    _button.visible = visible
    if visible:
        make_bottom_panel_item_visible(_panel)
    elif _panel.is_visible_in_tree():
        hide_bottom_panel()
