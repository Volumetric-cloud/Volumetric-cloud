# Hulpregels voor alle workflow-policies.
#
# Conftest geeft bij YAML geen regelnummers mee. Daarom eindigt elk bericht met de plek als
# pad in de YAML, bijvoorbeeld [plek: jobs.test.steps[0].uses]. Ontbreekt iets in het hele
# bestand, dan is de plek [plek: bestand]. In fase 4 zet een script de plek om naar een regelnummer.
package workflow

import rego.v1

workflow_plek_bestand := "[plek: bestand]"

# De plek van een pad, bijvoorbeeld ["jobs", "test", "steps[0]", "uses"] -> "[plek: jobs.test.steps[0].uses]".
workflow_plek(parts) := sprintf("[plek: %s]", [concat(".", parts)])

# Alle jobs als naam -> instellingen.
workflow_jobs := object.get(input, "jobs", {})

# Alle stappen van alle jobs, elk als [job, nummer van de stap, stap].
workflow_steps contains [job_name, n, step] if {
	some job_name, job in workflow_jobs
	some n, step in object.get(job, "steps", [])
}

# De plek van een sleutel in een stap, bijvoorbeeld "[plek: jobs.test.steps[2].run]".
workflow_step_plek(job_name, n, key) := workflow_plek(["jobs", job_name, sprintf("steps[%d]", [n]), key])

# De triggers onder "on". Een YAML 1.1-parser leest de sleutel on als true; daarom ook "true".
workflow_triggers := object.get(input, "on", object.get(input, "true", {}))

# on: pull_request_target  |  on: [push, pull_request_target]  |  on: {pull_request_target: ...}
workflow_has_trigger(name) if workflow_triggers == name

workflow_has_trigger(name) if {
	is_array(workflow_triggers)
	name in workflow_triggers
}

workflow_has_trigger(name) if {
	is_object(workflow_triggers)
	name in object.keys(workflow_triggers)
}
