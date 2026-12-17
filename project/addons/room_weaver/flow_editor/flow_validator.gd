@tool
extends RefCounted
## Rules for a valid flow: exactly one Start, at least one Finale,
## every node is connected to Start, and some Finale can be reached from it. Dead ends are fine.

const FlowGraph := preload("flow_graph.gd")
const FlowValidation := preload("flow_validation.gd")
const NodeData := preload("node_data.gd")


static func validate(nodes: Array[NodeData], edges: Array[Vector2i]) -> FlowValidation:
    var result := FlowValidation.new()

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
    var reachable: Dictionary[int, int] = FlowGraph.depths(FlowGraph.adjacency(nodes, edges), roots)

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
