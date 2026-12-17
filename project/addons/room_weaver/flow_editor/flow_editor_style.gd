@tool
extends RefCounted
## Colors and naming shared by the views of the Flow editor.

## Keys are RWFlowNode.RoomRole values (int: GDScript cannot use that enum as a type).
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

const NODE_NAME_PREFIX := "node_"


static func role_color(role: int) -> Color:
    return ROLE_COLORS[role] if ROLE_COLORS.has(role) else Color.GRAY


## The name of the GraphNode that shows the flow node with this id.
static func node_name(id: int) -> StringName:
    return StringName(NODE_NAME_PREFIX + str(id))


static func id_of(graph_node_name: StringName) -> int:
    return String(graph_node_name).trim_prefix(NODE_NAME_PREFIX).to_int()
