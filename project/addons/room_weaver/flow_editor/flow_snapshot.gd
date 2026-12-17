@tool
extends RefCounted
## A deep copy of the model state, used by undo/redo.

const NodeData := preload("node_data.gd")

var nodes: Array[NodeData] = []
var edges: Array[Vector2i] = []
