@tool
extends RefCounted
## Reads an RWFlow into editable data and writes it back.
## This is the only place that touches the RWFlow.

const FlowGraph := preload("flow_graph.gd")
const FlowLayout := preload("flow_layout.gd")
const FlowSnapshot := preload("flow_snapshot.gd")
const NodeData := preload("node_data.gd")

## Node positions in the graph view are stored in this metadata entry of the RWFlow resource.
const META_KEY := &"room_weaver_editor"


## Broken data in the resource is dropped, and each kind of drop is reported in `notes`.
static func read(flow: RWFlow, notes: Array[String]) -> FlowSnapshot:
    var result := FlowSnapshot.new()

    var known: Dictionary[int, bool] = { }
    var empty_nodes := 0
    var duplicate_nodes := 0
    for flow_node: RWFlowNode in flow.nodes:
        if flow_node == null:
            empty_nodes += 1
        elif known.has(flow_node.id):
            duplicate_nodes += 1
        else:
            known[flow_node.id] = true
            result.nodes.append(NodeData.new(flow_node.duplicate() as RWFlowNode))

    var broken_edges := 0
    var duplicate_edges := 0
    for edge: Vector2i in flow.edges:
        if edge.x == edge.y or not known.has(edge.x) or not known.has(edge.y):
            broken_edges += 1
        elif FlowGraph.has_edge(result.edges, edge.x, edge.y):
            duplicate_edges += 1
        else:
            result.edges.append(edge)

    if empty_nodes > 0:
        notes.append("Ignored %d empty node slot(s)." % empty_nodes)
    if duplicate_nodes > 0:
        notes.append("Ignored %d node(s) with a duplicate id." % duplicate_nodes)
    if broken_edges > 0:
        notes.append("Ignored %d edge(s) that are loops or refer to a missing node." % broken_edges)
    if duplicate_edges > 0:
        notes.append("Ignored %d duplicate edge(s)." % duplicate_edges)

    var stored_positions := _stored_positions(flow)
    var layout := FlowLayout.auto_layout(result.nodes, result.edges)
    for data in result.nodes:
        data.position = layout[data.node.id]
        if stored_positions.get(data.node.id) is Vector2:
            data.position = stored_positions[data.node.id]

    return result


static func write(flow: RWFlow, nodes: Array[NodeData], edges: Array[Vector2i]) -> void:
    var flow_nodes: Array[RWFlowNode] = []
    var positions: Dictionary[int, Vector2] = { }

    for data in nodes:
        flow_nodes.append(data.node.duplicate() as RWFlowNode)
        positions[data.node.id] = data.position

    var flow_edges: Array[Vector2i] = []
    flow_edges.assign(edges)

    flow.nodes = flow_nodes
    flow.edges = flow_edges
    flow.set_meta(META_KEY, { "positions": positions })
    flow.emit_changed()


## Node positions saved in the resource metadata (id -> Vector2); empty if there are none.
static func _stored_positions(flow: RWFlow) -> Dictionary:
    if not flow.has_meta(META_KEY):
        return { }

    var meta: Variant = flow.get_meta(META_KEY)
    if typeof(meta) != TYPE_DICTIONARY:
        return { }

    var meta_dictionary: Dictionary = meta
    var positions: Variant = meta_dictionary.get("positions")
    if typeof(positions) != TYPE_DICTIONARY:
        return { }

    var result: Dictionary = positions
    return result
