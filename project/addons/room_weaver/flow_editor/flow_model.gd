@tool
extends RefCounted
## Editable copy of an RWFlow.
## The editor works on this plain GDScript data instead of the RWFlow itself,
## so undo/redo can snapshot it and validation stays cheap.

const FlowGraph := preload("flow_graph.gd")
const FlowIO := preload("flow_io.gd")
const FlowSnapshot := preload("flow_snapshot.gd")
const FlowValidation := preload("flow_validation.gd")
const FlowValidator := preload("flow_validator.gd")
const NodeData := preload("node_data.gd")

var nodes: Array[NodeData] = []
var edges: Array[Vector2i] = []

## What load_from() had to drop (broken data in the resource), so it is never lost silently.
var load_notes: Array[String] = []


func load_from(flow: RWFlow) -> void:
    load_notes.clear()
    restore(FlowIO.read(flow, load_notes))


func save_to(flow: RWFlow) -> void:
    FlowIO.write(flow, nodes, edges)


func validate() -> FlowValidation:
    return FlowValidator.validate(nodes, edges)


func snapshot() -> FlowSnapshot:
    var result := FlowSnapshot.new()
    result.nodes = _copy_nodes(nodes)
    result.edges.assign(edges)
    return result


func restore(source: FlowSnapshot) -> void:
    nodes = _copy_nodes(source.nodes)
    edges.assign(source.edges)


func has_node(id: int) -> bool:
    for data in nodes:
        if data.node.id == id:
            return true
    return false


## Adds a node with the next free id and returns that id.
func add_node(role: int, position: Vector2) -> int:
    var id := 0
    for data in nodes:
        id = maxi(id, data.node.id + 1)

    var node := RWFlowNode.new()
    node.id = id
    node.role = role
    nodes.append(NodeData.new(node, position))
    return id


## Returns false if there is no such node or it already has the role.
func set_role(id: int, role: int) -> bool:
    for data in nodes:
        if data.node.id == id:
            if data.node.role == role:
                return false
            data.node.role = role
            return true
    return false


## Removes the nodes and every edge that touches them. Returns false if nothing was removed.
func remove_nodes(ids: Array[int]) -> bool:
    var kept_nodes: Array[NodeData] = []
    for data in nodes:
        if not ids.has(data.node.id):
            kept_nodes.append(data)
    if kept_nodes.size() == nodes.size():
        return false

    var kept_edges: Array[Vector2i] = []
    for edge in edges:
        if not ids.has(edge.x) and not ids.has(edge.y):
            kept_edges.append(edge)

    nodes = kept_nodes
    edges = kept_edges
    return true


## Returns false if the edge is a loop, a duplicate, or touches a missing node.
func add_edge(a: int, b: int) -> bool:
    if a == b or not has_node(a) or not has_node(b) or FlowGraph.has_edge(edges, a, b):
        return false
    edges.append(Vector2i(a, b))
    return true


func remove_edge(a: int, b: int) -> bool:
    for i in edges.size():
        var edge := edges[i]
        if (edge.x == a and edge.y == b) or (edge.x == b and edge.y == a):
            edges.remove_at(i)
            return true
    return false


## Returns false if no position changed.
func set_positions(positions: Dictionary[int, Vector2]) -> bool:
    var changed := false
    for data in nodes:
        if positions.has(data.node.id) and positions[data.node.id] != data.position:
            data.position = positions[data.node.id]
            changed = true
    return changed


static func _copy_nodes(source: Array[NodeData]) -> Array[NodeData]:
    var result: Array[NodeData] = []
    for data in source:
        result.append(NodeData.new(data.node.duplicate() as RWFlowNode, data.position))
    return result
