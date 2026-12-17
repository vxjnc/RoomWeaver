@tool
extends RefCounted
## Automatic placement of nodes in the graph view.

const FlowGraph := preload("flow_graph.gd")
const NodeData := preload("node_data.gd")

## Distance between nodes.
const SPACING := Vector2(280, 160)


## Layers by distance from Start (or from the first node if there is no Start);
## unreachable nodes go to the last layer.
static func auto_layout(nodes: Array[NodeData], edges: Array[Vector2i]) -> Dictionary[int, Vector2]:
    var roots: Array[int] = []
    for data in nodes:
        if data.node.role == RWFlowNode.START:
            roots.append(data.node.id)
    if roots.is_empty() and not nodes.is_empty():
        roots.append(nodes[0].node.id)

    var depth: Dictionary[int, int] = FlowGraph.depths(FlowGraph.adjacency(nodes, edges), roots)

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
