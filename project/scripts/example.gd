extends Node2D

@export_group("Generation")
@export var flow: RWFlow
@export var generator_config: RWGeneratorConfig
@export var room_scenes: Array[PackedScene] = []

@export_group("Seed")
@export var initial_seed: int = 0

@onready var _renderer: LayoutRenderer = $Generated
@onready var _debug_panel: DebugPanel = $CanvasLayer/DebugPanel

var _generation_controller: GenerationController

var _seed: int
var _is_generating: bool = false


func _ready() -> void:
    _seed = initial_seed
    _debug_panel.regenerate_requested.connect(_on_regenerate_requested)

    _generation_controller = GenerationController.new()
    if not _generation_controller.setup(flow, generator_config, room_scenes):
        _debug_panel.show_error(_generation_controller.last_error)
        return

    _run_generation()


func _on_regenerate_requested() -> void:
    if _is_generating:
        return

    _seed += 1
    _run_generation()


func _run_generation() -> void:
    if _is_generating:
        return

    _is_generating = true
    _debug_panel.set_generating(_seed)

    var generation_data := _generation_controller.generate(_seed)

    var result_variant: Variant = generation_data.get("result")
    if result_variant is not RWGenerationResult:
        push_error("Generation result is missing or has an invalid type.")
        return
    var result: RWGenerationResult = result_variant

    var elapsed_ms: float = generation_data.get("elapsed_ms", 0.0)
    var error: String = generation_data.get("error", "")

    if result == null:
        _debug_panel.show_failure(error, elapsed_ms)
        _is_generating = false
        return

    if not result.is_success():
        _debug_panel.show_failure("No layout found.", elapsed_ms, result)
        _is_generating = false
        return

    var rendered := _renderer.display_layout(result.layout, _generation_controller.prefabs_by_id)
    if not rendered:
        _debug_panel.show_failure("Failed to render layout.", elapsed_ms, result)
        _is_generating = false
        return

    _debug_panel.show_success(result, elapsed_ms)
    _is_generating = false
