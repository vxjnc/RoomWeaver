@tool
extends RefCounted
## Runs model changes as undoable actions.
## A state is a snapshot of the whole model,
## so undo and redo are the same step: make a snapshot current.

const FlowModel := preload("flow_model.gd")
const FlowSnapshot := preload("flow_snapshot.gd")

var undo_redo: EditorUndoRedoManager
var model: FlowModel
## The object the history belongs to (the edited RWFlow).
var context: Object
## Called with the snapshot that must become current: on do, undo and redo.
var apply: Callable


## `change` edits the model and returns whether anything changed; nothing is recorded if it did not.
func commit(action_name: String, change: Callable) -> void:
    var before := model.snapshot()
    var changed: bool = change.call()
    var after := model.snapshot()
    model.restore(before)
    if not changed:
        return

    undo_redo.create_action(action_name, UndoRedo.MERGE_DISABLE, context)
    undo_redo.add_do_method(self, &"_apply", after)
    undo_redo.add_undo_method(self, &"_apply", before)
    undo_redo.commit_action()


func _apply(snapshot: FlowSnapshot) -> void:
    apply.call(snapshot)
