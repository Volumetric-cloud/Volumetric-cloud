package workflow

import rego.v1

gw03_messages(workflow) := {msg |
	messages := deny with input as workflow
	some msg in messages
	startswith(msg, "GW-03")
}

gw03_job(steps) := {"on": {"pull_request": null}, "jobs": {"test": {"steps": steps}}}

# Zoals fixture GW-03_conform: de titel via een env-variabele.
test_gw03_conform_via_env if {
	count(gw03_messages(gw03_job([{
		"env": {"TITLE": "${{ github.event.pull_request.title }}"},
		"run": "echo \"PR title: $TITLE\"",
	}]))) == 0
}

# Een expressie zonder onvertrouwd veld mag wel.
test_gw03_conform_trusted_field if {
	count(gw03_messages(gw03_job([{"run": "echo ${{ github.sha }} ${{ github.event.pull_request.head.sha }}"}]))) == 0
}

# Zoals fixture GW-03_fout_a: pull request-titel in run.
test_gw03_fout_pr_title if {
	gw03_messages(gw03_job([
		{"run": "python -m pytest"},
		{"run": "echo \"PR title: ${{ github.event.pull_request.title }}\""},
	])) == {`GW-03: een run-stap in job "test" zet een onvertrouwde waarde rechtstreeks in het script; geef hem door via env [plek: jobs.test.steps[1].run]`}
}

# Zoals fixture GW-03_fout_b: head_ref in run.
test_gw03_fout_head_ref if {
	count(gw03_messages(gw03_job([{"run": "echo \"Branch: ${{ github.head_ref }}\""}]))) == 1
}

test_gw03_fout_commit_message if {
	count(gw03_messages(gw03_job([{"run": "echo \"${{ github.event.head_commit.message }}\""}]))) == 1
}

test_gw03_fout_comment_body if {
	count(gw03_messages(gw03_job([{"run": "echo \"${{ github.event.comment.body }}\""}]))) == 1
}

# Twee onvertrouwde velden in één stap geven één melding.
test_gw03_fout_two_fields_one_message if {
	count(gw03_messages(gw03_job([{"run": "echo ${{ github.head_ref }} ${{ github.event.issue.title }}"}]))) == 1
}
