@tool
extends RefCounted
## An RWFlowNode (a copy, never the one owned by the resource) plus its position in the graph view.

var node: RWFlowNode
var position: Vector2


func _init(p_node: RWFlowNode, p_position := Vector2.ZERO) -> void:
    node = p_node
    position = p_position
