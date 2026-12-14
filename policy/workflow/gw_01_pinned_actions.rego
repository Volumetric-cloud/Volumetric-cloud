# GW-01: elke action buiten de eigen repository (ook actions/*) is vastgezet op een volledige commit-SHA.
#
# Toets (catalog.csv): elke uses: met een action buiten de eigen repository, dus ook actions/*,
# eindigt op @ plus een commit-SHA van 40 hex-tekens. Lokale actions (./...) en
# docker://-verwijzingen tellen niet mee.
package workflow

import rego.v1

# Een volledige commit-SHA: @ en daarna precies 40 hexadecimale tekens tot het eind.
gw01_pinned(uses) if regex.match(`@[0-9a-fA-F]{40}$`, uses)

gw01_external(uses) if {
	not startswith(uses, "./")
	not startswith(uses, "docker://")
}

deny contains msg if {
	some entry in workflow_steps
	[job_name, n, step] := entry
	uses := step.uses
	gw01_external(uses)
	not gw01_pinned(uses)
	msg := sprintf("GW-01: action %q is niet vastgezet op een volledige commit-SHA %s", [uses, workflow_step_plek(job_name, n, "uses")])
}
