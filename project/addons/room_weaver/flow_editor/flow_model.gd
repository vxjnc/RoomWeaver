@tool
extends RefCounted
## Editable copy of an RWFlow. The editor works on this plain GDScript data instead of the RWFlow itself, so undo/redo
## can snapshot it and validation stays cheap. RWFlow is only touched in load_from() and save_to().

## Node positions in the graph view are stored in this metadata entry of the RWFlow resource.
const META_KEY := &"room_weaver_editor"

## Distance between nodes in the automatic layout.
const SPACING := Vector2(280, 160)


## An RWFlowNode (a copy, never the one owned by the resource) plus its position in the graph view.
class NodeData:
    var node: RWFlowNode
    var position: Vector2


    func _init(p_node: RWFlowNode, p_position := Vector2.ZERO) -> void:
        node = p_node
        position = p_position


class Validation:
    ## Human-readable problems; empty if the flow is valid.
    var messages: Array[String] = []
    ## Ids of the nodes to highlight.
    var bad_nodes: Dictionary[int, bool] = { }


    func is_valid() -> bool:
        return messages.is_empty()


## A deep copy of the model state, used by undo/redo.
class Snapshot:
    var nodes: Array[NodeData] = []
    var edges: Array[Vector2i] = []


var nodes: Array[NodeData] = []
var edges: Array[Vector2i] = []

## What load_from() had to drop (broken data in the resource), so it is never lost silently.
var load_notes: Array[String] = []


## "Start", "Finale" and so on. The names come from the constants of RWFlowNode.RoomRole, looked up through ClassDB:
## GDScript cannot use an enum of a GDExtension class as a value or as a type.
static func role_name(role: int) -> String:
    for constant_name in ClassDB.class_get_enum_constants(&"RWFlowNode", &"RoomRole"):
        if ClassDB.class_get_integer_constant(&"RWFlowNode", constant_name) == role:
            return constant_name.capitalize()
    return "?"


func load_from(flow: RWFlow) -> void:
    nodes.clear()
    edges.clear()
    load_notes.clear()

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
            nodes.append(NodeData.new(flow_node.duplicate() as RWFlowNode))

    var broken_edges := 0
    var duplicate_edges := 0
    for edge: Vector2i in flow.edges:
        if edge.x == edge.y or not known.has(edge.x) or not known.has(edge.y):
            broken_edges += 1
        elif has_edge(edge.x, edge.y):
            duplicate_edges += 1
        else:
            edges.append(edge)

    if empty_nodes > 0:
        load_notes.append("Ignored %d empty node slot(s)." % empty_nodes)
    if duplicate_nodes > 0:
        load_notes.append("Ignored %d node(s) with a duplicate id." % duplicate_nodes)
    if broken_edges > 0:
        load_notes.append(
            "Ignored %d edge(s) that are loops or refer to a missing node." % broken_edges
        )
    if duplicate_edges > 0:
        load_notes.append("Ignored %d duplicate edge(s)." % duplicate_edges)

    var stored_positions := _stored_positions(flow)
    var layout := _auto_layout()
    for data in nodes:
        data.position = layout[data.node.id]
        if stored_positions.get(data.node.id) is Vector2:
            data.position = stored_positions[data.node.id]


func save_to(flow: RWFlow) -> void:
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


func snapshot() -> Snapshot:
    var result := Snapshot.new()
    for data in nodes:
        result.nodes.append(NodeData.new(data.node.duplicate() as RWFlowNode, data.position))
    result.edges.assign(edges)
    return result


func restore(source: Snapshot) -> void:
    nodes.clear()
    for data in source.nodes:
        nodes.append(NodeData.new(data.node.duplicate() as RWFlowNode, data.position))
    edges.assign(source.edges)


func has_node(id: int) -> bool:
    for data in nodes:
        if data.node.id == id:
            return true
    return false


func has_edge(a: int, b: int) -> bool:
    for edge in edges:
        if (edge.x == a and edge.y == b) or (edge.x == b and edge.y == a):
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
    if a == b or not has_node(a) or not has_node(b) or has_edge(a, b):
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


## Rules: exactly one Start, at least one Finale, every node is connected to Start, and some Finale can be reached
## from it. Dead ends are fine.
func validate() -> Validation:
    var result := Validation.new()

    var starts: Array[int] = []
    var finales: Array[int] = []
    for data in nodes:
        match data.node.role:
            RWFlowNode.START:
                starts.append(data.node.id)
            RWFlowNode.FINALE:
                finales.append(data.node.id)

    if starts.size() != 1:
        result.messages.append("There must be exactly one Start node (found %d)." % starts.size())
        if starts.size() > 1:
            for id in starts:
                result.bad_nodes[id] = true
    if finales.is_empty():
        result.messages.append("There must be at least one Finale node.")
    if starts.size() != 1:
        return result

    var roots: Array[int] = [starts[0]]
    var reachable: Dictionary[int, int] = _depths(_adjacency(), roots)

    var finale_reachable := false
    for id in finales:
        finale_reachable = finale_reachable or reachable.has(id)
    if not finales.is_empty() and not finale_reachable:
        result.messages.append("There is no path from Start to any Finale.")

    var disconnected: Array[int] = []
    for data in nodes:
        if not reachable.has(data.node.id):
            disconnected.append(data.node.id)
            result.bad_nodes[data.node.id] = true
    if not disconnected.is_empty():
        result.messages.append("Nodes not connected to Start: %s." % _join_ids(disconnected))

    return result


static func _join_ids(ids: Array[int]) -> String:
    return ", ".join(
        PackedStringArray(
            ids.map(
                func(id: int) -> String:
                    return str(id),
            )
        )
    )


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


func _adjacency() -> Dictionary[int, Array]:
    var adjacency: Dictionary[int, Array] = { }
    for data in nodes:
        adjacency[data.node.id] = []
    for edge in edges:
        adjacency[edge.x].append(edge.y)
        adjacency[edge.y].append(edge.x)
    return adjacency


## Breadth-first distances from the roots: id -> steps. Nodes that cannot be reached are not in the result.
static func _depths(adjacency: Dictionary[int, Array], roots: Array[int]) -> Dictionary[int, int]:
    var depth: Dictionary[int, int] = { }
    var queue: Array[int] = []

    for root in roots:
        depth[root] = 0
        queue.append(root)

    var head := 0
    while head < queue.size():
        var id := queue[head]
        head += 1
        for neighbour: int in adjacency[id]:
            if not depth.has(neighbour):
                depth[neighbour] = depth[id] + 1
                queue.append(neighbour)

    return depth


## Layers by distance from Start (or from the first node if there is no Start); unreachable nodes go to the last layer.
func _auto_layout() -> Dictionary[int, Vector2]:
    var roots: Array[int] = []
    for data in nodes:
        if data.node.role == RWFlowNode.START:
            roots.append(data.node.id)
    if roots.is_empty() and not nodes.is_empty():
        roots.append(nodes[0].node.id)

    var depth: Dictionary[int, int] = _depths(_adjacency(), roots)

    var last_depth := 0
    for id: int in depth:
        last_depth = maxi(last_depth, depth[id])

    var rows: Dictionary[int, int] = { }
    var positions: Dictionary[int, Vector2] = { }
    for data in nodes:
        var layer: int = depth.get(data.node.id, last_depth + 1)
        var row: int = rows.get(layer, 0)
        rows[layer] = row + 1
        positions[data.node.id] = Vector2(layer * SPACING.x, row * SPACING.y)
    return positions
