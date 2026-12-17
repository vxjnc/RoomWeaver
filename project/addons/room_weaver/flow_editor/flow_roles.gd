@tool
extends RefCounted
## Room roles of the core (rw::RoomRole), looked up through ClassDB
## GDScript cannot use an enum of a GDExtension class as a value or as a type.


## RWFlowNode.RoomRole value -> "Start", "Finale" and so on.
static func roles() -> Dictionary[int, String]:
    var result: Dictionary[int, String] = { }
    for constant_name in ClassDB.class_get_enum_constants(&"RWFlowNode", &"RoomRole"):
        var value := ClassDB.class_get_integer_constant(&"RWFlowNode", constant_name)
        result[value] = constant_name.capitalize()
    return result


static func role_name(role: int) -> String:
    var names: Dictionary[int, String] = roles()
    return names[role] if names.has(role) else "?"
