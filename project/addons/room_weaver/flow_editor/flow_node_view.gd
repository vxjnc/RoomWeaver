@tool
extends GraphNode
## One room of the flow graph: a title, a role selector and a connection port on each side.

signal role_selected(node_id: int, role: int)

const FlowRoles := preload("flow_roles.gd")
const NodeData := preload("node_data.gd")
const Style := preload("flow_editor_style.gd")

var _node_id := 0


func setup(data: NodeData, is_bad: bool) -> void:
    _node_id = data.node.id
    name = Style.node_name(_node_id)
    title = "Room %d" % _node_id
    position_offset = data.position

    # The role is the item id, so it does not depend on the order of the items.
    var role_button := OptionButton.new()
    var roles: Dictionary[int, String] = FlowRoles.roles()
    for role in roles:
        role_button.add_item(roles[role], role)
    role_button.select(role_button.get_item_index(data.node.role))
    role_button.item_selected.connect(_on_item_selected.bind(role_button))
    add_child(role_button)

    # One slot with a port on each side; any number of connections can attach to a port.
    var color := Style.role_color(data.node.role)
    set_slot(0, true, 0, color, true, 0, color)

    if is_bad:
        modulate = Style.BAD_NODE_TINT


func _on_item_selected(index: int, role_button: OptionButton) -> void:
    role_selected.emit(_node_id, role_button.get_item_id(index))
