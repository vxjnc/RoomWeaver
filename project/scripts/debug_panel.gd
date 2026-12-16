class_name DebugPanel
extends PanelContainer

signal regenerate_requested

@onready var _regenerate_button: Button = %Regenerate
@onready var _status_label: Label = %Status
@onready var _seed_label: Label = %Seed
@onready var _time_label: Label = %GenerationTime
@onready var _iterations_label: Label = %Iterations
@onready var _stop_reason_label: Label = %StopReason
@onready var _rooms_label: Label = %Rooms
@onready var _connections_label: Label = %Connections


func _ready() -> void:
    _status_label.text = "Ready"
    _seed_label.text = "Seed: -"
    _time_label.text = "Generation time: -"
    _iterations_label.text = "Iterations: -"
    _stop_reason_label.text = "Stop reason: -"
    _rooms_label.text = "Rooms: -"
    _connections_label.text = "Connections: -"
    _regenerate_button.text = "Regenerate"
    _regenerate_button.pressed.connect(_on_regenerate_pressed)


func _on_regenerate_pressed() -> void:
    regenerate_requested.emit()


func set_generating(seed: int) -> void:
    _regenerate_button.disabled = true
    _status_label.text = "Generating..."
    _seed_label.text = "Seed: %d" % seed


func show_success(result: RWGenerationResult, elapsed_ms: float) -> void:
    _regenerate_button.disabled = false
    _status_label.text = "Success"
    _time_label.text = "Generation time: %.3f ms" % elapsed_ms
    _iterations_label.text = ("Iterations: %d" % result.iterations)
    _stop_reason_label.text = ("Stop reason: %s" % str(result.stop_reason))
    _rooms_label.text = ("Rooms: %d" % result.layout.rooms.size())
    _connections_label.text = ("Connections: %d" % result.layout.connections.size())


func show_failure(message: String, elapsed_ms: float, result: RWGenerationResult = null) -> void:
    _regenerate_button.disabled = false
    _status_label.text = "Failed: %s" % message
    _time_label.text = "Generation time: %.3f ms" % elapsed_ms
    if result == null:
        _iterations_label.text = "Iterations: -"
        _stop_reason_label.text = "Stop reason: -"
        _rooms_label.text = "Rooms: -"
        _connections_label.text = "Connections: -"
        return

    _iterations_label.text = ("Iterations: %d" % result.iterations)
    _stop_reason_label.text = ("Stop reason: %s" % str(result.stop_reason))

    if result.is_success():
        _rooms_label.text = ("Rooms: %d" % result.layout.rooms.size())
        _connections_label.text = ("Connections: %d" % result.layout.connections.size())
    else:
        _rooms_label.text = "Rooms: 0"
        _connections_label.text = "Connections: 0"


func show_error(message: String) -> void:
    _regenerate_button.disabled = false
    _status_label.text = "Error: %s" % message
