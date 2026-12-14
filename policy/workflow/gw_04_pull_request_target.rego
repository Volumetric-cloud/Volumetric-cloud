# GW-04: geen pull_request_target samen met een checkout van de pull-request-code.
#
# Toets (catalog.csv): geen workflow met trigger pull_request_target die de code uit de pull
# request uitcheckt: actions/checkout met ref naar github.event.pull_request.head.* of github.head_ref.
package workflow

import rego.v1

gw04_pull_request_code := [`github\.event\.pull_request\.head\.`, `github\.head_ref`]

deny contains msg if {
	workflow_has_trigger("pull_request_target")
	some entry in workflow_steps
	[job_name, n, step] := entry
	startswith(step.uses, "actions/checkout@")

	# "with" is een sleutelwoord in Rego, daarom step["with"] in plaats van step.with.
	ref := step["with"].ref
	some pattern in gw04_pull_request_code
	regex.match(pattern, ref)
	msg := sprintf("GW-04: pull_request_target checkt de code uit de pull request uit %s", [workflow_plek(["jobs", job_name, sprintf("steps[%d]", [n]), "with", "ref"])])
}
