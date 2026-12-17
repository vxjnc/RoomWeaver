class_name GenerationController
extends RefCounted

var _flow: RWFlow
var _generator: RWGenerator

var prefabs_by_id: Dictionary[int, RWRoomPrefab] = { }
var last_error: String = ""


func setup(flow: RWFlow, config: RWGeneratorConfig, room_scenes: Array[PackedScene]) -> bool:
    last_error = ""
    prefabs_by_id.clear()
    _flow = null
    _generator = null

    if flow == null:
        last_error = "Flow is not assigned."
        return false

    if config == null:
        last_error = "GeneratorConfig is not assigned."
        return false

    if room_scenes.is_empty():
        last_error = "No room scenes assigned."
        return false

    var prefabs := RWPrefabBaker.bake_all(room_scenes)
    if prefabs.is_empty():
        last_error = "Failed to bake room scenes."
        return false

    for prefab in prefabs:
        prefabs_by_id[prefab.id] = prefab

    _generator = RWGenerator.new()
    _generator.config = config
    _generator.prefabs = prefabs

    _flow = flow

    return true


func generate(seed: int) -> Dictionary:
    if _generator == null:
        return { "result": null, "elapsed_ms": 0.0, "error": "Generator is not initialized." }

    var start_time := Time.get_ticks_usec()

    var result: RWGenerationResult = _generator.generate(_flow, seed)

    var elapsed_usec := Time.get_ticks_usec() - start_time
    var elapsed_ms := elapsed_usec / 1000.0

    return {
        "result": result,
        "elapsed_ms": elapsed_ms,
        "error": "" if result != null else "Generation returned null.",
    }
