@tool
extends RefCounted
## Graph helpers over the nodes and edges of a flow.

const NodeData := preload("node_data.gd")


static func has_edge(edges: Array[Vector2i], a: int, b: int) -> bool:
    for edge in edges:
        if (edge.x == a and edge.y == b) or (edge.x == b and edge.y == a):
            return true
    return false


## Node id -> ids of its neighbours.
static func adjacency(nodes: Array[NodeData], edges: Array[Vector2i]) -> Dictionary[int, Array]:
    var result: Dictionary[int, Array] = { }
    for data in nodes:
        result[data.node.id] = []
    for edge in edges:
        result[edge.x].append(edge.y)
        result[edge.y].append(edge.x)
    return result


## Breadth-first distances from the roots: id -> steps.
## Nodes that cannot be reached are not in the result.
static func depths(
    adjacency_map: Dictionary[int, Array],
    roots: Array[int],
) -> Dictionary[int, int]:
    var depth: Dictionary[int, int] = { }
    var queue: Array[int] = []

    for root in roots:
        depth[root] = 0
        queue.append(root)

    var head := 0
    while head < queue.size():
        var id := queue[head]
        head += 1
        for neighbour: int in adjacency_map[id]:
            if not depth.has(neighbour):
                depth[neighbour] = depth[id] + 1
                queue.append(neighbour)

    return depth
