# GW-03: geen onvertrouwde github.event-waarden of head_ref rechtstreeks in een run-stap.
#
# Toets (catalog.csv): geen ${{ }}-expressie in een run-stap met een onvertrouwd veld:
# github.head_ref, of een github.event-veld dat een buitenstaander kan kiezen (lijst uit de
# GitHub-richtlijn over script injection). Via een env-variabele doorgeven is conform.
package workflow

import rego.v1

# De onvertrouwde velden, als reguliere expressies.
gw03_untrusted_fields := [
	`github\.head_ref`,
	`github\.event\.(issue|pull_request)\.(title|body)`,
	`github\.event\.(comment|review)\.body`,
	`github\.event\.pull_request\.head\.(ref|label|repo\.default_branch)`,
	`github\.event\.(commits(\.\*|\[[^\]]*\])|head_commit)\.(message|author\.(name|email))`,
	`github\.event\.pages(\.\*|\[[^\]]*\])\.page_name`,
]

# Waar in het script staat een ${{ }}-expressie met een onvertrouwd veld?
gw03_uses_untrusted(script) if {
	some expression in regex.find_n(`\$\{\{[^}]*\}\}`, script, -1)
	some field in gw03_untrusted_fields
	regex.match(field, expression)
}

# Eén melding per run-stap, ook als er meer onvertrouwde velden in staan.
deny contains msg if {
	some entry in workflow_steps
	[job_name, n, step] := entry
	gw03_uses_untrusted(step.run)
	msg := sprintf("GW-03: een run-stap in job %q zet een onvertrouwde waarde rechtstreeks in het script; geef hem door via env %s", [job_name, workflow_step_plek(job_name, n, "run")])
}
