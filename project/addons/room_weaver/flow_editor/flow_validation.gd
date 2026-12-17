@tool
extends RefCounted
## The result of validating a flow.

## Human-readable problems; empty if the flow is valid.
var messages: Array[String] = []
## Ids of the nodes to highlight.
var bad_nodes: Dictionary[int, bool] = { }


func is_valid() -> bool:
    return messages.is_empty()
