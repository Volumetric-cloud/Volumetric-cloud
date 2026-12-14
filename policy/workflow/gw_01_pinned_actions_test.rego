package workflow

import rego.v1

gw01_messages(workflow) := {msg |
	messages := deny with input as workflow
	some msg in messages
	startswith(msg, "GW-01")
}

gw01_job(steps) := {"on": {"push": null}, "jobs": {"test": {"steps": steps}}}

# Zoals fixture GW-01_conform: twee actions op een SHA en een lokale action.
test_gw01_conform_sha_and_local if {
	count(gw01_messages(gw01_job([
		{"uses": "actions/checkout@0123456789abcdef0123456789abcdef01234567"},
		{"uses": "actions/setup-python@89abcdef0123456789abcdef0123456789abcdef"},
		{"uses": "./.github/actions/lint"},
		{"run": "python -m pytest"},
	]))) == 0
}

test_gw01_conform_docker_reference if {
	count(gw01_messages(gw01_job([{"uses": "docker://alpine:3.20"}]))) == 0
}

# Zoals fixture GW-01_fout_a: actions/checkout op een tag.
test_gw01_fout_tag if {
	gw01_messages(gw01_job([{"uses": "actions/checkout@v4"}])) == {`GW-01: action "actions/checkout@v4" is niet vastgezet op een volledige commit-SHA [plek: jobs.test.steps[0].uses]`}
}

# Een verkorte SHA is niet genoeg.
test_gw01_fout_short_sha if {
	count(gw01_messages(gw01_job([{"uses": "actions/checkout@11d5960"}]))) == 1
}

test_gw01_fout_branch if {
	count(gw01_messages(gw01_job([{"uses": "some-org/some-action@main"}]))) == 1
}

# Twee niet-vastgezette actions geven twee meldingen met een eigen plek.
test_gw01_fout_two_actions if {
	count(gw01_messages(gw01_job([{"uses": "actions/checkout@v4"}, {"uses": "actions/setup-python@v5"}]))) == 2
}
