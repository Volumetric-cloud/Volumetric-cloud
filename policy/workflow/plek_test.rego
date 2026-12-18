package workflow

import rego.v1

test_step_plek if {
	workflow_step_plek("test", 2, "run") == "[plek: jobs.test.steps[2].run]"
}

test_trigger_as_text if {
	workflow_has_trigger("pull_request_target") with input as {"on": "pull_request_target"}
}

test_trigger_in_list if {
	workflow_has_trigger("pull_request_target") with input as {"on": ["push", "pull_request_target"]}
}

test_trigger_as_key if {
	workflow_has_trigger("pull_request_target") with input as {"on": {"pull_request_target": null}}
}

# Als de parser de sleutel on als true leest.
test_trigger_under_true_key if {
	workflow_has_trigger("pull_request_target") with input as {"true": {"pull_request_target": null}}
}

test_trigger_absent if {
	not workflow_has_trigger("pull_request_target") with input as {"on": {"pull_request": null}}
}
