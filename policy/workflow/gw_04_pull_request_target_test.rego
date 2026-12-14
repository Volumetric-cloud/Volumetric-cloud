package workflow

import rego.v1

gw04_messages(workflow) := {msg |
	messages := deny with input as workflow
	some msg in messages
	startswith(msg, "GW-04")
}

gw04_checkout(ref) := {"uses": "actions/checkout@0123456789abcdef0123456789abcdef01234567", "with": {"ref": ref}}

# Zoals fixture GW-04_conform: pull_request_target, checkout zonder ref (de basisbranch).
test_gw04_conform_checkout_without_ref if {
	count(gw04_messages({"on": {"pull_request_target": null}, "jobs": {"check": {"steps": [
		{"uses": "actions/checkout@0123456789abcdef0123456789abcdef01234567"},
	]}}})) == 0
}

# Een gewone pull_request-trigger met een checkout van de pull request mag wel.
test_gw04_conform_pull_request_trigger if {
	count(gw04_messages({"on": {"pull_request": null}, "jobs": {"check": {"steps": [
		gw04_checkout("${{ github.event.pull_request.head.sha }}"),
	]}}})) == 0
}

# Zoals fixture GW-04_fout_a.
test_gw04_fout_head_sha if {
	gw04_messages({"on": {"pull_request_target": null}, "jobs": {"check": {"steps": [
		gw04_checkout("${{ github.event.pull_request.head.sha }}"),
	]}}}) == {`GW-04: pull_request_target checkt de code uit de pull request uit [plek: jobs.check.steps[0].with.ref]`}
}

test_gw04_fout_head_ref if {
	count(gw04_messages({"on": ["pull_request_target"], "jobs": {"check": {"steps": [
		gw04_checkout("${{ github.head_ref }}"),
	]}}})) == 1
}

# Als de parser de sleutel on als true leest.
test_gw04_fout_on_read_as_true if {
	count(gw04_messages({"true": {"pull_request_target": null}, "jobs": {"check": {"steps": [
		gw04_checkout("${{ github.event.pull_request.head.ref }}"),
	]}}})) == 1
}
